# PS5ToNet roadmap

## Goal and scope
Use PS5's existing Game Base / Party and messaging UI with a custom server backend. The goal is to replace or reroute the Sony service used by those native features, preserving their existing console UI. A separate homebrew messaging UI is outside the project goal. Do not claim feasibility until a controlled native-client-to-custom-backend vertical slice is demonstrated.

## Required onboarding
Every agent must read this roadmap and AGENTS.md, then docs/WORKFLOW.md. Record every research/implementation handoff in docs/PROGRESS.md. Isolate concurrent work by branch/worktree; if unavailable, keep work investigation-only and report before editing shared files.

## Current evidence and unknowns
- src/party_unlock.cpp and the cave sources hook Party Daemon and Shell UI at firmware-specific offsets and alter Discord-oriented callbacks/token context. This is an experimental native-UI integration path, not proof of compatibility with Sony PSN Party or messaging services.
- src/main.cpp starts a custom UDP client after a hook reports a party join. The UDPVoice packet format is project-defined; no evidence yet maps it to Sony's native request/session contract.
- Current client limitations include IPv4-only address parsing, deterministic peer identity, and handshake sends without response-driven validation.
- Unknown: target surface (PSN Game Base vs Discord subpanel vs both), native service endpoints/contracts, auth/session model, endpoint selection, message/party schema, voice transport, server compatibility, and firmware coverage.
- Work is research-first and limited to controlled, user-owned test endpoints/accounts. Preserve evidence, redact tokens, and do not disrupt production Sony services.

## Research and delivery phases
### Phase 1 — Native flow map (next; planned)
Trace party_cave.c, shellui_cave.c, party_unlock.cpp, and relevant module call paths. For every hook record firmware, module, offset, arguments/results, original behavior, replacement behavior, evidence, confidence, and failure recovery. Compare with pinned ps5-discord-ng source and classify Discord-specific vs native PlayStation functionality.
Done when a callback/data-flow map and per-firmware evidence table are checked in.

### Phase 2 — Protocol and service contract discovery (planned; depends on Phase 1)
Identify the exact native feature and observable operations. Search authorized public SDK materials and user-owned server source. Determine which requests are configurable/routable and what backend operations/auth/session semantics are required. Do not infer protocol from symbol names.
Done when a versioned contract matrix lists operation, client path, server behavior, source/capture evidence, and unknowns.

### Phase 3 — Controlled vertical slice (planned; depends on Phase 2)
Use an isolated test console/account and local controlled endpoint to demonstrate one non-destructive native operation through the existing UI. Capture client/server evidence with secrets redacted. Do not use production Sony endpoints for experiments.
Done when repeatable request/response evidence proves a native UI operation reaches the custom service and the UI handles its response.

### Phase 4 — Messaging and voice compatibility (planned; depends on vertical slice)
Implement the proven server contract incrementally: messaging/party membership first, then real-time voice signaling/media. Separately validate audio codec, packetization, latency, device routing, and foreground-game behavior.
Done when native message flow is repeatable and voice has on-console end-to-end results with failure/reconnect coverage.

### Phase 5 — Firmware coverage and hardening (planned)
Validate hooks and service flow per supported firmware. Fail closed on mismatched module/prologue assumptions; document rollback/reboot recovery and known service limitations.
Done when each supported firmware has a reproducible test record and compatibility matrix.

## Parallel lanes
1. Native flow and cave data-flow map (read-only initially).
2. ps5-discord-ng comparison, pinned to commit; separate Discord-specific logic from PlayStation service behavior.
3. UDPVoice server audit against native operations; no server changes until requirements are evidenced.
4. Firmware/audio feasibility research.
5. After contract review, implementation lanes with explicit file ownership and isolated branches.

## Evidence log
See docs/notes/2026-12-05-custom-service-architecture.md and docs/PROGRESS.md. Distinguish observed source facts, controlled test results, inference, and unknowns. No phase is complete based solely on static source reading.
