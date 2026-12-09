# PS5ToNet roadmap

## Goal

Use the existing Sony PS5 shell, Game Base, party and messaging surfaces with a user-owned custom service in place of the corresponding Sony/PSN backends. Start with the current Discord/Game Base party path and prove one service operation end-to-end; expand toward a broader PSN-like service only when each native boundary and contract is supported by evidence. A separate homebrew messaging UI is out of scope.

## Required handoff

Agents read `AGENTS.md`, this roadmap and `docs/REA-LARGE-BINARY-WORKFLOW.md` before analysis or probing. Check `git status` and existing reports first. Keep snapshots, projects and bulky generated output local under ignored `rea-snapshots/` and `rea-work/`. Commit evidence-led, redacted findings and update `docs/PROGRESS.md` after meaningful work. A zero-Evidence snapshot is not an analysis result.

## Current implementation

- Payload build and cave generation are defined by `CMakeLists.txt` and `cmake/gen_caves.py`.
- `src/party_unlock.cpp` locates Party Daemon/Shell UI, injects caves and installs firmware-offset detours. It currently supports nominal 13.20/13.60 offsets and falls back to 13.20 for other versions; this must fail closed before trusting any runtime results.
- Party and Shell UI cave sources expose current join and availability/token hook paths. `PartyUnlock` polls a join flag and aggregate counters.
- `src/udp_client.*` and `src/udpvoice_proto.*` implement a custom UDP voice protocol; `src/ps5_audio.*` provides capture/playback.
- Server endpoint is runtime-configurable: `uv::load_default_config()` reads `/data/ps5tonet/server.conf`, then `/data/ps5_udpvoice.ini`, else built-in defaults (host/port/nickname; no rebuild to switch servers).
- Windows builds use `cmake/prospero-win-toolchain.cmake` (direct clang + `ld.lld`) because the SDK's `win\prospero-clang.cmd` wrapper misresolves `--sysroot` under space-containing LLVM paths; `build-win/` is the local build tree.
- Current code is a prototype. Build success, supported firmware, hook integrity, controlled-console telemetry and native UI/server compatibility are not established by this roadmap.

## Research and tool workflow

- Default for a single native executable, regardless of size: persistent Ghidra project plus atomic per-function export using `tools/rea/run-ghidra-checkpoint.ps1`. For a small collection, use `tools/rea/run-ghidra-multiimport.ps1` to amortize startup in one Ghidra process while keeping full analyzers enabled. For larger collections where bounded parallel workers are more effective, use `tools/rea/run-ghidra-batch.ps1` with isolated per-binary projects. These workflows extract strings, procedures, resolved string xrefs, call edges, and per-function pseudocode to local disk without sending the full corpus into an AI prompt.
- Create focused summaries with `tools/rea/summarize-checkpoint.ps1`; review only relevant excerpts, then use REA for exact xrefs/function dossiers, Evidence export and a reload-verified `.rea` snapshot. Persistent Ghidra project/export state is not an REA `.rea` snapshot.
- Parallel strategy: for small collections, prefer `tools/rea/run-ghidra-multiimport.ps1` to amortize JVM startup while preserving the full analyzer set; use separate headless projects for bounded parallel work on different files. Do not run two workers against one project. Limit ShellCore to one heavy worker when memory is constrained. Benchmark: two ~19 KB cave ELFs completed full-profile inventory in 22.567 s through one JVM (two outputs, 9 functions, zero failures), versus 65.69 s for the earlier two-worker batch; details and comparison caveats are in `docs/REA-MULTIIMPORT-PERFORMANCE.md`.
- Speed path: first persist inventory, then explicitly opt in to exhaustive call-edge scan/decompilation with `-Deep`. Independent function decompilation uses Ghidra's bounded parallel pool for larger jobs and serial execution for small jobs; `-MaxCpu` caps decompiler workers as well as Ghidra analysis. On the 3,381-function sample, deep export dropped from 61.347 s serial to 26.889 s parallel with byte-identical output and zero failures. The Ghidra runner exposes `-MaxCpu`; the batch runner bounds both workers and per-worker CPUs. `tools/rea/fast_elf_triage.py` accelerates ELF64 triage; Ghidra remains the cross-vendor native workflow. `docs/CHAT-MODE-REA.md` documents REA MCP use from a chat session. See `docs/REA-MULTIIMPORT-PERFORMANCE.md` for benchmark scope and limitations.
- Interactive Ghidra use: `tools/rea/ExportReaCheckpoint.java` now supports Script Manager prompts when run without arguments. Add `tools/rea` as a Ghidra script directory and run `ExportReaCheckpoint` to choose inventory/deep mode, worker count, strategy, input identity, and output checkpoint. Setup and scope are in `docs/GHIDRA-CHECKPOINT-EXPORTER.md`. It speeds the opt-in export/decompilation phase; it does not accelerate initial import or auto-analysis.
- For all files, preserve input hashes, provider/version, coverage and unknowns. Never treat an empty snapshot as complete.

