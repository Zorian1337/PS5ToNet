# Project progress and handoffs

Newest entries first. See docs/WORKFLOW.md for the required format.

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
