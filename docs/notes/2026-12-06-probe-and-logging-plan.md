# Probe and logging plan for custom-service research

Date: 2026-12-06
Status: Passive baseline instrumentation added; no console validation yet.

## Purpose
Collect enough observable evidence to map the existing Discord/Game Base integration and eventually connect its native UI actions to our own service. Longer term, the user's ambition is a broader PSN-like online service; the first milestone remains the existing Discord/Game Base panel, followed by measured expansion feature by feature.

## Instrumentation added in this pass
### Party Daemon hook path
The existing party cave already increments counters for JoinRequest::Start, GetUserContext, GetDiscordAccessTokenJob::Run, and DiscordDaemonCore::Join. PartyUnlock now polls all four known counter fields and emits a line only when values change. It does not copy or log token bytes, user IDs, object contents, or message data.

### Shell UI / DiscordAccessor path
PartyUnlock now retains the existing Shell UI PID and cave address and polls the cave's existing counters for IsSignedIn, CheckAvailability, GetAvailabilityInfo, and GetDiscordAccessToken. It logs count changes only. The polling uses mdbg_copyout of the counter fields; it does not add detours or write additional target-process fields.

### UDP transport path
UdpClient now tracks transmitted/received datagram counts and bytes, send failures, short datagrams, bad magic, and voice packet counts. It logs control packet type/action/length and send/receive outcomes, plus a summary at disconnect. It does not log packet payloads, audio samples, peer IDs, nicknames, or token-like values.

## Existing write behavior and limits
This pass adds observation only; it does not add memory mutation or restore probes. The existing payload already injects caves and patches function prologues as part of its prior behavior. Those writes have not been made more extensive here. New experiments that temporarily change live Sony/Discord object fields would need a separately reviewed target, exact structure/firmware evidence, a controlled test setup, pre/post snapshots of only the relevant non-secret field, guaranteed restore on all paths, and reboot recovery. Do not run arbitrary write/restore probes or probe auth/token contents.

## Remaining probe paths to add, in order
1. Hook-install diagnostics: per-hook attempted/succeeded flags, copyin/mprotect status, target prologue hash/bytes and firmware/module identity. Treat this as integrity/compatibility telemetry; do not dump whole process memory.
2. Lifecycle: join detection, backend connect result, leave/disconnect/reconnect and worker start/stop. Preserve event ordering and avoid one-bit event loss; design after the current event contract is mapped.
3. Audio: start/stop result, frame counts, callback errors, underrun/overrun counts and coarse timing histograms. Never log PCM or audio payload.
4. Native service action map: discover which panel actions call which existing hooks/Discord operations and what UI state is expected. Add new observation hooks only after each target and layout is verified per firmware.
5. Custom endpoint correlation: per-session random trace ID and request/action IDs; redact auth fields and user content; align client/server timestamps. Keep logs local and bounded/rotated before long captures.

## Safety/evidence rules for probes
- Prefer counters/status/timing at already-installed hooks and our own transport boundary.
- Do not dump arbitrary memory, credentials, bearer tokens, cookies, message bodies, or voice data.
- Do not insert speculative new hooks or patch unknown call sites to “see what happens.” Map first, verify firmware/module/prologue, then isolate.
- No temporary memory writes in this baseline. If a future experiment genuinely requires a reversible field change, scope it to one known field in a controlled test, snapshot the original value, use a guard/canary, restore even on failure, verify restoration, and document reboot recovery before running it.
- Keep separate agent lanes and file ownership. Cave context layouts and their C++ writers are a single coordinated change.
- Update ROADMAP.md and PROGRESS.md after every probe design/run with target, firmware, evidence, redactions, and outcome.

## Current validation
Static GitHub edits only. No SDK build or console run. The new counters/logging must be compiled and reviewed before use. Runtime hook offsets and cave layouts are not revalidated by this change.