Setup and AI/token-efficient handoff: `docs/AI-ANALYSIS-SETUP.md`.
- Current target: `SceShellCore.elf`, SHA-256 `ce3ce15a6db21f055e5314b65b97db8d7c42fd844b91732f7234cf992338c1af`. Fast ELF triage completed in ~4 seconds and is documented in `docs/notes/2026-12-06-sceshellcore-fast-triage.md`; REA opened the same SHA, but the first Ghidra inventory call was cancelled after several minutes and no completed REA snapshot exists. Local Ghidra worker remains active; status and no-duplicate guidance are in `docs/PROGRESS.md`.
- Static work ranks and prior findings are tracked in `docs/notes/2026-12-06-rea-artifact-work-queue.md` when available, and the durable REA reports in `docs/notes/`.

## Milestones

### P0 — Resumable static analysis

Use the persistent Ghidra workflow on ShellCore. First obtain the full string and procedure inventory, then let per-function decompilation checkpoint in the background. Review relevant Shell UI, Party Daemon, DiscordAccessor, message and session paths. Record hashes, tool versions, coverage, xrefs, functions, limitations and exact next steps. Reopen the Ghidra project and resume incomplete output without importing the ELF again.

Done when inventory and function output are complete or failures are enumerated, REA follow-up findings are documented, and a non-empty REA snapshot is saved/reload-verified when REA can complete its analysis.

### P1 — Make probe results trustworthy

Before runtime use, harden installer firmware allowlisting, module identity, expected-byte/prologue checks, every memory-operation result, and per-hook installation status. Unknown firmware and mismatched code must fail closed. Build and review on a controlled setup before interpreting counters.

Done when an unsupported or mismatched target installs no hooks and controlled logs distinguish each install/read failure from success.

Status (2026-12-08, branch `ow/handoff3-offset-probe`): code side complete and building; console validation outstanding.

Status (2026-12-09, handoff 3): probe ran on the 13.60 console. 17 of 19 targets clean; one blocker.

- `ps5_udpvoice_probe` (`-DPS5TONET_PROBE_ONLY=1`) resolves the module bases and reads each candidate offset's bytes without writing. Every mprotect/write/cave path is compiled out and the caves are not embedded.
- Console result (fw `0x1360`): all 3 module bases resolved, 0 `UNRESOLVED`; 9 prologue-verified hooks all `PASS`, 0 mismatches; report at `/data/ps5tonet/probe_1360.log`. See `docs/notes/2026-12-09-handoff-3-offset-probe.md`.
- `pd_on_csus_resp = 0x216a80` is confirmed as a canonical function entry at the expected address. Still not proven to be the *correct* function (no reference prologue exists).
- **Blocker:** `pd_discord_join` (`0x9290` -> `0x27515290`) is mid-function, so `verify_canonical_entry` refuses it and the party join trigger does not fire on 13.60. Needs the real enclosing entry or a documented mid-function hook.
- Probe classification now distinguishes `Hook` / `Call` / `Data`, so call-only thunks (`mono_domain_get`) no longer produce a false `PROBLEMS` verdict.
- Not done: no detour has been installed on hardware; console validation of the patching build remains outstanding.

