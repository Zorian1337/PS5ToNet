# Research: custom backend for Sony Game Base features

Date: 2026-12-05
Status: Preliminary; implementation feasibility is not established.

## Required project objective
Use the existing PS5 Game Base / Party and messaging UI with a custom service backend. The target is to replace or reroute the service used by those native features while retaining their UI. A separate homebrew messaging UI is outside the project goal.

## Current source findings
Reviewed PS5ToNet main and cave sources:
- src/party_unlock.cpp hooks Party Daemon and Shell UI modules using firmware-specific offsets and installs two caves. It supplies a synthetic bearer token label and alters Discord-oriented token/accessor paths.
- caves/party_cave.c explicitly bypasses the communication-restriction web check, fabricates a user context on failure, returns a placeholder token, and intercepts DiscordDaemonCore::Join. That join hook only raises party_joined and returns success; its comment says it suppresses the Discord WebRTC session so the custom UDPVoice payload owns audio. This is a Discord integration shim, not evidence of PSN-native party backend replacement.
- caves/shellui_cave.c forces sign-in, availability, account-link, and restriction fields true/clear; it supplies the placeholder token and triggers the Discord accessor state callback. Those writes are firmware-layout assumptions and need evidence per supported firmware.
- src/main.cpp starts the custom UDP client after party_joined. src/udp_client.cpp accepts IPv4 literals only, uses a deterministic peer ID, and sends Syn/Ready/Join without response-driven transitions. src/udpvoice_proto.hpp defines this project's 78-byte UDPVoice format, not a demonstrated Sony protocol.
- src/ps5_audio.cpp requests 48 kHz audio I/O, but actual in-game routing and device behavior remain unverified.

These source comments describe intended behavior, not runtime proof. No build, console test, packet capture, or live endpoint test was run.

## Comparison reference
At review time, ps5-discord-ng main resolved to commit 0981f25f8b79bdde48e590f76a3e6ecae1afdbd1. Its public README describes hooks in Shell UI, Party Daemon, and Discord components to restore the Discord Game Base path. It targets Discord's service and protocol; it does not show a generic interface for substituting the native PSN Party or messaging backend. PS5ToNet's cave comments explicitly say they were adapted from this project. Therefore the current code lineage supports the conclusion that this repository is presently hijacking the Discord sub-flow, not replacing PSN's own party/messaging service.
Reference: https://github.com/geodox/ps5-discord-ng/tree/0981f25f8b79bdde48e590f76a3e6ecae1afdbd1

## Technical decomposition
1. **Native UI integration:** what Game Base surface is being used, and what callbacks/state make it appear and accept input?
2. **Service routing:** where are hostname, TLS, identity, credentials/session, and service routes chosen? Can the stock client be configured to use a custom server, or does this require a client-side compatibility layer?
3. **Backend contract:** what exact operations/data formats are required for sign-in, friend/message lists, party membership/invites, presence, and voice signaling/media?
4. **Console audio:** can the native Party UI's audio/session path be attached to that backend on each firmware without breaking device routing?

A UI hook alone does not provide the service contract; a UDPVoice server alone does not make native Game Base speak UDPVoice.

## Research plan
1. Map each hook/cave data flow, structure fields, module/firmware, original and replacement behavior, source evidence, confidence, and rollback. Separate Discord-specific code from native PSN service code.
2. Clarify the intended surface precisely: PSN Game Base party/message groups, Discord panel in Game Base, or both. Current hooks are Discord-specific.
3. Identify documented or user-owned service contracts. Do not infer protocol/auth from symbol names. Record endpoints, request/response schemas, account/session semantics, and evidence.
4. With an isolated console/account and controlled local endpoint, test one non-destructive native operation after the contract is mapped. Keep credentials/tokens redacted and avoid production-service disruption.
5. Implement only proven compatibility increments: first messaging or party-state operation, then invites/presence, then voice signaling/media. Record firmware and exact test setup.
6. Repeat evidence and recovery validation per firmware. Fail closed on unexpected module/prologue/layout.

## Immediate next tasks
- Compare Party Daemon/Shell UI offsets and callback behavior against the pinned ps5-discord-ng sources, identifying what can be reused conceptually and what is Discord-only.
- Determine whether the user-owned UDPVoice server source can implement the native service contract or is only a custom voice relay.
- Build a requirements matrix with native surface, operation, current hook, required backend operation, evidence, firmware, and status.
- Continue updating ROADMAP.md and PROGRESS.md for each research pass.

## Evidence limits
Public Sony support pages distinguish PlayStation Party from Discord voice but do not specify internal service protocols. No public generic PSN backend-substitution interface was found in this pass; that is an evidence gap, not a proof of impossibility. No SDK build, console test, live Sony interaction, packet capture, or controlled endpoint experiment was performed. Auth/session behavior, route selection, native PSN protocol, and firmware behavior remain unknown.

## Sources
- PS5ToNet source: https://github.com/Zorian1337/PS5ToNet
- ps5-discord-ng pinned review: https://github.com/geodox/ps5-discord-ng/tree/0981f25f8b79bdde48e590f76a3e6ecae1afdbd1
- Sony Party support: https://www.playstation.com/en-us/support/games/ps5-party-voice-chat/
- Sony Discord support: https://www.playstation.com/en-us/support/games/discord-voice-chat/
- PS5 system software license: https://www.playstation.com/en-us/legal/ps5-ssla/
