# REA analysis: PS5 Discord binaries (12.20)

Date: 2026-12-06
Status: Static string and selected function review complete. No runtime, console, or live network observation.

## Scope and identity

REA opened and scanned the three user-supplied local ELF/x86-64 files. Original artifact bytes were not modified. Ghidra 12.1.3 was the selected analysis provider. Paths below are the user-provided Windows locations; REA accessed them in its Linux environment using corresponding /mnt/d paths.

| Artifact | SHA-256 | REA string inventory |
|---|---|---:|
| [12.20]Sce.Vsh.DiscordAccessor.dll.sprx | `befcb7c9f1f03082ff637439f91cf00bf08d6ade22fc1f8526d1e45eb7a35cb3` | 3,204 |
| app/eboot.bin | `e6fa4d6b295bf0d39403e2da73d4d81803b85b9e6c273a3b3f7f364187c2523e` | 1,133 |
| app/libdiscord.sprx | `86f512319b7317e614146211c3fd522775703aa31ac39b3c54633616987e980d` | 12,024 |

Inventory count means all strings reported by the selected provider in the completed view. Ghidra's inventory is defined-string data; provider discovery coverage is reported as unknown, so these counts are not proof that every printable sequence or packed/undefined literal was recovered. The three artifacts were identified by their supplied paths and ELF headers; matching firmware/version is inferred from the directory names, not independently authenticated.

## Executive map

The files expose three useful layers:

1. **DiscordAccessor (managed/UI-facing layer):** Shell UI availability/sign-in, token request, Discord API dispatch, message accessors, gateway event parsing, presence, voice join/state, and PSN WebAPI request helpers.
2. **SceDiscordDaemon (native party/session layer):** validates the voice-chat info passed to Connect, manages Discord client/resource lifecycle, translates participant and connection events into daemon/IPC-facing operations, and reports state/error information.
3. **libdiscord (Discord client/media layer):** gateway and RTC control sockets, resume/heartbeat behavior, WebSocket client, voice-session/audio-device integration, WebRTC and Opus support, and Discord partner SDK code.

This gives a plausible end-to-end investigation map from Shell UI action → daemon operation/event → Discord client transport/media. It does not show that a custom service can impersonate or replace the Discord backend, nor that all visible method names are reachable on this exact console firmware.

## 1. DiscordAccessor: strings and likely boundaries

The provider reported 3,204 defined strings. Relevant names and protocol markers include:

- UI/account/availability: `IsSignin`, `UpdateSigninState`, `CheckAvailability`, `GetAvailabilityInfo`, `DiscordAvailabilityInfo`, `AvailabilityType`, `UPDATED_AVAILABILITY_INFO`, and account-connect status callbacks.
- Access token: `GenerateGetDiscordAccessToken`, `ParseDiscordAccessToken`, `accessToken`, `discordToken`, `discordTokenType`, `discordTokenExpireDateTime`, `AccessTokenError`. These names show a token retrieval/parsing path; token values must never be captured.
- Discord client control: `InitializeDiscordApi`, `ConnectDiscordApi`, `DisconnectDiscordApi`, `TerminateDiscordApi`, `SendIdentifyDiscordApi`, `SendResumeDiscordApi`, `SendHeartBeatDiscordApi`, `JobConnectDiscord`, `JobDisconnectDiscord`.
- Gateway state/events: `ParseGatewayUrl`, `GetGatewayUrl`, `GatewayOpcode`, `PRESENCE_UPDATE`, `VOICE_STATE_UPDATE`, `HEARTBEAT`, `HEARTBEAT_ACK`, `heartbeat_interval`, `InvalidSessionResume`, `RetryConnection`.
- Voice and messages: `JoinVoiceChat`, `ParseVoiceStateUpdate`, `ParseVoiceChatMember`, `GetDiscordDMChannelList`, `GetDiscordDMChannelDetail`, `GetDiscordGuildChannelList`, `GetDiscordGuildChannelDetail`, message-accessor create/delete operations, message event notification methods, and send-text method labels `sceSendTextMessageDiscord` / `_sceMsgSendTextMessageDiscord`.
- Backend/API split: `Sce.Vsh.Np.Webapi2`, `System.Net.Http`, `RequestDispatcherNpWebApi`, `MessagesDbAccessWebAPI`, `sceNpWebApi2SendRequest`, and HTTP verb labels. This indicates both Discord client/gateway operations and PSN WebAPI/message-database calls are present in the accessor surface.

The accessor's method names are managed metadata strings. REA's native procedure-name search found no matching native procedures, and xrefs from selected managed-name strings (including SendIdentify, GetGatewayUrl, ParseVoiceStateUpdate, send-text, and access-token generation) returned no static code references. This is a mapping limitation, not evidence that those operations are unused. Follow up with managed metadata/IL reconstruction if the artifact representation supports it, or correlate known UI operations with controlled runtime telemetry. Do not guess function offsets from string addresses.

