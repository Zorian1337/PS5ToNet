# Handoff 3 — read-only 13.60 offset probe

Date: 2026-12-09
Branch: `ow/handoff3-offset-probe`
Roadmap item: P1 — Make probe results trustworthy
Status: **probe has run on the 13.60 console.** 17 of 19 targets are clean. One real
blocker remains (`pd_discord_join`). No detour has ever been installed on hardware.

## Why this exists

`kOffsets1360` in `src/party_unlock.cpp` was copied from ps5-discord-ng reference
profiles, not from our own dump. `pd_on_csus_resp = 0x216a80` had never been checked
against a real 13.60 console. Installing a detour at a wrong address is exactly the
failure mode P1 exists to eliminate, so the first step is to *read* the bytes at every
candidate address and compare them with the expected prologues — writing nothing.

## What the probe does

`ps5_udpvoice_probe.elf` — a separate target built with `-DPS5TONET_PROBE_ONLY=1`:

1. `kmem_lock_enable()`.
2. Opens the first writable report sink: `/data/ps5tonet`, `/data`,
   `/user/data/ps5tonet`, `/user/data`, `/tmp` → `probe_1360.log`. Logs which one it
   opened, or the `errno` reason each failed.
3. Prints firmware `raw=0x… -> 0x1360`.
4. Resolves `ScePartyDaemon/eboot.bin`, `SceShellUI/Sce.Vsh.DiscordAccessor.dll.sprx`,
   `SceShellUI/libmonosgen-2.0.sprx`, plus `probe_shellcore()`.
5. Classifies 19 targets and prints a summary plus `VERDICT: PASS|PROBLEMS`. Exit 0/2.

### Safety properties

In probe builds these are compiled out entirely, not merely unused: the
`caves_embed.hpp` include, `protect_range`, `write_u32/u64`, `verify_prologue`, the entry
guard, `patch_entry`, `write_detour*`, trampoline rebuild and `inject_cave`.
`PartyUnlock::init()` returns immediately with `"probe-only build; installing no hooks"`.
A probe binary contains no call site that can reprotect or write target memory. (The
SDK's own `so_open` still calls `kernel_mprotect` on the probing process while linking
libraries — that is the loader, not the probe.)

### How targets are classified

Each target declares how the payload uses the address, which decides what "correct" means:

| Kind | Meaning | Verdict effect |
|---|---|---|
| `Hook` | A detour is written at the entry | Prologue must match, or must be a canonical entry. Failure. |
| `Call` | Address handed to a cave, only ever called | Any valid code address works. Reported, never fails. |
| `Data` | Pointer or flag dereferenced | Bytes are the value. Never fails. |

This split was added after the first console run: the earlier `is_function` flag treated
all 19 sites as function entries, so `mono_domain_get` (a legitimate tail-call thunk that
is only ever *called*) produced a false `NOT-CANON` and made the verdict read `PROBLEMS`
when only one site was actually broken. Distribution: 10 Hook, 7 Call, 2 Data.

## Console result (firmware 13.60, 2026-12-09)

Source log: `probe_1360.log` (console `/data/ps5tonet/`), mirrored to
`probe_1360_klog.txt`. Copy both to a safe place before wiping `/data`.

Firmware: `raw=0x13600007 -> 0x1360` — exact match on `kOffsets1360`.
All three module bases resolved; **zero `UNRESOLVED`**.
Report file was **written successfully**, so `/data` is writable on this console and the
multi-path fallback was not needed.

| Target | Address | Probe | Used as | Notes |
|---|---|---|---|---|
| pd_join_request_start | 0x27722720 | PASS | Hook | |
| pd_on_csus_resp | 0x27722a80 | CANON | Call | **the previously-unverified `0x216a80`** |
| pd_get_user_ctx | 0x277263a0 | PASS | Hook | |
| pd_token_job_run | 0x2771ef20 | PASS | Hook | |
| **pd_discord_join** | 0x27515290 | **NOT-CANON** | **Hook** | **blocker — see below** |
| pd_canary_ptr | 0x2806e798 | DATA | Data | |
| pd_str_assign_heap | 0x2750e220 | CANON | Call | |
| pd_get_cur_sec | 0x2771abb0 | CANON | Call | |
| sh_on_np_state_changed | 0x814d77a40 | CANON | Call | |
| sh_is_signin | 0x814d7dde0 | PASS | Hook | |
| sh_check_availability | 0x814d6f660 | PASS | Hook | |
| sh_get_availability_info | 0x814d7ac10 | PASS | Hook | |
| sh_get_account_link_status | 0x814d77fe0 | PASS | Hook | |
| sh_get_csus_status | 0x814d78470 | PASS | Hook | |
| sh_get_discord_access_token | 0x814d72dd0 | PASS | Hook | |
| da_avail_flag | 0x814e80c19 | DATA | Data | `01 00 00 00 …` |
| mono_domain_get | 0x800512520 | NOT-CANON | Call | thunk, harmless |
| mono_string_new | 0x8004eb000 | CANON | Call | |
| mono_gc_wbarrier | 0x8004d8ed0 | CANON | Call | |

Summary line from the run:

```
targets=19 pass=9 mismatch=0 unresolved=0 canonical=6 noncanonical=2 data=2
```

(The shipped binary printed `noncanonical=2`; the current source splits that into
`hook-not-canonical` and `call-thunk` so the verdict is unambiguous.)

Every address was checked against `kOffsets1360` plus the resolved bases: all 19 land
exactly where the table says. **No prologue mismatched its reference bytes.**

## The blocker: `pd_discord_join` @ 0x27515290

