# PS5ToNet protocol audit (read-only)

Scope: `Zorian1337/PS5ToNet` as cloned at handoff time, commit `4ae39d3` (branch
`main`, `refs/heads/main` = `4ae39d3e067a596cfa33fd09396ac0592f43dc93`).
No file under `src/` or `caves/` was modified. Everything below is derived from
source only; nothing was observed on a console.

---

## 1. Wire packet structure

Source of truth: `src/udpvoice_proto.hpp`, `src/udpvoice_proto.cpp`
(`serialize_packet` / `parse_packet`), and the hand-rolled sender in
`src/udp_client.cpp` (`UdpClient::send_packet`).

### Header — fixed 78 bytes (`kHeaderLength = 0x4E`), little-endian

| Offset | Size | Type | Field | Notes |
|---|---|---|---|---|
| 0x00 | 2 | u16 | `magic` | `0x4E43` ("CN"); reject anything else |
| 0x02 | 1 | u8 | `version` | `2`; reject other versions |
| 0x03 | 1 | u8 | `header_length` | `78`; must equal 78 or the packet is dropped |
| 0x04 | 4 | i32 | `payload_length` | signed; must be `>= 0` and `<= datagram - 78` |
| 0x08 | 8 | i64 | `sent_at_ms` | Unix epoch ms |
| 0x10 | 8 | u64 | `packet_id` | sender-local counter |
| 0x18 | 1 | u8 | `type` | 0 None, 1 Control, 2 Peer, 3 Data |
| 0x19 | 1 | u8 | `action` | 0 None, 1 Syn, 2 SynAck, 3 Ack, 4 Ready, 5 Join, 6 Leave, 7 Ping, 8 Pong, 9 Voice |
| 0x1A | 1 | u8 | `encoding` | 0 None only (no other value implemented) |
| 0x1B | 1 | u8 | `encryption` | 0 None only — **traffic is plaintext** |
| 0x1C | 1 | u8 | `route` | 0 None, 1 Direct, 2 Broadcast, 3 Gossip |
| 0x1D | 16 | bytes | `origin_peer_id` | .NET `Guid` layout |
| 0x2D | 16 | bytes | `last_hop_id` | |
| 0x3D | 16 | bytes | `recipient_peer_id` | all-zero = no specific target |
| 0x4D | 1 | u8 | `ttl` | default 7 |

Payload follows immediately at 0x4E. There is **no room/member ID field** and no
length prefix beyond `payload_length`.

### GUID encoding

16 raw bytes in .NET `Guid` mixed-endian order: `Data1` u32 LE, `Data2` u16 LE,
`Data3` u16 LE, then `Data4[8]` big-endian. Text form is
`%08x-%04x-%04x-%02x%02x-%02x...` reading Data1/2/3 numerically and Data4 bytewise
(`guid_to_string`, `udpvoice_proto.cpp:188`). A mock server that echoes GUIDs
back must preserve these bytes verbatim rather than re-parsing text.

### Two payload dialects exist in the tree

1. **Raw PCM voice (what the payload actually sends).** `UdpClient::send_voice`
   → `send_packet(Data, Voice, pcm)`. Payload = `kFrameSamples = 256` mono S16
   samples = **512 bytes**, 48 kHz, captured by `sceAudioInInput`
   (`src/ps5_audio.cpp:21-22, 95-99`). No header, no base64, no framing.
2. **JSON chat envelope (defined but unused by the client path).**
   `serialize_chat_voice_json` emits
   `{"PeerId":..,"Nickname":..,"ContentType":1,"Message":null,"Voice":"<base64>"}`
   with `ContentType` 0 = Message, 1 = Voice, 2 = Video, and 16 kHz
   (`kWireSampleRate`) in the DSP constants. Only `build_chat_voice_packet`
   uses it, and nothing in `src/main.cpp` calls it.

A mock server should accept both; `mock_udp_server.py` sniffs for `{` +
`ContentType:1` and base64-decodes it.

### Control flow actually used

- On connect the client fires **Syn, Ready, Join back-to-back with no wait for a
  reply** (`udp_client.cpp:66-68`); it does not implement a state machine and
  never retries.
