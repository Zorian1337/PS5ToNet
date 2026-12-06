

## 2026-12-06 — Persistent worker status and resume guard

- ShellCore SHA-256 `ce3ce15a6db21f055e5314b65b97db8d7c42fd844b91732f7234cf992338c1af`: PID `84236` alive, custom worker lock held. The `.gpr` is 0 bytes, progress state remains `launched`, and no strings, procedures or function exports exist. This is not a completed analysis or yet a durable analyzed project.
- A local runner change now exposes lock/log status and prevents duplicate launch while the recorded PID is alive. The local `.git` index is read-only in this environment; GitHub contents API is used for the remote update.
- Next: watch log timestamp and `.gpr` growth. If worker exits, inspect launcher stderr, confirm locks are clear, and resume the same SHA-keyed project.

# Project progress and handoffs

Newest entries first. See docs/WORKFLOW.md for the required format.

## 2026-12-06 — Resumable multi-file analysis pipeline and AI handoff
- Expanded persistent Ghidra analysis to the default for all native artifact sizes. Added a per-artifact SHA-keyed project/exporter, atomic decompilation files, defined-string xrefs, resolved call-edge inventory, a bounded multi-project scheduler, and a focused summary script to reduce prompt/context use.
- Added `docs/REA-LARGE-BINARY-WORKFLOW.md` and `docs/AI-ANALYSIS-SETUP.md` with workstation setup, Ghidra/JDK requirements, REA/GitHub connection checks, background/resume/status commands, safe parallelism, AI token efficiency, and evidence limits.
- Ghidra's built-in AutoAnalysisManager thread pool supports parallel tasks for analyzers that use it. Batch concurrency uses isolated projects for different files; no third-party plugin is required and same-project concurrent workers are prohibited.
- ShellCore SHA-256 `ce3ce15a6db21f055e5314b65b97db8d7c42fd844b91732f7234cf992338c1af` is still processing in initial import/auto-analysis under worker PID `84236`. Current log: `rea-work/logs/SceShellCore.elf-ce3ce15a6db2.log`. No ShellCore inventory results have been produced yet. The prior REA snapshot contains zero Evidence.
- Safety: all current work is offline static analysis. No console, process memory, network, or account data is touched. Runtime probe code remains unchanged; installer integrity validation remains ahead of runtime probe expansion.
- Next: monitor the current ShellCore process, then reuse its persistent project and atomically checkpoint outputs. Use Ghidra results to select targeted REA dossiers and save/reload a non-empty `.rea` snapshot if REA can finish its own analysis. Continue the artifact queue and document Party Daemon/Shell UI probe sites.

## 2026-12-06 — Resumable ShellCore analysis launched
- Added a persistent Ghidra headless project and resumable exporter. SHA-verified ShellCore is running as hidden worker PID `84236`; current log shows initial import/auto-analysis. No string or function results are available yet.
- Outputs and project are local under ignored `F:\\tools\\PS5ToNet\\rea-work\\`; progress and status command are documented in `docs/REA-LARGE-BINARY-WORKFLOW.md`.
- REA's earlier ShellCore checkpoint is 2,002 bytes with zero Evidence. It is not reusable analysis. The Ghidra project plus atomic per-function files are a separate durable workflow; an REA `.rea` snapshot remains a follow-up after REA can complete.
- Added `AGENTS.md` handoff rules, a Ghidra post-script, background PowerShell launcher, workflow documentation, and local-artifact `.gitignore` entries. No firmware or generated pseudocode is uploaded.
- Safety: offline static analysis only. No console, process memory, network, or account data touched. Runtime probe implementation remains pending; P1 hook integrity still precedes trusting probes.
- Next: let import finish, check `-Status` and log, then capture strings/procedure inventory and resume per-function exports. Update roadmap/progress with evidence and failures before continuing the size-ranked files.

## 2026-12-06 — ShareServerPostWrapper REA checkpoint
- Opened the next size-ranked target (87,072 bytes; SHA-256 `09bca23a00e1c1d9d1402f1f462601228862f3c7bad4180711ef745899577b79`). Its first Ghidra inventory did not return before client cancellation; no strings or functions were analyzed.
- REA status then showed no cleanup pending or provider activity. Closed the target and saved a 2,002-byte empty checkpoint with zero Evidence; this snapshot does not contain reusable analysis.
- Handoff: resume string/procedure inventories at size rank 19 after increasing the REA client deadline if needed. Exact instructions: `docs/notes/2026-12-06-rea-share-server-post-wrapper-checkpoint.md`.