- Firmware selection is exact-match only (`0x1320`, `0x1360`); any other version returns no offsets and `init()` installs no hooks.
- Every hook target carries an expected prologue byte prefix, checked with `mdbg_copyout` before any write. All prologues are verified first; if any mismatch, nothing is patched.
- `kernel_mprotect`, `mdbg_copyin` and trampoline-pointer writes now have their return values checked and abort installation on failure.
- The two trampolines were rebuilt from verified prologues instead of copying bytes: both prologues contain RIP-relative operands (`mov r14,[rip+…]` in `pd_get_user_ctx`, `cmp byte [rip+…],0` in `sh_get_availability_info`), so the absolute canary/flag addresses are loaded with `movabs`.
- `pd_discord_join` (`0x9290`) has no reference prologue; it is installed only after a canonical-function-entry check and is logged as UNVERIFIED. See `docs/decisions/0001-hook-installation-fail-closed.md`.
- 13.60 offsets are sourced from the ps5-discord-ng reference profiles, not from a this-project dump; the earlier `0x216a80` value was never verified here.

### P2 — Passive Party Daemon and Shell UI lifecycle evidence

Add bounded counters for known hook invocation, argument validity categories, branch outcomes, original trampoline result categories, Shell UI availability/keep-alive outcomes, join flag transitions and audio/transport lifecycle. Add sequence/time correlation only with a defined event record. Do not log credentials, tokens, cookies, account/participant IDs, messages, audio, or raw memory.

Done when controlled logs can explain UI action → hook outcome → daemon state → custom transport result without sensitive content.

### P3 — Map an existing native action end-to-end

Trace one action (party join/leave or message send) from Sony UI through accessor/IPC/daemon callbacks to response handling. Identify the exact custom-service insertion boundary and response/state requirements from static evidence and authorized controlled traces. Keep observed behavior distinct from inference.

Done when a request/response contract is documented from evidence and the selected native UI surface demonstrably consumes custom-service state.

### P4 — Custom service vertical slice and expansion

Implement only the mapped operation against the user-owned service, validate in an isolated controlled environment, and expand to additional party/messaging/session surfaces. Evaluate broader PSN-like functions independently; a global backend switch is not assumed.

Done per operation when compatibility, service contract, privacy/security boundaries, firmware scope and repeatable UI-visible validation are documented.

## Parallel ownership

Use separate worktrees/branches and non-overlapping files. Coordinate shared cave layouts and C++ writers as one ownership unit. Keep REA artifact research read-only and have one integrator update the roadmap/progress. Detailed current candidate lanes and owners belong in the research queue/probe review, not duplicated here.

## Safety and evidence limits

Prefer offline static analysis and passive, bounded runtime observation. Do not dump process memory. No speculative memory writes. Any future reversible experiment requires exact structure and firmware evidence, an isolated controlled setup, narrow captured original value, guaranteed restoration/readback, and explicit authorization. Strings and pseudocode do not establish server routes, authentication, wire formats, runtime reachability or service authorization.

## Starting points

- Large binary/resume setup: `docs/REA-LARGE-BINARY-WORKFLOW.md`
- Current progress and next actions: `docs/PROGRESS.md`
- Snapshot and artifact queue: `rea-snapshots/` (local, ignored); prior analysis notes: `docs/notes/`
- Existing probe implementation: `src/party_unlock.cpp`, `caves/party_cave.c`, `caves/shellui_cave.c`

## 2026-12-06 — Ghidra throughput test and recovery notes

- User authorized a speed test and later asked that the failures be documented before further fixes. The long ShellCore job was stopped on user instruction; no full Ghidra or REA inventory was produced for it. The 34 MB ShellCore fast ELF triage did finish separately in about 4 seconds and is documented at `docs/notes/2026-12-06-sceshellcore-fast-triage.md`.
- Benchmark target: `build/caves/party_cave.elf` (18,744 bytes; SHA-256 `111351bdcf077d3861cfceadc150659a9e8d182070760f8cacf7bcc3850e9bb6`). Ghidra 12.1.3 successfully imported/analyzed and saved it in about 23 seconds. This is import timing only; inventory/decompile timings are not yet available.
- Failures found: relative project path gave invalid Ghidra profile; `.gpr` presence and then a non-empty `.rep/idata` check incorrectly implied the program existed; retries then selected `-process` on an empty/stale project. A Java header annotation was inserted among imports, preventing script loading. The profile-isolated worker also lacked standard PowerShell cmdlet discovery and used a SHA API unavailable in its runtime; hashing is now .NET stream based. `TaskMonitor` import was missing in the exporter parallel callback. Each root cause is being addressed in `tools/rea/run-ghidra-checkpoint.ps1` and `tools/rea/ExportReaCheckpoint.java`.
- Persistent import marker now gates `-process`; only write it after Ghidra logs a successful import. A remaining issue is to confirm the marker after import and ensure the post-script compiles, then measure inventory and deep passes. Do not claim complete checkpoint/decompile results until `progress.json` says `inventory-complete`/`complete` and outputs exist.
- Generated project/log/export data stays under ignored `rea-work/`; do not commit it. The benchmark is generic ELF workflow, not PS5-specific.

