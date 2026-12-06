# Resumable REA workflow for large binaries

## Default analysis method

Use the persistent Ghidra workflow as the default for every native executable in the artifact queue, regardless of file size. It preserves a reusable project, exports strings/procedures/string xrefs/call edges, and writes pseudocode one function at a time. This gives small binaries the same durable, full-function record and prevents large binaries from depending on one long AI/MCP call.

REA's Ghidra-backed `open_binary` session is ephemeral until analysis returns and `close_binary` writes a `.rea` snapshot. A timeout/cancel during initial whole-program analysis may therefore leave only a tiny zero-Evidence checkpoint. The persistent Ghidra project is the recovery layer; use REA for focused, high-value function dossiers and save a `.rea` snapshot when its analysis can complete. A Ghidra project is not itself an REA snapshot.

The included workflow is static only. It does not execute the target, connect to the console, inspect process memory, or access a network service.

## Start one binary in the background

From the repository root in PowerShell:

```powershell
pwsh -NoProfile -ExecutionPolicy Bypass -File .\tools\rea\run-ghidra-checkpoint.ps1
```

Defaults point at the supplied `SceShellCore.elf` and Ghidra 12.1.3 installation. The command returns a PID, SHA-256, output path and log path. The worker runs hidden. Use this same method for smaller binaries; the artifact SHA and complete progress state skip work already finished. Override paths when needed:

```powershell
pwsh -NoProfile -ExecutionPolicy Bypass -File .\tools\rea\run-ghidra-checkpoint.ps1 `
  -BinaryPath 'D:\ghildra\projects\SceDiscord.rep\other\12.20\SceShellCore.elf' `
  -GhidraSupport 'D:\ghildra\ghidra_12.1.3_PUBLIC\support' `
  -Workspace 'F:\tools\PS5ToNet'
```

## Check progress and resume

Progress and log paths are returned at startup. Ghidra's Java user profile is redirected into ignored `rea-work/ghidra-user-profile/`, keeping settings writes inside the workspace. Progress JSON is written atomically after each function; pseudocode is committed per function through temp-file rename. Already complete function files are skipped on rerun. Inventory files are regenerated from the existing Ghidra program. The project directory is keyed by source filename and SHA-256 prefix, and an output marker refuses a mismatched full SHA. A separate `.worker.lock` prevents duplicate workers without colliding with Ghidra's own project lock.

Check status:

```powershell
pwsh -NoProfile -ExecutionPolicy Bypass -File .\tools\rea\run-ghidra-checkpoint.ps1 -Status
Get-Content .\rea-work\logs\SceShellCore.elf-<hash>.log -Tail 40 -Wait
```

To resume, launch the same command again. If the persistent Ghidra project exists, it uses `-process` and the exporter skips complete function files. If Ghidra is still running, wait for it or stop that exact worker PID first; do not launch duplicate workers against the same project. On forced termination, function output already atomically renamed remains valid; inspect the log and project before restarting.

Outputs live under ignored local `rea-work/`:

- `ghidra-projects/<artifact>-<sha-prefix>.gpr` and companion project files
- `<artifact>-<sha-prefix>/export/strings.tsv`
- `procedures.tsv`
- `functions/<address>.c` (one decompilation per file)
- `progress.json`, `failures.jsonl`, and a per-artifact log

The exporter additionally writes `string_xrefs.tsv` (Ghidra references into defined strings, with containing function where resolved) and `calls.tsv` (resolved call references found in function instructions). Unresolved indirect calls/data paths remain unknown.

## Analyze a folder or several binaries concurrently

The batch runner creates one isolated Ghidra project and private Ghidra user profile per unique SHA-256 and schedules a bounded number of projects at once. This is the safe way to parallelize separate files; do not open the same project from two workers.

```powershell
# Analyze every recognized executable under a supplied firmware folder, with two projects in flight.
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\rea\run-ghidra-batch.ps1 `
  -InputDirectory 'D:\ghildra\projects\SceDiscord.rep\other\12.20' `
  -MaxParallel 2

# Or list a selected set.
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\rea\run-ghidra-batch.ps1 `
  -InputPaths @('D:\firmware\SceShellCore.elf','D:\firmware\libSceNpParty.sprx') `
  -MaxParallel 2
```

The command returns a batch manifest path. Check it with:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\rea\run-ghidra-batch.ps1 -Status -ManifestPath 'F:\tools\PS5ToNet\rea-work\batches\<batch-id>.json'
```

