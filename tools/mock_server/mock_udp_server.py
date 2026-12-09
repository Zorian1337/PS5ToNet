#!/usr/bin/env python3
"""Local UDP mock server for PS5ToNet (ps5_udpvoice).

Zero-dependency (Python 3.8+ standard library only) listener that speaks the
custom UDP voice/control protocol implemented in `src/udpvoice_proto.cpp`, so a
PS5 running `ps5_udpvoice.elf` can be tested over LAN without the remote
(upstream) server.

Two modes:
  --mode echo     Loop incoming voice packets back to the sender (headset
                  self-test: speak into the PS5 and hear yourself).
  --mode record   Log control/handshake/heartbeat packets to JSONL and save
                  incoming audio frames to per-peer WAV/raw files.

Both modes always answer the transport handshake (Syn -> SynAck, Join -> Ready)
and reply to Ping with Pong, because the payload expects a peer on the other end.

Wire format (see AUDIT.md for the full derivation): 78-byte little-endian header
followed by `payload_length` bytes of payload.
"""

from __future__ import annotations

import argparse
import base64
import json
import os
import signal
import socket
import struct
import sys
import time
import wave
from dataclasses import dataclass, field

# ---------------------------------------------------------------------------
# Protocol constants (mirror of src/udpvoice_proto.hpp)
# ---------------------------------------------------------------------------

MAGIC = 0x4E43          # "CN" little-endian
VERSION = 2
HEADER_LEN = 78         # 0x00..0x4D inclusive
DEFAULT_TTL = 7
DEFAULT_PORT = 4203
PING_PAYLOAD = b"<PING>"

# 0x00 u16 magic | 0x02 u8 ver | 0x03 u8 hdr_len | 0x04 i32 payload_len
# 0x08 i64 sent_at_ms | 0x10 u64 packet_id
# 0x18 u8 type | 0x19 u8 action | 0x1A u8 encoding | 0x1B u8 encryption | 0x1C u8 route
# 0x1D 16B origin_peer_id | 0x2D 16B last_hop_id | 0x3D 16B recipient_peer_id | 0x4D u8 ttl
HEADER_FMT = "<HBBIqQBBBBB16s16s16sB"
assert struct.calcsize(HEADER_FMT) == HEADER_LEN, struct.calcsize(HEADER_FMT)


class PacketType:
    NONE, CONTROL, PEER, DATA = 0, 1, 2, 3


class PacketAction:
    NONE, SYN, SYN_ACK, ACK, READY, JOIN, LEAVE, PING, PONG, VOICE = range(10)


class PacketRoute:
    NONE, DIRECT, BROADCAST, GOSSIP = range(4)


TYPE_NAMES = {0: "None", 1: "Control", 2: "Peer", 3: "Data"}
ACTION_NAMES = {
    0: "None", 1: "Syn", 2: "SynAck", 3: "Ack", 4: "Ready",
    5: "Join", 6: "Leave", 7: "Ping", 8: "Pong", 9: "Voice",
}


# ---------------------------------------------------------------------------
# Header codec
# ---------------------------------------------------------------------------

@dataclass
class Header:
    magic: int = MAGIC
    version: int = VERSION
    header_length: int = HEADER_LEN
    payload_length: int = 0
    sent_at_ms: int = 0
    packet_id: int = 0
    type: int = PacketType.NONE
    action: int = PacketAction.NONE
    encoding: int = 0
    encryption: int = 0
    route: int = PacketRoute.NONE
    origin_peer_id: bytes = b"\x00" * 16
    last_hop_id: bytes = b"\x00" * 16
    recipient_peer_id: bytes = b"\x00" * 16
    ttl: int = DEFAULT_TTL

    def describe(self) -> str:
        return (
            f"{TYPE_NAMES.get(self.type, self.type)}/"
            f"{ACTION_NAMES.get(self.action, self.action)} "
            f"peer={guid_to_string(self.origin_peer_id)} "
            f"len={self.payload_length} ttl={self.ttl}"
        )


def guid_to_string(g: bytes) -> str:
    """16-byte .NET Guid (mixed endian) -> canonical 8-4-4-4-12 text."""
    a, b, c = struct.unpack_from("<IHH", g, 0)
    return (
        f"{a:08x}-{b:04x}-{c:04x}-{g[8]:02x}{g[9]:02x}-"
        f"{''.join(f'{x:02x}' for x in g[10:16])}"
    )


def guid_from_string(text: str) -> bytes:
    parts = text.replace("{", "").replace("}", "").split("-")
    if len(parts) != 5:
        raise ValueError(f"not a GUID: {text!r}")
    a = int(parts[0], 16)
    b = int(parts[1], 16)
    c = int(parts[2], 16)
    d = bytes.fromhex(parts[3])
    e = bytes.fromhex(parts[4])
    return struct.pack("<IHH", a, b, c) + d + e


