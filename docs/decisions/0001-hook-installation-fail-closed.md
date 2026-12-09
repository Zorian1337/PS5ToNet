# 0001 - Hook installation fails closed on firmware and prologue mismatch

- Date: 2026-12-08
- Status: accepted
- Branch: `agent/harden-hooks`

## Context

`PartyUnlock::init()` patched ScePartyDaemon and SceShellUI by adding fixed
offsets to module bases. Two defects could crash the console before the payload
finished loading:

1. `select_offsets()` returned the 13.20 table for any firmware `>= 0x1320` and
   also as a final fallback, so a 13.60 console (or any newer firmware) was
   patched with 13.20 addresses.
2. `write_detour()` never compared the bytes it was about to overwrite against
   the expected function prologue, so a wrong offset wrote a jump into the
   middle of unrelated code.

The 13.60 `pd_on_csus_resp` offset `0x216a80` had no source citation anywhere
in this repository (no dump, hash or note); it was an unverified guess.

## Decision

- `select_offsets()` matches the detected firmware exactly and returns
  `std::nullopt` for anything else. `init()` then installs no hooks and logs the
  detected version. There is no nearest-version fallback.
- Every patch target declares an expected prologue byte prefix taken from the
  ps5-discord-ng reference firmware profiles. All targets are verified with
  `mdbg_copyout` before any byte is written; a single mismatch aborts the whole
  install with no partial patching.
- `kernel_mprotect`, `mdbg_copyin` and trampoline-pointer writes have their
  return values checked; any failure aborts.
- Trampolines are rebuilt from the verified prologue, not copied, because both
  trampolined prologues contain RIP-relative operands that would resolve to the
  wrong address if relocated: `pd_get_user_ctx` loads the canary pointer with
  `mov r14,[rip+disp]`, and `sh_get_availability_info` tests the availability
  flag with `cmp byte [rip+disp],0`. The trampolines load the absolute
  canary/flag address with `movabs` and then jump back to `target+prologue_len`.
- `pd_discord_join` (`0x9290`) has no reference prologue. It is installed only
  after a canonical x86-64 function-entry check and is logged as UNVERIFIED; a
  failed check skips the hook instead of patching.

## Alternatives

- Keep the `>= 0x1320` fallback and only log a warning: rejected, it is the
  exact failure mode that panics the console.
- Copy prologue bytes verbatim into trampolines: rejected, RIP-relative
  operands break when relocated.
- Remove the `pd_discord_join` hook entirely: deferred; it is the only source of
  the `party_joined` flag, so it is kept behind the heuristic guard until a
  verified prologue or module identity is available.

## Consequences

- Unsupported or mismatched firmware installs nothing and logs why, instead of
  crashing.
- A wrong offset in any listed table now produces a logged prologue mismatch
  rather than a corrupted process.
- The 13.60 table is trusted only as far as the reference payload is; it is not
  yet confirmed on a live console by this project.

## Evidence

- `src/party_unlock.cpp` (tables, `select_offsets`, `verify_prologue`,
  `patch_entry`, trampoline builders).
- Reference profiles and prologues: ps5-discord-ng `src/main.c`
  (`FW_PROFILES`, `o_join`, `o_uctx`, `o_geta`, `o_csus`, `pd_canary_ptr`,
  `da_avail_flag`).
- `tools/mock_server/AUDIT.md` records that `0x216a80` had no source citation.
