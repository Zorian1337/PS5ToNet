# 0002 - Probe targets declare how the address is used, not whether it "is a function"

- Date: 2026-12-09
- Status: accepted
- Branch: `ow/handoff3-offset-probe`

## Context

The first read-only probe run on the 13.60 console classified all 19 candidate
offsets with a single boolean, `is_function`. Any site without a reference
prologue was then required to start with a canonical x86-64 function entry, and
any that did not incremented a `noncanonical` counter that failed the verdict.

That produced a false failure. `mono_domain_get` (`0x46520`) resolved to:

```
8b 3d 36 69 4c 00   mov edi, [rip+0x4c6936]
e9 85 f0 38 00      jmp rel32
cc cc …
```

A tail-call thunk. It is written into the cave context at `sh_cave+0x10` as a
callable address and is never detoured, so calling through the thunk is
identical to calling the real function. The run reported `VERDICT: PROBLEMS`
when only one site — `pd_discord_join` — was actually broken.

The same run also printed a fixed 16 bytes per target regardless of how many
were read, so short prologues showed a zeroed tail that looked like real bytes.

## Decision

Each probe target declares a `ProbeKind` describing how the payload uses the
address, and the verdict follows from that:

- `Hook` — a detour is written at the entry. The bytes must match the reference
  prologue, or at minimum be a canonical function entry. A failure is a real
  failure.
- `Call` — the address is handed to a cave and only ever called. Any valid code
  address works, including a thunk. Canonical shape is reported but never fails
  the verdict.
- `Data` — a pointer or flag is dereferenced. The bytes are the value. Never
  fails.

Hex dumps print exactly `want` bytes, so no padding can be mistaken for content.

Distribution on 13.60: 10 `Hook`, 7 `Call`, 2 `Data`.

## Alternatives

- Keep the boolean and special-case `mono_domain_get` by name: rejected, it
  encodes one exception instead of the actual rule and would recur for the next
  call-only address.
- Drop the canonical-entry check for any target without a prologue: rejected,
  that removes the only guard protecting `pd_discord_join`, which is a `Hook`.
- Treat `Call` sites as always fine and skip reading them: rejected, the bytes
  are still the evidence that the offset lands in the right module.

## Consequences

- The verdict now means "a hook is wrong", not "some address is not a function
  entry". `PROBLEMS` becomes actionable.
- `pd_discord_join` still fails, correctly, and still needs its offset resolved.
- Adding a target now requires stating its use, which is the information that
  was missing.

## Evidence

- Console run 2026-12-09, fw `0x13600007 -> 0x1360`; summary
  `targets=19 pass=9 mismat unresolved=0 canonical=6 noncanonical=2 data=2`.
- `src/party_unlock.cpp`: `ProbeKind`, `ProbeTarget`, `run_offset_probe()`.
- Call sites that establish the split: `write_detour`/`install_*_trampoline`
  (Hook), `write_u64(... offsets->mono_*)` (Call), `write_u64(... canary/flag)`
  (Data).
- `docs/notes/2026-12-09-handoff-3-offset-probe.md`.