Resume a paused batch from the same manifest:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\rea\run-ghidra-batch.ps1 `
  -ResumeManifest 'F:\tools\PS5ToNet\rea-work\batches\<batch-id>.json' -MaxParallel 2
```

Use `-MaxParallel 1` for ShellCore or when memory is limited. Two is a conservative starting point for smaller/medium libraries; increase only after watching memory and elapsed time. The batch manifest records each SHA, project/output path, state, worker PID and retry/resume status. A worker that ends before exporting a checkpoint becomes `resume-ready`; rerun the same manifest to resume it.

## Keep AI/token use low without throwing away evidence

Ghidra can export the whole local inventory/decompilation without sending that bulk text into an AI context. First let the background job run unattended. Use the focused-summary script to create a compact report from stored inventories and xrefs:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\rea\summarize-checkpoint.ps1 `
  -ExportDirectory '.\rea-work\SceShellCore.elf-ce3ce15a6db2\export' `
  -Pattern '(?i)party|message|chat|voice|discord|session|presence|friend|invite|notification|login|server|token'
```

Only inspect the selected functions and small code excerpts needed for the current question. Keep full pseudocode, references and snapshots on disk; do not paste whole function directories into prompts. Ask the agent for compact evidence tables and explicit unknowns. At a new session, read `AGENTS.md`, this workflow, `ROADMAP.md`, and `docs/PROGRESS.md`, then point it to the existing batch manifest/export directory. This preserves evidence while keeping model context and token use focused.

Connect REA MCP in the agent's MCP settings for semantic function dossiers, targeted xrefs, Evidence export, and `.rea` snapshots. Verify the connection with `binary_session` before analysis. The Ghidra runner works independently of REA MCP and does not require an API key.

## Parallel-analysis plugin question

No third-party plug-in is needed to get parallel work. Ghidra's `AutoAnalysisManager` includes a shared analysis thread pool and a “Max Threads” option for analyzers that implement parallel tasks; the official API describes this pool as shared for parallel analyzer work. This does not make every analyzer or decompilation parallel, and it does not guarantee linear speedup. For concurrency across binaries, the batch runner uses separate headless processes and isolated projects. Sources: [Ghidra AutoAnalysisManager](https://github.com/NationalSecurityAgency/ghidra/blob/master/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java), [Headless Analyzer docs](https://github.com/NationalSecurityAgency/ghidra/blob/master/GhidraDocs/GhidraClass/Intermediate/HeadlessAnalyzer.html).

Do not commit the Ghidra project, original firmware, raw memory, or generated pseudocode tree. Commit a concise evidence-led report, hashes, tool version, coverage, notable strings/functions, unresolved questions, and a precise next step. After the long analysis completes, open the same artifact in REA for focused cross-reference/function dossiers and save/reload a non-empty `.rea` snapshot. The Ghidra project/export layer makes future function review resumable; it is not itself an REA snapshot.

## Smaller binaries

For any binary, after the persistent Ghidra exports, use REA for the question-specific semantic layer: verify SHA, search all defined strings, follow selected xrefs, analyze relevant functions, inspect exports with explicit coverage, export Evidence, close with a snapshot path, reopen that snapshot against the same artifact, verify cached overview, and close cleanly. If provider/client deadline expires without an REA result, check `binary_session`; do not repeat unchanged work. Increase `mcp_servers.rea.tool_timeout_sec` with cleanup/response headroom before an operation that exceeded its client deadline.

## Probe work: safe order

1. Finish static maps of Party Daemon, Shell UI, DiscordAccessor and messaging/party support libraries.
2. Harden the existing hook installer before trusting counters: exact firmware allowlist, module identity and expected-byte checks, checked memory-operation results, and explicit per-hook status.
3. Build and validate passive counters on a controlled console; record only aggregate transitions, errors, and coarse timing. Never record tokens, cookies, message contents, participant/account identifiers, audio or raw memory.
4. Map one native action from UI callback through local IPC/daemon and response callback. Define the observed request/response boundary before implementing service routing.
5. Keep runtime probes read-only and bounded. Any future memory mutation needs exact structure/version evidence, a narrow reversible change, guaranteed restoration/readback, isolated account/console and explicit user authorization.

The project's immediate integration target is the existing Sony/Game Base surface with the user's custom backend. Static names and decompiler output are leads, not protocol specifications or proof that a global PSN endpoint can be replaced.


### Current worker observation

ShellCore worker PID `84236` is alive, but its progress remains `launched`, the `.gpr` is still 0 bytes, and no inventories have been exported. Check the per-project worker lock and log timestamp before attempting resume; never start a second worker against the same project.
