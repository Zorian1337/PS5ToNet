# REA artifact work queue — PS5 firmware 12.20

Date: 2026-12-06
Purpose: durable handoff for the user-supplied artifact batch. Keep this index synchronized with each REA result and update ROADMAP.md plus docs/PROGRESS.md at meaningful checkpoints.

## Rules for this batch
- Analyze one native binary at a time. ShellCore currently has an active string-inventory request; do not duplicate it or switch the session until it returns.
- For each artifact record SHA-256, format/architecture, provider and analysis-profile digest, string coverage, selected function evidence, limitations, and evidence IDs.
- Save a local provider-neutral `.rea` snapshot before closing each completed target. Verify it has nonzero Evidence records and reload it against the same artifact/profile.
- Never commit supplied firmware binaries. Commit redacted findings and this manifest to GitHub. Keep snapshot blobs local unless size and repository policy are explicitly checked.
- Work through strings, then relevant references/functions. A string is a lead, not proof of behavior; unknown and inferred claims stay labeled.
- Preserve payloads and sensitive user data out of logs and reports.

## Inputs and status

All paths below are relative to `D:/ghildra/projects/SceDiscord.rep/other/12.20/`.

| # | Artifact | Current status | Planned local snapshot |
|---:|---|---|---|
| 1 | `SceShellCore.elf` | Full inventory call returned no result; the targeted literal `Discord` search exceeded the REA client deadline of 3,600 seconds without Evidence. Session status afterward: target open, cleanup_pending=false. This does not prove the timed-out provider work stopped; do not repeat or close the target until REA status is clarified and the client timeout is raised. SHA-256 `ce3ce15a6db21f055e5314b65b97db8d7c42fd844b91732f7234cf992338c1af`. Existing snapshot checkpoint has zero evidence and is incomplete. | `rea-snapshots/SceShellCore-12.20.rea` |
| 2 | `[12.20]Sce.Vsh.DiscordAccessor.dll.sprx` | Prior analysis exists in `docs/notes/2026-12-06-rea-ps5-discord-binary-analysis.md`; snapshot was not saved. Reopen after ShellCore to capture a reusable snapshot. | `rea-snapshots/root-DiscordAccessor-12.20.rea` |
| 3 | `libSceInvitationDialog.sprx` | Pending | `rea-snapshots/libSceInvitationDialog-12.20.rea` |
| 4 | `libSceLoginMgrServer.sprx` | Pending | `rea-snapshots/libSceLoginMgrServer-12.20.rea` |
| 5 | `libSceNpFriendListDialog.sprx` | Pending | `rea-snapshots/libSceNpFriendListDialog-12.20.rea` |
| 6 | `libSceNpGameIntent.sprx` | Pending | `rea-snapshots/libSceNpGameIntent-12.20.rea` |
| 7 | `libSceNpPartner001.sprx` | Pending | `rea-snapshots/libSceNpPartner001-12.20.rea` |
| 8 | `libSceNpPartnerSubscription.sprx` | Pending | `rea-snapshots/libSceNpPartnerSubscription-12.20.rea` |
| 9 | `libSceNpParty.sprx` | Pending | `rea-snapshots/libSceNpParty-12.20.rea` |
| 10 | `libSceSigninDialog.sprx` | Pending | `rea-snapshots/libSceSigninDialog-12.20.rea` |
| 11 | `libSceSocialScreen.sprx` | Pending | `rea-snapshots/libSceSocialScreen-12.20.rea` |
| 12 | `libSceSocialScreenDialog.sprx` | Pending | `rea-snapshots/libSceSocialScreenDialog-12.20.rea` |
| 13 | `libSceVoiceChat.sprx` | Pending | `rea-snapshots/libSceVoiceChat-12.20.rea` |
| 14 | `libSceVoiceQoS.sprx` | Pending | `rea-snapshots/libSceVoiceQoS-12.20.rea` |
| 15 | `app/eboot.bin` | Prior analysis exists in `docs/notes/2026-12-06-rea-ps5-discord-binary-analysis.md`; snapshot was not saved. Reopen after ShellCore to capture a reusable snapshot. | `rea-snapshots/app-eboot-12.20.rea` |
| 16 | `app/libdiscord.sprx` | Prior analysis exists in `docs/notes/2026-12-06-rea-ps5-discord-binary-analysis.md`; snapshot was not saved. Reopen after ShellCore to capture a reusable snapshot. | `rea-snapshots/app-libdiscord-12.20.rea` |
| 17 | `more/libSceNetworkProfiler.sprx` | Pending | `rea-snapshots/more-libSceNetworkProfiler-12.20.rea` |
| 18 | `more/libSceNotificationClient.sprx` | Pending | `rea-snapshots/more-libSceNotificationClient-12.20.rea` |
| 19 | `more/Sce.Vsh.CloudClient.dll.sprx` | Pending | `rea-snapshots/more-CloudClient-12.20.rea` |
| 20 | `more/Sce.Vsh.DiscordAccessor.dll.sprx` | Pending; distinct artifact from item 2 despite the same basename. | `rea-snapshots/more-DiscordAccessor-12.20.rea` |
| 21 | `more/Sce.Vsh.MessagesAccessor.dll.sprx` | Pending | `rea-snapshots/more-MessagesAccessor-12.20.rea` |
| 22 | `more/Sce.Vsh.Np.RifManager.dll.sprx` | Pending | `rea-snapshots/more-RifManager-12.20.rea` |
| 23 | `more/Sce.Vsh.Np.ServiceChecker.dll.sprx` | Pending | `rea-snapshots/more-ServiceChecker-12.20.rea` |
| 24 | `more/Sce.Vsh.Np.ServiceChecker2.dll.sprx` | Pending | `rea-snapshots/more-ServiceChecker2-12.20.rea` |
| 25 | `more/Sce.Vsh.Np.SessionService.dll.sprx` | Pending | `rea-snapshots/more-SessionService-12.20.rea` |
| 26 | `more/Sce.Vsh.PsnUtil.dll.sprx` | Pending | `rea-snapshots/more-PsnUtil-12.20.rea` |
| 27 | `more/Sce.Vsh.ShareServerPostWrapper.dll.sprx` | Pending | `rea-snapshots/more-ShareServerPostWrapper-12.20.rea` |
| 28 | `more/Sce.Vsh.ShellUI.VoiceChat.dll.sprx` | Pending | `rea-snapshots/more-ShellUI-VoiceChat-12.20.rea` |
| 29 | `more/Sce.Vsh.VoiceAndAgent.dll.sprx` | Pending | `rea-snapshots/more-VoiceAndAgent-12.20.rea` |
| 30 | `more/Sce.Vsh.VoiceMsg.VoiceMsgWrapper.dll.sprx` | Pending | `rea-snapshots/more-VoiceMsg-12.20.rea` |

## Analysis sequence after ShellCore
1. Reuse the prior three reports as leads, reopen each of those artifacts and save snapshots; verify hashes before merging old observations with new runs.
2. Analyze the smaller UI and service libraries first: invitation, friend/social dialogs, login/sign-in, partner/session/service-checker utilities.
3. Analyze party/network dependencies: NP Party, Game Intent, profiler, notification client, PSN utilities, cloud/share wrappers.
4. Analyze voice group: VoiceChat, VoiceQoS, ShellUI VoiceChat, VoiceAndAgent, VoiceMsg wrapper.
5. Cross-reference each supported action back to ShellCore and DiscordAccessor. Document route/callback/state contracts only when supported by evidence. Then publish the probe matrix and custom-service integration gates in ROADMAP.md.

## Interpretation boundary
This is a static firmware artifact queue, not a claim that a custom service can replace every PSN endpoint. The immediate milestone remains using the existing Sony/Game Base UI surface with a custom service. Broader PSN-like features are separate, evidence-gated vertical slices. Static strings or functions do not establish server compatibility, authorization, or runtime behavior.
