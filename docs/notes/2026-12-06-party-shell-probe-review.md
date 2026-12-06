# Party Daemon and Shell UI probe review

Date: 2026-12-06
Status: Static source review complete; no implementation or console validation in this pass.

## Objective

Identify high-value probes around Party Daemon and Shell UI that will help map the existing Sony/Game Base interaction to a future custom service. Keep the existing native UI as the target integration surface. This review records source facts separately from recommendations and unverified hypotheses.

## Current project observations

### Party Daemon

Current cave counters cover JoinRequest::Start, UserManager::GetUserContext, GetDiscordAccessTokenJob::Run, and DiscordDaemonCore::Join. Existing polling reports aggregate counter changes. The join-start hook reads request state/ID/user ID, changes request state, and invokes the CSUS response callback; the user ID is not suitable for logs. The user-context hook calls the original and supplies a dummy context on failure. The token-job hook writes configured placeholder token fields. Discord join sets a one-bit party flag and returns success.

The existing one-bit party flag can lose short transitions when polled. Treat it as a current-state hint, not a complete event history. The cave's counter fields are known offsets, but their runtime validity still needs controlled-console validation.

### Shell UI / DiscordAccessor

Current counters cover IsSignedIn, CheckAvailability, GetAvailabilityInfo, and GetDiscordAccessToken. Availability hooks write accessor fields; GetAvailabilityInfo calls the original trampoline; maybe_autostart may invoke the state callback when the accessor status at +0x1a0 equals -1. The token hook constructs placeholder strings and writes result/date fields. Accessor pointers and object fields are firmware-sensitive and must not be logged or newly inspected without verified layouts.

The pinned upstream reference also contains a Discord send-text hook in MsgApi.sceMsgSendTextMessageDiscord, plus counters and redacted IDENTIFY handling. This is useful evidence that upstream observes an outgoing Discord gateway path. It does not establish that the hook works on this repository's supported firmware or that it is a safe or compatible route to a custom service. Do not port upstream message rewrite/raw-mode behavior as passive telemetry. Reference: [pinned Shell UI cave](https://github.com/geodox/ps5-discord-ng/blob/0981f25f8b79bdde48e590f76a3e6ecae1afdbd1/caves/shellui_cave.c).

## Probe matrix

| Path | Existing observation | Recommended next measurement | Data to exclude | Confidence / prerequisite |
|---|---|---|---|---|
| Hook installer, both processes | Final “hooked” log and occasional cave/prologue diagnostics | Per-hook attempted/succeeded result; mprotect, copyin/copyout, cave-init and trampoline status; module identity and exact firmware selection | Raw target addresses, whole process memory, unbounded prologue dumps | High value; first fix unsupported-firmware fallback and unchecked memory-operation results before trusting counters |
| Party join start | Invocation count | Bounded counts for null request, state guard skipped, callback path selected; event sequence and monotonic time | Request ID, user ID, request contents | Static code path known; add only after installer integrity checks |
| User context | Invocation count | Original call success/failure and dummy-context fallback counts | User ID, context pointer/content | Static behavior known; return categories can be counted without exposing values |
| Token job | Invocation count | Null-job and completion/error-stage counts if each stage can be observed without changing behavior | Token bytes/type, user ID, job memory | Existing hook writes placeholders; avoid logging token data or adding risky reads |
| Discord join / party state | Join count; polled one-bit flag | Current flag transitions and bounded event sequence; later map leave/reset path | Core pointer, arbitrary object fields | Counter is useful; polling may miss transitions and reset ownership must be understood |
| Shell UI availability | Four call counters | Null-self count; GetAvailabilityInfo trampoline null/non-null result count; keep-alive aggregate count; autostart condition/trigger counts | Accessor pointer and object contents | Hook sites known in source; accessor fields/layouts remain firmware-specific |
| Shell UI token | Request count | Null-self and bounded construction-stage outcome counts | Token strings, managed objects, token request contents | Existing placeholder token behavior; do not instrument auth values |
| Potential send-text path | Not present in current PS5ToNet hook set | First statically map module, caller, signature, firmware offsets and prologue; only later consider call count, bounded length bucket, return category, strict opcode category | Message body, IDENTIFY payload, tokens/auth, user/peer IDs, raw buffers | Upstream reference evidence only; no current-firmware compatibility claim |
| End-to-end lifecycle | Separate aggregate counters and UDP totals | Shared monotonic sequence/time across known hooks, backend connect/disconnect, worker start/stop, audio start/stop | Payload, PCM, account data | Requires a small event contract owned by integrator before changing cave layouts |

## Recommended order

1. **Make hook installation trustworthy.** Fail closed on unsupported firmware instead of falling back to 13.20 offsets. Check every protection, cave initialization, trampoline, and detour operation. Report status per hook and module, without exposing unnecessary addresses. The current installer ignores several return values and assumes a 12-byte prologue boundary; do not interpret counter silence as proof that an operation was absent until these checks exist.
2. **Validate the current counters on a controlled console.** Confirm each known cave counter can be read and changes on a deliberate UI action. Record firmware, module, action, and sanitized result. Do not add new hook targets yet.
3. **Add passive decision/outcome counts to known hooks.** Start with null arguments, state-guard outcomes, original trampoline result category, autostart trigger count, and keep-alive count. Do not read unknown object fields to make these counters.
4. **Correlate lifecycle.** Define an event sequence and coarse monotonic timestamp at the integrator boundary, then correlate Shell UI, Party Daemon, UDP backend, worker, and audio lifecycle. Use bounded logs and rotation before longer captures.
5. **Research send-text separately.** Static map first; verify exact module, firmware, signature, caller, and prologue. Consider a passive, strictly bounded metadata probe only after review. The reference implementation's rewriting behavior is not a probe template.
6. **Only after evidence, map service semantics.** For each native action, document request trigger, response/state consumed by the UI, failure path, firmware, confidence, and unknowns. This is what will inform a custom-service contract.

## Parallel ownership and handoff

- Research note, source comparisons, and roadmap/progress: read-only research lane.
- Installer integrity and per-hook status: src/party_unlock.cpp/.hpp, one owner.
- Cave counters/layouts and their C++ readers: coordinated single change across caves/party_cave.c or caves/shellui_cave.c, generated embeds, and src/party_unlock.cpp/.hpp.
- Shared event contract/logger and src/main.cpp: integrator-owned until interfaces are agreed.
- Potential send-text hook: static research first; no runtime hook until exact firmware evidence and ownership review.

All agents should read [ROADMAP.md](../../ROADMAP.md), [AGENTS.md](../../AGENTS.md), and [WORKFLOW.md](../WORKFLOW.md) before work, then append meaningful evidence and handoffs to [PROGRESS.md](../PROGRESS.md).

## Validation and limits

This was a static read-only review of current PS5ToNet Party Daemon/Shell UI sources and the pinned upstream Shell UI cave. No code was changed, no SDK build was run, and no console was accessed. The observations describe source behavior, not validated runtime behavior. Exact firmware offsets, object layouts, hook integrity, and service/UI response contracts remain open.
