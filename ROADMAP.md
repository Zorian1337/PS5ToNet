# PS5ToNet roadmap

## Long-range goal
Build our own online service for PS5 by integrating with the existing Sony/Discord Game Base surfaces and, over time, expanding beyond voice/chat toward the user's broader PSN-like online-service goal. The first vertical slice is still the existing PS5 Discord/Game Base panel backed by our service. A separate homebrew messaging UI is out of scope. Do not claim feature support until the native UI demonstrably consumes custom-service state.

## Required onboarding and tracking
Every agent reads this roadmap, AGENTS.md, and docs/WORKFLOW.md before starting. Update this roadmap whenever priorities, ownership, evidence, or status change; log meaningful handoffs in docs/PROGRESS.md and longer research in docs/notes/. Use isolated worktrees/branches for concurrent implementation. If isolation is unavailable, keep parallel work read-only and have one integrator apply changes sequentially.

## Current source evidence
- Existing Party Daemon/Shell UI hooks are Discord-oriented. A join callback sets one flag and starts the UDP client; no leave/invite/message UI-response path is established yet.
- User-supplied 12.20 artifacts show three layers: DiscordAccessor UI/API methods; SceDiscordDaemon Connect, voice-chat JSON parsing and participant events; libdiscord gateway/RTC and PlayStation voice/audio. Detailed static findings: docs/notes/2026-12-06-rea-ps5-discord-binary-analysis.md.
- Party Daemon Connect consumes a structured voice-chat info object with channel/user/version/nonce fields and has connection/resource state checks. Participant changes are dispatched as daemon events. libdiscord resume builds token/session/sequence fields; RTC heartbeat lapse triggers cleanup; PS voice recording has explicit initialization paths. These are static decompiler observations, not validated service contracts or stable hook offsets.
- DiscordAccessor contains managed method names for token, availability, gateway, messages, voice, and send-text APIs, but native static xrefs did not map the named methods to code. Managed metadata/runtime mapping remains open.
- ShellCore research on the supplied 12.20 ELF remains incomplete. SHA-256: `ce3ce15a6db21f055e5314b65b97db8d7c42fd844b91732f7234cf992338c1af`. The full inventory returned no result and the targeted `Discord` search hit the 3,600-second REA client deadline without Evidence. After verifying `cleanup_pending=false`, the empty session was closed to honor the user's newer smallest-first instruction. Its metadata-only snapshot remains incomplete; resume only after raising the REA client timeout. Checkpoint: docs/notes/2026-12-06-rea-shellcore-analysis.md.
- Eleventh size-ranked artifact analyzed: `more/Sce.Vsh.VoiceMsg.VoiceMsgWrapper.dll.sprx` (70,640 bytes; SHA-256 `1cac094ce104fd79292b2b227fc2635c11f110025079d6a28ba3b4eb25866fcf`). Its 161-string/37-procedure inventory names voice-message record/play/stop, microphone-audio lifecycle, callback, task type/state, and error surfaces; 34 non-external native procedures decompile to loader scaffolding and opaque indirect-call wrappers. Named strings have no native xrefs, ELF exports are unsupported, and managed parsing rejects the ELF wrapper. No payload or remote contract was recovered. Snapshot saved/reloaded with 27 Evidence records. Details: docs/notes/2026-12-06-rea-voice-message-wrapper-analysis.md.
- Tenth size-ranked artifact analyzed: `libSceNpParty.sprx` (70,588 bytes; SHA-256 `6b27815269b964de64553c9ab76b3edc56154b8c8de53e581ed75c4b90929c48`). The 73-string/117-procedure map identifies `ScePartyIpcService`, 25 numbered local IPC commands, a 25-code event dispatcher, cached records, and callback registration. Numeric operations remain unnamed; no endpoint or wire protocol was recovered. Snapshot saved/reloaded with 61 Evidence records. Details: docs/notes/2026-12-06-rea-np-party-analysis.md.
- Ninth size-ranked artifact analyzed: `more/Sce.Vsh.Np.ServiceChecker.dll.sprx` (70,428 bytes; SHA-256 `74de178eb0ea980024bffb28d8d6843da3b9495614686582bbf6aff0b2eec509`). Its 93-string/33-procedure map contains managed-looking service availability/request APIs and 25 opaque indirect-call stubs; no native xrefs, endpoint, or response contract were recovered. ELF exports are unsupported and managed PE/CLI parsing rejects the ELF wrapper. Snapshot saved/reloaded with 45 Evidence records. Details: docs/notes/2026-12-06-rea-service-checker-analysis.md.
- Eighth size-ranked artifact analyzed: `libSceNpFriendListDialog.sprx` (70,316 bytes; SHA-256 `d41393f1ac28238bc43f7c1cf9204850819e5178c3272c67bd780d7dbf1793b0`). Its 63-string/110-procedure map and named module-string xrefs lead to constructor-like object initialization and global/context setup; request schema and backend contract remain unknown, and ELF export enumeration is unsupported. Snapshot saved/reloaded with 19 Evidence records. Details: docs/notes/2026-12-06-rea-friend-list-dialog-analysis.md.
- Seventh size-ranked artifact analyzed: `more/Sce.Vsh.Np.ServiceChecker2.dll.sprx` (70,188 bytes; SHA-256 `d450cb28e205c5a6febc651e13ded6c34096ecd75e24932edda4683eb7a17a02`). Its 102 strings name service-availability/request lifecycle APIs, flag/type members and third-party service labels; managed method bodies are unavailable because the outer artifact is ELF, and native xrefs/exports do not resolve the contract. Snapshot saved/reloaded with 25 Evidence records. Details: docs/notes/2026-12-06-rea-service-checker2-analysis.md.
- Sixth size-ranked artifact analyzed: `more/libSceNotificationClient.sprx` (69,500 bytes; SHA-256 `c3db2fe4106f5900ca63ac7266273466f1150b5307fc91ff17b2af75a449aa1f`). The 65-string/20-procedure map includes notification send/send-by-ID and persistent-banner show/hide names; xrefs point at data slots, while signatures/table consumers remain unresolved. ELF exports unsupported. Snapshot saved/reloaded with 26 Evidence records. Details: docs/notes/2026-12-06-rea-notification-client-analysis.md.
- Fifth size-ranked artifact analyzed: `libSceSocialScreenDialog.sprx` (69,500 bytes; SHA-256 `accf56b3a011dae5e45e273c0d6e66a64120cbc3c2ad963cb14bacdc6e9aaeeb`). The 48-string/99-procedure static map and named string xrefs identify a Social Screen dialog client/object initialization boundary. IPC/request semantics and network contract remain unknown; exports unsupported. Snapshot saved/reloaded with 18 Evidence records. Details: docs/notes/2026-12-06-rea-social-screen-dialog-analysis.md.
- Fourth size-ranked supporting artifact analyzed: `more/Sce.Vsh.CloudClient.dll.sprx` (69,492 bytes; SHA-256 `673c9a50ca2065c48c17a2e4e7f96cdaf3fe69f22b8ef736abdfd09e8919814b`). Its 120 strings identify a CloudClient/game-streaming vocabulary (requests, stream readiness, session/title/launch metadata and queue/status); managed-member parsing is unsupported for the ELF container, sampled method-name xrefs are empty, and native export enumeration is unsupported. Snapshot saved/reloaded with 23 Evidence records. These strings do not establish an API or server contract. Details: docs/notes/2026-12-06-rea-cloud-client-analysis.md.
- Third size-ranked supporting artifact analyzed: `libSceSocialScreen.sprx` (68,848 bytes; SHA-256 `028e51a68d9ee180d57279b0ddfe084cae882b5fd240365b92adcdde0c6a6894`). Its 44-string/96-procedure static map identifies a singleton/context helper and Social Screen IPC client initialization via an unnamed interface operation; no IPC schema, server endpoint, or custom-service contract was recovered. Snapshot saved/reloaded with 27 Evidence records. Details: docs/notes/2026-12-06-rea-social-screen-analysis.md.
- Second size-ranked supporting artifact analyzed: `libSceSigninDialog.sprx` (68,736 bytes; SHA-256 `bc163ee1c542b55ece2695e0cfbcae635d84256a216cd76f5144056deb0f2d43`). Static strings/xrefs and focused functions map a sign-in request lifecycle through a Login Manager Server context and unresolved interface dispatch. It does not establish a custom endpoint or party/messaging contract. Snapshot saved/reloaded with 23 Evidence records. Details: docs/notes/2026-12-06-rea-signin-dialog-analysis.md.
- First size-ranked supporting artifact analyzed: `more/libSceNetworkProfiler.sprx` (67,232 bytes; SHA-256 `7866e1321aa957f8422e10f0e20220e321b28522792989a34037746b2b610ec9`). Ghidra 12.1.3 retained 16 defined strings and 7 procedures; available functions are loader initialization/finalization scaffolding, trivial helpers, and unresolved thunks. ELF exports were unsupported because the artifact has no section headers. No endpoint or Game Base behavior was identified. Snapshot verified with 17 Evidence records. Details: docs/notes/2026-12-06-rea-network-profiler-analysis.md. The full size order is in docs/notes/2026-12-06-rea-artifact-work-queue.md.\n- UdpClient is a prototype: it marks connected before acknowledgement, sends Syn/Ready/Join without response-driven transitions, handles only Ping/Voice inbound, parses IPv4 literals only, and uses deterministic peer identity.
- Exact panel actions, custom-service routing, response semantics, firmware behavior, and the user-owned server contract remain unknown. The long-term PSN-like scope is exploratory and staged from the existing Game Base UI.