## 2026-12-06 — benchmark complete

The previously reported ShellCore worker was stopped at the user's direction and has no full inventory. The small-file pipeline is now repaired and verified: party_cave.elf import/analyze/save 21–23 seconds, saved-project inventory 23.9 seconds, deep decompile 21.7 seconds, 4/4 functions and zero failures. See the benchmark record in docs/PROGRESS.md and the workflow. Do not claim large-file throughput improvement yet; next validate on a medium binary, then tune scheduling/parallel decompilation based on measured memory and elapsed time.

## 2026-12-06 — stock speed comparison

Controlled tiny-file comparison (Ghidra 12.1.3, max CPU 4, identical 18,744-byte ELF): stock headless import/analysis 19.24 s; modified cold import + inventory 23.32 s (repeat 23.60 s); resumed deep export 23.59 s for 4/4 functions and zero failures. Modified import is ~21% slower because it includes extra inventory work; full useful output is ~46.9 s. This does not demonstrate a speedup. The verified improvements are checkpoint reuse and automatic strings/xrefs/pseudocode output. Large-file speed needs a separate benchmark. Mixed-encoding log parsing was fixed and the automatic import marker was verified in a clean workspace.

## Fast-first analysis update — 2026-12-06

Checkpoint persistence alone did not speed Ghidra's analyzer. We added a fast local triage before starting Ghidra, with `-FastOnly` and `-SkipFastTriage` options. Same-host measurements: stock Ghidra import/analysis 19.24 s for 18.7 KB ELF and 89.18 s for 1.45 MB ELF; fast ELF triage 0.245 s and 0.432 s respectively. On the 1.45 MB input, triage extracted 6,057 symbols, 3,479 relocations and 11,400 strings. `-max-cpu 16` took 95.30 s on that input, so default set to 4. A generic PE scan of 360 KB took 0.569 s; ShellCore's 34 MB fast triage took about 4 s.

These results prove much faster time to basic strings/format/symbol evidence, not faster disassembly or decompilation. The default path returns the fast report and starts Ghidra in the background. Full analysis still needs separate tuning and large-file benchmarks. Full details and commands are in `docs/REA-LARGE-BINARY-WORKFLOW.md` and `docs/PROGRESS.md`.

Large-file integrated fast path verified on the 34 MB ShellCore: 2.541 s end-to-end, 2.155 s scanner time, 2,577 symbols, 43,420 relocations, 243,670 strings and 8,010 keyword candidates. This confirms rapid first results on a large file; full Ghidra decompilation is separate and remains unverified for ShellCore.

## 2026-12-06 — full Ghidra timing remains under optimization

Measured stock vs modified results: for 1.45 MB ELF, stock Ghidra at 4 CPUs took 89.18 s first run / 74.04 s warm; modified import+inventory took 79.24 s and generated 3,381 procedure rows. For 18.7 KB ELF, stock was 19.24 s and modified inventory path 23.32 s. Full Ghidra per-file speedup is therefore not established. Fast triage delivers the first useful format/string/symbol result in fractions of a second for these ELF/PE examples and 2.541 s for 34 MB ShellCore. These are lower-scope results, not decompilation.

Two-file inventory batch: 65.69 s with MaxParallel 2 vs 75.72 s with MaxParallel 1, both successful. Fixed batch manifest initialization and inventory-complete state handling. Keep parallelism bounded and profile actual hardware. Full-analysis optimization remains an active item; max CPU 16 was slower than 4 on the medium ELF.
