# REA artifact work queue — PS5 firmware 12.20

Date: 2026-12-06
Purpose: durable handoff for the user-supplied artifact batch. Keep this index synchronized with each REA result and update ROADMAP.md plus docs/PROGRESS.md at meaningful checkpoints.

## Rules for this batch
- Analyze one native binary at a time. Follow the user's current smallest-first priority. ShellCore's 3,600-second REA client timeout returned no Evidence; its empty session was closed after status check to switch to smaller files. Raise the client timeout before resuming ShellCore; its checkpoint remains incomplete.
- For each artifact record SHA-256, format/architecture, provider and analysis-profile digest, string coverage, selected function evidence, limitations, and evidence IDs.
- Save a local provider-neutral `.rea` snapshot before closing each completed target. Verify it has nonzero Evidence records and reload it against the same artifact/profile.
- Never commit supplied firmware binaries. Commit redacted findings and this manifest to GitHub. Keep snapshot blobs local unless size and repository policy are explicitly checked.
- Work through strings, then relevant references/functions. A string is a lead, not proof of behavior; unknown and inferred claims stay labeled.
- Preserve payloads and sensitive user data out of logs and reports.

## Inputs and status

All paths below are relative to `D:/ghildra/projects/SceDiscord.rep/other/12.20/`.