## 2026-12-06 — LoginMgrServer analysis and snapshot
- Task: Continue the smallest-first REA queue with `libSceLoginMgrServer.sprx` (86,864 bytes).
- Status: Complete static pass: 134 defined strings, 197 procedures, 177 decompilations written locally, 20 externals skipped and zero failures.
- Findings: Local login/dialog/user lifecycle, sign-in completion, child/reserved Online ID, store-device, SharePlay, HMD and safety-notice surfaces. Startup initializes a client mutex and attempts to open `SceLoginMgrSharePlayEventFlag`. ELF export enumeration is unsupported because section headers are absent. No endpoint, wire protocol, authentication scheme or remote payload contract recovered.
- Snapshot: `rea-snapshots/libSceLoginMgrServer-12.20.rea`, 5,655,766 bytes and 93 Evidence records; reopened against the same SHA and confirmed cached overview (197 procedures, 134 strings). Full decompiler output: `rea-snapshots/LoginMgrServer-decompilation/`; local Evidence JSON: `rea-snapshots/libSceLoginMgrServer-evidence.json`. Firmware and generated files remain local.
- Documentation: Added `docs/notes/2026-12-06-rea-login-manager-server-analysis.md`; updated queue and roadmap.
- Next: Size rank 19, `more/Sce.Vsh.ShareServerPostWrapper.dll.sprx` (87,072 bytes).
- Safety: Static read-only analysis only; no console, process memory, network, or account data was accessed.

## 2026-12-06 — PartnerSubscription analysis and snapshot
- Task: Continue the smallest-first REA queue with `libSceNpPartnerSubscription.sprx` (85,772 bytes).
- Status: Complete static pass: 57 defined strings, 71 procedures, and 27/27 local non-external/non-thunk procedures decompiled. Reviewed the facade lifecycle, command wrappers, request/poll/cleanup path and provider/category string. Details and limits: docs/notes/2026-12-06-rea-partner-subscription-analysis.md.
- Identity: ELF x86-64, Ghidra 12.1.3, SHA-256 `7cd20722ca394198e5c5d7e359bf3451b22a28d5a313428befc29ce8099f1063`, profile `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`.
- Finding: The module opens local service `SceNpPartnerSubs` through a refcounted facade and uses commands `0x20000`–`0x20005`. Wrapper 0x8a0 passes literal `UBISOFT_PLUS` to the generic request path. This does not disclose remote provider semantics or any server protocol.
- Exports: unsupported because the ELF has no section headers and dynamic-segment symbol enumeration is unavailable.
- Snapshot: `rea-snapshots/libSceNpPartnerSubscription-12.20.rea`, 127,136 bytes, 11 Evidence records; reopened against same SHA and verified 57 strings/71 procedures, then closed.
- Next: `libSceLoginMgrServer.sprx` (86,864 bytes), string-first.

## 2026-12-06 — Partner001 analysis and snapshot
- Task: Continue the smallest-first REA queue with `libSceNpPartner001.sprx` (85,376 bytes).
- Status: Complete static pass: 50 defined strings, 62 procedures, 21/21 local non-external/non-thunk functions decompiled. Reviewed facade initialization/refcount lifecycle and the local request, polling, completion and cleanup methods. Details and limits: docs/notes/2026-12-06-rea-partner001-analysis.md.
- Identity: ELF x86-64, Ghidra 12.1.3, SHA-256 `4ef2ee2babf909af72b01b25640cac030bbea5bb8fb8c0171c2f6cafa480c6a2`, profile `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`.
- Finding: `SceNpPartner001UtilIpcFacade` opens local service `SceNpPartner001`; client dispatch uses IDs `0x20000`–`0x20005`, including a poll loop and cleanup. SDK method names, payload meanings, wait units, network route and remote contract remain unknown. Dependency labels for HTTP/network/SSL do not prove direct networking.
- Exports: unsupported because the ELF has no section headers and dynamic-segment symbol enumeration is unavailable.
- Snapshot: `rea-snapshots/libSceNpPartner001-12.20.rea`, 110,203 bytes, 9 Evidence records; reopened against same SHA and verified 50 strings/62 procedures, then closed.
- Next: `libSceNpPartnerSubscription.sprx` (85,772 bytes), string-first.