- `recv_loop` only acts on two actions: `Ping` → reply `Pong`; `Voice` → hand the
  payload to the playback callback. Everything else is logged as `rx_control`
  and dropped (`udp_client.cpp:168-178`).
- The canonical Pong is `type=Data, action=Pong, encryption=None,
  payload_length=0` (`is_pong_packet`, `udpvoice_proto.cpp:298`).
- There is **no heartbeat thread, no reconnect and no disconnect path** in
  `main.cpp`: once connected the loop only polls the party flag.
- Default port `4203` (`kDefaultPort`).

---

## 2. Hardcoded IPs, ports, paths

| Value | Where | Overridable? |
|---|---|---|
| `192.168.68.40` | `src/config.hpp:9` default `server_host` | Yes — `/data/ps5_udpvoice.ini`, key `host` |
| `4203` | `src/config.hpp:10`, `src/udpvoice_proto.hpp:18` | Yes — ini key `port` |
| `/data/ps5_udpvoice.ini` | `src/main.cpp:14` | Path is fixed |
| `/data/ps5_udpvoice.log` | `src/main.cpp:13` | Path is fixed |
| `/opt/ps5-payload-sdk` | `CMakeLists.txt:20` fallback | Yes — `PS5_PAYLOAD_SDK` env or CMake var |

No IP or port literals exist in `caves/*.c` — the caves are address-agnostic and
only read the context struct that `party_unlock.cpp` populates. Nothing in the
repo references `:8099` (that port belongs to the separate ps5-discord-ng
project, not this one).

Config keys parsed (`src/config.cpp`): `host`, `port`, `nickname`,
`vad_threshold`, `vad_hangover_ms`, `unlock_party`. Unknown keys are ignored
silently; a malformed `port` falls back to 4203.

---

## 3. Firmware offset status — is 13.60 supported?

**Yes, nominally.** `src/party_unlock.cpp:39-64` defines `kOffsets1360` and
`select_offsets()` returns it for `fw >= 0x1360`. `kernel_get_fw_version() >> 16`
gives the major.minor word, so 13.60 → `0x1360`.

| Offset | 13.20 (`kOffsets1320`) | 13.60 (`kOffsets1360`) |
|---|---|---|
| `pd_join_request_start` | 0x2163b0 | 0x2163b0 |
| `pd_on_csus_resp` | 0x216710 | **0x216a80** |
| `pd_get_user_ctx` | 0x21a0b0 | 0x21a0b0 |
| `pd_token_job_run` | 0x212bd0 | 0x212bd0 |
| `pd_discord_join` | 0x9290 | 0x9290 |
| `csus_by_ptr` | `false` (u8 value) | `true` (ptr to `{u8 csus,u8 age}`) |
| `sh_on_np_state_changed` | 0xf7b0 | 0xf7b0 |
| `sh_is_signin` | 0x15a80 | 0x15a80 |
| `sh_check_availability` | 0x7410 | 0x7410 |
| `sh_get_availability_info` | 0x12940 | 0x12940 |
| `sh_get_account_link_status` | 0xfd50 | 0xfd50 |
| `sh_get_csus_status` | 0x101e0 | 0x101e0 |
| `sh_get_discord_access_token` | 0xab40 | 0xab40 |

Modules: `ScePartyDaemon` → `eboot.bin`; `SceShellUI` →
`Sce.Vsh.DiscordAccessor.dll.sprx` (`party_unlock.cpp:191-196, 226, 269`).
Cave-side firmware differences are data-driven, not compiled in:
`csus_by_ptr` (party cave 0x4c) and `csus_is_dword` (shellui cave 0x68) select
the 13.20 vs 13.40+ calling convention at runtime.

### Gaps that make a 13.60 result untrustworthy today

1. **Fails open, not closed.** `select_offsets` returns `kOffsets1320` for any
   firmware *below* 0x1320 and the caller never rejects it — the exact behaviour
   `ROADMAP.md` P1 says must be fixed. A console on an unlisted firmware will
   install 13.20 hooks into 13.60+ code.
