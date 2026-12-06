# Project progress and handoffs

Newest entries first. See docs/WORKFLOW.md for the entry format.

## 2026-12-05 — Custom service architecture research
- Task: Assess how PS5ToNet can provide custom-server messaging and parties when PSN is unavailable.
- Status: Initial research done; protocol and console validation remain open.
- Findings: Recommend an independent homebrew client/service as the primary route; native Game Base integration remains optional and firmware-specific. Full Sony PSN replacement is not the initial project target. Current UDP path is a prototype, not proof of deployed-server compatibility.
- Evidence: docs/notes/2026-12-05-custom-service-architecture.md; reviewed current party hooks, UDP client/protocol, audio path, and main loop; compared Omega architecture/server docs, ps5-discord-ng project notes, and Phony FAQ.
- Checks: Source/document review only. No build, packet capture, live server, or console test.
- Unknowns: Authoritative UDPVoice server revision and deployed behavior; PS5 audio during gameplay; system UI integration per firmware; desired LAN-only vs internet-hosted operation.
- Next: Phase 1 protocol/lifecycle audit and independent service contract/threat model.

## 2026-12-05 — Agent workflow baseline
- Task: Establish shared rules, roadmap-first onboarding, and durable progress recording.
- Status: Done (documentation setup only).
- Changes: Added root agent instructions and contributor workflow; refined roadmap task ordering and explicit status/evidence fields.
- Evidence: Read current roadmap, source tree, and build definition via GitHub. No source code, SDK build, simulator, network, or console validation was performed.
- Unknowns: UDPVoice server compatibility, live protocol behavior, firmware offsets, and console audio behavior remain unverified.
- Next: Start Phase 1 protocol/lifecycle audits in isolated worktrees or conduct read-only investigation first.