## 2026-12-06 — VoiceQoS analysis and snapshot
- Task: Continue the smallest-first REA queue with `libSceVoiceQoS.sprx` (74,648 bytes).
- Status: Complete static pass: 66 defined strings, 126 procedures, and 34/34 local non-external/non-thunk procedures decompiled. Reviewed mode-dependent initialization, slot/resource management, selected getters/setters, numeric value mapping, stale-value handling and teardown. Details and limitations: docs/notes/2026-12-06-rea-voice-qos-analysis.md.
- Identity: ELF x86-64, Ghidra 12.1.3, SHA-256 `d9d78dc06438d0299e39a75f428fc9f2075e7e705a4826fd149bb099ddb615f9`, profile `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`.
- Finding: Native code maintains mode-specific slot/record state with locks, timing, cleanup, and bounded numeric-value mappings. The values' units and fields' semantics are unresolved. No endpoint, remote framing, authentication or service contract recovered.
- Exports: unsupported because the ELF has no section headers and dynamic-segment symbol enumeration is unavailable.
- Snapshot: `rea-snapshots/libSceVoiceQoS-12.20.rea`, 234,583 bytes, 8 Evidence records; reopened against same SHA and verified 66 strings/126 procedures, then closed.
- Next: `libSceNpPartner001.sprx` (85,376 bytes), string-first.

## 2026-12-06 — InvitationDialog analysis and snapshot
- Task: Continue the smallest-first REA queue with `libSceInvitationDialog.sprx` (71,752 bytes).
- Status: Complete static pass: 84 defined strings, 152 procedures, and 33/33 non-external/non-thunk procedures decompiled. Reviewed module/singleton initialization, validators, paired structured request paths, result copying and cleanup. Details and limits: docs/notes/2026-12-06-rea-invitation-dialog-analysis.md.
- Identity: ELF x86-64, Ghidra 12.1.3, SHA-256 `2e064bc36d2bed5bd249429a933fe3cc15f31a597b4f63d3b834d6c633bab7e0`, profile `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`.
- Finding: Static evidence maps `SceCdlgIvmUti` and `SceInvitationDialog` into object initialization, and shows guarded structured-input validation, two request paths, variable-record copies and an indirect completion boundary. Generated labels obscure operation names and fields. No endpoint, remote protocol or wire schema recovered.
- Exports: unsupported because the ELF has no section headers and dynamic-segment symbol enumeration is unavailable.
- Snapshot: `rea-snapshots/libSceInvitationDialog-12.20.rea`, 197,191 bytes, 15 Evidence records; reopened against same SHA and verified 84 strings/152 procedures, then closed.
- Next: `libSceVoiceQoS.sprx` (74,648 bytes), string-first.

## 2026-12-06 — GameIntent analysis and snapshot
- Task: Continue the smallest-first REA queue with `libSceNpGameIntent.sprx` (71,136 bytes).
- Status: Complete static pass: 79 defined strings, 187 procedures and all 92 non-external, non-thunk procedures decompiled (5 batches; 92 succeeded, 0 failed). Reviewed two service contexts, request wrappers, callback lifecycle and bounded map/list behavior. Details and limits: docs/notes/2026-12-06-rea-game-intent-analysis.md.
- Identity: ELF x86-64, Ghidra 12.1.3, SHA-256 `4bb040a701afb7d2b09afb52419a8ca0701ebbb3e19776aeafff510587f20ff4`, profile `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`.
- Finding: Static xrefs and pseudocode show distinct `SceNpGameIntent` and `SceNpSessionService` IPC client contexts, callback registration under `SceNpGameIntentIpcCallback`, and local request IDs in the `0x30000` range. Generated procedure labels are opaque. The command meanings, transport, endpoint, authentication and wire protocol remain unknown; these local IDs are not evidence of remote opcodes.
- Exports: unsupported because the ELF has no section headers and dynamic-segment symbol enumeration is unavailable.
- Snapshot: `rea-snapshots/libSceNpGameIntent-12.20.rea`, 1,908,137 bytes, 53 Evidence records. Reopened against the same SHA, verified 79 strings/187 procedures, then closed.
- Next: `libSceInvitationDialog.sprx` (71,752 bytes), string-first.

## 2026-12-06 — SessionService analysis and snapshot
- Task: Continue the smallest-first REA queue with `more/Sce.Vsh.Np.SessionService.dll.sprx` (70,972 bytes).
- Status: Complete static pass: 123 defined strings, 41 procedures and successful decompilation of all 38 non-external procedures. Reviewed session/player/party identifiers, API-like join/invitation names, data labels, xrefs and the one small opaque field-copy helper. Details and limits: docs/notes/2026-12-06-rea-session-service-analysis.md.
- Identity: ELF x86-64, Ghidra 12.1.3, SHA-256 `45ece73e145c2c80f3df2ccf5a4a28c344157791d11a11f0c690d6c18a18c9ad`, profile `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`.
- Finding: Strings imply player/party session lookup, join request, invitations and JSON session metadata. Named APIs have no native xrefs in the observed analysis; most native code is opaque indirect dispatch. The ELF wrapper is not accepted by managed PE/CLI inspection. No endpoint, authentication flow, serialized wire contract or remote behavior was recovered.
- Snapshot: `rea-snapshots/more-SessionService-12.20.rea`; previous close response was client-truncated, but the session was closed and the snapshot successfully reloaded against the same SHA. Inventory and retained analysis confirmed.
- Next: `libSceNpGameIntent.sprx` (71,136 bytes), string-first.

