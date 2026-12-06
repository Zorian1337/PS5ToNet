# Resumable REA workflow for large binaries

## Default analysis method

Use the persistent Ghidra workflow as the default for every Ghidra-supported native executable in the artifact queue, regardless of vendor or file size. The first pass saves a persistent project and exports strings, procedures, and string xrefs; this gives the team an early, durable inventory before the optional deep pass scans call edges and decompiles every local function. This avoids making a complete serial pseudocode corpus a prerequisite for the first useful checkpoint.

Ghidra auto-analysis is still the expensive phase. The runner exposes `-MaxCpu` and passes Ghidra's documented `-max-cpu` setting (default 8) so analyzers that support parallel work can use bounded cores. This can improve throughput but does not make serial analyzers parallel or guarantee a fixed speedup. Separate binaries can also run as isolated headless projects through the bounded batch scheduler. Do not run two workers against one project.

For ELF64 files without section headers, run `tools/rea/fast_elf_triage.py` before Ghidra. It reads program headers, dynamic symbols, relocations, ASCII/UTF-16LE strings and maps file offsets to load-segment virtual addresses. It produces a small summary plus ignored local TSVs quickly. This is an ELF accelerator; the Ghidra workflow remains the general native-binary path.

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
  -Workspace 'F:\tools\PS5ToNet' -MaxCpu 8
```

The default run stops after the durable inventory checkpoint (`inventory-complete`). Resume the same SHA-keyed project with `-Deep` when you need every function decompiled; completed pseudocode files are skipped:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\rea\run-ghidra-checkpoint.ps1 `
  -BinaryPath 'D:\ghildra\projects\SceDiscord.rep\other\12.20\SceShellCore.elf' `
  -Workspace 'F:\tools\PS5ToNet' -MaxCpu 8 -Deep
```

Fast ELF-only triage, independent of Ghidra auto-analysis:

```powershell
python .\tools\rea\fast_elf_triage.py `
  'D:\ghildra\projects\SceDiscord.rep\other\12.20\SceShellCore.elf' `
  --out '.\rea-work\SceShellCore-fast-triage'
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

The batch runner creates one isolated Ghidra project and private Ghidra user profile per unique SHA-256 and schedules a bounded number of projects at once. It defaults to inventory mode with `-MaxCpu 8` per worker; use `-Deep` for exhaustive decompilation. Direct `-InputPaths` accept any extension supported by the installed Ghidra loader. For a carefully selected directory containing raw or uncommon binary suffixes, `-IncludeAllFiles` passes every file to Ghidra's format detector; unsupported files are reported for attention. This is the safe way to parallelize separate files; do not open the same project from two workers.

```powershell
# Analyze every recognized executable under a supplied firmware folder, with two projects in flight.
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\rea\run-ghidra-batch.ps1 `
  -InputDirectory 'D:\ghildra\projects\SceDiscord.rep\other\12.20' `
  -MaxParallel 2 -MaxCpu 8

# Or list a selected set.
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\rea\run-ghidra-batch.ps1 `
  -InputPaths @('D:\firmware\SceShellCore.elf','D:\firmware\libSceNpParty.sprx') `
  -MaxParallel 2 -MaxCpu 8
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

## Verified small-file benchmark (2026-12-06)

The earlier ShellCore worker was stopped by user instruction; ShellCore full analysis remains undone. The 34 MB static triage report is separate and does not use Ghidra's decompiler.

Ghidra 12.1.3 was verified on `build/caves/party_cave.elf` (18,744 bytes; SHA-256 `111351bdcf077d3861cfceadc150659a9e8d182070760f8cacf7bcc3850e9bb6`): import/analyze/save 21–23 s; saved-project inventory 23.9 s; deep pass 21.7 s; 4 procedures, 4 pseudocode files, 0 failures. This is a tiny-file baseline, not proof of faster large-binary analysis.

Fixes confirmed in the successful run: normalized absolute workspace, .NET-compatible stream hashing, successful-import marker, `-process` uses the imported program basename, valid Java script metadata placement, and atomic output/checkpoints. Deep mode now uses Ghidra's supported `ParallelDecompiler` for larger function sets and serial processing for small sets; see the measured large-file comparison in `docs/REA-MULTIIMPORT-PERFORMANCE.md`. The `-MaxCpu` setting bounds analysis and decompiler workers. Function output is byte-identical in the measured 3,381-function serial/parallel comparison.

Earlier unsuccessful attempts included stale `.rep` data, script import/compile errors and wrong process target; their generated logs remain local and ignored. Never infer success from launcher exit alone: require `progress.json` terminal state and expected TSV/function files.

## Stock Ghidra comparison (2026-12-06)

