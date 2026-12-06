# PS5ToNet roadmap

## Goal and scope
Deliver messaging and voice parties for PS5 homebrew users through an independent, user-configurable service, prioritizing LAN endpoint 192.168.68.40:4203 and remote zreal.duckdns.org:4203 where compatible. Keep Sony PSN/Game Base optional; full replacement of Sony's global services is not the project goal. The server remains outside this repository's scope.

## How to start
Every agent must read this roadmap and AGENTS.md, then follow docs/WORKFLOW.md. Record handoffs in docs/PROGRESS.md. Isolate active work by branch/worktree or keep it investigation-only if isolation is unavailable.

## Current evidence and constraints
- The project contains PS5 payload code, party/Shell UI caves, firmware hooks, UDP client/protocol, audio paths, and a CMake build requiring PS5 Payload SDK.
- Source review found IPv4-literal-only endpoint parsing, deterministic peer identity, and handshake packets sent without response-driven validation.
- Audio routing, firmware offsets, and deployed-server compatibility remain unverified. A prior server snapshot with disabled voice relay is not proof of deployed behavior.
- Recommended direction: standalone homebrew UX plus an independent service; native Game Base integration is optional and evidence-gated.
- Never change the external server or represent host-side analysis as PS5 validation.

## Architecture research
See docs/notes/2026-12-05-custom-service-architecture.md. Omega demonstrates a self-hostable PS5 homebrew social/party architecture; it is a reference, not a drop-in dependency. Sony global-service replacement is out of initial scope.

## Roadmap
### Phase 1 — Protocol and lifecycle audit (next)
Status: Planned; owner unassigned.
- Compare packet format/handshake with authoritative UDPVoice server source or captured exchange; document field table and evidence.
- Trace join/leave, events, reconnect, worker ownership, cancellation, socket cleanup, repeated joins.
- Inventory firmware offsets as verified/inferred/unknown with firmware and evidence.
- Decide offline modes: LAN-only, self-hosted over internet, or both.
Done when protocol claims are evidenced and lifecycle/offset tables are checked in.

### Phase 2 — Independent service contract and threat model
Status: Planned; can run alongside Phase 1.
- Define PSN-independent identity, server selection, auth/session model, messages, parties/invites/presence, privacy/moderation, retention.
- Select control/media transport based on SDK capabilities, latency, NAT, encryption, and LAN operation.
- Specify behavior without WAN/DNS and remote fallback.
Done when a versioned protocol/API spec, threat model, and deployment requirements are reviewed.

### Phase 3 — Transport correctness
Status: Planned; depends on Phase 1.
- Add hostname resolution and retain IPv4; define local-first/LAN-only fallback policy.
- Make handshake response-driven with validation/timeouts and secure per-session peer identity.
- Test with a deterministic host simulator before PS5 SDK build.
Done when endpoint, identity, handshake, and timeout tests pass; record PS5 build separately.

### Phase 4 — Session lifecycle and audio
Status: Planned; depends on Phases 1–3.
- Guarantee one worker per joined room; stop/join on leave, shutdown, negotiation failure, heartbeat loss.
- Verify capture/playback routing during foreground gameplay on console.
Done when lifecycle tests and console results cover transitions, recovery, devices, and latency.

### Phase 5 — UX and compatibility
Status: Planned; depends on feasibility results.
- Build standalone homebrew messaging/friends/party UX if native UI cannot safely target the custom service.
- Keep Game Base integration optional, firmware-specific, separately validated; Discord/Sony hooks are not a generic backend API.
- Validate firmware individually; keep PS4 support separate.
Done when firmware/UX support matrix has evidence and limitations.

## Parallel lanes
1. Protocol audit (research first; no transport edits until contract shared).
2. Lifecycle audit (coordinate before main/party hook edits).
3. Service spec (API, identity, privacy, threat model; docs only until review).
4. Firmware/audio feasibility (evidence required; human review for sensitive changes).
5. Transport implementation (after protocol contract; owns UDP client/protocol files).
Use isolated branches/worktrees; without isolation, report findings and let one integrator apply edits sequentially.

## Status and evidence
Update phase status, owner, evidence, next action. Detailed handoffs go in docs/PROGRESS.md; long research in docs/notes/. Distinguish implemented, server-supported, and console-verified behavior.

## References
- https://github.com/Zorian1337/PS5ToNet
- https://github.com/TheCriicom/omega-dashboard/blob/main/docs/architecture.md
- https://github.com/TheCriicom/omega-dashboard/blob/main/server/README.md
- https://github.com/geodox/ps5-discord-ng
- https://phony.network/