| # | Artifact | Current status | Planned local snapshot |
|---:|---|---|---|
| 1 | `SceShellCore.elf` | Deferred until the size-ranked smaller artifacts are analyzed. The targeted literal `Discord` search hit the 3,600-second REA client deadline with no Evidence. After a status check (open=true, cleanup_pending=false), the empty session was closed to switch to the user's smallest-first queue. Raise `mcp_servers.rea.tool_timeout_sec` above 3,600 before resuming; do not repeat the unchanged query. SHA-256 `ce3ce15a6db21f055e5314b65b97db8d7c42fd844b91732f7234cf992338c1af`. Existing snapshot checkpoint has zero evidence and is incomplete. | `rea-snapshots/SceShellCore-12.20.rea` |
| 2 | `[12.20]Sce.Vsh.DiscordAccessor.dll.sprx` | Prior analysis exists in `docs/notes/2026-12-06-rea-ps5-discord-binary-analysis.md`; snapshot was not saved. Reopen and save/verify the snapshot at its size-ranked position. | `rea-snapshots/root-DiscordAccessor-12.20.rea` |
| 3 | `libSceInvitationDialog.sprx` | Complete: 84 strings, 152 procedures (33 non-external/non-thunk functions decompiled); reviewed singleton lifecycle, structure validation, request dispatch and result copying. [Analysis](2026-12-06-rea-invitation-dialog-analysis.md). | `rea-snapshots/libSceInvitationDialog-12.20.rea` |
| 4 | `libSceLoginMgrServer.sprx` | Complete: 134 strings, 197 procedures; all 177 decompilable procedures saved locally, with 20 external procedures skipped and zero failures. Reviewed login/dialog/user, store-device, SharePlay, HMD and safety surfaces; export enumeration unsupported because ELF section headers are absent. [Analysis](2026-12-06-rea-login-manager-server-analysis.md). | `rea-snapshots/libSceLoginMgrServer-12.20.rea` |
| 5 | `libSceNpFriendListDialog.sprx` | Complete: 63 strings, 110 procedures, focused init/context paths reviewed; snapshot saved (19 Evidence records) and reload-verified. [Analysis](2026-12-06-rea-friend-list-dialog-analysis.md). | `rea-snapshots/libSceNpFriendListDialog-12.20.rea` |
| 6 | `libSceNpGameIntent.sprx` | Complete: 79 strings, 187 procedures; all 92 non-external, non-thunk functions decompiled. Reviewed GameIntent/SessionService client setup, local IPC request wrappers, callback lifecycle and bounded map/list helpers. [Analysis](2026-12-06-rea-game-intent-analysis.md). | `rea-snapshots/libSceNpGameIntent-12.20.rea` |
| 7 | `libSceNpPartner001.sprx` | Complete: 50 strings, 62 procedures (21 local functions decompiled); reviewed the Partner001UtilIpcFacade lifetime and local request/poll/completion commands `0x20000`–`0x20005`. [Analysis](2026-12-06-rea-partner001-analysis.md). | `rea-snapshots/libSceNpPartner001-12.20.rea` |
| 8 | `libSceNpPartnerSubscription.sprx` | Complete: 57 strings, 71 procedures (27 local functions decompiled); reviewed the PartnerSubs facade and `0x20000`–`0x20005` request/poll path. The `UBISOFT_PLUS` label is passed as a request argument; remote meaning is unproven. [Analysis](2026-12-06-rea-partner-subscription-analysis.md). | `rea-snapshots/libSceNpPartnerSubscription-12.20.rea` |
| 9 | `libSceNpParty.sprx` | Complete: 73 strings, 117 procedures (97 in-image decompiled); initialization, 25 IPC command wrappers, event dispatcher and callback registration reviewed. [Analysis](2026-12-06-rea-np-party-analysis.md). | `rea-snapshots/libSceNpParty-12.20.rea` |
| 10 | `libSceSigninDialog.sprx` | Complete: 47 strings, 84 procedures, targeted sign-in request-path functions reviewed; snapshot saved (23 Evidence records) and reload-verified. [Analysis](2026-12-06-rea-signin-dialog-analysis.md). | `rea-snapshots/libSceSigninDialog-12.20.rea` |
| 11 | `libSceSocialScreen.sprx` | Complete: 44 strings, 96 procedures, Social Screen IPC initialization path traced; snapshot saved (27 Evidence records) and reload-verified. [Analysis](2026-12-06-rea-social-screen-analysis.md). | `rea-snapshots/libSceSocialScreen-12.20.rea` |
| 12 | `libSceSocialScreenDialog.sprx` | Complete: 48 strings, 99 procedures, focused context/object setup reviewed; snapshot saved (18 Evidence records) and reload-verified. [Analysis](2026-12-06-rea-social-screen-dialog-analysis.md). | `rea-snapshots/libSceSocialScreenDialog-12.20.rea` |
| 13 | `libSceVoiceChat.sprx` | Pending | `rea-snapshots/libSceVoiceChat-12.20.rea` |
| 14 | `libSceVoiceQoS.sprx` | Complete: 66 strings, 126 procedures (34 local non-thunk functions decompiled); reviewed mode-dependent QoS initialization, slot/record lifecycle, value mapping and stale-measurement checks. [Analysis](2026-12-06-rea-voice-qos-analysis.md). | `rea-snapshots/libSceVoiceQoS-12.20.rea` |
| 15 | `app/eboot.bin` | Prior analysis exists in `docs/notes/2026-12-06-rea-ps5-discord-binary-analysis.md`; snapshot was not saved. Reopen and save/verify the snapshot at its size-ranked position. | `rea-snapshots/app-eboot-12.20.rea` |
| 16 | `app/libdiscord.sprx` | Prior analysis exists in `docs/notes/2026-12-06-rea-ps5-discord-binary-analysis.md`; snapshot was not saved. Reopen after ShellCore to capture a reusable snapshot. | `rea-snapshots/app-libdiscord-12.20.rea` |
| 17 | `more/libSceNetworkProfiler.sprx` | Complete: 16 strings, 7 procedures, loader/thunk inventory reviewed; snapshot saved (17 Evidence records) and reload-verified. [Analysis](2026-12-06-rea-network-profiler-analysis.md). | `rea-snapshots/more-libSceNetworkProfiler-12.20.rea` |
| 18 | `more/libSceNotificationClient.sprx` | Complete: 65 strings, 20 procedures, notification API/data-slot xrefs reviewed; snapshot saved (26 Evidence records) and reload-verified. [Analysis](2026-12-06-rea-notification-client-analysis.md). | `rea-snapshots/more-libSceNotificationClient-12.20.rea` |
| 19 | `more/Sce.Vsh.CloudClient.dll.sprx` | Complete: 120 strings, 18 procedures, focused string/xref review; snapshot saved (23 Evidence records) and reload-verified. [Analysis](2026-12-06-rea-cloud-client-analysis.md). | `rea-snapshots/more-CloudClient-12.20.rea` |
| 20 | `more/Sce.Vsh.DiscordAccessor.dll.sprx` | Pending; distinct artifact from item 2 despite the same basename. | `rea-snapshots/more-DiscordAccessor-12.20.rea` |
| 21 | `more/Sce.Vsh.MessagesAccessor.dll.sprx` | Pending | `rea-snapshots/more-MessagesAccessor-12.20.rea` |
| 22 | `more/Sce.Vsh.Np.RifManager.dll.sprx` | Pending | `rea-snapshots/more-RifManager-12.20.rea` |
| 23 | `more/Sce.Vsh.Np.ServiceChecker.dll.sprx` | Complete: 93 strings, 33 procedures batch-decompiled; availability/request metadata reviewed. [Analysis](2026-12-06-rea-service-checker-analysis.md). | `rea-snapshots/more-ServiceChecker-12.20.rea` |
| 24 | `more/Sce.Vsh.Np.ServiceChecker2.dll.sprx` | Complete: 102 strings, 26 procedures, service availability/request lifecycle metadata reviewed; snapshot saved (25 Evidence records) and reload-verified. [Analysis](2026-12-06-rea-service-checker2-analysis.md). | `rea-snapshots/more-ServiceChecker2-12.20.rea` |
| 25 | `more/Sce.Vsh.Np.SessionService.dll.sprx` | Complete: 123 strings, 41 procedures (38 non-external decompilations); session/join/invitation vocabulary and an opaque field-copy helper reviewed. [Analysis](2026-12-06-rea-session-service-analysis.md). | `rea-snapshots/more-SessionService-12.20.rea` |
| 26 | `more/Sce.Vsh.PsnUtil.dll.sprx` | Pending | `rea-snapshots/more-PsnUtil-12.20.rea` |
| 27 | `more/Sce.Vsh.ShareServerPostWrapper.dll.sprx` | Checkpoint only: first Ghidra inventory did not return before client cancellation; no Evidence collected. A 2,002-byte empty snapshot exists but cannot accelerate analysis. See [checkpoint](2026-12-06-rea-share-server-post-wrapper-checkpoint.md). | `rea-snapshots/more-ShareServerPostWrapper-12.20.rea` |
| 28 | `more/Sce.Vsh.ShellUI.VoiceChat.dll.sprx` | Pending | `rea-snapshots/more-ShellUI-VoiceChat-12.20.rea` |
| 29 | `more/Sce.Vsh.VoiceAndAgent.dll.sprx` | Pending | `rea-snapshots/more-VoiceAndAgent-12.20.rea` |
| 30 | `more/Sce.Vsh.VoiceMsg.VoiceMsgWrapper.dll.sprx` | Complete: 161 strings, 37 procedures (34 non-external decompiled); voice-message API vocabulary and opaque native indirection reviewed. [Analysis](2026-12-06-rea-voice-message-wrapper-analysis.md). | `rea-snapshots/more-VoiceMsg-12.20.rea` |