def decode(datagram: bytes) -> tuple[Header, bytes] | None:
    """Parse a datagram; returns None if it is not a valid protocol packet."""
    if len(datagram) < HEADER_LEN:
        return None
    (magic, version, hdr_len, payload_len, sent_at, packet_id, ptype, action,
     enc, encryption, route, origin, last_hop, recipient, ttl) = struct.unpack_from(
        HEADER_FMT, datagram, 0)
    if magic != MAGIC or version != VERSION or hdr_len != HEADER_LEN:
        return None
    if payload_len < 0 or payload_len > len(datagram) - HEADER_LEN:
        return None
    hdr = Header(
        magic=magic, version=version, header_length=hdr_len,
        payload_length=payload_len, sent_at_ms=sent_at, packet_id=packet_id,
        type=ptype, action=action, encoding=enc, encryption=encryption,
        route=route, origin_peer_id=origin, last_hop_id=last_hop,
        recipient_peer_id=recipient, ttl=ttl,
    )
    return hdr, datagram[HEADER_LEN:HEADER_LEN + payload_len]


def encode(hdr: Header, payload: bytes = b"") -> bytes:
    hdr.payload_length = len(payload)
    if not hdr.sent_at_ms:
        hdr.sent_at_ms = int(time.time() * 1000)
    return struct.pack(
        HEADER_FMT, hdr.magic, hdr.version, hdr.header_length, hdr.payload_length,
        hdr.sent_at_ms, hdr.packet_id, hdr.type, hdr.action, hdr.encoding,
        hdr.encryption, hdr.route, hdr.origin_peer_id, hdr.last_hop_id,
        hdr.recipient_peer_id, hdr.ttl,
    ) + payload


# ---------------------------------------------------------------------------
# Audio sinks
# ---------------------------------------------------------------------------

class PeerAudioWriter:
    """Writes one peer's stream as both a playable WAV and a raw PCM file."""

    def __init__(self, out_dir: str, peer: str, sample_rate: int, channels: int):
        self.path_wav = os.path.join(out_dir, f"{peer}.wav")
        self.path_raw = os.path.join(out_dir, f"{peer}.pcm16")
        self.frames = 0
        self.bytes_written = 0
        self._wav = wave.open(self.path_wav, "wb")
        self._wav.setnchannels(channels)
        self._wav.setsampwidth(2)
        self._wav.setframerate(sample_rate)
        self._raw = open(self.path_raw, "ab")

    def write(self, pcm: bytes) -> None:
        if not pcm:
            return
        self._wav.writeframes(pcm)
        self._raw.write(pcm)
        self.frames += len(pcm) // 2
        self.bytes_written += len(pcm)

    def close(self) -> None:
        try:
            self._wav.close()
        finally:
            self._raw.close()

    def summary(self) -> str:
        secs = self.frames / max(1, self._wav.getframerate())
        return f"{os.path.basename(self.path_wav)}: {self.frames} samples ({secs:.1f}s), {self.bytes_written} bytes"


def try_parse_chat_voice(payload: bytes) -> bytes | None:
    """Detect the JSON chat dialect (ContentType=1 + base64 Voice) and decode it.

    The payload transport in `udp_client.cpp` sends raw PCM in a Voice action,
    but `udpvoice_proto.cpp` also defines a JSON chat envelope. Accept both so
    recordings are not silently empty when the other dialect is in use.
    """
    if not payload.startswith(b"{"):
        return None
    try:
        obj = json.loads(payload.decode("utf-8", "strict"))
    except Exception:
        return None
    if not isinstance(obj, dict):
        return None
    if obj.get("ContentType", obj.get("contentType")) != 1:
        return None
    voice = obj.get("Voice", obj.get("voice"))
    if not isinstance(voice, str):
        return None
    try:
        return base64.b64decode(voice, validate=False)
    except Exception:
        return None


# ---------------------------------------------------------------------------
# Server
# ---------------------------------------------------------------------------

@dataclass
class PeerInfo:
    addr: tuple
    peer_id: bytes
    packets: int = 0
    voice_packets: int = 0
    voice_bytes: int = 0
    first_seen: float = field(default_factory=time.time)
    last_seen: float = field(default_factory=time.time)


