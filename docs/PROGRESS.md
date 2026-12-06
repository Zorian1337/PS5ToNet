# Project progress and handoffs

Newest entries first. See docs/WORKFLOW.md for the entry format.

## 2026-12-05 — Scope corrected: native Sony UI/custom backend
- Task: Refocus research on using PS5's existing Game Base / Party and messaging surfaces with a custom backend.
- Status: Research plan updated; native service compatibility unknown.
- Findings: Current hooks target firmware-specific Party Daemon/Shell UI paths with Discord-oriented symbols and synthetic token context. Existing UDPVoice protocol is not evidence of compatibility with Sony native service calls. Need a callback/data-flow map and a controlled local vertical slice before claiming the approach works.
- Changes: Rewrote ROADMAP.md for native UI/server substitution; replaced the prior architecture note with native-flow research tasks. Standalone homebrew messaging is explicitly outside goal.
- Evidence: docs/notes/2026-12-05-custom-service-architecture.md; reviewed current party_unlock.cpp, udp_client.cpp, udpvoice_proto.hpp, ps5_audio.cpp and main.cpp; public ps5-discord-ng documentation describes Discord-specific native UI hooks, not a general PSN backend interface.
- Checks: Source and public-document review only; no SDK build, packet capture, controlled endpoint test, production service interaction, or console test.
- Unknowns: Target feature surface (PSN Game Base vs Discord panel vs both), native request/auth/session contracts, routing points, UDPVoice server suitability, firmware behavior, audio path.
- Next: Read caves/party_cave.c and caves/shellui_cave.c end-to-end; produce callback/data-flow map and compare hooks against pinned ps5-discord-ng source.

## 2026-12-05 — Custom service architecture research (superseded scope)
- Initial research recommended an independent homebrew client; user clarified that this is not the product goal. See the newer entry and corrected roadmap.

## 2026-12-05 — Agent workflow baseline
- Task: Establish shared rules, roadmap-first onboarding, and durable progress recording.
- Status: Done (documentation setup only).
- Changes: Added root agent instructions and contributor workflow; refined roadmap task ordering and explicit status/evidence fields.
- Evidence: Read current roadmap, source tree, and build definition via GitHub. No source code, SDK build, simulator, network, or console validation was performed.
- Unknowns: UDPVoice server compatibility, live protocol behavior, firmware offsets, and console audio behavior remain unverified.
- Next: Start research in isolated worktrees or conduct read-only investigation first.