## Size-ordered execution plan

Measured sizes from the supplied files. Analyze in this order, saving and reloading each snapshot before proceeding. NetworkProfiler, SigninDialog, SocialScreen, CloudClient, SocialScreenDialog, NotificationClient, ServiceChecker2, FriendListDialog, ServiceChecker, NpParty, VoiceMsgWrapper, SessionService, GameIntent, InvitationDialog, VoiceQoS, Partner001, PartnerSubscription and LoginMgrServer are complete with reload-verified snapshots; all other artifacts remain pending snapshot-backed analysis. ShellCore is last because it is the largest and exceeded the current REA client timeout.

1. `more/libSceNetworkProfiler.sprx` — 67,232 bytes — complete; [analysis](2026-12-06-rea-network-profiler-analysis.md), snapshot `rea-snapshots/more-libSceNetworkProfiler-12.20.rea`.
2. `libSceSigninDialog.sprx` — 68,736 bytes — complete; [analysis](2026-12-06-rea-signin-dialog-analysis.md), snapshot `rea-snapshots/libSceSigninDialog-12.20.rea`.
3. `libSceSocialScreen.sprx` — 68,848 bytes — complete; [analysis](2026-12-06-rea-social-screen-analysis.md), snapshot `rea-snapshots/libSceSocialScreen-12.20.rea`.
4. `more/Sce.Vsh.CloudClient.dll.sprx` — 69,492 bytes — complete; [analysis](2026-12-06-rea-cloud-client-analysis.md), snapshot `rea-snapshots/more-CloudClient-12.20.rea`.
5. `libSceSocialScreenDialog.sprx` — 69,500 bytes — complete; [analysis](2026-12-06-rea-social-screen-dialog-analysis.md), snapshot `rea-snapshots/libSceSocialScreenDialog-12.20.rea`.
6. `more/libSceNotificationClient.sprx` — 69,500 bytes — complete; [analysis](2026-12-06-rea-notification-client-analysis.md), snapshot `rea-snapshots/more-libSceNotificationClient-12.20.rea`.
7. `more/Sce.Vsh.Np.ServiceChecker2.dll.sprx` — 70,188 bytes — complete; [analysis](2026-12-06-rea-service-checker2-analysis.md), snapshot `rea-snapshots/more-ServiceChecker2-12.20.rea`.
8. `libSceNpFriendListDialog.sprx` — 70,316 bytes — complete; [analysis](2026-12-06-rea-friend-list-dialog-analysis.md), snapshot `rea-snapshots/libSceNpFriendListDialog-12.20.rea`.
9. `more/Sce.Vsh.Np.ServiceChecker.dll.sprx` — 70,428 bytes — complete; [analysis](2026-12-06-rea-service-checker-analysis.md), snapshot `rea-snapshots/more-ServiceChecker-12.20.rea`.
10. `libSceNpParty.sprx` — 70,588 bytes — complete; [analysis](2026-12-06-rea-np-party-analysis.md), snapshot `rea-snapshots/libSceNpParty-12.20.rea`.
11. `more/Sce.Vsh.VoiceMsg.VoiceMsgWrapper.dll.sprx` — 70,640 bytes — complete; [analysis](2026-12-06-rea-voice-message-wrapper-analysis.md), snapshot `rea-snapshots/more-VoiceMsg-12.20.rea`.
12. `more/Sce.Vsh.Np.SessionService.dll.sprx` — 70,972 bytes — complete; [analysis](2026-12-06-rea-session-service-analysis.md), snapshot `rea-snapshots/more-SessionService-12.20.rea`.
13. `libSceNpGameIntent.sprx` — 71,136 bytes — complete; [analysis](2026-12-06-rea-game-intent-analysis.md), snapshot `rea-snapshots/libSceNpGameIntent-12.20.rea`.
14. `libSceInvitationDialog.sprx` — 71,752 bytes — complete; [analysis](2026-12-06-rea-invitation-dialog-analysis.md), snapshot `rea-snapshots/libSceInvitationDialog-12.20.rea`.
15. `libSceVoiceQoS.sprx` — 74,648 bytes — complete; [analysis](2026-12-06-rea-voice-qos-analysis.md), snapshot `rea-snapshots/libSceVoiceQoS-12.20.rea`.
16. `libSceNpPartner001.sprx` — 85,376 bytes — complete; [analysis](2026-12-06-rea-partner001-analysis.md), snapshot `rea-snapshots/libSceNpPartner001-12.20.rea`.
17. `libSceNpPartnerSubscription.sprx` — 85,772 bytes — complete; [analysis](2026-12-06-rea-partner-subscription-analysis.md), snapshot `rea-snapshots/libSceNpPartnerSubscription-12.20.rea`.
18. `libSceLoginMgrServer.sprx` — 86,864 bytes — complete; [analysis](2026-12-06-rea-login-manager-server-analysis.md), snapshot `rea-snapshots/libSceLoginMgrServer-12.20.rea`.
19. `more/Sce.Vsh.ShareServerPostWrapper.dll.sprx` — 87,072 bytes — next; checkpoint has zero Evidence, resume after raising client deadline if needed. [checkpoint](2026-12-06-rea-share-server-post-wrapper-checkpoint.md).
20. `libSceVoiceChat.sprx` — 107,008 bytes.
21. `more/Sce.Vsh.PsnUtil.dll.sprx` — 141,392 bytes.
22. `more/Sce.Vsh.Np.RifManager.dll.sprx` — 193,576 bytes.
23. `more/Sce.Vsh.ShellUI.VoiceChat.dll.sprx` — 198,444 bytes.
24. `app/eboot.bin` — 433,268 bytes; prior report exists, but its snapshot must be rebuilt here.
25. `more/Sce.Vsh.VoiceAndAgent.dll.sprx` — 775,304 bytes.
26. `[12.20]Sce.Vsh.DiscordAccessor.dll.sprx` — 1,269,944 bytes; prior report exists, but its snapshot must be rebuilt here.
27. `more/Sce.Vsh.DiscordAccessor.dll.sprx` — 1,269,944 bytes; distinct artifact from item 26.
28. `more/Sce.Vsh.MessagesAccessor.dll.sprx` — 1,664,200 bytes.
29. `app/libdiscord.sprx` — 10,334,528 bytes; prior report exists, but its snapshot must be rebuilt here.
30. `SceShellCore.elf` — 34,093,492 bytes; resume only after the client timeout is raised.

For each binary: record identity/provider/profile, collect strings first, follow relevant references and functions, distinguish observed/inferred/unknown, redact opaque identifiers and user data, save the local snapshot, confirm nonzero Evidence, reload with the same artifact hash, then update this queue and docs/PROGRESS.md.

## Interpretation boundary
This is a static firmware artifact queue, not a claim that a custom service can replace every PSN endpoint. The immediate milestone remains using the existing Sony/Game Base UI surface with a custom service. Broader PSN-like features are separate, evidence-gated vertical slices. Static strings or functions do not establish server compatibility, authorization, or runtime behavior.