## Probe status
**P0 — Passive baseline instrumentation: implemented in source, unbuilt/unverified.** Existing cave counters for Party Daemon and Shell UI are polled and logged when changed. UDP transport logs sanitized packet metadata and aggregate outcomes, never payloads/audio/tokens. Details: docs/notes/2026-12-06-probe-and-logging-plan.md.

**Static probe review — complete, not runtime validated.** Party/Shell next probes: docs/notes/2026-12-06-party-shell-probe-review.md. Binary research: docs/notes/2026-12-06-rea-ps5-discord-binary-analysis.md. These add source-level candidate boundaries; no new runtime probes were implemented or run.

## Current active task
**P1 — Harden and validate hook installation before trusting telemetry. Status: pending implementation/build/controlled-console validation. Owner: integrator.** Fail closed for unknown firmware, verify module/prologue assumptions, check memory operation results per hook, and expose bounded install status. Then build and validate existing counters on a controlled console before adding runtime probe points.

## Probe and research sequence
### P1 — Validate current probes and hook integrity
Compile the current passive telemetry. Before enabling target hooks, harden the existing installer with exact firmware matching, module/prologue checks, checked memory-operation returns, and per-hook status. Confirm counters are read from only known cave offsets and logging does not contain credentials or user content.
Done when build and controlled-console logs show expected counters; unsupported/mismatched targets fail closed and the log is reviewed for redaction.

