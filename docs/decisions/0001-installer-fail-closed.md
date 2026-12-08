# 0001 — Fail-closed installer and cave null guards

- **Date:** 2026-12-08
- **Status:** accepted
- **Owner lane:** P1 installer (`src/party_unlock.*`) plus null guards in cave hook bodies (`caves/party_cave.c`, `caves/shellui_cave.c`). Shared `party_ctx` / `shellui_ctx` layouts remain the cave lane's ownership.

## Context

`PartyUnlock::init()` installed firmware-offset detours into `ScePartyDaemon` and
`SceShellUI` without a trustworthy failure boundary:

- `select_offsets()` fell back to 13.20 below and 13.60 above, so the `if (!offsets)`
  guard could never fire. An unknown firmware wrote detours at wrong offsets inside
  system processes.
- Every `mdbg_copyin`, `kernel_mprotect`, `write_detour` and
  `install_trampoline_detour` result was ignored. A partial install still logged
  success.
- `find_safe_cave_addr()` returned `mod_base + 0x1000` when vmmap failed, which is
  inside the module's code, not a free cave.
- Both caves called context function pointers that the installer never populated
  (`fn_str_assign_heap`, `fn_get_cur_sec` in `party_ctx`; `mono_domain_get`,
  `mono_string_new`, `mono_gc_wbarrier`, `fn_on_np_state` in `shellui_ctx`). The
  first token-job or get-token call jumped to address 0 and killed the daemon.

`ROADMAP.md` P1 requires: exact firmware allowlisting, module identity,
expected-byte/prologue checks, checked memory-operation results, per-hook status,
and fail-closed behavior on unknown firmware or mismatched code.

## Decision

1. `select_offsets()` returns `std::optional` and yields `nullopt` for anything
   other than the two verified profiles (0x1320, 0x1360). `init()` aborts before
   injecting a cave when it is `nullopt`.
2. Every memory operation is checked. `inject_cave()` fails when vmmap cannot prove
   a segment or when `mprotect`/`copyin` fail; `write_detour()` validates that the
   target is mapped, reads the prologue, rejects implausible or already-detoured
   bytes, and checks `mprotect` and `copyin`.
3. Each detour reports success or failure by name. `init()` tracks a single `ok`
   and returns `false` if any required hook fails, logging that a reboot is needed
   before retrying.
4. Cave hook bodies null-guard every context function pointer. An unpopulated slot
   is a no-op or a safe fallback, never a null call. `assign_std_string()` keeps
   short strings in SSO storage and truncates rather than calling a null heap
   assigner.

## Alternatives considered

- **Keep the 13.20/13.60 fallback and only log a warning.** Rejected: the roadmap
  explicitly requires unknown firmware to install no hooks, and a wrong offset
  corrupts a system process.
- **Skip the token hooks entirely until the missing context slots are populated.**
  Rejected as the only fix: it would make the payload inert. The cave guards keep
  the hooks safe while the context-slot evidence gap stays open.
- **Change the cave struct layouts.** Rejected: layouts are the cave lane's
  ownership and have static-assert ABI checks.

## Consequences

- Unknown firmware and unverifiable targets now install no hooks and log why.
- A partial install is reported as failure; callers must reboot before retrying.
- The token hooks no longer crash, but the managed-string path is still a no-op
  until `mono_*` and `fn_get_cur_sec` are resolved. That is tracked as a P1
  evidence gap, not claimed as working.
- Exact per-firmware expected-byte tables and module fingerprint identity are not
  yet implemented; the current prologue check is structural only.

## Evidence

- Branch `agent/p1-fail-closed`.
- Cave objects and `party_unlock.cpp` compile with the real PS5 Payload SDK
  (`prospero-clang` / `prospero-clang++`).
- Full `ps5_udpvoice.elf` CMake link with the SDK passed (exit 0, 1,482,712 bytes,
  SHA-256 `a7608dddaf1995b60635153c05c661e9bdede07d257cf1113ea114d4d61e852a`;
  validation rung 3). The `_start` warnings are from the freestanding cave objects.
- No console run (rung 4) was performed.
