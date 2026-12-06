# REA analysis: SceShellCore.elf (12.20)

Date: 2026-12-06
Status: Analysis opened; complete string inventory is still pending. A reusable snapshot path is configured; its first checkpoint had metadata only and must be overwritten after evidence is collected.

## Artifact identity

- User path: `D:/ghildra/projects/SceDiscord.rep/other/12.20/SceShellCore.elf`
- REA path: `/mnt/d/ghildra/projects/SceDiscord.rep/other/12.20/SceShellCore.elf`
- Format / architecture: ELF / x86-64
- SHA-256: `ce3ce15a6db21f055e5314b65b97db8d7c42fd844b91732f7234cf992338c1af`
- Selected provider: Ghidra 12.1.3
- Read-only: no target bytes changed.

## Analysis plan

The request is string-first, followed by cross-reference/function analysis using the earlier 12.20 artifacts as vocabulary and comparison context:

1. Shell UI action names, Game Base/Discord panel and feature-availability strings.
2. Managed DiscordAccessor boundary names found previously: availability/sign-in, token request, `JoinVoiceChat`, `ParseVoiceStateUpdate`, send-text, message accessors, gateway connect/identify/resume/heartbeat.
3. Party Daemon boundary names found previously: voice-chat-info parse/Connect, participant join/leave dispatch, user mapping, resource/client lifecycle.
4. IPC/service names and response/event paths that connect ShellCore UI actions to DiscordAccessor and Party Daemon.
5. Follow string references into functions; distinguish actual functions from metadata/log strings, and record unresolved mappings as unknown.
6. Turn only exact verified paths into later console probe candidates. Do not use string addresses as runtime hook offsets.

## Request status

REA accepted the file and returned the identity above. The first `list_strings(detail=summary)` request ran for about 90 minutes without returning a result. Closing the analysis saved only an empty evidence checkpoint and stopped that request. REA reopened the target and a second full inventory call later completed from the client without a result; `get_evidence_bundle(detail=summary)` still reports zero records. REA session status reports the ShellCore target remains open and cleanup_pending=false. A narrower literal `search_strings("Discord")` request then timed out at the REA client deadline of 3,600 seconds, without returning Evidence. A subsequent binary_session check reports Ghidra 12.1.3, ShellCore open, cleanup_pending=false; this does not establish whether timed-out provider work stopped. The evidence bundle still contains zero records. Do not retry the same call or close the target until status is clarified and the client timeout is increased. No inventory count or ShellCore function findings are available yet.

The first three artifacts established useful analysis context, documented in [the earlier binary report](2026-12-06-rea-ps5-discord-binary-analysis.md):
- Shell UI/DiscordAccessor carries UI-facing availability, token, gateway, voice, and messaging methods.
- Party Daemon Connect parses voice-chat info, and participant changes become daemon-side events.
- libdiscord handles gateway resume/RTC heartbeat and PlayStation audio initialization.

## Snapshot workflow and status

REA snapshots are written by `close_binary(snapshot_path=...)`; they can be loaded later by passing the same `snapshot_path` to `open_binary`. The source artifact digest, provider, and analysis profile must match. A snapshot is useful only if the analysis Evidence has completed and been retained before closing.

- A writable local output folder was created with the normal approval flow: `F:\tools\PS5ToNet\rea-snapshots\`.
- First checkpoint: `F:\tools\PS5ToNet\rea-snapshots\SceShellCore-12.20.rea`, 2,002 bytes, zero evidence records. It saved artifact/session metadata but not strings or function analysis.
- REA reopened the same artifact with that snapshot and confirmed the artifact SHA-256. A new full string inventory is running.
- After string/function Evidence is available, close with `overwrite: true` and the same snapshot path. Verify `evidence_records > 0`, then test reload with `open_binary(path, snapshot_path)`.
- The earlier three artifact sessions were closed without snapshots. Their old ephemeral analysis cannot be retroactively saved; they must be reopened and reanalyzed if reusable REA snapshots are required.

Codex desktop official permission docs describe the permissions control beneath the composer. Select **Ask for approval** for workspace write with approval outside the boundary, or a custom profile with `sandbox_mode = "workspace-write"` and `approval_policy = "on-request"`. Avoid **Full access** for this task. If the control is hidden/locked, organization policy or the current managed profile may control it. [Official permissions and sandbox guide](https://learn.chatgpt.com/docs/sandboxing?surface=app).

## Next update

When REA returns, add the full provider string count/coverage, targeted string families, xrefs, selected function decompilation and confidence/limitations. Prioritize concrete ShellCore UI action → accessor/daemon call → callback/result paths for the custom service, and add a probe matrix for non-secret counters/status/timing. Update the snapshot with the completed Evidence and update ROADMAP.md and docs/PROGRESS.md.
\n## Priority update\n\nThe latest user instruction puts the smaller supplied artifacts first. The active empty ShellCore session was closed after checking status; its metadata-only snapshot was left incomplete. Follow the size-ordered queue in [the artifact work list](2026-12-06-rea-artifact-work-queue.md), then resume ShellCore after increasing the REA client timeout above 3,600 seconds.\n