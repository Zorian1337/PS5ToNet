# Project progress and handoffs

Newest entries first. See docs/WORKFLOW.md for the entry format.

## 2026-12-05 — Native flow source map, first pass
- Task: Determine what current PS5ToNet hooks actually integrate with.
- Status: First-pass static source map done; exact runtime contracts remain unknown.
- Findings: party_cave.c and shellui_cave.c target Discord-specific token/accessor/join paths. They force availability/restriction fields, provide a placeholder token, and turn Discord join into a trigger for the custom UDP client. This does not demonstrate replacing native PSN Party or message services. The current repo's own comments say the caves were adapted from ps5-discord-ng.
- Comparison: Pinned ps5-discord-ng main at 0981f25f8b79bdde48e590f76a3e6ecae1afdbd1; its docs describe Discord service integration, not a general PSN backend contract.
- Evidence: docs/notes/2026-12-05-custom-service-architecture.md; read party_unlock.cpp, party_cave.c, shellui_cave.c, main.cpp, udp_client.cpp, and udpvoice_proto.hpp from GitHub.
- Checks: Static source review only; no build, console test, packet capture, or network experiment.
- Next: Map offsets/data structures against pinned reference source; identify user-owned UDPVoice server source; confirm target surface (PSN party/message groups vs Discord Game Base panel).

## 2026-12-05 — Scope corrected: native Sony UI/custom backend
- Task: Refocus research on using PS5's existing Game Base / Party and messaging surfaces with a custom backend.
- Status: Research plan updated; native service compatibility unknown.
- Changes: Rewrote ROADMAP.md and research note for native UI/service substitution. Separate homebrew messaging UI is outside the goal.
- Unknowns: Native request/auth/session contracts, routing points, UDPVoice server suitability, firmware behavior, audio path.

## 2026-12-05 — Agent workflow baseline
- Task: Establish shared rules, roadmap-first onboarding, and durable progress recording.
- Status: Done (documentation setup only).
- Changes: Added root agent instructions and contributor workflow; refined roadmap task ordering and explicit status/evidence fields.
- Evidence: Read current roadmap, source tree, and build definition via GitHub.