## 2026-12-06 — VoiceMsg wrapper analysis and snapshot
- Task: Continue the smallest-first REA queue with `more/Sce.Vsh.VoiceMsg.VoiceMsgWrapper.dll.sprx` (70,640 bytes).
- Status: Complete static pass: 161 defined strings, 37 procedures, 34 non-external decompilations; reviewed record/play/stop and mic-audio API names, task/error vocabulary, and native indirection boundaries. Details and limitations: docs/notes/2026-12-06-rea-voice-message-wrapper-analysis.md.
- Identity: ELF x86-64, Ghidra 12.1.3, SHA-256 `1cac094ce104fd79292b2b227fc2635c11f110025079d6a28ba3b4eb25866fcf`, profile `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`.
- Finding: managed-looking strings name voice-message record/play/stop, callback, microphone audio, task state/type, and error surfaces. Native export/managed parsing are unsupported; the named strings have no native xrefs and 25 in-image wrappers are opaque indirect-call stubs. No message payload or remote service contract was recovered.
- Snapshot: `rea-snapshots/more-VoiceMsg-12.20.rea`, 258,850 bytes, 27 Evidence records; reopened against the same SHA and verified inventory/pseudocode evidence, then closed cleanly. Snapshot remains local.
- Next: `more/Sce.Vsh.Np.SessionService.dll.sprx` (70,972 bytes), string-first.

## 2026-12-06 — NP Party IPC analysis and snapshot
- Task: Continue the smallest-first REA queue with `libSceNpParty.sprx` (70,588 bytes).
- Status: Complete static pass: 73 defined strings, 117 procedures (97 in-image functions batch-decompiled; 20 external entries), Party module/service initialization, 25 IPC command wrappers, event poll/dispatch and callback registration paths. Findings and limitations: docs/notes/2026-12-06-rea-np-party-analysis.md.
- Identity: ELF x86-64, Ghidra 12.1.3, SHA-256 `6b27815269b964de64553c9ab76b3edc56154b8c8de53e581ed75c4b90929c48`, profile `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`.
- Finding: initializes `ScePartyIpcService`, sends commands `0x210000`–`0x210018` through one client vtable path, and receives event codes `0x00`–`0x18` with callback/cache state. Numeric operations remain unnamed; no remote host or wire protocol was found.
- Snapshot: `rea-snapshots/libSceNpParty-12.20.rea`, 1,496,748 bytes, 61 Evidence records; reopened against the same SHA with retained inventory and function Evidence, then closed cleanly. Snapshot remains local.
- Next: `more/Sce.Vsh.VoiceMsg.VoiceMsgWrapper.dll.sprx` (70,640 bytes), string-first.

## 2026-12-06 — ServiceChecker analysis and snapshot
- Task: Continue the smallest-first REA queue with `more/Sce.Vsh.Np.ServiceChecker.dll.sprx` (70,428 bytes).
- Status: Complete static pass: 93 defined strings, 33 procedures and a complete batch decompilation; focused review of service-checker availability/request metadata, generated indirect-call stubs, and loader init/fini paths. Findings and limits: docs/notes/2026-12-06-rea-service-checker-analysis.md.
- Identity: ELF x86-64, Ghidra 12.1.3, SHA-256 `74de178eb0ea980024bffb28d8d6843da3b9495614686582bbf6aff0b2eec509`, profile `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`.
- Finding: strings name request create/abort/destroy, availability/list queries, cache and service-name fields. Native methods remain opaque indirect-call stubs; names have no native xrefs and the ELF wrapper cannot be parsed by the managed PE/CLI inspector. No endpoint or response contract was recovered.
- Snapshot: `rea-snapshots/more-ServiceChecker-12.20.rea`, 379,752 bytes, 45 Evidence records, 24 primitive entries, 4 workflows; reopened against the same SHA and verified with retained overview/pseudocode Evidence, then closed cleanly. Snapshot remains local.
- Next: `libSceNpParty.sprx` (70,588 bytes), string-first.

