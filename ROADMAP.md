# PS5ToNet roadmap

## Goal
Build our own custom service integration through the existing PS5 Discord/Game Base surface: retain Sony's Game Base UI and familiar party controls while routing its messaging and party operations to our independently operated backend. A separate homebrew messaging UI is out of scope. Opening the panel or triggering a join hook alone does not prove success; the native UI must consume state/actions from our backend.

## Required onboarding and tracking
Every agent reads this roadmap, AGENTS.md, and docs/WORKFLOW.md before starting. Update this roadmap whenever priorities, ownership, evidence, or status change; log meaningful handoffs in docs/PROGRESS.md and longer research in docs/notes/. Use isolated worktrees/branches for concurrent implementation. If isolation is unavailable, keep parallel work read-only and have one integrator apply changes sequentially.

## Current source evidence
- party_unlock.cpp and the cave files alter Discord-oriented availability/token paths. party_cave's DiscordDaemonCore::Join hook sets one party_joined flag and returns success; main.cpp starts UdpClient afterward. No leave/invite/message event model or native UI response path exists in this app yet.
- The hook/reference lineage is ps5-discord-ng, pinned at 0981f25f8b79bdde48e590f76a3e6ecae1afdbd1. It uses Discord's own service flow and does not provide a generic custom backend switch.
- UdpClient is a prototype: it marks connected before acknowledgement, sends Syn/Ready/Join back-to-back, handles only Ping/Voice inbound, uses IPv4-only parsing and deterministic identity. The packet format is not yet mapped to native panel operations.
- Exact callbacks, data layouts, route selection, response semantics, firmware behavior, and the user-owned server contract remain unknown. Current evidence is static source only; no build/console validation is claimed.

## Current active task
**P0 — Native UI action-to-operation map. Status: In progress (read-only brainstorm completed). Owner: integrator.** Build a matrix: UI action → current hook/accessor → downstream Discord operation → state/data UI requires → custom endpoint operation → source/firmware evidence → confidence. Include panel/open, availability, party list/state, join/leave, invites, text messages, voice state/media, errors/reconnect. See docs/notes/2026-12-05-next-changes-brainstorm.md.

## Prioritized implementation plan
### P1 — Hook installation integrity (parallel, isolated)
Own src/party_unlock.cpp/.hpp only. Replace broad fallback offset selection with exact supported firmware matching; check module identity/prologue/instruction boundaries; check every patch/write return; record per-hook install results and fail closed on mismatch. Do not alter cave layouts in this lane.
Done when every supported target has evidence and unsupported/mismatched targets install no hooks and report why.

### P2 — Freeze the event and service adapter contract (design gate)
Define typed session/party events and operations: availability/session, party state, join, leave, invite, message, voice start/stop, error/reconnect. Specify which hook observes each UI action and the exact UI response/state required. Keep network I/O out of injected callbacks. Name one integrator for cave context and shared interfaces.
Done when the action map and versioned client/backend contract are reviewed and linked here.

### P3 — Transport foundation (parallel after packet contract)
Protocol owner: explicit serialize/parse validation and golden vectors/fake host endpoint, with no shared client lifecycle edits. Transport owner: response-driven states, timeouts, leave/reconnect, secure random session identity, DNS after endpoint policy is agreed. Do not mistake these generic fixes for Game Base integration.
Done when host-side contract tests exercise valid/invalid packets and session transitions; record target SDK build separately.

### P4 — Native UI vertical slice
Use an isolated console/account and controlled custom endpoint to make one observable existing-panel action reflect backend-owned state. Prefer the smallest operation from P0. Capture redacted request/response and UI result.
Done when repeatable evidence proves request reaches our service and the existing panel displays the returned state.

### P5 — Messaging, party, and voice expansion
Add backend operations in dependency order: session/presence, party state/join/leave, invites, text messaging, then voice signaling/media and audio routing. Keep the existing Game Base surface. Validate failure, reconnect, and per-firmware behavior.
Done when each operation has protocol and console evidence, with compatibility limits documented.

## Parallel agent lanes and file ownership
- **A: Action map / reference research** — docs/notes and roadmap only; read-only source review first.
- **B: Hook safety** — src/party_unlock.cpp and src/party_unlock.hpp only.
- **C: Packet codec** — src/udpvoice_proto.cpp/.hpp and isolated host vectors/harness after contract freeze.
- **D: Transport lifecycle** — src/udp_client.cpp/.hpp after shared packet/event interfaces are agreed.
- **Integrator: Cave contract and main flow** — caves/party_cave.c, caves/shellui_cave.c, generated cave symbols/layouts, src/main.cpp. No parallel edits to context structs and their C++ writers.
- **Server audit** — identify/pin the user-owned UDPVoice server source; report whether it fits the native-panel contract before any server/client schema change.

Dependencies: A and server audit are read-only and can run concurrently. B is isolated from cave edits. C begins after packet format/contract is documented. D begins after C's interface is stable. The integrator owns shared headers, event contract, caves, and main until those interfaces are frozen. Each lane updates roadmap ownership/status at handoff; no one edits another lane's owned files without coordination.

## Architecture choice still open
Investigate a client-side translation shim first: intercept the Discord-facing operations the panel needs and translate them to our own backend contract. Compare with implementing a Discord-compatible subset server only after the action map shows the exact required surface. Avoid broad DNS/TLS redirection as the initial experiment. Document evidence and select an approach after one controlled vertical slice.

## Evidence and links
- Brainstorm and ownership plan: docs/notes/2026-12-05-next-changes-brainstorm.md
- Native integration research: docs/notes/2026-12-05-custom-service-architecture.md
- Durable handoffs: docs/PROGRESS.md
- Reference commit: https://github.com/geodox/ps5-discord-ng/tree/0981f25f8b79bdde48e590f76a3e6ecae1afdbd1

Update this roadmap at each task start/finish, scope or ownership change, and material evidence change. Keep observations, inference, and unknowns separate. No build or console behavior is complete based only on static inspection.
