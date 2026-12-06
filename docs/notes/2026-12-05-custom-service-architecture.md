# Research: replacing Sony services vs building an independent party network

**Date:** 2026-12-05  
**Status:** Initial architecture research; source and console validation remain open.  
**Scope:** Messaging and voice parties for homebrew users when PSN is unavailable. This note does not propose impersonating PSN, bypassing Sony authentication, or redirecting production PSN traffic.

## Executive finding

The practical route is to build an independent homebrew social client and server, and treat Sony Game Base as optional UI integration only where a supported external-service interface exists. Do not make “replace PSN globally” the first milestone. PSN is a broad authenticated platform (identity, friends, presence, messaging, parties, invitations, entitlements, matchmaking); a DNS redirect alone cannot reproduce its service contracts, client trust, account state, or system UI semantics.

Omega is a concrete PS5 precedent for the independent-service model: a native homebrew client speaks HTTPS to a self-hostable server, supports user-created server selection, and implements accounts/social features, messages, parties, and voice itself. Its docs describe bearer sessions, PostgreSQL-backed API, party signaling, and voice delivery. This is much closer to the requested offline/custom-server outcome than emulating the full Sony platform.

## What the current repository actually does

Reviewed current `main` source on 2026-12-05:
- `src/party_unlock.cpp` locates/hook-patches Party Daemon and Shell UI modules at firmware offsets and writes a synthetic token label (`ps5_udpvoice`, type `Bearer`) into injected caves. This is an experimental system-integration shim, not evidence of a documented Sony custom-server API.
- `src/udp_client.cpp` uses UDP to one configured endpoint, accepts only IPv4 literals via `inet_pton`, generates a deterministic peer ID, starts a receive worker, then sends Syn, Ready, and Join without waiting for server responses.
- `src/udpvoice_proto.hpp` defines a 78-byte UDPVoice header and actions including Syn/Ack/Ready/Join/Leave/Ping/Pong/Voice. It also has chat/voice JSON helpers, but these declarations do not establish that the deployed server supports text messages or relays voice.
- `src/ps5_audio.cpp` attempts 48 kHz audio input/output. Current code is not proof the APIs work during foreground gameplay or route to the expected devices.
- `src/main.cpp` starts the custom UDP client after the party-joined hook reports a join. Its default app flow therefore depends on that experimental Party UI hook rather than presenting a standalone friends/rooms UI.

These are code observations only. No SDK build, packet capture, server test, or console test was run for this note.

## Evidence from public projects

### Independent PS5 homebrew service is feasible
Omega’s public architecture describes an SDL2 PS5 client, HTTPS API, self-hostable Node.js/PostgreSQL backend, account sessions, sync/presence, friends, messages, party invites/chat/voice, and a server picker. Its voice design sends binary voice packets to the server and delivers them to other party members through a long-poll endpoint. The server project says it does not use Sony accounts or servers.
- [Omega architecture](https://github.com/TheCriicom/omega-dashboard/blob/main/docs/architecture.md)
- [Omega server guide and API](https://github.com/TheCriicom/omega-dashboard/blob/main/server/README.md)
- [Omega client configuration and server selection](https://github.com/TheCriicom/omega-dashboard/blob/main/client/README.md)

This provides a useful architecture reference, not a drop-in library or proof that its exact audio path works for this project. Review licenses before copying code; Omega is GPL-3.0-or-later.

### Native Game Base integration is possible but is a fragile, third-party-specific integration
The public ps5-discord-ng project reports in-memory hooks across Shell UI, Party Daemon, and Discord libraries to enable the native Discord pathway without PSN. This demonstrates that firmware-specific system integration exists in the homebrew scene; it does not establish a generic API for substituting arbitrary party backends or replacing Sony's global services.
- [ps5-discord-ng project and implementation notes](https://github.com/geodox/ps5-discord-ng)

Our current hooks resemble this class of integration and should be treated as firmware-specific experiments requiring exact-version review, backups/reboot recovery, and human review. Do not infer compatibility from matching function names or offsets.

### Full PSN replacement is a different scale and not a PS5-ready path
Phony explicitly targets PS3 and PS Vita, says it does not wish to target PS4/PS5, and notes that existing Sony accounts cannot be migrated. This is a useful illustration of the scope and identity separation involved, not a service this project can target as a PS5 backend.
- [Phony FAQ](https://phony.network/)

## Recommended architecture

1. **Standalone app/service first.** Build a homebrew-facing friends/DMs/rooms/party UX and a backend the user can run on LAN or a public host. This gives offline/LAN operation without depending on PSN login or Sony's message/party APIs.
2. **Separate control plane from media plane.** HTTPS control API for accounts, contacts, presence, room membership, invites, and chat; dedicated voice transport (UDP/WebRTC or another suitable real-time transport) with explicit codecs, framing, encryption, NAT traversal, and reconnect semantics. Select based on what PS5 SDK APIs can actually support.
3. **LAN-first and user-configured endpoint.** Make server address and secure transport explicit. Support LAN-only mode and clear remote fallback. Never silently redirect general Sony domains; keep PSN and the custom service distinct.
4. **Keep system UI integration as an optional adapter.** First prove a supported hook/API boundary for signaling and device audio. If none exists, use a standalone app, overlay, or helper UI. Do not couple server identity/session tokens to Sony or Discord internals.
5. **Use independent accounts and security.** Separate users from PSN IDs; use secure password/session handling, TLS, rate limits, abuse controls, privacy export/deletion, minimal logs, and documented retention. Do not ask users to provide PSN credentials or tokens.
6. **Ship in evidence-gated milestones.** Protocol contract and threat model → host simulator and server → host client/UI → PS5 SDK client → console audio/lifecycle validation → optional system UI bridge by firmware.

## Decision and next research tasks

**Proposed direction:** re-scope the product goal from replacing Sony's default servers to providing PS5 homebrew messaging and parties through a user-selectable independent service. Keep the existing UDPVoice server contract only if its implementation/deployment can be verified. Defer any Sony server redirection or native Game Base backend substitution.

Next:
- Obtain/identify the authoritative UDPVoice server source and revision, then compare every header field, handshake transition, peer lifecycle, and voice/chat route.
- Define product requirement for “offline”: same-LAN server only, internet-hosted self-host, or both; document expected behavior when DNS/WAN is unavailable.
- Compare Omega's transport, session, voice encoding, and server selection with this repository; reuse ideas, not code, until license and technical fit are reviewed.
- Trace current party hook and cave callbacks, confirm supported firmware and recovery behavior, and investigate whether custom signaling can be integrated without impersonating Sony/Discord.
- Verify PS5 microphone/output APIs and whether game foregrounding changes permissions/routing on target firmware.
- Produce a minimal protocol spec and threat model before changing implementation.

## Limitations
This is an architecture feasibility review based on public project documentation and current repository source. It does not establish legality for every jurisdiction, Sony policy compatibility, current runtime behavior, PS5 console support, or deployed UDPVoice server behavior. No exploit execution or live service testing was performed.
