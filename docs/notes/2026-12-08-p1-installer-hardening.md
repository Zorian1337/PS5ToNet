# 2026-12-08 — P1 installer hardening and cave context evidence gaps

- **Status:** implementation complete on branch `agent/p1-fail-closed`; build validated, not console-validated.
- **Roadmap item:** P1 — Make probe results trustworthy.
- **Related:** `docs/decisions/0001-installer-fail-closed.md`, `ROADMAP.md`, `docs/PROGRESS.md`.

## What changed

### Installer (`src/party_unlock.cpp`)

- `select_offsets()` returns `std::optional<PartyOffsets>` and yields `nullopt` for
  any firmware other than the verified 0x1320 / 0x1360 profiles. `init()` aborts
  before cave injection on an unknown firmware.
- `write_detour()`:
  - rejects null target/hook,
  - requires the 12-byte target window to be inside a mapped vmmap entry,
  - reads and logs the prologue,
  - rejects an all-zero prologue, an `int3` (`0xCC`) first byte, or an
    already-installed `48 b8 … ff e0` detour,
  - checks `kernel_mprotect` and `mdbg_copyin` results.
- `install_trampoline_detour()` checks the read, the already-patched/plausibility
  guards, the trampoline write, the context-field write and the final detour.
- `find_safe_cave_addr()` now fails closed (returns 0) when vmmap cannot be read or
  no segment is large enough, instead of returning `mod_base + 0x1000`.
- `inject_cave()` checks `mprotect` and `copyin` and returns 0 on failure.
- `init()` tracks one `ok` across cave population, every Party Daemon hook and every
  Shell UI hook; any failure returns `false` and logs that a reboot is required.
- Every `mdbg_copyin` that populates a cave context field is checked; a failed
  population aborts before hooks are installed.

### Caves (`caves/party_cave.c`, `caves/shellui_cave.c`)

Function bodies now null-guard context pointers. Layouts and static asserts are
unchanged.

- `hook_join_start`: returns before mutating state if `fn_on_csus_resp` is unset.
- `hook_get_user_ctx`: returns the dummy context if the trampoline is unset.
- `hook_token_job_run`: calls `fn_get_cur_sec` only when set.
- `assign_std_string`: short strings use SSO; a missing heap assigner truncates to
  15 bytes instead of calling null.
- `hook_get_avail`: returns 0 if the trampoline is unset.
- `hook_get_token`: returns unless all three `mono_*` pointers are set.
- `maybe_autostart`: already guarded `fn_on_np_state`; unchanged.

## Observed evidence gaps (not fixed)

The installer never populated these context slots, so the dependent hooks are safe
but incomplete:

| Struct | Offset | Field | Populated? | Used by |
|---|---|---|---|---|
| `party_ctx` | 0x18 | `fn_str_assign_heap` | no | `assign_std_string` for len ≥ 16 |
| `party_ctx` | 0x20 | `fn_get_cur_sec` | no | `hook_token_job_run` timestamp |
| `shellui_ctx` | 0x10 | `mono_domain_get` | no | `hook_get_token` |
| `shellui_ctx` | 0x18 | `mono_string_new` | no | `hook_get_token` |
| `shellui_ctx` | 0x20 | `mono_gc_wbarrier` | no | `hook_get_token` |
| `shellui_ctx` | 0x30 | `fn_on_np_state` | no | `maybe_autostart` |

Because the placeholder token (`"ps5_udpvoice"`, 12 bytes) and type (`"Bearer"`,
6 bytes) fit in SSO, `assign_std_string` does not need `fn_str_assign_heap` for the
current strings. `hook_get_token` does nothing until the `mono_*` trio is resolved,
so the Discord access token is not injected yet.

### Evidence required to close the gaps

1. Identify the `mono_domain_get`, `mono_string_new` and `mono_gc_wbarrier` entry
   points inside `Sce.Vsh.DiscordAccessor.dll.sprx` (or its Mono runtime) from a
   verified 13.20/13.60 dump, with function boundaries and prologues.
2. Identify a current-time-seconds helper reachable in `ScePartyDaemon`
   (e.g. a libc `time` export) for `fn_get_cur_sec`.
3. Identify the `std::string` heap-assign helper for `fn_str_assign_heap` if token
   strings ever exceed 15 bytes.
4. Add module identity evidence (build id / size / fingerprint) so a same-named
   module with different code cannot be patched.

Until (1)–(4) exist, the token hooks must stay guarded and the payload must not be
described as injecting a Discord token.

## Remaining P1 gaps

- Exact per-firmware expected-byte tables (current check is structural only).
- Instruction-boundary verification for the 12-byte detour; the trampoline still
  assumes the first 12 bytes end on an instruction boundary.
- Module build/fingerprint identity.
- Console (rung 4) validation of the fail-closed logs and per-hook status.

## Validation actually run

- `prospero-clang` / `prospero-clang++` compile of `caves/party_cave.c`,
  `caves/shellui_cave.c`, and syntax check of `src/party_unlock.cpp` and
  `src/udp_client.cpp` — pass.
- Full CMake build of `ps5_udpvoice.elf` with
  `PS5_PAYLOAD_SDK=/opt/ps-payload-sdk/ps5` — pass (exit 0), 1,482,712 bytes,
  SHA-256 `a7608dddaf1995b60635153c05c661e9bdede07d257cf1113ea114d4d61e852a`.
  The `cannot find entry symbol _start` warnings come from the freestanding cave
  objects and are expected.
- No console, network, or server validation.
