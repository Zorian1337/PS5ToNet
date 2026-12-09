# Blockers Log

## REA MCP Unavailable (2026-12-09)
**Status**: CRITICAL BLOCKER  
**Reason**: `opencode` CLI not recognized in PATH; cannot verify ghidra/re-mcp-ghidra MCP connection.  
**Impact**: Cannot perform Phase 1 binary documentation loop as specified by objective (REA MCP mandatory for EVERY binary).  

### Verification Attempts
- Command: `opencode mcp list` → Exit code 1, error: "not recognized as cmdlet/function/script"
- REA MCP tools confirmed unavailable in current environment

### Workaround Status
- Shell-based extraction tools exist (`generate-documentation.ps1`, `extract-strings.ps1`) but violate objective rule requiring REA MCP only
- Existing Ghidra exports available in `rea-work/` directory for some binaries (file-only triage data)

### Current State
From checkpoint summary:
- 3 of 29 binaries documented via existing comprehensive docs:
  - libdiscord.sprx (~10 MB) — complete analysis exists
  - Sce.Vsh.MessagesAccessor.dll.sprx (~1.6 MB) — complete analysis exists  
  - Sce.Vsh.DiscordAccessor.dll.sprx (~1.27 MB) — complete analysis exists
- Remaining binaries in LEDGER.json: status varies (pending/verified/blocked)

### Next Step Required
User must decide on one of the following paths:

**Option A: Restore REA MCP Access (Preferred per Objective)**
- Install/configure opencode CLI and ghidra/re-mcp-ghidra server
- Requires WSL environment setup, uvx configuration, or alternative installation method
- Once restored, resume Phase 1 documentation loop with full REA MCP compliance

**Option B: Continue with Shell-Based Fallback (Violates Objective Rules)**
- Use existing exports in `rea-work/` directory for file-only triage analysis
- Generate comprehensive docs using shell scripts without full Ghidra decompilation/call graphs
- Document binaries but accept incomplete evidence per objective requirements

**Option C: Halt Until MCP Restored**
- Pause all binary processing until REA MCP is available
- Preserve current state in LEDGER.json and existing documentation
- Resume when user provides installation instructions or environment access

### Recommendation
Given the objective explicitly requires "REA MCP mandatory" and "Never substitute another tool," Option A (restore MCP) is preferred. However, if MCP cannot be restored within acceptable timeframe, Option B may be necessary to make progress while documenting limitations clearly in each output.

**Action Required**: User decision on which path to pursue before proceeding with binary documentation loop.