## 2026-12-06 — Friend List Dialog analysis and snapshot
- Task: Continue the smallest-first REA queue with `libSceNpFriendListDialog.sprx` (70,316 bytes).
- Status: Complete static pass: 63 defined strings, 110 procedures, two named module-string cross-references, and focused initialization/context setup dossiers. Findings and limits: docs/notes/2026-12-06-rea-friend-list-dialog-analysis.md.
- Identity: ELF x86-64, Ghidra 12.1.3, SHA-256 `d41393f1ac28238bc43f7c1cf9204850819e5178c3272c67bd780d7dbf1793b0`, profile `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`.
- Finding: the module names a friend-list dialog and common-dialog client. Named references reach constructor-like object initialization and global/context setup, but no request schema, backend endpoint, or custom-service behavior was recovered. ELF export enumeration is unsupported.
- Snapshot: `rea-snapshots/libSceNpFriendListDialog-12.20.rea`, 296,116 bytes, 19 Evidence records, 3 primitive entries, 1 workflow; reloaded against the same SHA, then closed cleanly. Snapshot remains local.
- Next: `more/Sce.Vsh.Np.ServiceChecker.dll.sprx` (70,428 bytes), string-first.

## 2026-12-06 — ServiceChecker2 analysis and snapshot
- Task: Continue the smallest-first REA queue with `more/Sce.Vsh.Np.ServiceChecker2.dll.sprx` (70,188 bytes).
- Status: Complete static pass: 102 strings, 26 native procedures, focused service-availability/request lifecycle metadata and sampled function analysis. Detailed findings and caveats: docs/notes/2026-12-06-rea-service-checker2-analysis.md.
- Identity: ELF x86-64, Ghidra 12.1.3, SHA-256 `d450cb28e205c5a6febc651e13ded6c34096ecd75e24932edda4683eb7a17a02`, profile `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`.
- Finding: metadata names availability/query APIs and service labels including YouTube, NicoLive, Twitch, Facebook, Ustream, Dailymotion, Twitter and Spotify. Managed parser rejects the ELF wrapper; native xrefs are absent and export enumeration unsupported. This is a lead, not evidence of active endpoints or a PSN replacement contract.
- Snapshot: `rea-snapshots/more-ServiceChecker2-12.20.rea`, 177,524 bytes, 25 Evidence records, 2 primitive entries and 1 workflow; reloaded against the same SHA, then closed cleanly. Snapshot remains local.
- Next: `more/Sce.Vsh.Np.ServiceChecker.dll.sprx` (70,428 bytes), string-first.

## 2026-12-06 — NotificationClient analysis and snapshot
- Task: Continue the smallest-first REA queue with `more/libSceNotificationClient.sprx` (69,500 bytes).
- Status: Complete static pass: 65 defined strings, 20 procedures, named notification API xrefs to data slots, two focused helper/stub dossiers, binary overview and export coverage check. Details/limits: docs/notes/2026-12-06-rea-notification-client-analysis.md.
- Identity: ELF x86-64, Ghidra 12.1.3, SHA-256 `c3db2fe4106f5900ca63ac7266273466f1150b5307fc91ff17b2af75a449aa1f`, profile `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`.
- Finding: strings expose send/send-by-ID and PS-button persistent-banner show/hide names plus a P/Invoke-registration log phrase. Their signatures/table consumers remain unknown; exports unsupported and no notification body should be logged.
- Snapshot: `rea-snapshots/more-libSceNotificationClient-12.20.rea`, 198,176 bytes, 26 Evidence records, 3 primitive entries and 1 workflow; reopened against same SHA, then closed cleanly. Snapshot remains local.
- Next: `more/Sce.Vsh.Np.ServiceChecker2.dll.sprx` (70,188 bytes), string-first.

## 2026-12-06 — SocialScreenDialog analysis and snapshot
- Task: Continue the smallest-first REA queue with `libSceSocialScreenDialog.sprx` (69,500 bytes).
- Status: Complete static pass: 48 defined strings, 99 procedures, named string xrefs to object/context setup routines, and focused function dossiers. Details/limits: docs/notes/2026-12-06-rea-social-screen-dialog-analysis.md.
- Identity: ELF x86-64, Ghidra 12.1.3, SHA-256 `accf56b3a011dae5e45e273c0d6e66a64120cbc3c2ad963cb14bacdc6e9aaeeb`, profile `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`.
- Snapshot: `rea-snapshots/libSceSocialScreenDialog-12.20.rea`, 293,106 bytes, 18 Evidence records, 3 primitive entries, 1 workflow entry; reloaded against the same hash, then closed cleanly. Snapshot remains local.
- Finding: module names and xrefs place it at a Social Screen dialog client/object initialization boundary; exact dialog request/IPC semantics and any network contract remain unknown. ELF export enumeration is unsupported.
- Next: `more/libSceNotificationClient.sprx` (69,500 bytes), string-first.