class MockServer:
    def __init__(self, host: str, port: int, mode: str, out_dir: str,
                 sample_rate: int, channels: int, verbose: bool):
        self.host = host
        self.port = port
        self.mode = mode
        self.out_dir = out_dir
        self.sample_rate = sample_rate
        self.channels = channels
        self.verbose = verbose
        self.peers: dict[tuple, PeerInfo] = {}
        self.writers: dict[tuple, PeerAudioWriter] = {}
        self.packet_id = 0
        self.control_log = None
        self.running = True
        self.rx_packets = 0
        self.rx_bytes = 0
        self.bad_packets = 0
        self.echo_packets = 0
        self.pongs = 0
        # Stable server identity so the PS5 sees a consistent peer across restarts.
        self.server_guid = guid_from_string("00000000-0000-4000-8000-706535756476")
        os.makedirs(out_dir, exist_ok=True)

    # -- lifecycle ---------------------------------------------------------

    def open(self) -> None:
        self.sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        self.sock.bind((self.host, self.port))
        self.sock.settimeout(0.5)
        if self.mode == "record":
            audio_dir = os.path.join(self.out_dir, "audio")
            os.makedirs(audio_dir, exist_ok=True)
            path = os.path.join(self.out_dir, "control_log.jsonl")
            self.control_log = open(path, "a", encoding="utf-8")
            print(f"[record] control log -> {path}")
            print(f"[record] audio dir   -> {audio_dir}")

    def close(self) -> None:
        for w in self.writers.values():
            w.close()
        self.writers.clear()
        if self.control_log:
            self.control_log.close()
            self.control_log = None
        try:
            self.sock.close()
        except Exception:
            pass

    def next_packet_id(self) -> int:
        self.packet_id += 1
        return self.packet_id

    def send(self, addr: tuple, ptype: int, action: int, payload: bytes = b"",
             route: int = PacketRoute.DIRECT, recipient: bytes = b"\x00" * 16) -> None:
        hdr = Header(
            type=ptype, action=action, route=route,
            origin_peer_id=self.server_guid, last_hop_id=self.server_guid,
            recipient_peer_id=recipient, packet_id=self.next_packet_id(),
            sent_at_ms=int(time.time() * 1000),
        )
        try:
            self.sock.sendto(encode(hdr, payload), addr)
        except OSError as exc:
            print(f"[warn] send to {addr} failed: {exc}", file=sys.stderr)

    # -- packet handling ---------------------------------------------------

    def handle(self, data: bytes, addr: tuple) -> None:
        parsed = decode(data)
        if parsed is None:
            self.bad_packets += 1
            if self.verbose:
                print(f"[drop] {addr} {len(data)}B not a ps5_udpvoice packet")
            return
        hdr, payload = parsed
        self.rx_packets += 1
        self.rx_bytes += len(data)

        peer = self.peers.get(addr)
        if peer is None:
            peer = PeerInfo(addr=addr, peer_id=hdr.origin_peer_id)
            self.peers[addr] = peer
            print(f"[peer] {addr[0]}:{addr[1]} joined as {guid_to_string(hdr.origin_peer_id)}")
        peer.packets += 1
        peer.last_seen = time.time()

        if self.control_log is not None and hdr.action != PacketAction.VOICE:
            self.control_log.write(json.dumps({
                "t": round(time.time(), 3),
                "from": f"{addr[0]}:{addr[1]}",
                "type": TYPE_NAMES.get(hdr.type, hdr.type),
                "action": ACTION_NAMES.get(hdr.action, hdr.action),
                "route": hdr.route,
                "packet_id": hdr.packet_id,
                "payload_len": hdr.payload_length,
                "ttl": hdr.ttl,
                "origin": guid_to_string(hdr.origin_peer_id),
            }) + "\n")
            self.control_log.flush()

        if hdr.action == PacketAction.SYN:
            self.send(addr, PacketType.CONTROL, PacketAction.SYN_ACK)
            if self.verbose:
                print(f"[rx] {addr} Syn -> SynAck")
        elif hdr.action == PacketAction.JOIN:
            self.send(addr, PacketType.PEER, PacketAction.READY,
                      recipient=hdr.origin_peer_id)
            if self.verbose:
                print(f"[rx] {addr} Join -> Ready")
        elif hdr.action == PacketAction.PING:
            self.send(addr, PacketType.DATA, PacketAction.PONG,
                      recipient=hdr.origin_peer_id)
            self.pongs += 1
            if self.verbose:
                print(f"[rx] {addr} Ping -> Pong")
        elif hdr.action == PacketAction.LEAVE:
            print(f"[peer] {addr[0]}:{addr[1]} left")
        elif hdr.action == PacketAction.VOICE:
            self.handle_voice(addr, hdr, payload)
        else:
            if self.verbose:
                print(f"[rx] {addr} {hdr.describe()}")

    def handle_voice(self, addr: tuple, hdr: Header, payload: bytes) -> None:
        peer = self.peers[addr]
        pcm = payload
        chat = try_parse_chat_voice(payload)
        if chat is not None:
            pcm = chat
            if self.verbose:
                print(f"[rx] {addr} chat-voice JSON frame -> {len(pcm)}B PCM")
        peer.voice_packets += 1
        peer.voice_bytes += len(pcm)

        if self.mode == "record":
            writer = self.writers.get(addr)
            if writer is None:
                name = guid_to_string(hdr.origin_peer_id)
                writer = PeerAudioWriter(os.path.join(self.out_dir, "audio"),
                                         name, self.sample_rate, self.channels)
                self.writers[addr] = writer
                print(f"[record] capturing {name} from {addr[0]}:{addr[1]} -> {writer.path_wav}")
            writer.write(pcm)
        elif self.mode == "echo":
            self.send(addr, PacketType.DATA, PacketAction.VOICE, pcm,
                      route=PacketRoute.DIRECT, recipient=hdr.origin_peer_id)
            self.echo_packets += 1
            if self.verbose:
                print(f"[rx] {addr} Voice {len(pcm)}B -> echoed")

    # -- main loop ---------------------------------------------------------

    def serve_forever(self) -> None:
        while self.running:
            try:
                data, addr = self.sock.recvfrom(65535)
            except socket.timeout:
                continue
            except OSError:
                break
            try:
                self.handle(data, addr)
            except Exception as exc:  # never die on a single bad packet
                print(f"[warn] handler error from {addr}: {exc}", file=sys.stderr)

    def stop(self) -> None:
        self.running = False

    def report(self) -> str:
        lines = [
            "",
            "==== mock server summary ====",
            f"mode: {self.mode}   bind: {self.host}:{self.port}",
            f"rx packets: {self.rx_packets}   rx bytes: {self.rx_bytes}   "
            f"malformed: {self.bad_packets}",
            f"pongs sent: {self.pongs}   voice echoed: {self.echo_packets}",
        ]
        for addr, peer in self.peers.items():
            lines.append(
                f"peer {addr[0]}:{addr[1]} {guid_to_string(peer.peer_id)} "
                f"packets={peer.packets} voice={peer.voice_packets} "
                f"audio={peer.voice_bytes}B")
        for w in self.writers.values():
            lines.append("  " + w.summary())
        return "\n".join(lines)


