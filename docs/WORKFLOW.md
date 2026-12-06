# Working efficiently on PS5ToNet

## Required reading
Every human or coding agent starts by reading, in order:
1. `ROADMAP.md` — goal, current facts, priorities, and evidence gaps.
2. `AGENTS.md` — mandatory task and collaboration rules.
3. This file — workflow, state recording, and validation expectations.
4. Relevant source and any decision note before implementation.

## Project map
- `src/party_unlock.*`, `caves/*`: firmware-sensitive party hooks and UI caves.
- `src/udp_client.*`, `src/udpvoice_proto.*`: transport and wire protocol.
- `src/ps5_audio.*`, `src/audio_dsp.*`: console audio and processing.
- `src/config.*`, `src/main.cpp`, `src/log.*`: settings, startup/lifecycle, diagnostics.
- `cmake/*`, `CMakeLists.txt`: cave generation and PS5 payload build.
- `docs/PROGRESS.md`: append/update concise durable task outcomes.
- `docs/decisions/`: accepted architecture choices with context and consequences.

## Parallel task protocol
- Partition work by a named subsystem and assign explicit file ownership.
- Create one branch/worktree per independent implementation. If unavailable, agents investigate independently and return findings; a single integrator edits shared files.
- Before changing an interface used by another workstream, publish the proposed contract and wait for coordination.
- Integrator checks each branch against current main, resolves conflicts deliberately, and runs available checks once on the combined result.
- Keep PRs small, describe scope, evidence, risks, and exact validation. Require human review for firmware-sensitive or protocol behavior.

## Durable progress format
Update `docs/PROGRESS.md` after each meaningful investigation or implementation:
- Date (UTC), task/roadmap phase, owner or agent label.
- Status: planned / in progress / blocked / done.
- Findings or changes, with file paths and links/commit IDs where possible.
- Evidence: exact command, test, source citation, or console setup and result.
- Unknowns and risks; never turn inference into fact.
- Next action and a clear handoff.

Keep the newest entry at the top. Summarize old entries monthly rather than letting the file grow without bound. Long analysis belongs in a focused note under `docs/notes/`; progress log links to it.

## Validation ladder
Use the cheapest relevant checks first: diff/status review, host unit or protocol simulation, build with the actual PS5 Payload SDK, then controlled console/server verification. State which rung was reached. Host success does not prove PS5 behavior. Do not add test infrastructure unrelated to the task.

## Roadmap hygiene
Roadmap items must have an owner label when active, a measurable completion condition, and evidence link when complete. Keep phases ordered by dependency. Add newly discovered work under the right phase; do not silently replace the project goal or scope.
