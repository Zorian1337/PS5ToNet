# PS5ToNet roadmap

## Project goal

Connect a PS5 homebrew client to the existing UDPVoice server, prioritizing 192.168.68.40:4203 locally and zreal.duckdns.org:4203 remotely. Preserve the Game Base party flow where feasible and add messaging only after confirming server protocol compatibility. The server remains unchanged.

## Current findings

- PS5ToNet already includes a payload build, party and Shell UI caves, firmware-aware party hooks, a UDP client/protocol, PS5 audio input/output, and a main loop that starts the network client after its party join poll.
- The current UDP client uses inet_pton, which accepts an IPv4 literal and cannot resolve the requested DuckDNS hostname.
- Its peer GUID bytes are generated deterministically, which risks duplicate identities across clients and sessions.
- The client sends Syn, Ready, and Join back to back without validating a response at each step. Compare this sequence with the deployed server protocol before relying on it.
- Audio start is attempted after UDP connection. The PS5 audio calls and their routing while a game is foregrounded need console verification.
- The earlier supplied UDPVoice server snapshot has voice queue handling commented out. If this matches the deployed server, bidirectional voice will not work against it without compatible server-side implementation. Server changes are outside this project's scope.
- ps5-discord-ng enables the native Discord Game Base pathway through firmware-specific hooks, then uses Discord's connectivity and protocol. Its code is a reference for system lifecycle integration, not a generic custom-server Party API.
- Sony's support pages describe PlayStation Party voice and Discord voice as separate services. A custom service cannot be assumed to appear as a native PlayStation Party or be controlled by its member UI.
- Omega is an example of a self-hosted PS5 homebrew client/server design for friends, messaging, and Opus party voice. This suggests a separate homebrew interface and service is a viable architecture if native Game Base audio cannot attach to a custom backend.

## Roadmap

### Phase 1: Protocol and lifecycle audit
- Compare PS5ToNet packet encoding and handshake behavior with the supplied UDPVoice C# implementation and deployed server.
- Verify the semantics of poll_party_joined, event reset, leave detection, reconnect handling, socket cleanup, thread ownership, and repeated joins.
- Mark each firmware offset as verified or inferred, with test evidence.

### Phase 2: Transport correctness
- Resolve the remote DNS hostname and retain IPv4 support.
- Add local-first selection and an explicit LAN-only setting that suppresses remote fallback when the server is locally expected but unavailable.
- Make handshake transitions response-driven, validate replies, and use secure random peer IDs.
- Test protocol behavior with a host simulator before compiling with the actual PS5 Payload SDK.

### Phase 3: Session lifecycle
- Start one transport worker only after a confirmed party join.
- Stop and join that worker on party leave, shutdown, failed negotiation, or sustained heartbeat loss.
- Verify duplicate join/leave events, server outages, recovery, and local-to-remote transitions.

### Phase 4: Messaging and audio compatibility
- Document the server's message and voice packet formats, codec, sample format/rate, framing, peer identity, and room semantics.
- Determine whether the deployed server already relays text and voice. Do not claim support from client packet code alone.
- Verify capture and playback permissions, latency, and routing in console tests.

### Phase 5: User experience and compatibility
- Test whether native Game Base controls can meaningfully operate the custom connection. If the console UI remains Discord-specific, evaluate a distinct homebrew interface similar in architecture to Omega.
- Validate supported firmware individually. Keep PS4 support separate.

## Active parallel work

1. **Protocol audit** — trace PS5ToNet's wire format against UDPVoice C# source and determine existing-server compatibility.
2. **Lifecycle audit** — inspect party join/leave hooks, polling, cancellation, and worker/socket lifetime.
3. **Transport audit** — inspect DNS, endpoint policy, identity generation, and handshake behavior.
4. **Audio feasibility** — inspect console audio API use and research tested in-game capture/playback paths.

Agents should make findings in isolated branches or report recommendations before editing shared files. Update this roadmap with evidence and status as work completes.

## Verification status

- Source review completed through GitHub file access for the central entry point, build definition, party unlock, UDP client, protocol, audio, and config modules.
- No PS5 SDK compilation, live server test, or on-console audio/party verification is claimed.
- This roadmap captures research and tasks only. No server changes are included.

## References

- [PS5ToNet](https://github.com/Zorian1337/PS5ToNet)
- [ps5-discord-ng](https://github.com/geodox/ps5-discord-ng)
- [Omega PS5 homebrew client/server](https://github.com/TheCriicom/omega-dashboard-ps5)
- [PlayStation Party voice chat](https://www.playstation.com/en-us/support/games/ps5-party-voice-chat/)
- [PlayStation Discord voice chat](https://www.playstation.com/en-us/support/games/discord-voice-chat/)