```
b8 18 00 00 00   mov eax, 0x18
45 39 7e 18      cmp [r14+0x18], r15d
74 2e            je +0x2e
b8 60 01 00 00   mov eax, 0x160
```

That is mid-function, not an entry. `write_detour_unverified` gates on
`verify_canonical_entry`, so on 13.60 this hook **is refused** at install time and logs
`WARNING: pd_discord_join not installed; party-join trigger will not fire`; the rest of
the install continues. Fail-closed is behaving as designed. The consequence: **the party
join trigger does not fire on 13.60.**

Next step is to resolve this properly, not to relax the guard:

1. Locate the real function entry that contains 0x27515290 (walk back to the preceding
   `int3`/alignment padding, or use Ghidra on the 13.60 `eboot.bin`).
2. Either hook that entry, or — if the mid-function site is genuinely the right place to
   intercept — give it its own expected-byte prologue and an explicit
   `write_detour_midfunction` that is documented as such. Do not simply exempt it from
   the canonical check.

## The non-issue: `mono_domain_get` @ 0x800512520

```
8b 3d 36 69 4c 00   mov edi, [rip+0x4c6936]
e9 85 f0 38 00      jmp rel32
cc cc …
```

A tail-call thunk. It is written into the cave context at `sh_cave+0x10` as a callable
address and is never detoured, so calling through the thunk is identical to calling the
real function. Harmless; the current source no longer counts it as a failure.

## What is validated, and what is not

| Check | Result |
|---|---|
| `ps5_udpvoice_probe.elf` builds on Windows | Yes — 673,104 B, zero source warnings |
| `ps5_udpvoice.elf` still builds | Yes — 1,480,472 B |
| Probe runs on the 13.60 console | **Yes** — report written to `/data/ps5tonet/probe_1360.log` |
| All module bases resolve | **Yes** — 0 UNRESOLVED |
| Prologues match references | **Yes** — 0 mismatches across 9 verified hooks |
| `pd_on_csus_resp = 0x216a80` is a real function entry | **Yes** — canonical prologue observed |
| `0x216a80` is the *correct* function | **No** — no reference prologue exists for it |
| `pd_discord_join` offset is usable | **No** — mid-function, hook refused |
| Any detour actually installed on hardware | **No** — never attempted |

Note the last two rows. `0x216a80` is now *structurally sound and correctly located*, but
"it's a function entry" is not the same as "it's the right function". Treat it as
credible, not proven.

## Build

```powershell
$env:PS5_PAYLOAD_SDK='C:\Users\gotay\ps5-payload-sdk'
$env:PATH="C:\Users\gotay\ps5-payload-sdk\win;C:\Program Files\LLVM\bin;$env:PATH"
cmake -S . -B build-win -G Ninja `
  -DCMAKE_TOOLCHAIN_FILE=cmake/prospero-win-toolchain.cmake `
  -DCMAKE_MAKE_PROGRAM="C:\Users\gotay\ps5-payload-sdk\win\ninja.exe"
cmake --build build-win
```

Artifacts (2026-12-09, after the classification fix):

| File | Size | SHA-256 |
|---|---|---|
| `build-win/ps5_udpvoice_probe.elf` | 673,104 | `C41B96362B91F7DCBA7D20F86E604C0C4BCFC3AC2F799503E9F8F83FBEBAF8F2` |
| `build-win/ps5_udpvoice.elf` | 1,480,472 | `3CD42DE79E43D59062F5D9178E954251E4CC4F7EB25E7D775E54CE08023222B6` |

The probe ELF differs from the run only in the classification strings; the classification
logic change does not alter which bytes are read or where. Re-running it would produce the
same addresses with a cleaner verdict.

## Next steps, in order

1. **Resolve `pd_discord_join`.** Real entry, or a documented mid-function hook. This is
   the only thing standing between the current code and a trustworthy 13.60 install.
2. Re-run the probe to confirm `VERDICT: PASS` with the new classification.
3. Only then attempt `ps5_udpvoice.elf` on the console, and expect the install log to list
   each hook as installed or refused. Anything refused is a finding, not a nuisance.
4. Apply the firewall rule (still not done, needs elevation):
   ```powershell
   New-NetFirewallRule -DisplayName "PS5ToNet UDP 4203 (Private)" `
     -Direction Inbound -Action Allow -Protocol UDP -LocalPort 4203 -Profile Private
   ```

## Console is single-owner

`192.168.12.228` — before any live operation take the bridge lease:
`claim --resources ps5:9021` (elfldr) or `ps5:744` (ps5debug), and `release` when done.
Two people loading ELFs on the same console produces meaningless measurements.

## Files touched

- `src/probe_main.cpp` (new) — probe entry point, report-sink selection.
- `src/party_unlock.cpp` — `PS5TONET_PROBE_ONLY` guards, `run_offset_probe()`,
  `ProbeKind` classification, byte-accurate hex dump.
- `src/party_unlock.hpp` — `run_offset_probe()` declaration.
- `src/log.cpp` / `src/log.hpp` — `log_init` returns bool, gains `truncate`,
  adds `log_open_error()`.
- `CMakeLists.txt` — `ps5_udpvoice_probe` target.
- `ROADMAP.md`, `docs/PROGRESS.md`, `RESUME.md` — status updates.

## Rules that applied

From `AGENTS.md`: never claim console validation that was not run (the validation table
above is explicit about which rung was reached); update `ROADMAP.md` and
`docs/PROGRESS.md`; don't merge or push to `main` unasked; keep `build-win/` and secrets
out of commits.
