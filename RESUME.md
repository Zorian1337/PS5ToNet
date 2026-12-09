# PS5ToNet — resume here

Date: 2026-12-08 · Branch: `ow/handoff2-endpoint-config` (commit `51bd248`, not pushed)
Repo root: `C:\Users\gotay\Desktop\PS5ToNet\src-repo`

## What this project is
Jailbroken PS5 (firmware 13.60, `192.168.12.228`) running `ps5_udpvoice.elf`, which hooks
the party/Shell UI, unlocks Discord party, and streams voice over a custom UDP protocol
(port 4203) to a PC mock server (`192.168.12.212`).

## What was just done (handoff 2)
1. **Endpoint config is runtime-configurable.**
   `uv::load_default_config()` reads, in order:
   - `/data/ps5tonet/server.conf`  (new)
   - `/data/ps5_udpvoice.ini`      (legacy)
   - built-in defaults (`192.168.68.40:4203`)
   No rebuild to switch servers. Example:
   ```
   host = 192.168.12.212
   port = 4203
   nickname = gotay
   ```
2. **13.60 offsets: present but unverified.**
   `src/party_unlock.cpp` has `kOffsets1360` (`pd_on_csus_resp = 0x216a80`,
   `csus_by_ptr = true`), selected for FW `>= 0x1360`; 13.20 is the fallback.
   Caves (`caves/*.c`) hold no firmware offsets.
   No repo evidence proves `0x216a80` is right on a real 13.60 console.
3. **Build works.** `build-win/ps5_udpvoice.elf`, 1,446,080 bytes, 0 errors.
   Added `cmake/prospero-win-toolchain.cmake`; patched `cmake/gen_caves.py`.
4. **Firewall rule NOT created** — needs an elevated shell ("Access is denied").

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
Notes: SDK wrapper `win\prospero-clang.cmd` is broken (bad `--sysroot` when LLVM is under
`Program Files`, duplicate `crt1.o`). Toolchain file calls clang directly, adds
`-isystem <sdk>/target/include/c++/v1` before `<sdk>/target/include` (include_next order),
links `-lc++ -lc++abi -lunwind -lc`. Old `build/` dir is stale/Linux — do not reuse.

## Open items (next)
1. **Firewall** — run once as admin, then confirm the PS5 can reach `192.168.12.212:4203`:
   ```powershell
   New-NetFirewallRule -DisplayName "PS5ToNet UDP 4203 (Private)" -Direction Inbound -Action Allow -Protocol UDP -LocalPort 4203 -Profile Private
   ```
2. **Verify 13.60 `pd_on_csus_resp = 0x216a80`** on the live console before trusting joins.
3. **Harden hooks** (from `tools/mock_server/AUDIT.md` — "fails open" gaps):
   - `select_offsets` falls back to 13.20 for unknown firmware instead of refusing.
   - No prologue/byte comparison before patching.
   - `kernel_mprotect` / `write_detour` return values ignored.
   - Trampoline copies 12 bytes assuming an instruction boundary.
   - `0x216a80` unverified.

## Key files
| File | Purpose |
|---|---|
| `src/config.cpp` / `.hpp` | endpoint loader, defaults |
| `src/main.cpp` | startup, reads config |
| `src/udp_client.cpp` | UDP handshake/voice |
| `src/party_unlock.cpp` | firmware offset tables + detours |
| `caves/party_cave.c`, `caves/shellui_cave.c` | injected hooks (FW-agnostic) |
| `cmake/prospero-win-toolchain.cmake` | Windows SDK toolchain (new) |
| `cmake/gen_caves.py` | cave build, uses `ld.lld` directly on Windows |
| `tools/mock_server/AUDIT.md` | protocol audit + gap list |
| `docs/notes/2026-12-08-handoff-2-endpoint-and-build.md` | full write-up of this work |

## Rules of the road (from AGENTS.md)
- Never claim console validation that wasn't run.
- Update `ROADMAP.md` + `docs/PROGRESS.md` after work.
- Don't merge/push unless asked. Keep `build-win/` and secrets out of commits.