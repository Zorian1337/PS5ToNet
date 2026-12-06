# PS5ToNet roadmap

## Long-range goal
Build our own online service for PS5 by integrating with the existing Sony/Discord Game Base surfaces and, over time, expanding beyond voice/chat toward the user's broader PSN-like online-service goal. The first vertical slice is still the existing PS5 Discord/Game Base panel backed by our service. A separate homebrew messaging UI is out of scope. Do not claim feature support until the native UI demonstrably consumes custom-service state.

## Required onboarding and tracking
Every agent reads this roadmap, AGENTS.md, and docs/WORKFLOW.md before starting. Update this roadmap whenever priorities, ownership, evidence, or status change; log meaningful handoffs in docs/PROGRESS.md and longer research in docs/notes/. Use isolated worktrees/branches for concurrent implementation. If isolation is unavailable, keep parallel work read-only and have one integrator apply changes sequentially.

## Current source evidence
- Existing Party Daemon/Shell UI hooks are Discord-oriented. A join callback sets one flag and starts the UDP client; no leave/invite/message UI-response path is established yet.
- UdpClient is a prototype: it marks connected before acknowledgement, sends Syn/Ready/Join without response-driven transitions, handles only Ping/Voice inbound, parses IPv4 literals only, and uses deterministic peer identity.
- Exact panel actions, hook data layouts, custom-service routing, response semantics, firmware behavior, and the user-owned server contract remain unknown.
- The long-term PSN-like scope is exploratory. The staged plan must first prove a custom backend can drive one operation through the current Game Base surface, then expand based on evidence.

## Probe status
**P0 — Passive baseline instrumentation: implemented in source, unbuilt/unverified.** Existing cave counters for Party Daemon and Shell UI are now polled and logged when changed. UDP transport logs sanitized packet metadata and aggregate outcomes, never payloads/audio/tokens. Details and constraints: docs/notes/2026-12-06-probe-and-logging-plan.md. No new target-process memory writes or speculative hooks were added by this instrumentation change.

## Current active task
**P1 — Compile/review passive telemetry and complete hook/action map. Status: pending console/build validation. Owner: integrator.** Verify build on PS5 Payload SDK, inspect logs on a controlled console, then map each UI action → hook/accessor → downstream service operation → UI response → custom endpoint. Record firmware and redactions.

## Probe and research sequence
### P1 — Validate current probes and hook integrity
Compile the current passive telemetry. Before enabling target hooks, harden the existing installer with exact firmware matching, module/prologue checks, checked memory-operation returns, and per-hook status. Confirm counters are read from only known cave offsets and logging does not contain credentials or user content.
Done when build and controlled-console logs show expected counters; unsupported/mismatched targets fail closed and the log is reviewed for redaction.

### P2 — Expand passive lifecycle/audio telemetry
Add bounded, rate-limited status for join/leave, connect/handshake states, worker lifecycle, audio start/stop, frames, errors, underruns/overruns, and coarse timing. Keep raw PCM, messages, tokens, and arbitrary memory out of logs. Rotate/cap logs before long-running captures.
Done when controlled runs can reconstruct event ordering and failure points from sanitized logs.

### P3 — Native action/service map
Map panel availability, opening, party state, join/leave, invites, messages, voice state/media, reconnect, and errors to observed callbacks and expected UI data. Compare pinned ps5-discord-ng sources and identify which operations remain Discord-specific.
Done when each action has source evidence, firmware/confidence, response requirements, and unknowns listed.

### P4 — Custom service contract and one native vertical slice
Choose the smallest mapped action; define server request/response and state semantics; use an isolated console/account and controlled endpoint. Prove the existing panel sends/receives custom-service state with redacted captures.
Done when the same action is repeatable and UI-visible without relying on the production Discord backend.

### P5 — Expand toward the user's PSN-like service goal
Add supported Game Base features in dependency order (session/presence, party membership/invites, messaging, voice), then evaluate other Sony online surfaces one at a time. Each feature needs its own route/protocol map, data model, security/privacy plan, firmware evidence, and controlled integration test. Do not treat global server replacement as a single switch.
Done when each added feature has an independently documented compatibility and validation record.

## Parallel agent lanes and file ownership
- **A: Probe/action-map research** — docs/notes and roadmap; read-only discovery.
- **B: Hook integrity/firmware matrix** — src/party_unlock.cpp/.hpp only; do not change cave struct layouts.
- **C: Party/Shell cave event contract** — caves/party_cave.c, caves/shellui_cave.c, generated cave symbols/layouts; only after interface coordination with C++ writer.
- **D: Packet codec/validation** — src/udpvoice_proto.cpp/.hpp and host vectors after protocol contract freezes.
- **E: UDP/audio lifecycle telemetry** — src/udp_client.* and src/ps5_audio.* after shared event contract.
- **Integrator:** src/main.cpp, shared interfaces, roadmap/progress integration; owns conflict resolution.
- **Server audit:** locate/pin the user-owned UDPVoice source; compare against mapped UI operations before schema changes.

Read-only lanes can run concurrently. Implementation agents use isolated branches/worktrees and non-overlapping files. Cave context structs and their C++ memory writers are one coordinated ownership unit. Shared packet/event headers change only through the integrator after review.

## Probe safety and evidence
Prefer counters, status, timing, and known-field reads at existing hooks. Do not dump process memory or log credentials, bearer tokens, cookies, message bodies, or audio. No speculative hooks or temporary memory writes in the baseline. Any future reversible field experiment requires exact layout/firmware evidence, an isolated controlled setup, a narrowly scoped original-value snapshot, guaranteed restoration and verification, and documented reboot recovery before execution.

## Links
- Probe plan: docs/notes/2026-12-06-probe-and-logging-plan.md
- Custom integration brainstorm: docs/notes/2026-12-05-next-changes-brainstorm.md
- Native flow research: docs/notes/2026-12-05-custom-service-architecture.md
- Progress/handoffs: docs/PROGRESS.md
- Reference commit: https://github.com/geodox/ps5-discord-ng/tree/0981f25f8b79bdde48e590f76a3e6ecae1afdbd1
