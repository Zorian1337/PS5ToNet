# Full-analysis multi-import performance

## Optimization

`tools/rea/run-ghidra-multiimport.ps1` accepts several distinct binary paths, stages them into one batch directory, and runs them through one Ghidra headless JVM/project invocation. It exports a separate SHA-keyed inventory directory for each input through `ExportReaCheckpoint.java` batch-manifest mode. The workflow selects the **full** Ghidra analysis profile and leaves analyzers enabled. It does not promise per-function decompilation unless `-Deep` is supplied.

The expected benefit is shared process startup, language/compiler initialization, and project setup across files. Analyzer work for every file still runs. `-MaxCpu` defaults to 4 based on the local measurements; increasing it is not assumed to help.

Example:

```powershell
& .\tools\rea\run-ghidra-multiimport.ps1 `
  -InputPaths @('.\first.elf', '.\second.sprx') `
  -MaxCpu 4
```

Add `-Deep` for call-edge scanning and pseudocode export. Results, staged inputs, project, and log are under ignored `rea-work\multiimport\<batch-id>\`. Inputs with duplicate basenames are rejected because Ghidra's current per-program manifest maps by program name. Exact duplicate contents are deduplicated by SHA-256.

## Benchmark

Host: Windows, Ghidra 12.1.3, `-max-cpu 4`; two small ELF cave objects (18,680 and 18,848 bytes). Both outputs were checked for terminal inventory state, function count and failures.

| Workflow | Elapsed | Outputs | Scope |
|---|---:|---|---|
| Existing batch, `MaxParallel 2` | 65.69 s | 2 inventories complete | Two separate workers/projects/JVM startups |
| Existing batch, `MaxParallel 1` | 75.72 s | 2 inventories complete | Two sequential worker launches |
| New multi-import runner | 22.567 s | 4 + 5 functions; zero failures | One JVM/project, full analyzers, two inventory exports |
| Stock Ghidra multi-import control | 21.45 s | Both imports/analyzes saved | One JVM/project, no REA inventory-export script |

Against the comparable existing batch workflow, the measured two-file inventory job took 43.12 s less (65.6% lower wall time, about 2.9x the files per wall-clock time). This is a small two-file workload and not a universal speedup claim. The stock 21.45 s run lacks the export step, so it is only an import/analysis control; it is not a like-for-like comparison. The new runner's own 22.567 s includes inventory exports and finished both outputs. The earlier 1.45 MB single-file comparison still showed no established full-analysis speedup (79.24 s modified vs 74.04 s warm stock); this optimization targets amortizing per-process overhead across a collection.

## Limits and next measurement

- One JVM serializes Ghidra's import/analysis per input in this observed run. It reduces repeated setup; it does not make one unusually expensive binary's analyzer faster.
- For a one-file job, use the single-file runner; multi-import offers no startup amortization.
- `-Deep` may increase memory and elapsed time substantially; benchmark it separately before selecting concurrency.
- Next compare the same 2, 4, and 8 inputs through one multi-import invocation and the bounded worker batch, including export completion and peak working set. Keep full analyzers enabled in both arms.
- If a batch is interrupted, preserve its `rea-work` directory and log for diagnosis. The current multi-import runner creates a batch-specific persistent project but does not yet implement a resume/status command.