# ---------------------------------------------------------------------------
# CLI
# ---------------------------------------------------------------------------

def lan_hint(host: str) -> str:
    if host not in ("0.0.0.0", ""):
        return host
    try:
        probe = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        probe.connect(("8.8.8.8", 53))
        ip = probe.getsockname()[0]
        probe.close()
        return ip
    except OSError:
        return "<your-LAN-IP>"


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(
        description="Local UDP mock server for PS5ToNet (ps5_udpvoice).")
    ap.add_argument("--host", default="0.0.0.0",
                    help="bind address (default 0.0.0.0 so the PS5 can reach it)")
    ap.add_argument("--port", type=int, default=DEFAULT_PORT,
                    help=f"UDP port (default {DEFAULT_PORT})")
    ap.add_argument("--mode", choices=("echo", "record"), default="echo",
                    help="echo = loop voice back to sender; record = save audio + control log")
    ap.add_argument("--out", default="mock_capture",
                    help="output directory for --mode record (default ./mock_capture)")
    ap.add_argument("--sample-rate", type=int, default=48000,
                    help="WAV sample rate of incoming PCM (default 48000, the payload's capture rate)")
    ap.add_argument("--channels", type=int, default=1, choices=(1, 2),
                    help="WAV channel count of incoming PCM (default 1 = mono)")
    ap.add_argument("--verbose", "-v", action="store_true",
                    help="log every packet")
    args = ap.parse_args(argv)

    server = MockServer(args.host, args.port, args.mode, args.out,
                        args.sample_rate, args.channels, args.verbose)
    server.open()

    print("ps5_udpvoice mock server")
    print(f"  mode     : {args.mode}")
    print(f"  bind     : {args.host}:{args.port}")
    print(f"  LAN hint : point the PS5 at {lan_hint(args.host)}:{args.port}")
    if args.mode == "record":
        print(f"  output   : {os.path.abspath(args.out)}")
    print("  Ctrl+C to stop")
    print()

    def _shutdown(_signum=None, _frame=None):
        server.stop()

    try:
        signal.signal(signal.SIGINT, _shutdown)
        if hasattr(signal, "SIGTERM"):
            signal.signal(signal.SIGTERM, _shutdown)
    except ValueError:
        pass  # not in main thread (tests)

    try:
        server.serve_forever()
    finally:
        print(server.report())
        server.close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
