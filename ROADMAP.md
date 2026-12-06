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
**P0 — Passive baseline instrumentation: implemented in source, unbuilt/unverified.** Existing cave counters for Party Daemon and Shell UI are polled and logged when changed. UDP transport logs sanitized packet metadata and aggregate outcomes, never payloads/audio/tokens. Details: docs/notes/2026-12-06-probe-and-logging-plan.md. No new target-process memory writes or speculative hooks were added by that instrumentation change.

**Static probe review — complete, not runtime validated.** Party Daemon and Shell UI probe opportunities, upstream send-text reference evidence, risks, and a staged plan are documented in docs/notes/2026-12-06-party-shell-probe-review.md. Source review found installer integrity gaps: unsupported firmware falls back to 13.20 offsets, many memory operation results are unchecked, and the detour assumes a 12-byte instruction boundary. Existing aggregate counters cannot establish hook success or complete event ordering.

## Current active task
**P1 — Harden and validate hook installation before trusting telemetry. Status: pending implementation/build/controlled-console validation. Owner: integrator.** Fail closed for unknown firmware, verify module/prologue assumptions, check memory operation results per hook, and expose bounded install status. Then build and validate existing counters on a controlled console before adding runtime probe points.

## Probe and research sequence
### P1 — Validate current probes and hook integrity
Compile the current passive telemetry. Before enabling target hooks, harden the existing installer with exact firmware matching, module/prologue checks, checked memory-operation returns, and per-hook status. Confirm counters are read from only known cave offsets and logging does not contain credentials or user content.
Done when build and controlled-console logs show expected counters; unsupported/mismatched targets fail closed and the log is reviewed for redaction.

### P2 — Add decision and lifecycle observability to known paths
After P1 validation, add passive bounded counters for known-hook null arguments, join-state guard outcomes, original user-context success/fallback, availability trampoline null/non-null result, Shell UI keep-alive/autostart outcomes, and party-flag transitions. Treat the one-bit party flag as lossy current state. Correlate with sequence numbers/coarse monotonic time only after agreeing on an event contract. Rotate/cap logs before extended capture.
Done when controlled logs reconstruct hook outcomes and event ordering without exposing account data or UI content.

### P3 — Map native actions and investigate send-text
Map panel availability, opening, party state, join/leave, invites, messages, voice state/media, reconnect, and errors to observed callbacks and expected UI state. Compare pinned ps5-discord-ng sources. The pinned upstream Shell UI cave has a Discord send-text observation/rewrite path; this is reference evidence only, not proof of compatibility. Static-map module, caller, signature, and firmware offsets before considering a bounded passive metadata probe. Never log or rewrite message bodies as a probe.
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
- Party/Shell probe review: docs/notes/2026-12-06-party-shell-probe-review.md
- Custom integration brainstorm: docs/notes/2026-12-05-next-changes-brainstorm.md
- Native flow research: docs/notes/2026-12-05-custom-service-architecture.md
- Progress/handoffs: docs/PROGRESS.md
- Reference commit: https://github.com/geodox/ps5-discord-ng/tree/0981f25f8b79bdde48e590f76a3e6ecae1afdbd1