## 2026-12-06 — CloudClient artifact analysis and snapshot
- Task: Continue the smallest-first REA queue with `more/Sce.Vsh.CloudClient.dll.sprx` (69,492 bytes).
- Status: Complete static pass: 120 strings and 18 Ghidra procedures; reviewed native entry/helper inventory and queried representative xrefs for method/field metadata strings. Detailed limits and leads: docs/notes/2026-12-06-rea-cloud-client-analysis.md.
- Identity: ELF x86-64, Ghidra 12.1.3, SHA-256 `673c9a50ca2065c48c17a2e4e7f96cdaf3fe69f22b8ef736abdfd09e8919814b`, profile `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`.
- Finding: strings indicate a CloudClient surface for game request/stream readiness, session/title/launch data and queue/status handling. Managed parser rejects the ELF container; no xrefs from sampled names to native procedures, and exports unsupported. These names do not establish API behavior or server contract.
- Snapshot: `rea-snapshots/more-CloudClient-12.20.rea`, 167,673 bytes, 23 Evidence records, 2 primitive entries and 1 workflow entry; reopened against the same hash and closed cleanly. Snapshot remains local.
- Next: `libSceSocialScreenDialog.sprx` (69,500 bytes), string-first. ShellCore stays last pending a longer client timeout.

## 2026-12-06 — SocialScreen IPC static analysis and snapshot
- Task: Continue the smallest-first REA queue with `libSceSocialScreen.sprx` (68,848 bytes).
- Status: Complete static pass: 44 defined strings, 96 procedures, focused xrefs and three function dossiers around singleton/context setup and Social Screen IPC client initialization. Findings and limits: docs/notes/2026-12-06-rea-social-screen-analysis.md.
- Identity: ELF x86-64, Ghidra 12.1.3, SHA-256 `028e51a68d9ee180d57279b0ddfe084cae882b5fd240365b92adcdde0c6a6894`, profile `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`.
- Snapshot: `rea-snapshots/libSceSocialScreen-12.20.rea` (967,662 bytes, 27 Evidence records, 4 primitive entries, 1 workflow) saved and reopened against the same hash; then closed cleanly. Snapshot remains local, not committed.
- Finding: initialization constructs a Social Screen IPC client/service context, invokes an unnamed interface operation, and cleans up failures. No IPC schema or remote/custom-server contract was recovered; ELF export enumeration is unsupported because section headers are absent.
- Next: analyze `more/Sce.Vsh.CloudClient.dll.sprx` (69,492 bytes) string-first. ShellCore remains last and its empty timed-out session is closed pending a longer client deadline.

## 2026-12-06 — SigninDialog static analysis and snapshot
- Task: Continue the smallest-first REA queue with `libSceSigninDialog.sprx` (68,736 bytes).
- Status: Complete static pass: 47 provider strings, 84 procedures, focused xrefs and request-path dossiers for the context/response routine, request lifecycle, dispatch adapter, and wrapper. Findings and limitations: docs/notes/2026-12-06-rea-signin-dialog-analysis.md.
- Identity: ELF x86-64, Ghidra 12.1.3, SHA-256 `bc163ee1c542b55ece2695e0cfbcae635d84256a216cd76f5144056deb0f2d43`, profile `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`.
- Snapshot: saved locally to `rea-snapshots/libSceSigninDialog-12.20.rea` (1,224,463 bytes, 23 Evidence records, 4 primitive entries) and reopened against the same artifact SHA; then closed cleanly. Snapshot blob remains local, not on GitHub.
- Finding: the module statically bridges sign-in request validation to a Login Manager Server context/interface dispatch and response/cleanup logic. Exact virtual methods and external service semantics remain unknown; no custom endpoint, schema, or messaging/party behavior was found.
- Safety/limits: static analysis only; opaque identifiers omitted; no console/runtime/network work. Ghidra addresses are not live hook offsets.
- Next: proceed to the next size-ranked file, `libSceSocialScreen.sprx` (68,848 bytes), string-first. Keep ShellCore last until client timeout is raised.

## 2026-12-06 — ShellCore search status update
- Both the full inventory and targeted `Discord` string query ended at the 3,600-second REA client deadline without retained Evidence. The session reported no cleanup pending and was closed before switching to the smaller-first queue.
- The saved ShellCore snapshot is a metadata-only checkpoint with zero Evidence records; it is not a completed analysis.
- Resume ShellCore last, after increasing `mcp_servers.rea.tool_timeout_sec` above 3,600 seconds with delivery headroom. Do not repeat the unchanged query before adjusting the client deadline.


