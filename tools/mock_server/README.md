# Local UDP mock server (PS5ToNet)

A standalone Python 3 UDP listener that speaks the `ps5_udpvoice` wire protocol,
so a jailbroken PS5 running `ps5_udpvoice.elf` can be tested over LAN without the
upstream remote server. No pip installs — standard library only.

See `AUDIT.md` for the full protocol derivation and the current firmware-offset
status (13.60 is wired up but unverified).

## Run it on Windows

From the repo root:

```powershell
# Headset self-test: speak on the PS5, hear yourself come back
python tools\mock_server\mock_udp_server.py --mode echo

# Capture: save control packets + each peer's audio to disk
python tools\mock_server\mock_udp_server.py --mode record --out mock_capture
```

Useful flags:

| Flag | Default | Meaning |
|---|---|---|
| `--host` | `0.0.0.0` | Bind address. Keep `0.0.0.0` so the PS5 can reach it. |
| `--port` | `4203` | Must match `port=` in the console config. |
| `--mode` | `echo` | `echo` or `record`. |
| `--out` | `mock_capture` | Output folder for `--mode record`. |
| `--sample-rate` | `48000` | WAV rate; matches the payload's capture rate. |
| `--channels` | `1` | Incoming PCM is mono S16. |
| `-v` | off | Log every packet. |

On start it prints the LAN address to point the console at, for example:

```
  LAN hint : point the PS5 at 192.168.12.212:4203
```

## Windows firewall

The first run will prompt, or add the rule up front (PowerShell **as admin**):

```powershell
New-NetFirewallRule -DisplayName "PS5ToNet mock UDP 4203" `
  -Direction Inbound -Protocol UDP -LocalPort 4203 -Action Allow -Profile Private
```

Allow it on the **Private** profile only; there is no reason to expose this on a
public network. The protocol is plaintext and unauthenticated (header fields
`encryption` and `encoding` are hardcoded to `None`), so treat it as LAN-only.

## Point the console at it

The payload reads `/data/ps5_udpvoice.ini` on the PS5. On the console:

```ini
host=192.168.12.212
port=4203
nickname=ps5-test
unlock_party=1
```

`host` is your Windows machine's LAN IP (the one the mock server prints). Restart
the payload after editing the file — it is only read at startup
(`src/main.cpp:14`).

Then in the PS5 UI join a party; `PartyUnlock` flips the join flag and the
payload connects to the mock server automatically.

## What you should see

`--mode echo`:

```
[peer] 192.168.12.228:5xxxx joined as xxxxxxxx-xxxx-4xxx-8xxx-xxxxxxxxxxxx
[rx] 192.168.12.228 Syn -> SynAck
[rx] 192.168.12.228 Join -> Ready
[rx] 192.168.12.228 Voice 512B -> echoed
```

`--mode record` writes:

```
mock_capture/
  control_log.jsonl          one JSON line per control/handshake packet
  audio/<peer-guid>.wav      playable 48 kHz mono S16
  audio/<peer-guid>.pcm16    raw stream, no header
```

`control_log.jsonl` deliberately records only header metadata (type, action,
route, packet id, lengths, peer GUID) — no audio content, matching the repo's
"no sensitive values in logs" rule in `AGENTS.md`.

## Troubleshooting

- **No packets at all.** Confirm the PS5 and PC are on the same subnet, that the
  firewall rule exists, and that `host=` in the ini is the PC's IP (not
  `127.0.0.1`). The payload sends UDP to a connected socket, so a wrong IP shows
  up as `tx_failures` in `/data/ps5_udpvoice.log`, not as an error dialog.
- **Packets arrive but `malformed` climbs.** The peer is not speaking this
  protocol (wrong port, or a different build). Compare a captured datagram's
  first four bytes: they must be `43 4E 02 4E` (magic, version, header length).
- **Echo is audible but choppy.** Expected for now: the payload's playback path
  feeds mono 512-byte frames into a stereo output opened for 1024-byte frames
  (see `AUDIT.md` §4). That is a payload bug, not a mock-server bug.

## Tested

`python -m py_compile tools/mock_server/mock_udp_server.py` and a local
loopback self-test (synthetic Syn/Join/Ping/Voice → SynAck/Ready/Pong/echo,
plus a record-mode WAV write). Not yet exercised against a real console.