### P2 — Add decision and lifecycle observability to known paths
After P1 validation, add passive bounded counters for known-hook null arguments, join-state guard outcomes, original user-context success/fallback, availability trampoline null/non-null result, Shell UI keep-alive/autostart outcomes, and party-flag transitions. Treat the one-bit party flag as lossy current state. Correlate with sequence numbers/coarse monotonic time only after agreeing on an event contract. Rotate/cap logs before extended capture.
Done when controlled logs reconstruct hook outcomes and event ordering without exposing account data or UI content.

### P3 — Map native actions and service boundaries
Map panel availability, opening, party connect/join/leave, invites, messages, voice state/media, reconnect, and errors to callbacks and expected UI state. Use the 12.20 static report to prioritize Connect/parser, participant-event dispatch, user mapping, gateway resume/heartbeat, RTC control, and voice-device lifecycle. Reconstruct DiscordAccessor managed methods and compare exact firmware/module identities. Incorporate ShellCore once its string inventory returns; prioritize UI event → DiscordAccessor/Party Daemon IPC → result/callback path. Static-map every candidate before adding hooks; do not use decompiler/string addresses as hook offsets.
Done when each action has source evidence, firmware/confidence, response requirements, and unknowns listed.

### P4 — Custom service contract and one native vertical slice
Choose the smallest mapped action; define server request/response and state semantics; use an isolated console/account and controlled endpoint. Prove the existing panel sends/receives custom-service state with redacted captures.
Done when the same action is repeatable and UI-visible without relying on the production Discord backend.

