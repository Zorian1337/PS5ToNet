# Project progress and handoffs

Newest entries first. See docs/WORKFLOW.md for the required format.

## 2026-12-06 — ShellCore REA analysis checkpoint
- Task: String-first REA analysis of the supplied 12.20 SceShellCore.elf, using the prior DiscordAccessor/Party Daemon/libdiscord maps to prioritize cross-references and console probe locations.
- Status: REA opened the x86-64 ELF and accepted the complete string-inventory request. The request has remained pending for about one hour with no provider error or partial result; no inventory count or ShellCore function findings are available yet.
- Artifact: SHA-256 ce3ce15a6db21f055e5314b65b97db8d7c42fd844b91732f7234cf992338c1af. Read-only analysis; no target bytes changed.
- Checkpoint: docs/notes/2026-12-06-rea-shellcore-analysis.md records scope, identity, prior-file context, persistence limitation, and next steps. ROADMAP.md links the checkpoint and marks ShellCore analysis as pending.
- Persistence: REA local analysis databases are ephemeral. The workspace is read-only, so no local analysis snapshot was written. Earlier three REA sessions were closed without snapshot_path and cannot be claimed as saved; report that limitation explicitly.
- Next: Continue waiting on the existing inventory call. If it returns, extract targeted panel/Discord/IPC strings, follow xrefs into relevant functions, append concrete probe candidates, update the checkpoint, roadmap, and progress. If it remains stuck or fails, record the provider/host error and recover with a supported analysis route without repeating an unchanged timed-out request.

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
