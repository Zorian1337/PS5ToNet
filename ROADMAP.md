# PS5ToNet roadmap

## Goal and scope
Build our own custom service integration through the existing PS5 Discord/Game Base surface: keep Sony's Game Base UI and its familiar party controls, while replacing the Discord service connection with our own backend for messaging and party features. The existing Discord-enabled path is the UI/integration starting point. A separate homebrew messaging UI is explicitly out of scope. The server must be independently operated and compatible with our client-side integration.

This is the project goal even though protocol, routing, and firmware details still need to be proven. Research and implementation should work toward that goal rather than redirecting the project to standalone UI or general PSN replacement.

## Required onboarding
Every agent must read this roadmap and AGENTS.md, then docs/WORKFLOW.md. Record every research/implementation handoff in docs/PROGRESS.md. Isolate concurrent work by branch/worktree; if unavailable, keep work investigation-only and report before editing shared files.

## Current implementation and open engineering questions
- party_unlock.cpp, party_cave.c, and shellui_cave.c already hook the Discord/Game Base path, provide placeholder token/accessor state, and detect the Discord join callback. This is the intended integration surface to extend.
- main.cpp currently starts the project's custom UDP client on that join event. The challenge is to replace Discord-specific service signaling/session/media behavior with our own service while retaining native UI controls.
- The UDPVoice packet format is project-defined; it is not yet proven to satisfy the service operations expected by the native Discord/Game Base client path.
- Current UDP client limitations include IPv4-only address parsing, deterministic peer identity, and handshake sends without response-driven validation.
- Still to map: how the hooked UI/daemon route signaling and auth, which client components own membership/invites/messages, and how audio transport and lifecycle attach to the custom service on each firmware.
- Work is research-first and limited to controlled, user-owned test endpoints/accounts. Redact tokens and avoid disrupting production services.

## Roadmap
### Phase 1 — Native Discord/Game Base integration map (next; planned)
Trace party_cave.c, shellui_cave.c, party_unlock.cpp, and relevant call paths. Compare against a pinned ps5-discord-ng source revision. Record hook, firmware, data structures, callbacks, original/replaced behavior, and which Discord service operations are currently bypassed or still required.
Done when a callback/data-flow map and per-firmware evidence table identify the exact integration points for a custom backend.

### Phase 2 — Custom backend contract
Define the minimal server contract for native UI sign-in/session, presence, party state/invites, text messages, and voice signaling/media. Determine which existing Discord client paths can be adapted and which operations must be intercepted/implemented by PS5ToNet. Specify account identity, session security, LAN/server selection, privacy, and failure behavior.
Done when a versioned API/protocol contract maps each UI action to client hook and backend operation.

### Phase 3 — Controlled vertical slice
On an isolated test console/account and a controlled custom endpoint, demonstrate one native Game Base action through the existing Discord panel against the new backend. Capture redacted client/server evidence and verify reconnect/failure behavior.
Done when a repeatable action proves the native surface is driven by the custom service rather than the production Discord backend.

### Phase 4 — Messaging and parties
Implement the backend operations in dependency order: session/presence, party membership/invites, messages, then voice signaling/media. Keep UI behavior in the existing Game Base surface.
Done when native UI messaging and party flows work end-to-end on console, with protocol tests and recovery evidence.

### Phase 5 — Firmware coverage and hardening
Validate offsets, callbacks, data layouts, and custom-service flow per supported firmware. Fail closed on unexpected module/prologue/layout; document reboot recovery and compatibility.
Done when each supported firmware has repeatable evidence and known limitations.

## Parallel lanes
1. Native Game Base/Discord callback map (read-only first).
2. Pinned ps5-discord-ng comparison (identify exact Discord dependencies and potential replacement boundaries).
3. UDPVoice server audit against the required custom contract.
4. Firmware/audio feasibility research.
5. Contract-approved implementation lanes with explicit file ownership and isolated branches.

## Evidence and handoffs
See docs/notes/2026-12-05-custom-service-architecture.md and docs/PROGRESS.md. Every agent must read this roadmap before starting. Distinguish observed source facts, controlled test results, inference, and unknowns. No phase is complete based only on static source reading.