### P5 — Expand toward the user's PSN-like service goal
Add supported Game Base features in dependency order (session/presence, party membership/invites, messaging, voice), then evaluate other Sony online surfaces one at a time. Each feature needs its own route/protocol map, data model, security/privacy plan, firmware evidence, and controlled integration test. Do not treat global server replacement as a single switch.
Done when each added feature has an independently documented compatibility and validation record.

## Parallel agent lanes and file ownership
- **A: Probe/action-map research** — docs/notes and roadmap; read-only discovery.
- **B: Hook integrity/firmware matrix** — src/party_unlock.cpp/.hpp only; do not change cave struct layouts.
- **C: Party/Shell cave event contract** — caves/party_cave.c, caves/shellui_cave.c, generated cave symbols/layouts; only after interface coordination with C++ writer.
- **D: Packet codec/validation** — src/udpvoice_proto.cpp/.hpp and host vectors after protocol contract freezes.
- **E: UDP/audio lifecycle telemetry** — src/udp_client.* and src/ps5_audio.* after shared event contract.
- **Integrator:** src/main.cpp, shared interfaces, roadmap/progress integration; owns conflict resolution.
- **Server audit:** locate/pin the user-owned UDPVoice source; compare against mapped UI operations before schema changes.

Read-only lanes can run concurrently. Implementation agents use isolated branches/worktrees and non-overlapping files. Cave context structs and their C++ memory writers are one coordinated ownership unit. Shared packet/event headers change only through the integrator after review.

## Probe safety and evidence
Prefer counters, status, timing, and known-field reads at existing hooks. Do not dump process memory or log credentials, bearer tokens, cookies, message bodies, account/participant identifiers, or audio. No speculative hooks or temporary memory writes in the baseline. Any future reversible field experiment requires exact layout/firmware evidence, an isolated controlled setup, a narrowly scoped original-value snapshot, guaranteed restoration and verification, and documented reboot recovery before execution.

## Links
- REA artifact queue and snapshot manifest: docs/notes/2026-12-06-rea-artifact-work-queue.md
- Probe plan: docs/notes/2026-12-06-probe-and-logging-plan.md
- Party/Shell probe review: docs/notes/2026-12-06-party-shell-probe-review.md
- 12.20 binary analysis: docs/notes/2026-12-06-rea-ps5-discord-binary-analysis.md
- Network Profiler analysis: docs/notes/2026-12-06-rea-network-profiler-analysis.md\n- ShellCore analysis checkpoint: docs/notes/2026-12-06-rea-shellcore-analysis.md
- Custom integration brainstorm: docs/notes/2026-12-05-next-changes-brainstorm.md
- Native flow research: docs/notes/2026-12-05-custom-service-architecture.md
- Progress/handoffs: docs/PROGRESS.md
- Reference commit: https://github.com/geodox/ps5-discord-ng/tree/0981f25f8b79bdde48e590f76a3e6ecae1afdbd1
