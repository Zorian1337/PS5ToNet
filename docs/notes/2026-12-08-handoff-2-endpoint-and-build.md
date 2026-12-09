# Handoff 2 — endpoint config, 13.60 check, Windows build

Status: endpoint config implemented and builds; 13.60 offsets present but unverified on
console; firewall rule not yet applied (needs elevation).

## 1. Endpoint configuration

Before: `src/udp_client.cpp` already took host/port from `AppConfig`, but `main()` only
read the legacy file `/data/ps5_udpvoice.ini`, so switching servers meant editing that
file by hand.

After: `uv::load_default_config()` (`src/config.cpp`) tries these paths in order and uses
the first one that exists:

1. `/data/ps5tonet/server.conf`  — new Phase 1 endpoint file
2. `/data/ps5_udpvoice.ini`      — legacy file, still honoured

If neither exists, built-in defaults apply (`src/config.hpp`: `192.168.68.40:4203`).
Unknown keys and malformed values are ignored, so a typo cannot crash startup.

Example `/data/ps5tonet/server.conf`:

```
# PS5ToNet endpoint
host = 192.168.12.212
port = 4203
nickname = gotay
```

Change `host` to `192.168.12.212` for the local Windows mock server, or to Zorian's
address for the shared server. No rebuild required.

## 2. Firmware 13.60 offsets

- `src/party_unlock.cpp` has a dedicated `kOffsets1360` table selected when
  `kernel_get_fw_version() >> 16 >= 0x1360`; `0x1320` remains the fallback.
- 13.60 differs from 13.20 in `pd_on_csus_resp` (`0x216a80` vs `0x216710`) and sets
  `csus_by_ptr = true`.
- `caves/*.c` contain no firmware offsets — they are position-independent and receive
  addresses through the injected context, so no 13.60 cave change is needed.

Status: implemented, **not verified on a 13.60 console**. The table is derived from prior
notes; the `0x216a80` address still needs a controlled runtime check.

## 3. Windows build

The SDK's `win\prospero-clang.cmd` wrapper breaks when LLVM is installed under
`Program Files` (it derives `--sysroot` from the compiler path and appends a duplicate
`crt1.o`). Added `cmake/prospero-win-toolchain.cmake`, which calls clang directly, and
updated `cmake/gen_caves.py` to invoke `ld.lld` directly for the cave linker script.

Build:

```powershell
$env:PS5_PAYLOAD_SDK='C:\Users\gotay\ps5-payload-sdk'
$env:PATH="C:\Users\gotay\ps5-payload-sdk\win;C:\Program Files\LLVM\bin;$env:PATH"
cmake -S . -B build-win -G Ninja `
  -DCMAKE_TOOLCHAIN_FILE=cmake/prospero-win-toolchain.cmake `
  -DCMAKE_MAKE_PROGRAM="C:\Users\gotay\ps5-payload-sdk\win\ninja.exe"
cmake --build build-win
```

Result: `build-win/ps5_udpvoice.elf`, 1,446,080 bytes, zero errors. Only benign
`argument unused during compilation: -L...` warnings remain.

## 4. Firewall

Rule not created: `New-NetFirewallRule -Protocol UDP -LocalPort 4203 -Profile Private`
returned "Access is denied" (needs an elevated shell). Run once from an admin
PowerShell:

```powershell
New-NetFirewallRule -DisplayName "PS5ToNet UDP 4203 (Private)" `
  -Direction Inbound -Action Allow -Protocol UDP -LocalPort 4203 -Profile Private
```

## Next

- Apply the firewall rule as admin and confirm the PS5 can reach `192.168.12.212:4203`.
- Verify `pd_on_csus_resp = 0x216a80` on a live 13.60 console before trusting join hooks.