# Resumable REA workflow for large binaries

## Why this exists

REA's Ghidra-backed `open_binary` session is ephemeral until analysis returns and `close_binary` writes a `.rea` snapshot. A timeout/cancel during the initial whole-program analysis may therefore leave only a tiny zero-Evidence checkpoint. Repeating the same call does not make it faster. For very large ELF images, use a persistent Ghidra project and incrementally exported function files as the durable work layer; use REA snapshots for smaller artifacts and targeted follow-up.

The included workflow is static only. It does not execute the target, connect to the console, inspect process memory, or access a network service.

## Start ShellCore in the background

From the repository root in PowerShell:

```powershell
pwsh -NoProfile -ExecutionPolicy Bypass -File .\tools\rea\run-ghidra-checkpoint.ps1
```

Defaults point at the supplied `SceShellCore.elf` and Ghidra 12.1.3 installation. The command returns a PID, SHA-256, output path and log path. The worker runs hidden. Override paths when needed:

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

Do not commit the Ghidra project, original firmware, raw memory, or generated pseudocode tree. Commit a concise evidence-led report, hashes, tool version, coverage, notable strings/functions, unresolved questions, and a precise next step. After the long analysis completes, open the same artifact in REA for focused cross-reference/function dossiers and save/reload a non-empty `.rea` snapshot. The Ghidra project/export layer makes future function review resumable; it is not itself an REA snapshot.

## Smaller binaries

For small artifacts, use REA directly: verify SHA, strings first, procedure inventory, follow relevant string xrefs into complete function dossiers, inspect exports with explicit coverage, export Evidence, close with a snapshot path, reopen that snapshot against the same artifact, verify the overview is cached, and close cleanly. If the provider/client deadline expires without a REA result, check `binary_session`; do not repeat unchanged work. Increase `mcp_servers.rea.tool_timeout_sec` with time for cleanup and response delivery before attempting an operation that exceeded the client deadline.

## Probe work: safe order

1. Finish static maps of Party Daemon, Shell UI, DiscordAccessor and messaging/party support libraries.
2. Harden the existing hook installer before trusting counters: exact firmware allowlist, module identity and expected-byte checks, checked memory-operation results, and explicit per-hook status.
3. Build and validate passive counters on a controlled console; record only aggregate transitions, errors, and coarse timing. Never record tokens, cookies, message contents, participant/account identifiers, audio or raw memory.
4. Map one native action from UI callback through local IPC/daemon and response callback. Define the observed request/response boundary before implementing service routing.
5. Keep runtime probes read-only and bounded. Any future memory mutation needs exact structure/version evidence, a narrow reversible change, guaranteed restoration/readback, isolated account/console and explicit user authorization.

The project's immediate integration target is the existing Sony/Game Base surface with the user's custom backend. Static names and decompiler output are leads, not protocol specifications or proof that a global PSN endpoint can be replaced.
