# Project progress and handoffs

Newest entries first. See docs/WORKFLOW.md for the entry format.

## 2026-12-05 — Goal clarified: custom Discord/Game Base integration
- Task: State the user-confirmed product target precisely in the repository.
- Status: Done; technical feasibility and backend contract remain open.
- Goal: Retain the existing PS5 Discord/Game Base panel and native party controls while replacing the Discord service connection with our own messaging/party backend. A separate homebrew messaging UI is out of scope.
- Changes: Rewrote ROADMAP.md to make the Discord/Game Base custom integration the explicit goal and adjust phases around hooks, backend contract, controlled vertical slice, messaging/parties, and firmware coverage. Reframed the research note around this target.
- Evidence: Current hooks already enter the Discord/Game Base flow and turn DiscordDaemonCore::Join into a custom UDP client trigger. See research note and pinned comparison at ps5-discord-ng commit 0981f25f8b79bdde48e590f76a3e6ecae1afdbd1.
- Checks: GitHub file updates verified; no build or console test.
- Next: Build a UI-action → hook → downstream Discord operation → custom endpoint mapping table by comparing current caves to pinned reference source.

## 2026-12-05 — Native flow source map, first pass
- Static source review found Discord-specific token/accessor/join paths and placeholder state handling; no native PSN backend contract has yet been demonstrated.
- Evidence: docs/notes/2026-12-05-custom-service-architecture.md. No build, console test, packet capture, or network experiment.

## 2026-12-05 — Agent workflow baseline
- Added roadmap-first agent instructions, contributor workflow, progress log, and decision-record format.