On the same host and Ghidra 12.1.3, `party_cave.elf` (18,744 bytes, SHA-256 `111351bdcf077d3861cfceadc150659a9e8d182070760f8cacf7bcc3850e9bb6`), with `-max-cpu 4`:

- Stock headless import/analysis without an exporter: 19.24 seconds.
- Modified cold import plus inventory: 23.32 seconds; repeated clean run 23.60 seconds. It produced the inventory for 4 procedures and string/xref tables.
- Modified resumed deep decompilation: 23.59 seconds; 4/4 pseudocode functions, zero failures.

The modified load/inventory path is ~21% slower than stock import on this tiny binary because it performs more work. Full inventory plus decompilation is ~46.9 seconds including cold import. This is not an apples-to-apples speed win: stock run did not emit those outputs. Current proven benefit is persistent resumability and unattended evidence export; speedup is unproven. Run folders/logs stay in ignored `rea-work/speed-compare/`.

A clean test also verified the runner now handles Ghidra's mixed UTF-8/UTF-16 Windows log and automatically writes the successful-import marker.

## Fast-first analysis mode

The runner now produces a lightweight, local triage report before launching Ghidra. This reduces time to first useful evidence; it does not make Ghidra's full decompilation complete faster.

```powershell
# Fast triage, then launch full Ghidra in the background
.\tools\rea\run-ghidra-checkpoint.ps1 -BinaryPath .\firmware\module.elf

# Return a quick report and do not start Ghidra
.\tools\rea\run-ghidra-checkpoint.ps1 -BinaryPath .\firmware\module.elf -FastOnly

# Skip the fast pass when comparing Ghidra itself
.\tools\rea\run-ghidra-checkpoint.ps1 -BinaryPath .\firmware\module.elf -SkipFastTriage
```

Reports appear at `<artifact>-<sha>/export/fast-triage/summary.json` and `strings.tsv`. ELF reports also include sections, load segments, symbols, relocations, and keyword candidates. PE, Mach-O, WebAssembly, archives, and unknown/raw inputs receive a quick signature guess plus ASCII/UTF-16LE runs. Generic strings can be false positives. None of these quick reports contain control flow or pseudocode.

On the local test host (Ghidra 12.1.3), stock Ghidra import/analysis took 19.24 s for an 18.7 KB ELF and 89.18 s for a 1.45 MB ELF at max CPU 4. Fast ELF triage took 0.245 s and 0.432 s respectively. The 1.45 MB ELF triage found 6,057 symbols, 3,479 relocations and 11,400 strings. This is a 78x/206x reduction in time to those limited outputs, not a full analysis speedup. Max CPU 16 took 95.30 s on the 1.45 MB file, so the runner defaults to 4 CPUs pending broader benchmarking.

A new 18.8 KB ELF object run returned and started background Ghidra in 0.654 s, with triage measured at 0.26 s; its persistent Ghidra inventory later completed with 4 functions and zero failures. The 34 MB ShellCore fast triage previously took about 4 s. See `docs/PROGRESS.md` for all comparison caveats and exact hashes.

Large-file confirmation: on the supplied 34,093,492-byte ShellCore ELF, integrated `-FastOnly` returned in 2.541 seconds (2.155 seconds parser stage), with 2,577 symbols, 43,420 relocations, 243,670 string runs, and 8,010 keyword candidates. It does not perform decompilation; the previously stopped full Ghidra run remains stopped.

## Updated full-analysis comparison and batch throughput

Full per-binary Ghidra speedup is not established. On the 1.45 MB ELF, stock import+analysis at 4 CPUs measured 89.18 s cold and 74.04 s on a warm repeat. Modified import+inventory took 79.24 s, including 0.491 s for fast triage, and exported 3,381 procedures. The modified run is within stock variability and about 7% slower than warm stock. On the 18.7 KB ELF, modified import+inventory (23.32 s) was 21% slower than stock Ghidra import+analysis (19.24 s), while exporting additional tables.

Across two small ELFs, bounded batch `MaxParallel 2` completed both inventories in 65.69 s, versus 75.72 s with `MaxParallel 1` (13.2% more throughput in one run). Both outputs reached inventory-complete. The batch manifest initialization and completion-state handling were fixed during this measurement. Continue using bounded concurrency and measure on the analysis host.

Fast triage is the measured speed improvement to first evidence: 0.245 s for the small ELF, 0.432 s for the 1.45 MB ELF, 0.569 s for a 360 KB PE, and 2.541 s end-to-end for 34 MB ShellCore. It returns format/strings and, for ELF, symbols/relocations, but no call graph or pseudocode. The full Ghidra speed objective remains active; do not describe these triage timings as full-analysis speedups.
