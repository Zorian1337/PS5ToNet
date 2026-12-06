# Research: custom backend for Sony Game Base features

Date: 2026-12-05
Status: Preliminary; implementation feasibility is not established.

## Required project objective
Use the existing PS5 Game Base / Party and messaging UI with a custom service backend. This project is not to build a separate homebrew messaging UI. The research and implementation target is server substitution or compatible service routing so Sony's existing console features communicate with our service.

## What current repository code establishes
Reviewed current main source:
- src/party_unlock.cpp hooks Party Daemon and Shell UI modules using firmware-specific offsets and installs caves. It writes the strings ps5_udpvoice and Bearer into injected context and intercepts Discord-oriented join/token/accessor paths. This confirms the repository is already experimenting with native UI integration. It does not prove a custom server is accepted by the native Sony PSN Party or messaging protocols.
- caves/party_cave.c and caves/shellui_cave.c must be traced alongside the source to identify which values/callbacks are rewritten, what requests remain directed to Discord/Sony, and where tokens/URLs enter the flow.
- src/main.cpp starts the custom UDP client after the hook reports a party join. src/udp_client.cpp currently accepts only IPv4 literals, generates deterministic peer IDs, and sends Syn/Ready/Join without waiting for replies. This is a custom media/control prototype, not yet a server implementing native Sony service contracts.
- src/udpvoice_proto.hpp describes the UDPVoice packet layout and actions. It is not evidence that Sony's Game Base protocol uses this format or that an existing UDPVoice deployment can serve native UI.
- src/ps5_audio.cpp requests 48 kHz audio in/out, but game-foreground routing and supported firmware behavior remain unverified.

## Key technical conclusion
There are two separate compatibility targets that must not be conflated:
1. **Native UI integration:** make the existing Game Base controls display and invoke the intended party/messaging flows.
2. **Backend protocol compatibility:** provide the services, identity/session semantics, request formats, and real-time voice behavior those native flows expect.

A successful UI hook alone does not supply a backend. A server that understands UDPVoice alone does not make native PS5 Game Base use it. The research must trace the boundary between these layers and identify exactly which calls can be routed/configured versus which are hard-coded or authenticated by Sony-managed services.

## Public evidence reviewed
- ps5-discord-ng publicly documents in-memory hooks involving Shell UI, Party Daemon, and Discord components to activate the native Discord Game Base pathway on specific firmware. This is evidence that native UI hooks are technically explored in homebrew, but its target backend is Discord and its implementation does not establish a generic PSN-server replacement interface: https://github.com/geodox/ps5-discord-ng
- The project source uses Party Daemon, DiscordAccessor, token job, and Discord join hook names/offsets. Our current source uses similar areas. This makes it the closest implementation reference for mapping native flow, but does not establish our offsets or semantics as correct: https://github.com/Zorian1337/PS5ToNet
- Sony's public support describes PlayStation Party and Discord voice as distinct user flows; it is not a public specification for PSN internal service protocols: https://www.playstation.com/en-us/support/games/ps5-party-voice-chat/ and https://www.playstation.com/en-us/support/games/discord-voice-chat/
- PSN replacement efforts such as Phony target older platforms and explicitly do not target PS4/PS5. This does not prove impossibility; it shows we have no identified turnkey PS5 replacement project to reuse: https://phony.network/
- Sony's PS5 System Software License Agreement warns that modified/unpermitted system software can lead to loss of online/service access. This is a project risk to document, not a technical verdict: https://www.playstation.com/en-us/legal/ps5-ssla/

## Research plan, in dependency order
1. **Map the present native flow.** Trace the hook and both cave binaries from entry points through Party Daemon/Shell UI callbacks. For each intercepted function, record firmware, module, offset, input/output structure evidence, original behavior, replacement behavior, and confidence. Identify where server hostname, TLS, session identity, and room identifiers are selected.
2. **Establish the actual target feature.** Determine whether the goal is native PSN Game Base party + message groups, the Discord subpanel inside Game Base, or both. The code currently targets Discord-specific paths, which may not equal Sony PSN party messaging.
3. **Find an authorized protocol source.** Search public SDK documentation, open-source clients, and user-owned server code for documented contracts. Do not infer request schemas or authentication from function names. Record source revision and packet evidence; mark unknowns explicitly.
4. **Prove a narrow vertical slice.** After protocol mapping, choose one non-destructive native action (e.g. listing a party/contact state) and test the route against a controlled local endpoint on an isolated test console/account. Capture client/server logs with tokens redacted. Do not test against or disrupt production Sony services.
5. **Implement compatibility incrementally.** Only after contracts are evidenced, specify server endpoints/session lifecycle and a local test harness. Keep media protocol separate from UI signaling but expose the exact native operations the UI requires. Validate messaging before voice; validate voice codec/device routing on-console.
6. **Expand by firmware.** Each firmware/module revision needs independent offset and behavior evidence. Include clean reboot recovery and fail-closed behavior if expected modules or prologues do not match.

## Immediate next tasks
- Inspect caves/party_cave.c and caves/shellui_cave.c and produce a callback/data-flow map.
- Compare our hook targets and behavior against the current public ps5-discord-ng source, pinned to a commit; identify which code is Discord-specific versus PlayStation-party-specific.
- Determine from the user-owned UDPVoice server source whether its existing server can be adapted to the native request/session contract, or whether it is only a voice relay target.
- Create a requirements matrix: native UI surface, expected operation, current hook, backend operation, evidence, firmware, status.
- Keep all findings in docs/notes and update ROADMAP.md / PROGRESS.md on each research pass.

## Evidence limits
This is source and public-document research only. No PS5 SDK build, controlled endpoint experiment, packet capture, live Sony service interaction, or console test was performed. Authentication/session behavior, endpoint selection, exact native protocol, account identity requirements, and whether the native PSN Party surface can be made to use a third-party backend remain unknown. Do not present the custom backend as feasible until the narrow vertical slice succeeds.
