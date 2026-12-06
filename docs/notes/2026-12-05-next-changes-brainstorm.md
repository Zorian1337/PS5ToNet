# Next-change brainstorm: native Discord/Game Base custom service

Date: 2026-12-05
Status: Design brainstorm based on static source review; no implementation selected.

## Goal
Keep the existing PS5 Discord/Game Base panel and controls, while routing its user-visible messaging and party operations to our independently operated backend. A separate homebrew messaging UI is out of scope.

## Evidence from three read-only reviews
- Hook path: party_unlock.cpp and the cave files unlock/alter Discord-specific availability and token paths. party_cave's DiscordDaemonCore::Join hook sets one party_joined flag, returns success, and suppresses the Discord session; main.cpp then starts UdpClient. There is no leave event, invite/message action model, or UI response path in this app.
- Reference comparison: pinned ps5-discord-ng commit 0981f25f8b79bdde48e590f76a3e6ecae1afdbd1 uses its own Discord service paths; it does not expose a generic custom backend switch. Our code is adapted from its native integration layer, not yet its backend behavior.
- Transport: UdpClient marks itself connected before server acknowledgement, sends Syn/Ready/Join back-to-back, handles only Ping/Voice inbound, uses IPv4-only parsing and deterministic identity, and sends raw PCM while protocol helpers also define JSON-wrapped chat/voice. There is no server-confirmed contract tying this to Game Base UI state.

These are source observations, not console runtime proof. No build, simulator, packet capture, server test, or console test was run.

## Architecture choices to investigate before coding
1. **Client-side service adapter/shim (preferred to investigate first):** intercept the Discord-facing client operations needed by the existing panel, translate them to our explicit custom API, and feed equivalent success/state/events back to the UI. This keeps the custom server protocol ours, but requires proving the actual callbacks and UI state contract.
2. **Discord-compatible backend:** implement the subset of Discord REST/gateway/voice behavior the PS5 panel expects, backed by our own data. This may reduce client-side changes but inherits a large, version-sensitive protocol surface. Do not choose this without a small compatibility spike and an explicit maintenance/security estimate.
3. **Global DNS/TLS redirection:** do not start here. It is broad and brittle; names, certificate validation, service auth, and unrelated console traffic make it a poor first experiment. Keep tests confined to a controlled endpoint.

A native panel can appear while its data and actions still come from Discord. Opening the UI or seeing a successful join callback is not success criteria; the proof must show an existing UI action reaching our endpoint and the UI rendering our response/state.

## Proposed modification sequence

### P0 — Action-to-operation map (documentation only)
Create a matrix: UI action → current hook/accessor → downstream Discord operation → data/state UI needs → candidate custom endpoint → firmware/source evidence → confidence. Cover availability, panel open, party list/state, join/leave, invite, text message, voice state/media, disconnect/error. This is the first shared artifact and prevents agents from inventing interfaces independently.

### P1 — Hook installation integrity (separate code lane)
Before adding more hooks, harden PartyUnlock installation: exact supported-firmware matching rather than fallback offsets; verify module identity and expected prologue/instruction boundaries before patching; check every memory write/detour result; expose per-hook install status; fail closed when any required target mismatches. Keep this work limited to src/party_unlock.cpp/.hpp and a focused firmware evidence note. Cave contexts and shared layouts are owned by a different lane.

### P2 — Agree on service adapter and event contract (design gate)
Define typed events and operations outside the cave callbacks: session state, party state, join, leave, invite, message, voice start/stop, error/reconnect. Decide which component observes each UI action and what response the UI requires. Caves should capture/forward verified events; no backend networking, allocation-heavy work, or blocking waits inside injected hooks. Name one integrator for shared headers and main.cpp.

### P3 — Transport foundation (independent only after packet contract is pinned)
The protocol lane can independently add golden encoding/decoding vectors and a loopback fake-server harness around the current project packet format. Replace raw struct memcpy/manual magic-only parsing with explicit serializer/parser validation. The client lane then implements response-driven connection state, timeouts, leave/reconnect, secure random session IDs, and DNS after the endpoint policy is specified. These are preparatory transport improvements; they alone do not connect Game Base messages to the backend.

### P4 — One vertical slice through existing UI
Choose the lowest-risk observable operation from the action map (e.g. show party connection state or join/leave acknowledgement). Run a controlled local endpoint with an isolated console/account; capture redacted request/response and confirm the native UI reflects server-controlled state. Only after this works should message lists/sends be added, then invitations/presence, then voice signaling/media/audio.

## Multi-agent work plan and file ownership
- **Agent A — UI/hook map:** read-only first; owns docs/notes/action-map and roadmap updates. No source edits during discovery.
- **Agent B — hook safety:** owns src/party_unlock.cpp and src/party_unlock.hpp only; no cave layout changes.
- **Agent C — protocol codec:** owns src/udpvoice_proto.cpp/.hpp plus host-only vectors/harness after protocol contract approval.
- **Agent D — transport lifecycle:** owns src/udp_client.cpp/.hpp after event/protocol interfaces are agreed.
- **Integrator — cave contract/main flow:** exclusively owns caves/party_cave.c, caves/shellui_cave.c, generated symbol/interface changes, and src/main.cpp until the shared contract is frozen.

Use a separate branch/worktree per lane. If isolation is unavailable, keep parallel agents on read-only research and let one integrator apply changes sequentially. Do not edit a cave context struct and its C++ writer in parallel: offsets and generated symbol layouts are coupled. Do not let the protocol and client agents independently change shared packet types. Reconcile findings and update ROADMAP.md before implementation begins; each meaningful handoff also updates PROGRESS.md.

## Immediate next actions
1. Produce the action-to-operation matrix from current PS5ToNet and pinned reference source.
2. Locate and pin the user-owned UDPVoice server source; compare its contract to the native-panel action matrix.
3. Select shim-translation vs Discord-compatible backend based on the matrix and one minimal spike.
4. Freeze the event/API contract and assign worktrees/file ownership.
5. Start only the independent hook-safety and protocol-codec tasks; defer cave behavior changes until the data-flow map is reviewed.

## Decision status
No implementation architecture has been selected. The current evidence favors investigating a client-side translation shim first because it preserves an owned backend contract, but the native UI response contract is unknown. This preference must be revisited after the action map and controlled vertical slice.
