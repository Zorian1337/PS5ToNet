# PS5ToNet roadmap

## Goal and scope
Connect a PS5 homebrew client to the existing UDPVoice service, preferring LAN endpoint `192.168.68.40:4203` and supporting remote `zreal.duckdns.org:4203`. Preserve the Game Base party flow where feasible; only claim messaging/voice compatibility after protocol and console evidence. The server remains out of scope.

## How to start
Every agent and contributor must read this file and [AGENTS.md](AGENTS.md), then follow [docs/WORKFLOW.md](docs/WORKFLOW.md). Record outcomes and handoffs in [docs/PROGRESS.md](docs/PROGRESS.md). Active work must be isolated by branch/worktree or remain investigation-only when isolation is unavailable.

## Current evidence and constraints
- The project contains PS5 payload code, party/Shell UI caves, firmware-specific hooks, UDP client/protocol, audio paths, and a CMake build requiring the PS5 Payload SDK.
- Existing research identified IPv4-literal-only endpoint parsing, deterministic peer identity, and a handshake sent without response-driven validation; verify these observations against current source before implementation.
- Audio routing, foreground-game behavior, firmware offsets, and deployed-server compatibility require specific evidence. A prior UDPVoice snapshot appeared to have voice relay code disabled; this is not proof of deployed behavior.
- Native PlayStation Game Base/Party behavior cannot be assumed for a custom backend. Investigate feasibility and define a fallback homebrew UX if necessary.
- Never change the external server or represent host-side analysis as PS5 validation.

## Roadmap and completion criteria

### Phase 1 — Protocol and lifecycle audit (next)
**Status:** Planned. **Owner:** unassigned.
- Compare packet encoding and handshake transitions against the authoritative UDPVoice server source/deployed protocol. Produce a message/field table and cite source revision or captured exchange.
- Trace join detection, event reset, leave, reconnect, worker ownership, cancellation, socket cleanup, and repeated joins.
- Inventory firmware offsets and label each verified/inferred/unknown with firmware and evidence.
**Done when:** protocol compatibility claims have source/test evidence; lifecycle state diagram and offset evidence table are checked in. No unsupported claims remain.

### Phase 2 — Transport correctness
**Status:** Planned; depends on Phase 1.
- Implement hostname resolution while retaining IPv4 support.
- Define local-first behavior and explicit LAN-only policy, including timeout/fallback semantics.
- Make handshake response-driven with validation/timeouts and secure per-session peer identity.
- Build a host simulator for deterministic protocol regression where feasible.
**Done when:** tests cover parsing, endpoint policy, identity uniqueness properties, valid/invalid/out-of-order handshake responses, and timeout/retry behavior; PS5 SDK build is recorded separately.

### Phase 3 — Session lifecycle
**Status:** Planned; depends on Phase 1.
- Guarantee a single transport worker after confirmed join.
- Stop/join it on leave, shutdown, failed negotiation, and heartbeat loss; verify recovery and repeated transitions.
**Done when:** lifecycle tests cover duplicate events, leave, outage/recovery, and local/remote transitions; ownership and cleanup are documented.

### Phase 4 — Messaging and audio compatibility
**Status:** Planned; depends on Phase 1 and server findings.
- Document text/voice packet formats, codec, sample format/rate, framing, identity, and room semantics.
- Verify deployed server relay behavior without modifying the server.
- Measure capture/playback routing and latency on console, including foreground-game conditions.
**Done when:** compatibility matrix distinguishes implemented, server-supported, and console-verified behavior with reproducible evidence.

### Phase 5 — UX and firmware compatibility
**Status:** Planned; depends on console feasibility results.
- Determine whether native Game Base controls can operate the custom service; if not, evaluate a separate homebrew UI.
- Validate supported firmware one by one; keep PS4 support out of scope unless explicitly approved.
**Done when:** supported firmware/UX matrix has evidence and known limitations.

## Parallel work lanes
1. **Protocol audit:** packet structures and server compatibility. Avoid editing transport until findings are shared.
2. **Lifecycle audit:** join/leave, threads, events, shutdown. Coordinate before edits to `main.cpp` or party hooks.
3. **Firmware audit:** offsets and cave assumptions. Research first; firmware-sensitive changes need human review.
4. **Audio feasibility:** API and routing evidence. No claims without console verification.
5. **Transport implementation:** begins after protocol contract is agreed; owns UDP client/protocol files.

One lane per isolated worktree/branch. If there is no isolated checkout, agents return reports and a designated integrator applies changes sequentially.

## Status and evidence
Update phase status, owner, evidence links, and next action when work changes. Detailed handoffs go in [docs/PROGRESS.md](docs/PROGRESS.md); long-form research goes in `docs/notes/`. At setup time, all phases remain planned; previous source-review notes are preliminary evidence, not completed phase criteria.

## References
- [Repository](https://github.com/Zorian1337/PS5ToNet)
- [ps5-discord-ng](https://github.com/geodox/ps5-discord-ng)
- [Omega PS5 homebrew client/server](https://github.com/TheCriicom/omega-dashboard-ps5)
- [PlayStation Party voice chat](https://www.playstation.com/en-us/support/games/ps5-party-voice-chat/)
- [PlayStation Discord voice chat](https://www.playstation.com/en-us/support/games/discord-voice-chat/)
