# Ghidra checkpoint exporter

## Add it to Ghidra

This is an opt-in Ghidra script, so it works with a normal Ghidra installation and does not require a compiled, version-specific extension.

1. Copy `F:\tools\PS5ToNet\tools\rea\ExportReaCheckpoint.java` into `%USERPROFILE%\ghidra_scripts` (for this Windows account, `C:\Users\Sympathy\ghidra_scripts`). Create `ghidra_scripts` if it does not exist. This avoids the Bundle Manager entirely.
2. Open Ghidra and choose **Window → Script Manager**. Click **Refresh Script Paths** (the green circular-arrow icon), then search for **ExportReaCheckpoint** (category `REA`).
3. Open the binary in CodeBrowser and let its normal analysis finish. Select the script and click **Run**.
4. Choose the exact input file (for its SHA-256 identity), an output directory, inventory or deep export, worker count, and `auto`, `parallel`, or `serial` strategy.

While it runs, Ghidra's task progress shows the current phase and, during decompilation, the completed-function count. The Script Manager console prints a `REA_CHECKPOINT START` line and a final `REA_CHECKPOINT complete` or `REA_CHECKPOINT complete-with-failures` line with counts and output path. Keep the task window open until it finishes. If the window closes or you are unsure, open the selected output folder and inspect `progress.json`:

- `state: "complete"` means the requested export finished successfully.
- `state: "complete-with-failures"` means it finished with failed decompilations; see `failures.jsonl`.
- `state: "inventory-complete"` means inventory mode finished (it does not decompile functions).
- `state: "inventory-exporting"`, `"call-edge-export"`, or `"decompiling"` means work was still in progress at the last checkpoint. `updated_at` tells you when that checkpoint was written. If it is stale and Ghidra is no longer running the script, rerun it with the same output directory to resume missing function exports.

For deep mode, `completed_functions` should equal `total_functions` when all functions are exported. A nonzero `failed_functions` count is recorded in `failures.jsonl`. `run_elapsed_ms` is total exporter time; `decompile_elapsed_ms` covers the decompilation phase only.

Alternatively, Script Manager's **Script Directories / Bundle Manager** action can register `F:\tools\PS5ToNet\tools\rea` as a script search directory. In Ghidra 12.x this directory-management window may be labeled **Bundle Manager**; it is separate from installing a compiled extension bundle. If it only offers bundle installation in your build, use the `%USERPROFILE%\ghidra_scripts` copy method above.

The output directory is a durable checkpoint. The exporter writes the input hash, strings, string references, function inventory, and progress state. Deep mode additionally writes call references and one pseudocode file per function. Running it again against the same output directory resumes missing per-function files; a hash mismatch is rejected.

To stop using the feature, remove `ExportReaCheckpoint.java` from `%USERPROFILE%\ghidra_scripts`, or remove the added `tools\rea` path if you used Bundle Manager. To use it on another machine, copy the script into that Ghidra user's `ghidra_scripts` folder or register its containing directory.

## What it speeds up

This is a manually toggled export/decompilation workflow on an already-open Ghidra program. It does **not** accelerate file loading or Ghidra's initial auto-analysis. Leave normal Ghidra analyzers enabled; the exporter consumes their functions and references after analysis.

For larger deep exports, `auto` uses Ghidra's `ParallelDecompiler`; small pending sets use serial decompilation to avoid thread setup overhead. The worker count is bounded by the requested count, pending function count, and the configured maximum (1–64). Set it near the number of CPU cores available to Ghidra, then benchmark memory and elapsed time on the target machine. Parallel work is local to one loaded program and is not a license to run competing Ghidra processes against the same project.

## Performance changes already present in the workflow

- **Fast triage before Ghidra:** the Python scanner returns basic format, strings, and format-specific ELF/PE metadata quickly. It is useful while full analysis is pending, but does not replace disassembly or decompilation.
- **Persistent Ghidra project:** imports are reused rather than repeated, and completed inventory/decompilation outputs survive process exit.
- **Checkpointed output:** each function is written atomically; existing non-empty per-function files are skipped on resume. Progress records input SHA-256, totals, failures, and elapsed decompilation time.
- **Parallel independent functions:** Ghidra's supported `ParallelDecompiler` processes independent pending functions using a bounded shared pool. Serial mode remains available as a control and for small jobs.
- **Avoid unused decompiler products:** C output is enabled and syntax-tree output is disabled because this workflow exports pseudocode text only.
- **Avoid unnecessary work:** inventory mode stops after strings, xrefs, and function inventory. Call-edge traversal and full pseudocode are opt-in via deep mode.
- **Bounded analysis CPU:** the headless runner defaults to four CPUs based on recorded comparisons; increasing the limit is not assumed to improve performance.
- **Parallel independent files:** the batch runner supports bounded separate projects and resume manifests. Never schedule two workers against the same Ghidra project.

These changes mostly reduce time to first evidence, avoid repeated analysis/export work, or improve independent-function decompilation throughput. They are not a general claim that Ghidra's analyzer phase or every binary loads faster.

## Measured validation and limits

The repository records prior serial/parallel byte-identity and timing comparisons in `REA-MULTIIMPORT-PERFORMANCE.md` and `REA-LARGE-BINARY-WORKFLOW.md`. Results are hardware-, Ghidra-version-, binary-, and warm-cache-dependent. The current script UI path still needs an interactive install/run check in the user's Ghidra desktop. No target-specific test binary or analysis dump is included in this repository.

## Next improvements

1. Verify the script in Ghidra desktop and check that cancellation leaves a resumable checkpoint.
2. Add configurable memory-aware worker defaults and report peak heap/RSS alongside time.
3. Benchmark cold and warm initial analysis separately from inventory and deep export; optimize the analyzer phase only when a profile identifies a safe, necessary bottleneck.
4. Add a compact report mode that ranks functions by string xrefs/call graph neighborhoods without generating every pseudocode file.
5. Add version-specific CI/build checks if the project later becomes a compiled Ghidra plugin. A compiled extension would provide a toolbar/menu action; the current script is portable across compatible Ghidra versions and already exposes an opt-in toggle through Script Manager.
