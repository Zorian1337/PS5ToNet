# Research: custom service integration through Discord/Game Base

Date: 2026-12-05
Status: Preliminary; custom backend compatibility is not yet demonstrated.

## Project objective
Use the existing PS5 Discord/Game Base panel and its native party controls as the UI. Build a custom service integration behind that surface for our own messaging and party servers. Keep this native UI path; do not pivot to a separate homebrew messaging UI. The existing Discord-enabled Game Base path is our starting point and integration target.

## Current implementation evidence
Reviewed PS5ToNet main and cave sources:
- src/party_unlock.cpp hooks Party Daemon and Shell UI modules using firmware-specific offsets and installs two caves. It supplies placeholder bearer token context and alters Discord-oriented accessor/token paths.
- caves/party_cave.c bypasses the communication-restriction WebAPI check, fabricates a user context if lookup fails, returns a placeholder token, and intercepts DiscordDaemonCore::Join. That hook marks party_joined and returns success; its comment says it suppresses the Discord WebRTC session so the custom UDPVoice payload owns audio.
- caves/shellui_cave.c forces availability/account-link/restriction fields and supplies placeholder token state before triggering the Discord accessor callback.
- src/main.cpp starts the custom UDP client after the intercepted join event. src/udp_client.cpp currently supports IPv4 literals only, generates a deterministic peer ID, and sends Syn/Ready/Join without response-driven transitions.
- src/udpvoice_proto.hpp defines a project-owned 78-byte UDPVoice format. It does not yet prove that this format carries every operation the native Discord/Game Base flow expects.
- src/ps5_audio.cpp requests 48 kHz input/output; device and in-game routing behavior remain unverified.

Comments and static source establish intended behavior only. No SDK build, console test, packet capture, or controlled endpoint test was performed.

## Research interpretation
The existing path is valuable because it opens the Discord/Game Base UI flow and intercepts the join. The project goal is to extend that integration so native UI actions use our own session, messaging, party signaling, and media service. The main unknown is the boundary: which Discord daemon/accessor operations remain necessary for UI state, and which can be redirected or replaced by PS5ToNet. The native UI hook is the integration point; the custom server must implement the backend contract expected by the adapted client path.

At review time, ps5-discord-ng main resolved to 0981f25f8b79bdde48e590f76a3e6ecae1afdbd1. Its public README describes firmware-specific hooks that activate the Discord Game Base pathway. PS5ToNet cave comments say they were adapted from that project. This provides an implementation comparison for the UI/daemon integration. It does not document a generic backend switch, so the custom-server side must be mapped and built deliberately.
Reference: https://github.com/geodox/ps5-discord-ng/tree/0981f25f8b79bdde48e590f76a3e6ecae1afdbd1

## Investigation plan
1. Map each hook and cave callback, structure offsets, firmware, original behavior, current replacement behavior, and remaining Discord daemon interactions.
2. Enumerate native UI actions needed for the goal: opening the panel, session state, contacts/presence, party list/join/leave/invites, text messages, voice state, and errors.
3. Trace where each action becomes a Discord API/gateway/WebRTC operation. Determine which operation to intercept and what UI response/state must be returned from our custom service.
4. Audit the user-owned UDPVoice server source against this operation list. Decide whether to extend it or replace its contract; do not assume the current UDP packet format is sufficient.
5. Specify server auth/session, identity, endpoint config, LAN operation, text/party signaling, voice codec/transport, error handling, and privacy before implementation.
6. Test a small native UI action against an isolated custom endpoint, then expand to messages and voice. Keep logs redacted and test away from production Discord/Sony endpoints.
7. Validate exact hooks and layout assumptions per firmware, including clean reboot recovery and failure behavior.

## Next concrete task
Produce a mapping table with columns: UI action, intercepted hook, downstream Discord operation, data/state needed by UI, custom endpoint operation, firmware evidence, status. Start by comparing the current caves to the pinned ps5-discord-ng party/shell/discord caves and main implementation. Then inspect the server source the user owns to assess protocol fit.

## Evidence limits
No public generic custom-backend switch was identified in this pass; this is an open implementation task, not a reason to change the project's goal. No live Discord/Sony service interaction, endpoint test, packet capture, build, or console validation was performed. Exact API contracts, UI state callbacks, session requirements, server compatibility, and firmware coverage remain unknown.

## Sources
- PS5ToNet: https://github.com/Zorian1337/PS5ToNet
- ps5-discord-ng pinned source: https://github.com/geodox/ps5-discord-ng/tree/0981f25f8b79bdde48e590f76a3e6ecae1afdbd1
- Sony Game Base/Party: https://www.playstation.com/en-us/support/games/ps5-party-voice-chat/
- Sony Discord support: https://www.playstation.com/en-us/support/games/discord-voice-chat/