## 2026-12-06 — REA batch queue and workspace cross-check
- Task: Preserve the full user-supplied 12.20 artifact list and the remaining snapshot/reanalysis work while the ShellCore string inventory is still active.
- Status: Added docs/notes/2026-12-06-rea-artifact-work-queue.md with all 30 inputs, unique local snapshot names, analysis order, and evidence rules. The ShellCore query ended without Evidence and its session was closed; processing continues smallest-first through the queue. NetworkProfiler, SigninDialog and SocialScreen now have reload-verified snapshots. The ShellCore snapshot remains a metadata checkpoint.
- Read-only source cross-check: The attached local checkout reports commit 33741bd ("Initial commit: PS5 offline party payload with voice probe scaffold") and its source/ROADMAP differ from GitHub main's current probe and task tracking. No code was changed or treated as current GitHub implementation. Reconcile the checkout before any source edits.
- Snapshot reminder: The prior DiscordAccessor, Party Daemon eboot, and libdiscord analyses have reports but no saved REA snapshots; the queue schedules those artifacts for reopening and snapshot verification after ShellCore.
- Evidence: REA session status reports Ghidra 12.1.3, ShellCore open, cleanup_pending=false; get_evidence_bundle(detail=summary) returned zero retained records at this checkpoint. No SDK build or console validation was run.
- Next: Continue from the next size-ranked artifact. Resume ShellCore after the smaller artifacts and after increasing the client timeout.
  

## 2026-12-06 — ShellCore REA analysis checkpoint
- Task: String-first REA analysis of the supplied 12.20 SceShellCore.elf, using prior DiscordAccessor/Party Daemon/libdiscord maps to prioritize cross-references and console probe locations.
- Status: REA opened the x86-64 ELF and recorded SHA-256 ce3ce15a6db21f055e5314b65b97db8d7c42fd844b91732f7234cf992338c1af. Full string inventory remains pending; no inventory count or function findings yet.
- Snapshot workflow: Escalation was approved to create `F:\\tools\\PS5ToNet\\rea-snapshots\\`. REA saved and reopened `SceShellCore-12.20.rea` (2,002 bytes); the first snapshot has zero Evidence records because inventory had not completed. After the current analysis completes, overwrite it with `close_binary(snapshot_path=..., overwrite=true)`, confirm evidence_records > 0, and reopen with the same snapshot_path.
- Earlier three REA sessions were closed without snapshots; their analysis states are not recoverable from those sessions and must be rerun to create reusable snapshots.
- Permission guidance and exact status are in docs/notes/2026-12-06-rea-shellcore-analysis.md. Desktop mode should use Ask for approval or custom workspace-write + on-request; Full access is unnecessary.
- Next: Continue the active string inventory, then trace targeted UI/Discord/IPC references into functions, add redacted console probe candidates, and replace the metadata-only snapshot with completed evidence.

## 2026-12-06 — REA review of supplied 12.20 binaries
- Task: Analyze the user-provided DiscordAccessor, Party Daemon eboot, and libdiscord binaries, starting with strings and following interesting function references.
- Status: Static string inventory and selected function review documented; no runtime, console, or network validation.
- Artifacts: All three opened as x86-64 ELF. SHA-256 fingerprints and provider string counts (3,204 / 1,133 / 12,024) are in docs/notes/2026-12-06-rea-ps5-discord-binary-analysis.md.
- Findings: DiscordAccessor managed metadata names UI availability/sign-in, token/API dispatch, gateway, message and voice paths, but static xrefs did not resolve these managed names to native code. Party Daemon Connect parses a structured voice-chat-info object and participant-change dispatches an event. libdiscord GatewaySocket resume includes token/session/sequence fields; RTC heartbeat lapse triggers cleanup; PlayStation voice recorder initialization is a distinct failure boundary.
- Probe design: Added redacted system-probe candidates for connect/parser outcomes, membership event delivery, gateway/RTC lifecycle, and audio init/state. No hooks or probes were added.
- Safety/limits: Original binaries were read-only. Tokens, account/user IDs, message contents, voice payloads, and identifiers are not copied into recommendations. Ghidra function labels/pseudocode are provider-derived; string inventory discovery coverage and some call/managed references are incomplete.
- Roadmap: Updated P3 with binary-derived priorities and kept P1 installer integrity/build/console validation as the active gate.
- Next: Harden existing hook installer, validate current counters, then continue static maps for parser/client/resource/IPC paths and managed Shell UI method linkage. Re-run the string-first pass on ShellCore when supplied.
- Evidence: REA evidence IDs and artifact hashes are recorded in the research note.