## 2. eboot.bin: Party Daemon strings and function evidence

The string inventory identifies this executable as `SceDiscordDaemon`. Native symbols/source-path strings expose a useful subsystem map: DiscordDaemonCore, DiscordDaemonIpcServer, resource arbitration, Discord client factory, stability/performance monitoring, signaling/call state, and audio-engine callbacks.

### Connect and voice-chat request parsing

REA cross-referenced the Connect log string at `0x4be40` into function `FUN_0000fdd0` (Connect implementation, decompiler identity inferred from the referenced source/signature string). The decompiled body shows:

- The operation expects the daemon's configured main thread; a thread mismatch is logged.
- It checks existing connect-in-progress and client/call connection state, returning distinct error values for duplicate/in-progress conditions.
- It creates/initializes real-time logging support, then parses the supplied voice-chat info JSON.
- The parser expects a `DiscordVoiceChatInfo` object and reads fields including `channelId`, `userId`, `version`, and `nonce`. A log string says the nonce must be 16 characters or less. This is source evidence for a request schema/validation boundary, not a complete schema specification.
- The function contains resource acquisition/setup and asynchronous state transitions; a single Connect return does not mean the signaling/client/audio path reached connected state.
- Some calls are indirect and five call targets remain unresolved in the summary, so Ghidra's call graph is incomplete.

The body logs account and user identifiers in the original binary. They are sensitive; do not copy those values from live logs. For probing, count outcomes and redact identifiers/JSON.

### Participant callback

REA cross-referenced the participant-change log at `0x4b518` into `FUN_00012f20`, corroborated by the signature string `DiscordDaemonCore::OnParticipantChanged(uint64_t, bool)`. The decompilation indicates this handler:

- Receives a participant ID and joined/left boolean.
- Builds a daemon-side event object carrying the participant identifier and boolean.
- Dispatches through an interface/vtable callback and reports failure if dispatch fails.

This is a promising event boundary for membership lifecycle telemetry. Observe only event count, join/leave category, callback success/failure, and coarse event order. Never record the participant ID.

### User mapping

REA cross-referenced `DiscordDaemonCore::FillUser` into `FUN_000194a0`. Its referenced strings show it chooses a nickname/display name fallback and avatar URL fallback and combines Discord user, PSN account, guild-member, and voice-state handle sources to fill an IPC user structure. This is a sensitive identity-translation boundary; instrumentation should report which source category was selected, not names, URLs, account IDs, or raw handles.

### Additional source-named investigation candidates

The eboot string pool names connection status transitions (connecting/signaling-connected/connected/disconnecting/disconnected), client/call reconnect counters, token update counters, call/participant/user/channel/mute/deaf/speaking callbacks, voice chat JSON parsing, participant ranged queries, force-leave/reset paths, and resource acquire/release. These are target candidates for further function-by-function analysis; the current pass deeply inspected Connect, participant-change, and FillUser plus selected string references, not every candidate.

## 3. libdiscord: transport and audio function evidence

The provider reported 12,024 defined strings. The strings reveal code/source families for `discord_partner_sdk/websocket`, `discord_native_lib`, WebRTC, Opus, BoringSSL, DAVE encryption, and PlayStation audio.

### Gateway resume

The string `GatewaySocket: attempting resume with seq=` at `0x892335` cross-references to `FUN_000a91b0`. Its decompilation builds a structured outbound object with fields for token, session_id, and sequence, wraps it in a gateway command object, and calls an internal send function. This establishes the resume message's field categories in the client implementation. It does not reveal a usable token or justify logging the serialized object. Probe only send attempt/result, reconnect/resume category, sequence-presence boolean, and timing.

### RTC control heartbeat

The `RTCControlSocket: sent heartbeat` string at `0x88940a` cross-references to `FUN_000c4560`. The function branches on an internal heartbeat/ack-related flag: when set it clears that flag, sends the heartbeat, and logs success; otherwise it logs a heartbeat lapse and calls cleanup/close logic. This is a useful controlled probe point for heartbeat sent, heartbeat-lapse, and cleanup outcome counters. The internal field offset is analysis-specific and should not be used as a runtime hook offset without exact firmware/module verification.

### PlayStation voice recorder initialization

The audio-recorder constructor string at `0x892e7c` cross-references to `FUN_003f1f30`. The visible decompilation allocates/initializes recorder state, checks audio channel/rate combinations, initializes the PS voice subsystem (including HQ/normal init paths), and reports failures. Its strings explicitly say 16 kHz on Discord is unsupported; a 48 kHz path is present. The decompilation page was partial (2,500 of 4,046 UTF-16 code units), so do not infer all cleanup/error branches from the excerpt. This suggests safe probe points around init attempt/result, selected rate/channel-count category, start/stop, callback/frame totals, and error category, never audio samples.

