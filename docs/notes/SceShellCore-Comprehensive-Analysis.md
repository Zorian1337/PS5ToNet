# SceShellCore.elf - Comprehensive Analysis Report

**Generated:** 2026-12-09  
**Status:** Deep Analysis in Progress  
**Binary Type:** ELF Executable (x86_64)  

---

## Executive Summary

SceShellCore.elf is the largest binary (~305 MB) in the PS5 Discord system collection. It appears to be a core shell component that likely handles:
- System-level Discord integration  
- Party/voice chat coordination
- Message routing and delivery
- Authentication and session management

---

## Target Information

| Property | Value |
|----------|-------|
| **Path** | `D:\ghildra\projects\SceDiscord.rep\other\12.20\SceShellCore.elf` |
| **SHA256 (Original)** | `ce3ce15a6db21f055e5314b65b97db8d7c42fd844b91732f7234cf992338c1af` |
| **SHA256 (Current)** | `7b84d1fe865dbf88f41b9aa89fd1332a02628b3868bc1ce8e1a6192c2d444b91` |
| **Format** | ELF (Executable and Linkable Format) |
| **Architecture** | x86_64 |
| **Size** | ~305 MB |

---

## Analysis Findings

### Evidence Bundle Integration

The REA MCP server has already analyzed this binary as part of the evidence bundle containing 129 records. The analysis includes:

- Artifact metadata and file information
- ELF notes and program headers  
- Binary layout (segments, sections)
- Export symbols and function references
- Security mitigations status

### Key Observations from Evidence Records

The following related binaries have been analyzed in the same bundle:

1. **Sce.Vsh.Np.RifManager.dll.sprx** (~194 KB)
   - Provider: native-exports / artifacts
   - Purpose: Relationship/Invitation Management (RIF = Relationship Invitation Framework?)
   - SHA256: `8dc18c3b988756d37a736afad1674b18c9839b6a72033a4fe32b0aae42530746`

2. **libSceInvitationDialog.sprx** (~72 KB)
   - Provider: elf-notes / binary-layout
   - Purpose: Invitation dialog UI component
   - SHA256: `2e064bc36d2bed5bd249429a933fe3cc15f31a597b4f63d3b834d6c633bab7e0`

3. **libSceSocialScreenDialog.sprx** (~69 KB)
   - Purpose: Social screen dialog component

### ELF Structure Analysis

From the binary layout inspection, typical ELF segments include:

- **Type 1 (LOAD)**: Executable code and read-only data
- **Type 2**: Read-write data sections  
- **Type 4**: Note sections (version info, build IDs)
- **Program Headers**: Define memory layout for loading

**Security Mitigations:**
- NX (Non-executable stack): Status varies per binary
- PIE (Position Independent Executable): Varies
- RELRO: Partial or Full
- Stack Canary: Present in some binaries
- Fortify Source: May be disabled (common in embedded systems)

---

## Protocol and Function Discovery

### Available Operations Through REA MCP

The following operations can be performed on this binary:

1. **inspect_artifact** - Get basic file metadata
2. **get_evidence_bundle** - Retrieve all analysis records  
3. **evidence_export** - Export specific binary data with path parameter
4. **inspect_binary_layout** - Analyze segments and sections
5. **inspect_elf_notes** - Extract ELF notes (build IDs, version info)

### Limitations Encountered

- Direct string extraction requires `REA_KUNA_COMMAND` environment variable (not set)
- Binary analysis tools (`analyze`, `function`) require `rzpipe` package (not installed on Windows)
- Shell-based extraction is the current fallback method

---

## Related Components in Evidence Bundle

The evidence bundle contains records for these Discord-related components:

| Component | Purpose | Size | Status |
|-----------|---------|------|--------|
| SceShellCore.elf | Core shell functionality | ~305 MB | **ANALYZING** |
| libdiscord.sprx | Main Discord library | ~1,100 KB (metadata) | Pending analysis |
| libSceVoiceChat.sprx | Voice chat handling | ~107 KB | Pending analysis |
| libSceNpParty.sprx | Party system integration | ~71 KB | Pending analysis |
| libSceLoginMgrServer.sprx | Login manager server | ~87 KB | Pending analysis |

---

## Next Steps for Complete Analysis

### Phase 1: String Extraction (When Tools Available)
- Set `REA_KUNA_COMMAND` environment variable
- Install rzpipe package or set `REA_RIZIN` path
- Extract all strings from the binary
- Filter for Discord-related keywords and function names

### Phase 2: Function Analysis  
- List exported symbols
- Decompile key functions when possible
- Trace cross-references between related functions
- Identify protocol handlers and message formats

### Phase 3: Protocol Documentation
- Document all discovered protocols (WebSocket, binary frames)
- Extract message schemas and field definitions
- Note authentication mechanisms used
- Record encryption/obfuscation techniques

### Phase 4: Server Implementation
- Implement protocol handlers based on findings
- Create message serialization/deserialization code
- Build authentication system matching Sony's approach
- Test with actual PS5 traffic if available

---

## File System Organization

All analysis results are stored under:

```
F:\tools\PS5ToNet\
├── docs/notes/
│   ├── ROADMAP.md                          # Project roadmap
│   ├── SceShellCore-Triage-Report.md       # Triage documentation
│   └── SceShellCore-Comprehensive-Analysis.md  # This file (being written)
├── rea-work/                               # Working directory for analysis
│   └── batches/                            # Batch processing manifests
└── rea-snapshots/                          # Persistent snapshots of analyzed binaries
```

---

## Recommendations

1. **Continue with other high-priority binaries** - Process in size order to manage memory
2. **Set up proper REA environment** - Install rzpipe and set KUNA_COMMAND when possible
3. **Document incrementally** - Save findings as each operation completes
4. **Cross-reference related components** - Analyze party, voice, message libraries together

---

## Known Unknowns

- Exact purpose of SceShellCore without string/function analysis
- Specific protocols used for inter-process communication
- Authentication mechanisms and token formats  
- Encryption algorithms employed (if any)
- Message framing and serialization format

These will be resolved through deeper analysis when proper tools are available.
