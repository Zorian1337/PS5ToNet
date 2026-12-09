# PS5ToNet — resume here

Date: 2026-12-09 · Branch: `ow/handoff3-offset-probe`
Repo root: `C:\Users\gotay\Desktop\PS5ToNet\src-repo`

**Read `docs/notes/2026-12-09-handoff-3-offset-probe.md` first.** It is the current,
detailed handoff. This file is only the 60-second version.

## What this project is

Jailbroken PS5 (firmware 13.60, `192.168.12.228`) running `ps5_udpvoice.elf`, which hooks
the party/Shell UI, unlocks Discord party, and streams voice over a custom UDP protocol
(port 4203) to a PC mock server (`192.168.12.212`).

## Where things stand

The read-only offset probe has **run on the 13.60 console** and mostly came back clean:

- Firmware `0x1360` exact match; all 3 module bases resolved; 0 UNRESOLVED.
- 9 hooked targets: every prologue **PASS**, 0 mismatches.
- `pd_on_csus_resp = 0x216a80` — the address this project had never verified — is a real
  canonical function entry. Credible now, still not *proven* to be the right function.
- **One blocker:** `pd_discord_join` (`0x9290` → `0x27515290`) is mid-function, not an
  entry, so the install guard refuses it and the **party join trigger will not fire on
  13.60**. That is the next task.
- No detour has ever been installed on hardware.

## Next action

Resolve `pd_discord_join`: find the real enclosing function entry for `0x27515290` and hook
that, or give the mid-function site its own expected-byte prologue with a documented
mid-function hook. Do not just relax the canonical guard. Details and the byte dump are in
the handoff note.

## Build command (works)

```powershell
cd C:\Users\gotay\Desktop\PS5ToNet\src-repo
$env:PS5_PAYLOAD_SDK='C:\Users\gotay\ps5-payload-sdk'
$env:PATH="C:\Users\gotay\ps5-payload-sdk\win;C:\Program Files\LLVM\bin;$env:PATH"
cmake -S . -B build-win -G Ninja `
  -DCMAKE_TOOLCHAIN_FILE=cmake/prospero-win-toolchain.cmake `
  -DCMAKE_MAKE_PROGRAM="C:\Users\gotay\ps5-payload-sdk\win\ninja.exe"
cmake --build build-win
```

Two targets: `ps5_udpvoice.elf` (the payload) and `ps5_udpvoice_probe.elf` (read-only
verifier). Notes: the SDK wrapper `win\prospero-clang.cmd` is broken (bad `--sysroot` when
LLVM is under `Program Files`, duplicate `crt1.o`), so the toolchain file calls clang
directly. Old `build/` dir is stale/Linux — do not reuse.

## Console access is single-owner

Before any live operation on `192.168.12.228`, take the bridge lease:
`python C:\Users\gotay\.agent-bridge\cli.py claim --resources ps5:9021` (elfldr) or
`ps5:744` (ps5debug), then `release` when done. Two people loading ELFs at once produces
meaningless results.

## Open items

1. **`pd_discord_join`** — the blocker above.
2. Re-run the probe to confirm `VERDICT: PASS` with the new `Hook`/`Call`/`Data`
   classification.
3. Firewall rule still not created (needs an elevated shell):
   ```powershell
   New-NetFirewallRule -DisplayName "PS5ToNet UDP 4203 (Private)" -Direction Inbound -Action Allow -Protocol UDP -LocalPort 4203 -Profile Private
   ```

## Key files

| File | Purpose |
|---|---|
| `src/probe_main.cpp` | probe entry point, report-sink selection |
| `src/party_unlock.cpp` | firmware offset tables, detours, `run_offset_probe()` |
| `caves/party_cave.c`, `caves/shellui_cave.c` | injected hooks (FW-agnostic) |
| `src/config.cpp` / `.hpp` | endpoint loader, defaults |
| `src/udp_client.cpp` | UDP handshake/voice |
| `cmake/prospero-win-toolchain.cmake` | Windows SDK toolchain |
| `tools/mock_server/AUDIT.md` | protocol audit + gap list |

## Rules of the road (from AGENTS.md)

- Never claim console validation that wasn't run.
- Update `ROADMAP.md` + `docs/PROGRESS.md` after work.
- Don't merge/push to `main` unless asked. Keep `build-win/` and secrets out of commits.
