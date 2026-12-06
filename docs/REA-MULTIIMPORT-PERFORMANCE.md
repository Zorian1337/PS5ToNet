# Full-analysis multi-import performance

## Optimization

`tools/rea/run-ghidra-multiimport.ps1` accepts several distinct binary paths, stages them into one batch directory, and runs them through one Ghidra headless JVM/project invocation. It exports a separate SHA-keyed inventory directory for each input through `ExportReaCheckpoint.java` batch-manifest mode. The workflow selects the **full** Ghidra analysis profile and leaves analyzers enabled. It does not promise per-function decompilation unless `-Deep` is supplied.

The expected benefit is shared process startup, language/compiler initialization, and project setup across files. Analyzer work for every file still runs. `-MaxCpu` defaults to 4 based on the local measurements; increasing it is not assumed to help.

Deep mode now recognizes that function decompilations are independent tasks. It uses Ghidra's `ParallelDecompiler` and a bounded worker pool for more than 31 pending functions, while small jobs stay serial to avoid queue/pool overhead. The default `-DecompileStrategy auto` selects this behavior; `serial` and `parallel` are available for controlled comparisons. The worker limit follows `-MaxCpu`. Existing per-function outputs are skipped and every new C file is written atomically.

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

### Independent function work

Controlled deep-export comparison used the same saved/analyzed Ghidra project for the 1,450,208-byte `ps5_udpvoice.elf` (SHA-256 `dd5bf3bdb4032d497afd2b2b2ab8ce3a537714fec1b5e64b0df6b215f1801a19`), Ghidra 12.1.3, identical decompiler options, and separate output directories. Serial decompilation completed 3,381/3,381 functions in 61.347 s. Four-worker parallel decompilation completed 3,381/3,381 in 26.889 s: 34.458 s less, a 56.2% reduction (2.28x faster). Both reported zero failures, and SHA-256 comparison of every generated C file found zero content differences. A repeat parallel run took 25.127 s with the same output hashes. The command-level comparison, which also includes Ghidra startup and the same inventory/call exports, was 85.31 s serial versus 49.927 s parallel.

The small-workload policy was checked on the two cave ELFs with nine functions total. `auto` selected serial and completed deep export in 23.016 s end-to-end; forced parallel took 25.435 s in a separate run. The total includes full import/analysis and so has normal run variation, but the per-export timing confirms the work is too small to amortize pool overhead. Automatic mode therefore stays serial under 32 pending functions. Strings, string xrefs, procedures, and call edges were verified unchanged after combining the string and xref scans into one data traversal.

A separate single-file analyzer-thread check on the 18,680-byte party ELF measured 23.139 s at `-MaxCpu 1` and 21.792 s at `-MaxCpu 4` for the same full-profile inventory job. Four CPUs was faster in this run; it produced the same 4-function inventory. The stock import-only baseline remains 19.24 s, so the modified full-output job is still slower in raw wall time because it also runs scripts and exports evidence. This does not satisfy a claim of faster small-file Ghidra import/analysis; startup/analyzer performance remains active work.

The 4-CPU log separates some fixed cost: Ghidra headless startup reached ready at 8.057 s, and extension class discovery took 1.010 s. This gives a concrete target for the next small-job optimization: safely reuse warm Ghidra state or run several inputs per invocation, without sharing mutable profiles across simultaneous workers.

## Limits and next measurement

- One JVM serializes Ghidra's import/analysis per input in this observed run. It reduces repeated setup; it does not make one unusually expensive binary's analyzer faster.
- Parallel decompilation speeds the independent deep-export stage on the measured 3,381-function binary; it does not make Ghidra's initial auto-analysis run 2.28x faster. On that file, the full first-run path including import and analysis was 113.752 s.
- For a one-file job, use the single-file runner; multi-import offers no startup amortization.
- `-Deep` may increase memory and elapsed time substantially; benchmark it separately before selecting concurrency.
- Next compare the same 2, 4, and 8 inputs through one multi-import invocation and the bounded worker batch, including export completion and peak working set. Keep full analyzers enabled in both arms.
- If a batch is interrupted, preserve its `rea-work` directory and log for diagnosis. The current multi-import runner creates a batch-specific persistent project but does not yet implement a resume/status command.
