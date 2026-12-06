# Project progress and handoffs

Newest entries first. See docs/WORKFLOW.md for the required format.

## 2026-12-05 — Next-change brainstorm and parallel ownership plan
- Task: Brainstorm concrete modifications that move PS5ToNet toward a custom service behind the existing Discord/Game Base UI, with multiple agents working concurrently.
- Status: Brainstorm documented; P0 action map is next.
- Findings: Current code only unlocks Discord-oriented UI/token paths, turns one Discord join callback into a boolean trigger, then starts a custom UDP prototype. It has no leave/invite/message event path or UI state response. Transport marks connected before server acknowledgement, sends handshake messages without sequencing, and only handles ping/voice inbound.
- Changes: Added docs/notes/2026-12-05-next-changes-brainstorm.md; rewrote ROADMAP.md with staged gates and explicit file ownership for parallel lanes.
- Parallel review: Three read-only agent lanes covered hook/data flow, pinned ps5-discord-ng comparison, and client/protocol. No files changed by those agents.
- Checks: Static source review and GitHub documentation writes only; no build, simulator, packet capture, network test, or console test.
- Next: P0 map each UI action through hook/downstream Discord operation to required custom endpoint; identify/pin the user-owned UDPVoice server source. Keep parallel implementation read-only until event/protocol contracts are frozen.

## 2026-12-05 — Goal clarified: custom Discord/Game Base integration
- Retain the existing PS5 Discord/Game Base panel and native party controls while routing messaging/party operations to our own backend; separate homebrew UI is out of scope.
- Technical feasibility and backend contract remain unknown; see the roadmap and research note.

## 2026-12-05 — Agent workflow baseline
- Added roadmap-first agent instructions, contributor workflow, progress log, and decision-record format.