2. **No byte/prologue verification.** `write_detour` reads 16 bytes of prologue
   only to *log* them (`party_unlock.cpp:100-105`); it never compares them to an
   expected pattern before overwriting with `movabs rax,hook; jmp rax`.
3. **Return values mostly ignored.** `kernel_mprotect` results are not checked;
   `write_detour`'s boolean is discarded at every call site in `init()`.
4. **Trampoline assumptions.** `install_trampoline_detour` copies exactly 12
   bytes and assumes the target's first 12 bytes end on an instruction boundary;
   if they do not, the trampoline resumes mid-instruction.
5. **13.60 `pd_on_csus_resp` (0x216a80) is unverified** against any note in
   `docs/notes/`; the audit found no source citation for it.

So: **13.60 is wired up and will compile, but nothing in the repo proves those
offsets are correct on a 13.60 console.** Treat it as "implemented, unverified".

---

## 4. Other findings worth fixing before console tests

- **Deterministic peer ID.** `udp_client.cpp:55-59` builds the 16 "random" bytes
  as `(i*37+13)&0xFF`. Every console produces the **same GUID**
  (`00000000-0000-4000-8000-...`-class value), so two PS5s in one session
  collide. Needs real entropy (`getrandom`/`arc4random`/`RAND_bytes`).
- **Struct-copy header serialization.** `send_packet` does
  `memcpy(buf, &hdr, 78)` (`udp_client.cpp:125-126`). It happens to be correct
  because the fields are packed at the documented offsets, but the C++ struct is
  almost certainly 80 bytes (alignment 8) — this is one field reorder away from
  silently sending a wrong header. `serialize_packet()` in
  `udpvoice_proto.cpp` does it field-by-field and is the safe path; the client
  bypasses it. *(Inference: struct size was reasoned from the layout, not
  compiled and measured.)*
- **Playback format mismatch (suspected bug).** `sceAudioOutOpen(..., len=256,
  freq=48000, ...)` with type 0 opens a stereo output that consumes 256 frames ×
  2 ch × 2 B = 1024 bytes per call, but `playback_loop` feeds 256 samples × 2 B =
  512 bytes mono frames (`ps5_audio.cpp:45, 107-121`). Output would be
  half-rate/garbled. The 16 kHz↔48 kHz converters and the stereo ring buffer in
  `audio_dsp.cpp` are fully implemented but **never called**.
- **No VAD in the send path.** `capture_loop` sends every frame; `vad_threshold`
  and `vad_hangover_ms` are read from config, passed to `Ps5Audio`, then
  explicitly discarded (`(void)vad_threshold_`, `ps5_audio.cpp:91-92`).
- **Silent capture failure.** `sceAudioInOpen`/`sceAudioOutOpen` are `weak`; if
  the symbols do not resolve the handle is 0 or negative and only a log line
  results, with no retry.
- **No `payload_length` trust boundary on receive.** `recv_loop` copies the
  header struct and slices the payload from `n`, ignoring the header's
  `payload_length` field, so a mismatched length is not detected.
- **Single-shot connect.** `main.cpp` sets `in_party = true` and never returns to
  `false`; leaving and rejoining a party cannot reconnect without restarting the
  payload.

---

## 5. What the mock server implements

`tools/mock_server/mock_udp_server.py` (stdlib only) mirrors sections 1–2:

- Binds `0.0.0.0:4203` by default so the console at `192.168.12.x` can reach it.
- Parses the 78-byte header exactly as `parse_packet` does, including the magic /
  version / header-length / payload-length rejections, and counts malformed
  datagrams instead of crashing.
- `--mode echo`: reflects `Data/Voice` payloads back to the sender
  (`route=Direct`, `recipient=origin`), i.e. headset self-test.
- `--mode record`: appends control/handshake/leave packets to
  `control_log.jsonl` and writes each peer's audio to
  `audio/<peer-guid>.wav` + `.pcm16`.
- Always answers `Syn → SynAck`, `Join → Ready`, `Ping → Pong` (canonical
  `Data/Pong`, zero payload).
- Accepts both payload dialects (raw PCM and the base64 JSON envelope).
- Prints a per-peer summary on Ctrl+C.