## 2026-12-06 — Party Daemon and Shell UI probe review
- Task: Identify additional high-value probe points for the native party and Game Base UI paths.
- Status: Static source review and documentation complete; no implementation, build, or console validation in this pass.
- Findings: Current counters provide invocation totals only. Important next evidence is hook-install success, guarded branch outcomes, original trampoline result category, Shell UI autostart/keep-alive outcomes, party-flag transitions, and ordered correlation with backend/audio lifecycle. The installer currently falls back to 13.20 offsets for unsupported versions, ignores several memory-operation results, and assumes 12-byte detour boundaries; counter telemetry is not trustworthy until these are addressed.
- Upstream comparison: Pinned ps5-discord-ng Shell UI source includes a Discord send-text observation/rewrite path. This does not establish current firmware compatibility; the review recommends static mapping first and no body/token logging or rewrite probe.
- Documentation: Added docs/notes/2026-12-06-party-shell-probe-review.md and updated ROADMAP.md with findings, P1/P2 priorities, and the next implementation gate.
- Safety: Read-only source review. No code, target process, console, or memory was changed or accessed.
- Next: Integrator hardens firmware selection and checks hook install/cave initialization results, then builds and validates existing counters on a controlled console. Only after that, add passive decision/outcome counters and event correlation.

## 2026-12-06 — Passive multi-path probes added
- Task: Set up detailed observability for the custom-service integration work.
- Status: Source instrumentation added; compile and console validation still pending.
- Changes: PartyUnlock now polls existing Party Daemon counters and newly retained Shell UI cave counters, logging only when counts change. UdpClient tracks send/receive counts, bytes, send failures, short packets, bad magic, and voice-frame totals; logs control metadata and disconnect summaries without payloads. Added docs/notes/2026-12-06-probe-and-logging-plan.md.
- Safety: No new hook targets, cave layouts, target-process writes, or value-change/restore experiments were added. No tokens, cookies, message bodies, peer IDs, nicknames, or audio samples are logged by the new probes. Existing hook code still performs its pre-existing modifications.
- Roadmap: Updated goal to include the user's long-term PSN-like online-service ambition, staged from Game Base integration; added probe validation and multi-agent ownership lanes. P1 is compile/review and controlled log validation.
- Checks: Source edits committed through GitHub and docs fetch-verified; no PS5 SDK build or console run.
- Risks/unknowns: C++ changes are uncompiled; live offset/layout accuracy is not newly verified. Log size/rotation still needs implementation before extended capture sessions.
- Next: Build with PS5 Payload SDK, inspect diff and compile diagnostics, then run on an isolated controlled console and review sanitized hook/network logs. Only then expand passive lifecycle/audio probes.

## 2026-12-05 — Next-change brainstorm and parallel ownership plan
- Three read-only review lanes covered hook/data flow, pinned ps5-discord-ng comparison, and transport contract. Findings and file ownership were recorded in the brainstorm note and roadmap.
- No build, simulator, packet capture, network test, or console test.

## 2026-12-05 — Goal clarified: custom Discord/Game Base integration
- Retain the existing PS5 Discord/Game Base panel and native party controls while routing messaging/party operations to our backend; separate homebrew UI is out of scope.

## 2026-12-05 — Agent workflow baseline
- Added roadmap-first agent instructions, contributor workflow, progress log, and decision-record format.


## 2026-12-06 — Ghidra speed test and repair handoff

- User explicitly stopped the long ShellCore job. No full ShellCore inventory/decompilation or valid non-empty REA snapshot exists. Fast static ELF triage of the 34 MB input completed in about 4 seconds; report: `docs/notes/2026-12-06-sceshellcore-fast-triage.md`.
- Speed test target: `build/caves/party_cave.elf`, 18,744 bytes, SHA-256 `111351bdcf077d3861cfceadc150659a9e8d182070760f8cacf7bcc3850e9bb6`. Ghidra 12.1.3 import/analyze/save was observed completing in ~23 seconds. This is not an end-to-end inventory or decompilation benchmark.
- The first inventory/decompile pass did not complete. Diagnosed issues: relative profile path; runner mistook empty/stale project metadata for an imported program and passed `-process`; Java Ghidra script category annotation was placed between imports; isolated worker PowerShell could not resolve `Get-FileHash`; the installed PowerShell/.NET runtime lacks `SHA256.HashData`; the parallel callback lacked `ghidra.util.task.TaskMonitor` import. The runner now uses a streamed .NET SHA provider and successful-import marker; exporter fixes are being verified. Treat current scripts as in-progress until a clean small-file run reaches `inventory-complete` or `complete`.
- Full failed-run cache/logs remain ignored in local `rea-work/`. Never publish that generated cache. Next: resolve the remaining script compile error from the latest Ghidra log, rerun inventory, then run `-Deep` and document actual timings/counts before using this path for ShellCore or batch work.
