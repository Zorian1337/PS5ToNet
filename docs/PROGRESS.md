# Project progress and handoffs

Newest first. Every entry should include status, evidence, limitations, and a concrete next action.

## 2026-12-09 — Handoff 3: 13.60 offset probe ran on console; one blocker found

- Status: probe implemented, built, and **executed on the 13.60 console**. 17 of 19 targets clean; `pd_discord_join` is a real blocker. No detour has been installed on hardware.
- Full write-up: `docs/notes/2026-12-09-handoff-3-offset-probe.md`.
- Added `src/probe_main.cpp` and a `PS5TONET_PROBE_ONLY` build of `src/party_unlock.cpp` that resolves `ScePartyDaemon/eboot.bin`, `SceShellUI/DiscordAccessor` and `libmonosgen-2.0`, then reads each 13.60 candidate offset's bytes and compares them with the expected prologues.
- Safety: all `protect_range`/`write_*`/`patch_entry`/`write_detour*`/trampoline/`inject_cave` code and the `caves_embed.hpp` include are compiled out; the probe cannot call `kernel_mprotect` on a target process, write a detour, or inject a cave. (The SDK's own `so_open` still uses `kernel_mprotect` on the probing process while it links libraries; that is the loader, not the probe.)
- **Console evidence (firmware `raw=0x13600007 -> 0x1360`):** all 3 module bases resolved, 0 `UNRESOLVED`; 9 prologue-verified hooks all `PASS`, 0 mismatches; report written to `/data/ps5tonet/probe_1360.log` (so `/data` *is* writable — the sink fallback was not needed). Source logs: `probe_1360.log` + `probe_1360_klog.txt`.
- **`pd_on_csus_resp = 0x216a80` is now credible:** it resolves to a canonical function entry (`55 48 89 e5 41 57 41 56 41 54 53 48 83 ec 30`). This is structural confirmation at the right address, not proof it is the correct function — there is still no reference prologue to compare against.
- **Blocker — `pd_discord_join` (`0x9290` -> `0x27515290`):** the bytes are `b8 18 00 00 00 45 39 7e 18 74 2e`, i.e. mid-function, not an entry. `verify_canonical_entry` refuses it, so on 13.60 the **party join trigger does not fire** while the rest of the install proceeds. Fail-closed is working as designed; the offset needs resolving, not the guard relaxing.
- **False positive fixed:** the probe's old `is_function` flag treated all 19 sites as function entries, so `mono_domain_get` (a tail-call thunk that is only ever *called*, never detoured) reported `NOT-CANON` and made the verdict read `PROBLEMS`. Targets now declare `Hook` / `Call` / `Data` (10/7/2) and only genuine hook failures affect the verdict. Hex dumps also print only the bytes actually read, instead of a zeroed 16-byte tail that looked like real data.
- Build: `build-win/ps5_udpvoice_probe.elf` 673,104 B (`C41B9636…EBAF8F2`), `build-win/ps5_udpvoice.elf` 1,480,472 B (`3CD42DE7…0222B6`), zero source warnings; only the toolchain's pre-existing unused `-L` warnings.
- Limitations: reference prologues are still ps5-discord-ng derived; the probe verifies them, it does not supply ground truth. Candidate list covers every offset field that exists today (`da_*` is only `da_avail_flag`).
- Next: resolve `pd_discord_join` (find the real enclosing entry for `0x27515290`, or add a documented mid-function hook with its own expected bytes), re-run the probe for a clean `VERDICT: PASS`, and only then attempt the patching build on console.

## 2026-12-08 — Handoff 2: endpoint config, 13.60 check, Windows build

- Status: endpoint configuration implemented; `13.60` offset table confirmed present; `ps5_udpvoice.elf` builds cleanly on Windows.
- `uv::load_default_config()` now loads `/data/ps5tonet/server.conf` first, falling back to `/data/ps5_udpvoice.ini`, then built-in defaults. Server IP/port and nickname can change without a rebuild. See `docs/notes/2026-12-08-handoff-2-endpoint-and-build.md`.
- 13.60: `src/party_unlock.cpp` has `kOffsets1360` (`pd_on_csus_resp = 0x216a80`, `csus_by_ptr = true`) selected at/firmware `>= 0x1360`. Caves carry no firmware offsets. Still unverified on a live console.
- Build: added `cmake/prospero-win-toolchain.cmake` and updated `cmake/gen_caves.py` (`ld.lld` direct link) to work around the SDK's Windows clang wrapper. `build-win/ps5_udpvoice.elf`, 1,446,080 bytes, zero errors.
- Not done: firewall rule for inbound UDP 4203 still needs an elevated shell ("Access is denied").
- Next: apply the firewall rule as admin; verify `0x216a80` on a 13.60 console.

## 2026-12-06 — Ghidra exporter status visibility

- Added explicit phase messages and Ghidra task progress for inventory, call-edge export, and decompilation; the script console prints start and terminal summaries including counts and output path.
- `progress.json` now records start/update timestamps, output directory, total runtime, and terminal `complete` / `complete-with-failures` state. Deep mode writes per-function progress; failures remain in `failures.jsonl`.
- Next: run it in Ghidra desktop and confirm the task progress, completion line, and result files are visible to the user. No target-specific test artifact is included in GitHub.

## 2026-12-06 — Analysis throughput and ShellCore fast triage

- Reviewed the current pipeline: the original Ghidra post-script scanned calls and decompiled every local function serially before it produced a completed checkpoint. Changed the local workflow so inventory is the default first checkpoint and exhaustive call-edge/decompilation export is an explicit resumable `-Deep` pass. Added bounded `-MaxCpu` support for Ghidra's headless analyzer and switched deep decompilation to Ghidra's `ParallelDecompiler` pool with per-function atomic output and periodic atomic progress checkpoints. The batch scheduler applies both per-worker CPU bounds and process-level concurrency.
- Added `tools/rea/fast_elf_triage.py`, a standard-library ELF64 triage path supporting sectionless images by parsing program headers, dynamic symbols and relocations, extracting ASCII/UTF-16LE strings and mapping file offsets to load-segment virtual addresses. On the 34 MB ShellCore input it completed in ~4 seconds and wrote local TSV/JSON under ignored `rea-work/`.
- ShellCore input SHA-256: `ce3ce15a6db21f055e5314b65b97db8d7c42fd844b91732f7234cf992338c1af`. Observed header: ELF64 little-endian x86-64, custom/OS-specific `e_type=0xfe10`, no section headers, 5 `PT_LOAD` segments, 2,577 dynamic symbols, 43,420 relocation records, 243,670 printable string runs, and 8,010 broad keyword candidates. Counts and limits are recorded in `docs/notes/2026-12-06-sceshellcore-fast-triage.md`; keyword hits include false positives.
- REA Ghidra 12.1.3 opened the same SHA via the server's `/mnt/d/...` path. Its first procedure-inventory request took several minutes and was cancelled at the user's direction. `binary_session` still reports an open Ghidra binding; no complete REA inventory/evidence bundle or valid new `.rea` snapshot exists. Do not call the old 2,002-byte empty ShellCore snapshot analyzed.
- Local headless Ghidra process PID `45584` (worker PowerShell PID `84236`) remains active from the earlier run and had ~1.15k CPU seconds / 1.33 GB working set at the latest check. It owns the project lock; do not start another process on that project. The run began before `-MaxCpu` was added and may not receive the updated exporter until its post-script stage.
- Chat-mode workflow and limitations are now documented in `docs/CHAT-MODE-REA.md`; local/remote workspace `rea-work` outputs are not committed. A narrow, typed live-console reader is only a future design note: no console-memory support was added or claimed.
- Next: finish publishing the new local scripts and note to GitHub without uploading raw input/pseudocode. For future binaries run fast format-specific triage when available, then Ghidra inventory mode with bounded CPU; use `-Deep` only when comprehensive decompilation is needed. Later return to the open REA session only after a useful checkpoint exists, then save and reload-verify a non-empty snapshot.

## 2026-12-06 — REA worker status and recoverability fix

- Rechecked the ShellCore worker using the status command. PID `84236` is alive and holds the per-project worker lock. The SHA-256 remains `ce3ce15a6db21f055e5314b65b97db8d7c42fd844b91732f7234cf992338c1af`.
- The log last changed at 3:02 PM; `progress.json` remains `launched`, the Ghidra `.gpr` remains 0 bytes, and no strings/procedure/function exports exist. This is not completed analysis and not yet a durable analyzed project; do not start a second worker against this project.
- Updated runner status to show project/custom lock presence and log timestamp, and to refuse a duplicate launch while its recorded worker PID is alive. Progress records the PID and preserves prior state for restart diagnosis. This runner adjustment is local pending a conflict-safe GitHub update.
- Next: allow the current Ghidra import to settle; recheck log timestamp, worker lock and `.gpr` growth. If it exits, inspect launcher stderr and resume the same SHA-keyed project only after confirming no worker holds its lock.
## 2026-12-06 — Resumable large-binary REA workflow

- Added `tools/rea/run-ghidra-checkpoint.ps1` and `tools/rea/ExportReaCheckpoint.java` for hidden background execution with a persistent Ghidra project, SHA-keyed output, atomic progress JSON, per-function pseudocode files, inventory TSVs, and resume by skipping completed function files.
- Added `docs/REA-LARGE-BINARY-WORKFLOW.md` with the exact PowerShell command, status/log checks, interruption/resume guidance, data handling boundaries and the limitation that a Ghidra project is not an REA `.rea` snapshot.
- Added `AGENTS.md` with roadmap-first handoff, evidence, local snapshot, privacy and concurrent-work rules. Added `.gitignore` for local analysis state.
- Expanded the workflow to all native binary sizes and added an isolated-project batch scheduler plus a focused string/xref/call summary script. Added `docs/AI-ANALYSIS-SETUP.md` for Ghidra/JDK, REA/GitHub connection, resumability, parallelism, and low-token handoffs.
- Updated the roadmap to describe the user's existing Sony UI/custom-service goal, current prototype limitations, analysis process and P0–P4 sequence.
- ShellCore SHA-256: `ce3ce15a6db21f055e5314b65b97db8d7c42fd844b91732f7234cf992338c1af`. Prior REA checkpoint has zero Evidence; no completed ShellCore analysis is claimed.
- Safety: this is offline static analysis only. No console process, memory, network, or account data is touched. No PS5 runtime probes or hook code changes were made in this setup step.
- Validation: Ghidra launcher and ShellCore input paths were confirmed. Background run started after fixing the user-profile location and separating the worker lock from Ghidra's lock. Active PID: `84236`; SHA matches the documented ShellCore input. The log currently shows Ghidra importing the 34 MB ELF; initial analysis is still in progress, and string/function output is not available yet. Each completed function export will be atomic; a hard stop during whole-program analysis still requires checking the persistent project before resume.
- Status command: `powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\rea\run-ghidra-checkpoint.ps1 -Status`. Log: `rea-work\logs\SceShellCore.elf-ce3ce15a6db2.log`.
- Next: let the current worker finish Ghidra import/analysis, then check `progress.json` and resume with the same command if function export is incomplete. After static inventory, document Party Daemon/Shell UI boundaries before adding runtime probes.

## 2026-12-06 — LoginMgrServer static analysis

- Complete static analysis and snapshot details are in `docs/notes/2026-12-06-rea-login-manager-server-analysis.md` when available in the connected repository history.
- Snapshot was reloaded and reported cached inventory. 134 strings, 197 procedures, 177 decompilations; 20 external functions skipped and zero decompilation failures.
- No server endpoint, wire protocol, authentication scheme, or remote payload contract was recovered.
- Next size-ranked target was ShareServerPostWrapper; its attempted Ghidra inventory was interrupted and yielded no Evidence. Do not count its empty checkpoint as analysis.

## 2026-12-06 — Ghidra speed-test status and failure log

- Stopped the long ShellCore Ghidra process at user direction. ShellCore is not fully analyzed; the fast 34 MB ELF triage took about 4 seconds and is separately documented. No durable non-empty REA snapshot was created.
- A requested timing test used the 18.7 KB `party_cave.elf` (SHA-256 `111351bdcf077d3861cfceadc150659a9e8d182070760f8cacf7bcc3850e9bb6`). Ghidra import/analyze/save completed in ~23 seconds. This number excludes post-script inventory and pseudocode export.
- The first full pipeline attempts exposed and documented path normalization, invalid stale-project detection, incorrect script annotation placement, isolated PowerShell profile/cmdlet and .NET compatibility, and missing `TaskMonitor` import. Repro steps and exact output cache paths are in the ignored `rea-work/` folder; only source scripts and this summary should be shared.
- Current state: exporter fix is underway. Inventory/deep performance remains unverified until exporter completes and output manifests reach terminal states. Next agent should inspect the latest `ExportReaCheckpoint.java` compile diagnostics before any large-binary run. Use `-MaxCpu` conservatively; `-Deep` is optional and checkpointed.

## Benchmark result — 2026-12-06

After fixing the runner and post-script, `build/caves/party_cave.elf` (18,744 bytes, SHA-256 `111351bdcf077d3861cfceadc150659a9e8d182070760f8cacf7bcc3850e9bb6`) completed successfully with Ghidra 12.1.3:

- Initial import, analysis, and save: 21–23 seconds wall time (log start 15:57:36, exit 15:57:57).
- Inventory on the saved project: 23.9 seconds (16:03:20.85–16:03:44.73); 4 procedures, strings and string-xref TSVs exported.
- Resumed deep pass: 21.7 seconds (16:04:02.70–16:04:24.39); 4/4 function pseudocode files, zero failures.
- These are one-machine, tiny-file baseline measurements; they do not show large-binary speedup or predict scaling. The persistent project avoids re-import; the inventory and deep stages still take startup time.

Root causes fixed: runner now normalizes the workspace path, computes SHA-256 with the installed .NET API, and only chooses `-process` after a successful-import marker; Ghidra `-process` receives the imported program basename rather than the project name; Java script category metadata is correctly placed after imports; the exporter uses the standard serial `DecompInterface` loop until a parallel implementation can be tested separately. The isolated profile remains to keep Ghidra state in the workspace.

Verified terminal checkpoint is under ignored local `rea-work/party_cave.elf-111351bdcf07/export/`: `progress.json` reports `complete`, total/completed 4, failures 0; 4 `.c` files exist. Do not upload generated project or pseudocode cache. Use this working baseline on one small file before batch or ShellCore.

## Stock-versus-checkpoint speed comparison — 2026-12-06

Tested on the same Windows host, Ghidra 12.1.3, `party_cave.elf` (18,744 bytes; SHA-256 `111351bdcf077d3861cfceadc150659a9e8d182070760f8cacf7bcc3850e9bb6`), and `-max-cpu 4`:

| Path | Time | Result |
|---|---:|---|
| Stock Ghidra headless `-import` + auto-analysis, no exporter | 19.24 s | Program imported/analyzed/saved; no TSV or pseudocode output |
| Modified cold `-import` + inventory exporter | 23.32 s (23.60 s repeat) | Inventory complete, 4 procedures, strings and xrefs; import marker verified |
| Modified resumed deep export | 23.59 s | 4/4 pseudocode files, zero failures |

For just import/auto-analysis, the modified path was about 4.1 seconds (21%) slower on this tiny file because it also initializes the script and writes the inventory. The complete useful result (inventory plus pseudocode) takes about 46.9 seconds across cold import and resumed deep pass. Stock Ghidra does not produce those exports, so it is not an equal-work comparison. **Conclusion: this benchmark does not show faster analysis or loading. It verifies resumability and automatic artifact extraction, with overhead.** A large-binary throughput improvement is unproven. All local run folders are under ignored `rea-work/speed-compare/` and were not uploaded.

This comparison also caught an import-marker encoding bug: Ghidra mixes UTF-8 and UTF-16 output in the redirected Windows log. The runner now strips NUL characters before matching `Import succeeded`; a clean-project run verified the marker is created automatically. Stock baseline command and logs are retained locally for repeatability.

## Updated speed comparison and fast-first path — 2026-12-06

The earlier checkpoint-only modification did not accelerate Ghidra itself. A controlled same-host comparison shows why we added a separate rapid triage phase:

| Input / path | Time | Available output |
|---|---:|---|
| `party_cave.elf` (18.7 KB), stock Ghidra `-import -max-cpu 4` | 19.24 s | Ghidra import and auto-analysis |
| Same ELF, fast parser | 0.245 s | ELF layout, 7 symbols, 24 strings; no call graph/decompilation |
| `ps5_udpvoice.elf` (1.45 MB), stock Ghidra `-import -max-cpu 4` | 89.18 s | Ghidra import and auto-analysis |
| Same ELF, fast parser | 0.432 s | 6,057 symbols, 3,479 relocations, 11,400 strings (201 keyword candidates); no call graph/decompilation |
| Same large ELF, stock Ghidra `-max-cpu 16` | 95.30 s | Slower than 4 CPUs on this host |
| Fresh integrated runner on `party_cave.o` | 0.654 s to return/start Ghidra | 0.26 s triage, then Ghidra runs in background; inventory reached 4 functions/zero failures |
| `notepad.exe` (PE, 360 KB), generic triage | 0.569 s | PE/MZ identification, 3,608 raw strings, 45 keyword candidates |
| ShellCore ELF (34 MB), existing fast triage | about 4 s | ELF layout, symbols, relocations, strings; no decompilation |

The fast pass is 78x faster than stock Ghidra on the small ELF and 206x faster on the 1.45 MB ELF **for its limited triage outputs**. This is not a full-analysis speedup. The full Ghidra analysis remains background work; the improvement is time to first useful inventory and ability to opt out with `-FastOnly`. Default runner now performs format-aware fast triage, saves it under the SHA-keyed export directory, and then starts persistent Ghidra. Non-ELF files get header classification and raw ASCII/UTF-16LE strings; ELF receives symbols/relocations too.

Use `-FastOnly` to return only the fast report. Use `-SkipFastTriage` if a caller wants to measure or run Ghidra alone. `-Deep` still requests pseudocode; it is intentionally separate from immediate triage. Four CPUs is the current tested Ghidra default; 16 was 7% slower on the 1.45 MB input. Fast parser output and timings live under ignored local `rea-work/speed-compare/` and per-file `rea-work/<artifact>/export/fast-triage/`.

### Large ShellCore fast-first verification

The integrated `-FastOnly` path was run on the supplied 34,093,492-byte ShellCore ELF. Wall time was 2.541 seconds including SHA-256 and command startup; the parser stage measured 2.155 seconds. It returned 2,577 symbols, 43,420 relocations, 243,670 printable string runs, and 8,010 keyword candidates. This is a fast triage inventory only; it does not replace the stopped full Ghidra analysis or produce control flow/pseudocode.

## Full Ghidra and multi-file speed audit — 2026-12-06

The richer Ghidra path is not yet proven faster per binary. On the 1.45 MB `ps5_udpvoice.elf`, stock Ghidra at 4 CPUs took 89.18 s on the first run and 74.04 s on a warm repeat. Modified import plus inventory took 79.24 s (including 0.491 s fast triage), exported 3,381 procedures, and completed successfully. This lies within stock run variance and is 7% slower than the warm stock repeat. On the 18.7 KB ELF, modified import+inventory took 23.32 s vs stock import+analysis 19.24 s. Extra outputs explain some overhead; no full Ghidra speedup is claimed.

A two-file small-binary batch (party and Shell UI cave ELFs, max CPU 4) completed both inventories in 65.69 s at MaxParallel 2 and 75.72 s at MaxParallel 1: 13.2% higher aggregate throughput in this one run. Keep bounded parallelism and validate it on target hardware. The batch test exposed two scheduler defects, now fixed: initialize `manager_pid` in new manifests, and treat `inventory-complete` as terminal when `-Deep` is off.

The demonstrated speed improvement is time to first triage evidence: <1 s for the 18 KB and 1.45 MB ELF examples, 0.569 s for a 360 KB Windows PE, and 2.541 s end-to-end for the 34 MB ShellCore ELF. This quick phase omits decompilation/control-flow; the objective of making full Ghidra analysis faster remains open. Max CPU 16 was slower (95.30 s) than tested 4-CPU runs, so 4 remains the default.

## Full-profile multi-import optimization — 2026-12-06

Added `tools/rea/run-ghidra-multiimport.ps1`: multiple distinct binaries share one headless Ghidra JVM/project invocation, while each gets a separate SHA-keyed inventory export. Full analysis options are explicitly enabled; analyzer-disabling profiles were removed from the profile helper. This amortizes process startup and Ghidra setup without reducing analysis coverage.

Verified with two ~19 KB ELF cave objects on Ghidra 12.1.3 / max CPU 4: 22.567 s total, two terminal inventories, 4 + 5 functions, zero failures. Existing two-worker batch on the small-file pair took 65.69 s; this is 43.12 s (65.6%) lower, about 2.9x throughput. Stock one-process import/analyze without inventory export took 21.45 s, so it is not a like-for-like comparator. See `docs/REA-MULTIIMPORT-PERFORMANCE.md` for scope, limitations and the next scaling test.

The single-file 1.45 MB full-analysis comparison remains unresolved (modified 79.24 s vs warm stock 74.04 s). Multi-import optimizes collections by sharing JVM startup; it does not establish faster per-binary analysis or decompilation. Next test 2/4/8 same-size inputs against bounded worker batches, including complete inventory output and peak memory.

## Parallel independent decompilation — 2026-12-06

- User pointed out that independent work should overlap instead of waiting for earlier function results. Inspection found the `-Deep` exporter decompiled every function serially. Replaced that loop with Ghidra's `ParallelDecompiler`, with atomic per-function output, synchronized failure logging/progress and worker count capped by `-MaxCpu`. Small jobs use serial processing to avoid thread-pool overhead; default `-DecompileStrategy auto` selects serial below 32 pending functions and bounded parallelism at/above 32. The inventory scan also now emits strings and their xrefs in the same traversal; output hashes matched prior exports.
- Measured the same saved and already analyzed `ps5_udpvoice.elf` project (1,450,208 bytes, SHA-256 `dd5bf3bdb4032d497afd2b2b2ab8ce3a537714fec1b5e64b0df6b215f1801a19`), Ghidra 12.1.3, same decompiler settings and `-MaxCpu 4`: serial deep export 61.347 s; four-worker parallel 26.889 s (56.2% less time, 2.28x speed); repeat parallel 25.127 s. Each exported 3,381/3,381 functions, zero failures; SHA-256 checks found all 3,381 pseudocode files byte-identical between serial and parallel. Total headless command time for same-project export was 85.31 s serial vs 49.927 s parallel.
- Small control with 9 functions: automatic policy selected serial; full two-file job 23.016 s. Forced parallel took 25.435 s in a separate run. These totals include imports and full auto-analysis, so use them as a guard against assuming thread pools always help, not as precise decompile-only timings. The threshold avoids parallel overhead on this measured tiny workload.
- Full initial run of the 1.45 MB file with analysis, inventory, calls and parallel deep export took 113.752 s. This does not mean auto-analysis became 2.28x faster: the measured 2.28x improvement is specifically serial vs parallel function decompilation after the same program was analyzed. Existing stock-vs-modified analyzer timing remains unresolved (79.24 s modified inventory vs 74.04 s warm stock).
- Direct comparisons initially showed pseudocode mismatches because the serial benchmark omitted the same `DecompileOptions` setup. Corrected the serial control to use the identical options, reran both modes, and confirmed byte-for-byte output equality. This mismatch was a benchmark configuration error, not accepted as valid speed evidence.
- Next: profile small-file JVM startup, auto-analysis, inventory and deep export as separate stages. Headless startup alone is ~8 seconds in the current log; investigate safe reuse of the isolated Ghidra profile/process where it can preserve correctness and parallel-agent isolation. Then repeat the serial/parallel A/B on another multi-thousand-function binary, collect peak memory, tune the 32-function cutoff, and assess whether call-edge export can safely overlap deep decompilation.
- Additional small-file check: the 18,680-byte party cave full-profile inventory took 23.139 s at `-MaxCpu 1` and 21.792 s at `-MaxCpu 4` (same 4-function output). Keep 4 as default; a single small sample does not establish a universal CPU optimum. Stock import-only still took 19.24 s, so inventory-producing path wall time is not faster because it performs extra export work. Faster small-file import/analysis itself remains open.
## 2026-12-06 — Ghidra Script Manager access

`tools/rea/ExportReaCheckpoint.java` supports interactive use from Ghidra's Script Manager without changing normal analyzer settings. Add `tools/rea` as a script directory, run `ExportReaCheckpoint`, and select inventory/deep export, worker count and serial/parallel strategy. The interactive flow is described in `GHIDRA-CHECKPOINT-EXPORTER.md`. This improves access to the resumable export/decompile workflow; initial import and auto-analysis remain separate performance work. No test-only sample binary, converted sample, snapshot, or per-function output belongs in GitHub.
## 2026-12-08 - Party unlock hook installation hardened (branch `agent/harden-hooks`)

Roadmap item: P1 - Make probe results trustworthy.

Outcome: `PartyUnlock::init()` now fails closed instead of patching a wrong-firmware address.

- `select_offsets()` exact-matches `0x1320`/`0x1360` and returns `std::nullopt` otherwise; the `>= 0x1320` and final 13.20 fallbacks are gone. Unsupported firmware installs no hooks and logs the detected version.
- Every patch target has an expected prologue prefix (from the ps5-discord-ng reference `FW_PROFILES`). All targets are verified with `mdbg_copyout` before any write; one mismatch aborts the whole install with no partial patching.
- `kernel_mprotect`/`mdbg_copyin`/trampoline-pointer writes now check return values and abort on failure.
- Trampolines are rebuilt, not byte-copied: `pd_get_user_ctx` (`mov r14,[rip+disp]`) and `sh_get_availability_info` (`cmp byte [rip+disp],0`) contain RIP-relative operands. Both now `movabs` the absolute canary (`pd_base+0xB62798`) / availability-flag (`da_base+0x118C13` / `0x118C19`) address, then jump to `target+prologue_len`.
- `pd_discord_join` (`0x9290`) has no reference prologue; it is installed only after a canonical-function-entry check and logged as UNVERIFIED. A failed check skips the hook.

Evidence note: the 13.60 `pd_on_csus_resp` value `0x216a80` is not backed by any dump/hash/note in this repository; it is taken from the reference payload's 13.60 profile. 13.60 also differs from 13.20 in `pd_join_start`/`pd_on_csus`/`pd_get_userctx`/`pd_token_job`/`pd_get_sec` and the `da_*` offsets, so the old assumption that only one offset differed was wrong.

Build (Windows, PS5 payload SDK): `cmake --build build-win` -> `build-win/ps5_udpvoice.elf` 1,480,328 bytes, 0 errors; only pre-existing unused `-L` linker-path warnings. SHA-256 `AFD249975367DA3837390049E2122DC41DF6EAF6345C39F78206CD48C30AA4DC`.

Config: `load_default_config()` reads `/data/ps5tonet/server.conf` then `/data/ps5_udpvoice.ini`, else defaults `192.168.68.40:4203`. To reach the server at `192.168.12.212:4203` the console needs a file containing `host = 192.168.12.212` and `port = 4203` (defaults otherwise point at 192.168.68.40).

Not run: no console validation. The 13.60 prologue bytes and offsets have not been confirmed against a live dump or the 13.60 console at 192.168.12.228.

Next: capture the real 13.60 prologue bytes (or a dump of the four party/daemon targets) on the console, then load the rebuilt ELF and read the `probe:` / `probe.party` / `probe.shellui` lines to confirm each hook installed and fires.