Other strings identify WebSocketClient/device OAuth helpers, gateway resume/heartbeat lapse, RTC control socket, voice activity/noise cancellation, audio input/output selection, Opus encode/decode, and message callbacks. Those are third-party and product components mixed together; string presence alone does not prove a runtime call path.

## Candidate probe matrix for later controlled system work

| Boundary | Passive observation to add after exact target/layout validation | Exclude from logs |
|---|---|---|
| Shell UI availability/sign-in | Call counts, result category, cancellation/error category | Account/session IDs, tokens, user-facing text |
| DiscordAccessor token/API dispatch | Request count, completion/error category, coarse duration | Token/auth headers, request/response bodies |
| Gateway connect/resume/heartbeat | Connect/resume/identify/heartbeat category, result, reconnect count, coarse timing | Gateway payloads, token, session ID, sequence value |
| Party Daemon Connect/parser | Parse accepted/rejected category, error class, resource/client lifecycle transition | Raw voice-chat JSON, nonce, channel/user/account IDs |
| Party membership/participant callbacks | Joined/left category, callback delivery result, event order | Participant/user IDs, names |
| User-to-IPC mapping | Source-presence/fallback category and mapping result | Account IDs, usernames, avatar URLs, handle/pointer values |
| RTC control | Heartbeat/ack/lapse/close counts and timing | Socket contents, IDs, raw buffers |
| Audio | Device/init/start/stop results, rate/channel category, frames/errors/underrun counts | PCM, encoded voice frames, device/account identifiers |
| Messaging | API operation category, bounded length bucket, success/error category after strict parser validation | Message body, recipients, IDs, auth/token, raw payload |

These are design recommendations, not probes implemented in this pass. Prefer existing known hook boundaries and status counters; do not add experimental writes. For any future new hook, first establish exact 12.20 module identity and executable fingerprint on the target, verify function boundary/prologue and firmware mapping, fail closed on mismatch, and check every memory operation. Correlate events with a bounded monotonic sequence at the host/integrator layer where possible.

## Prioritized follow-up

1. Continue the Party Daemon function map from Connect into the voice-chat parser, client setup, resource acquire/release, call/connection state transitions, and IPC event dispatch.
2. Analyze gateway connect/identify, heartbeat scheduling, response parsing, disconnect/reconnect, RTC signaling, and voice state update functions in libdiscord. Follow both data and error paths.
3. Reconstruct the managed DiscordAccessor method inventory and connect named UI methods to native/managed call boundaries; the current static string xrefs do not provide that mapping.
4. Compare the named Shell UI actions with exact 12.20 symbols/callbacks and with the project’s existing Party/Shell cave hooks. Do not lift guessed string addresses as hook offsets.
5. When ShellCore is supplied, repeat artifact identity + string inventory first, then search for cross-process call sites, IPC/service names, panel event identifiers, and callbacks. Record its hash and firmware provenance before combining evidence.
6. Only after static mapping, design controlled console observations that record counters, state categories, timings, and redacted return outcomes. Keep account/message/voice content out of logs.

## Evidence and limits

Selected REA evidence from this pass:

- Accessor string search: `ev_f55ac0e81cea7c7d5b6c64fbd9a43ca826552589675da7c9d3e1a24e33553e56`; targeted method-string search: `ev_2fe403f42fb4501585f5f71616582c6f3d4aff848e7aaf39a487bd9e8d6ecdc2`.
- eboot string search: `ev_0adaf1509dcf336659112b4f81dda115e0af6d2746e529886c3df18ce10c1442`; Connect function dossier/view parent: `ev_d10bf8e6579616b71ad4f2697e20cd1e91df3354a3c2e7a0e6f585cb3cb7bd59`; participant function dossier: `ev_97f81aa3bfe475d84e8f7f667455896e5caf534abf22e08693ccf538c79eee18`; FillUser dossier: `ev_0ab8a375f91fb8b1963980d0719a30c22e11d55daa8a342f472e44e6d6477924`.
- libdiscord targeted string search: `ev_801d1d609761802a2927931d04f80d49dd104ce6cb155d6df9e58ce28b7af14f`; resume function dossier: `ev_d364655ed39dbec492fc7379cf478478df0a1d41b38d9d298db81aef1c04c2e0`; RTC function dossier: `ev_6185523276790641b0d6765516059424c4ba5462f50e71209836fa0eb4d63f9c`; audio function dossier: `ev_b7c7b57833113a8d2defe7e5673907065a4fe68bcccef8ff14cf312fb6bd67cd`.

REA's provider-neutral databases are ephemeral and were closed after analysis. This note is the durable GitHub research record; the source binaries were not uploaded or changed. Function pseudocode and addresses are Ghidra-analysis observations, not source code or stable cross-firmware offsets. Decompiled function names such as FUN_* are provider assigned; the more descriptive attribution comes from cross-referenced source/signature strings. Some function call targets and managed metadata-to-code references remain unresolved. No console/runtime/network observation or build was performed.
