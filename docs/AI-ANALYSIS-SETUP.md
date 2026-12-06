# AI-assisted reverse-engineering setup

This is the onboarding path for a new agent or workstation. Read `AGENTS.md`, `ROADMAP.md`, `docs/REA-LARGE-BINARY-WORKFLOW.md`, and `docs/CHAT-MODE-REA.md` before analysis.

## One-time workstation setup

1. Clone the repository into a writable workspace, for example `F:\tools\PS5ToNet`.
2. Install Ghidra from the [official NSA GitHub releases](https://github.com/NationalSecurityAgency/ghidra/releases) and a supported 64-bit JDK for that release. This workspace is configured for Ghidra 12.1.3 at `D:\ghildra\ghidra_12.1.3_PUBLIC\support`.
3. Keep supplied binaries outside Git. `rea-work/` and `rea-snapshots/` are ignored local state; scripts make their output directories as needed.
4. For Codex/ChatGPT agent use, connect the GitHub app for `Zorian1337/PS5ToNet` and the REA MCP server in the application's MCP/plugin settings. Verify GitHub by fetching `ROADMAP.md`; verify REA with `binary_session` and confirm Ghidra is available. Never put MCP credentials, tokens, or private server configuration in the repository. The offline Ghidra workflow does not require an AI API key or REA MCP to extract inventories.

## Quick start

Single binary, background:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\rea\run-ghidra-checkpoint.ps1 `
  -BinaryPath 'D:\ghildra\projects\SceDiscord.rep\other\12.20\SceShellCore.elf'
```

Collection, with bounded parallelism:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\rea\run-ghidra-batch.ps1 `
  -InputDirectory 'D:\ghildra\projects\SceDiscord.rep\other\12.20' `
  -MaxParallel 2
```

The command returns a process ID and durable manifest path. Use `-Status` with that process/output or batch manifest. If work stops before completion, rerun the single-binary command or pass `-ResumeManifest` to the batch runner. Inspect the log before resuming after a failure. Full paths and resume behavior are in `docs/REA-LARGE-BINARY-WORKFLOW.md`.

## Use AI efficiently

- Let Ghidra build inventories and pseudocode in the background. This uses local CPU/disk and consumes no model tokens while it runs.
- Keep the complete local evidence. Do not paste entire string tables, databases, or pseudocode folders into an AI conversation.
- Generate a compact feature-specific report with `tools/rea/summarize-checkpoint.ps1`; narrow its pattern and request only a few relevant pseudocode excerpts.
- Use REA for exact xrefs, complete function dossiers, export coverage, and Evidence links for claims that need deeper interpretation. Save and reload a non-empty `.rea` snapshot when REA analysis completes.
- Handoffs include input SHA, tool versions, inventory counts, important addresses/functions, evidence IDs, confidence, limitations, and the exact next step. The next agent reads roadmap/progress and reuses existing project/output state rather than repeating broad analysis.
- Use separate worktrees/branches for concurrent source changes. Multiple read-only binary jobs are safe only in separate Ghidra projects; never run two workers on one project.
- Ghidra-supported binaries use `run-ghidra-checkpoint.ps1`, which first writes a quick local report then launches Ghidra in the background. Use `-FastOnly` to get only the quick report or `-SkipFastTriage` to measure Ghidra itself. Ghidra uses bounded `-MaxCpu` (default 4 based on current measurements); `-Deep` requests local pseudocode. Deep decompilation automatically uses Ghidra's parallel worker pool for larger jobs and serial work for small jobs; `-DecompileStrategy serial|parallel` is available for controlled comparisons. For collections, `run-ghidra-multiimport.ps1` amortizes Ghidra startup across files while keeping full analyzers enabled. ELF reports include symbols and relocations; other formats get a signature guess and printable strings. Fast triage is not a substitute for call graphs or decompilation. Chat-mode REA MCP workflows and their timeout/snapshot limitations are documented separately.
- The Ghidra runner accepts any file that its installed loader recognizes, independent of suffix. For batch folders, use `-IncludeAllFiles` only on a selected artifact folder; the default extension filter avoids trying unrelated documents. Direct `-InputPaths` accept an explicit extension-free or uncommon-format file.

## Evidence and safety

Static strings and decompiler output are leads, not proof of server routes or runtime behavior. Record unresolved indirect calls as unknown. Do not publish binaries, snapshots, full pseudocode, raw memory, credentials, messages, participant identifiers, or audio. Runtime probes should be passive, bounded, and separately validated on a controlled console; validate hook installation before interpreting telemetry.
