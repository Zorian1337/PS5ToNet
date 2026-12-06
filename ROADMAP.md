# PS5ToNet roadmap

Last updated: 2026-12-05

## Goal

Connect a PS5 homebrew client to the existing UDPVoice service at `192.168.68.40:4203` on the local network, with `zreal.duckdns.org:4203` as the remote endpoint. Preserve party lifecycle behavior where feasible and add messaging after confirming the server protocol. The server is out of scope for modification.

## Research findings

- The PS5ToNet initial commit is titled “PS5 offline party payload with voice probe scaffold.” The source shows an ELF project with firmware-specific `ScePartyDaemon` and `SceShellUI` caves, a party unlock layer, a UDP client/protocol, and PS5 audio capture/playback.
- `src/main.cpp` watches `poll_party_joined()` and calls the custom UDP client when it detects a join. It starts audio only after `client.connect()` returns true. Confirm whether the poll means confirmed join and inspect leave handling before relying on this lifecycle.
- `src/udp_client.cpp` currently accepts IPv4 literals via `inet_pton`, so the DuckDNS hostname does not resolve in the current client. It generates a deterministic byte pattern for the peer GUID. This needs secure randomness before multiple clients can safely identify themselves.
- The client sends Syn, Ready, then Join without waiting for a server response between stages. The handshake needs comparison against the actual server serializer and state machine before it can be considered compatible.
- `src/ps5_audio.cpp` calls SceAudioIn and SceAudioOut. Whether those APIs work in the payload context, while a game is foregrounded, and whether they route through native party controls requires on-console testing.
- The earlier UDPVoice server source had voice queue handling commented out. If that is the same server deployed at port 4203, bidirectional voice cannot be confirmed without a compatible server implementation. Server modifications are excluded by project request.
- `ps5-discord-ng` unlocks the native Discord Game Base flow by patching firmware-specific components and then uses Discord connectivity and protocol. Its implementation is a reference for how a resident payload can observe system events. It does not provide a generic custom-server party API.
- Sony documents PlayStation Party voice and Discord voice as distinct services. A custom UDP service can potentially provide a parallel voice experience, but it is not automatically joined to PSN's native party or its member UI.
- Omega's PS5 homebrew project documents a custom client/server approach for party chat and Opus voice. This supports evaluating a separate homebrew UI/service path if native Party audio integration proves unavailable.

## Roadmap

### Phase 1: Source and protocol audit

- Review all PS5ToNet files and trace packet encoding/decoding against the supplied UDPVoice C# source.
- Confirm join and leave state, reconnection, thread lifetime, socket cleanup, and duplicate event handling.
- Identify every required firmware offset and mark verified versus inferred offsets by firmware.

### Phase 2: Endpoint and transport

- Implement DNS resolution for the remote hostname and local-first endpoint selection.
- Add a LAN-only policy switch so a known local client does not contact the remote host during local outages.
- Implement a paced, response-validated handshake and heartbeat using the server's existing framing.
- Add protocol-level host tests, then build with the actual PS5 Payload SDK.

### Phase 3: Session lifecycle

- Start one transport worker only after a confirmed party join.
- Stop it on leave, shutdown, failed handshake, or sustained heartbeat loss. Ensure disconnect is sent where the server protocol supports it.
- Verify repeated join/leave, simultaneous clients, reconnect, and local/remote transitions.

### Phase 4: Voice and messaging compatibility

- Compare audio codec, sample format, sample rate, packet boundaries, and peer/room identifiers with the server.
- Determine whether messaging packet support exists in the current server and define interoperable behavior without server edits.
- Do not claim working audio or messages until server-side interoperability is demonstrated.

### Phase 5: PS5 integration and validation

- Test microphone and output APIs under the target payload loader and with a foreground game.
- Confirm whether native Game Base controls can manage the custom transport. If they cannot, plan a separate homebrew user interface.
- Validate each supported firmware on console and keep PS4 support separate.

## Current status

- GitHub integration now reports push access for this repository.
- Working branch: `codex/research-roadmap`.
- The source files were inspected through GitHub's file API. The repository is nonempty. A previous contents API fetch returned misleading 404s for some paths; fetching source paths through the newly created branch works.
- Research roadmap only. No payload source changes or server modifications in this step.
- PS5 SDK compilation, live server interoperability, audio routing, and console tests remain unverified.

## References

- [PS5ToNet](https://github.com/Zorian1337/PS5ToNet)
- [PS5 custom voice reference: ps5-discord-ng](https://github.com/geodox/ps5-discord-ng)
- [Custom PS5 client/server reference: Omega](https://github.com/TheCriicom/omega-dashboard-ps5)
- [PlayStation Party voice chat](https://www.playstation.com/en-us/support/games/ps5-party-voice-chat/)
- [PlayStation Discord voice chat](https://www.playstation.com/en-us/support/games/discord-voice-chat/)
