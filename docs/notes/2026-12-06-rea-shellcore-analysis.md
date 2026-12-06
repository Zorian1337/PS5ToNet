# REA analysis: SceShellCore.elf (12.20)

Date: 2026-12-06
Status: Analysis opened; full string inventory request still pending. This file is a durable checkpoint and will be expanded with REA results if the request completes.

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

REA accepted the file and returned the identity above. A complete `list_strings(detail=summary)` request was started, but has remained pending for about one hour without a provider result or error. The request has not been restarted or duplicated. Inventory count and any function-level conclusions remain unknown at this checkpoint.

The first three artifacts established useful analysis context, documented in [the earlier binary report](2026-12-06-rea-ps5-discord-binary-analysis.md):
- Shell UI/DiscordAccessor carries UI-facing availability, token, gateway, voice, and messaging methods.
- Party Daemon Connect parses voice-chat info, and participant changes become daemon-side events.
- libdiscord handles gateway resume/RTC heartbeat and PlayStation audio initialization.

## Persistence and snapshot limitation

REA's local Ghidra project is ephemeral and must be saved with `close_binary(snapshot_path=...)` before closing. This workspace session is configured with read-only filesystem access, so no local snapshot output has been written. The GitHub research note is the durable checkpoint available so far. Once workspace write access is available, preserve snapshots for this artifact and, if needed, reopen the previous three artifacts and save their snapshots too. Do not claim their prior ephemeral sessions were saved; they were closed without snapshot paths.

## Next update

When REA returns, add the full provider string count/coverage, targeted string families, xrefs, selected function decompilation and confidence/limitations. Prioritize concrete ShellCore UI action → accessor/daemon call → callback/result paths for the custom service, and add a probe matrix for non-secret counters/status/timing. Update ROADMAP.md and docs/PROGRESS.md after the results. Revisit snapshot persistence before closing the active REA session.
