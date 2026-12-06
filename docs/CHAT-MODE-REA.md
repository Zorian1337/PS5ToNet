# REA workflow from chat mode

This is the MCP/ChatGPT workflow for a new chat or agent. It is designed to use the same local artifact and durable Ghidra outputs while keeping model context small. Read `AGENTS.md`, `ROADMAP.md`, and `docs/REA-LARGE-BINARY-WORKFLOW.md` first.

## Before opening a target

1. Check the existing `rea-work/<artifact>-<sha-prefix>/` output, progress JSON, log, and `rea-snapshots/` manifest. Do not create a duplicate session or repeat a completed inventory.
2. Confirm REA with `binary_session`. REA may run on Linux even when the user's workstation is Windows; use the REA host's absolute artifact path (for example `/mnt/d/...`), not `D:\...`. Verify the SHA-256 returned by `open_binary` matches the roadmap.
3. Use the persistent local Ghidra runner for broad inventory/decompilation. The REA MCP Ghidra session is ephemeral until `close_binary` writes a profile-matched `.rea` snapshot; it requires completed auto-analysis before its inventories are available. Opening is not analysis completion.

## Low-token MCP analysis

- Prefer focused `search_strings`, `list_strings`, `list_procedures`, `xrefs`, and `analyze_function` requests, one evidence question at a time. Use summary/detail options first; fetch complete function dossiers only for relevant addresses.
- Keep full inventories and pseudocode in ignored local outputs. Feed the model a focused summary and the small number of referenced functions, not the entire binary corpus.
- Preserve each returned Evidence ID, artifact hash, provider/version, analysis profile, coverage, and limitations in a compact note. Distinguish observed facts from hypotheses.
- When useful analysis is complete and no metadata edits were made, close with an absolute `.rea` path under `rea-snapshots/`. Reload only against the same artifact SHA, Ghidra provider/version, and canonical analysis profile. Reopening an exact matching snapshot is the fast reuse path; never count a 0-Evidence snapshot as saved analysis.
- Export an evidence bundle before closing when the complete inline evidence is needed locally. Confirm its destination is on the shared workspace, then write a redacted note/manifest to GitHub. Do not publish credentials, raw console memory, account identifiers, message contents, audio, or whole pseudocode corpora.

## Chat-mode limitations and recovery

- The MCP catalog does not expose the headless runner's `-max-cpu` control. For large-file throughput, run the repository's persistent Ghidra workflow with bounded `-MaxCpu` and `-MaxParallel`; use REA MCP afterward for exact semantic dossiers and snapshot lifecycle.
- REA Ghidra performs whole-program default auto-analysis before serving its binary inventories. A slow request or client cancellation is not proof that the server-side analysis stopped. Check `binary_session`; do not issue a second `open_binary` for the same target. Use the local persistent project/fast triage for immediate progress, then return to REA after durable inventory exists.
- Never work around a timeout by repeating the same request or starting parallel analyses of the same project. Follow REA's returned remediation; preserve any partial Evidence and report missing analysis rather than claiming completion.

## Local helper

For ELF64 (including sectionless images), run `tools/rea/fast_elf_triage.py` first. It produces an offline, token-free local summary of program headers, dynamic symbols/relocations, and strings with file offsets and mapped addresses. It is a triage aid, not a substitute for REA/Ghidra control-flow and function analysis.

