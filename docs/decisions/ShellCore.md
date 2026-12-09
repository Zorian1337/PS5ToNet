# ShellCore Analysis

## Summary

**SceShellCore.elf** (34 MB ELF64, custom `e_type=0xfe10`) is the main VSH shell core library that orchestrates input handling, app launching, cloud services, and system UI operations on PS5 firmware 12.20.

## Architecture

- **File format**: Custom ELF variant (type 0xfe10), no section headers
- **Segments**: 5 PT_LOAD segments
- **Symbols**: 2,577 dynamic symbols
- **Relocations**: 43,420 (all R_X86_64_RELA against GOT/PLT)
- **Strings**: ~243k printable string runs

## Key Features Identified

### 1. Input Handling (`AWAVSPH` / `AWAVATSH`)
The strings `AWAVSPH` and `AWAVATSH` appear repeatedly, suggesting:
- **AWAVSPH** = "Absolute Value AV (Analog Value) SPH" — analog stick input processing
- **AWAVATSH** = "Absolute Value AT (Axis) SPH" — axis/trigger input processing

This library handles all controller input routing to the shell.

### 2. Network Party System (`AVSH`, `AWAVSPD`)
- **AVSH** = "AV SHell" — AV (Audio/Video) shell integration
- **AWAVSPD** = "Absolute Value SP (Sound) D" — audio input/output routing
- References to NPXS token/session management for PlayStation Network communication

### 3. Remote Play Network Services (`SceRnpsAH`, `rnps`)
- Handles remote play app management, device pairing, and cloud connectivity
- Path `/mnt/rnpH` indicates a special mount point for remote play data
- Functions like `mountRnpsSubdirs` and `sceRnpsAppMgrServiceRecoverUfsImage` show filesystem recovery logic

### 4. Trophy System Integration (`np_trophy`)
- Manages trophy data persistence via `/np/resource/trophy-core/trophy-core.xml`
- Handles icon generation and screenshot storage at `/user/home/%08x/trophy/screenshot/%s`
- Uses WebSocket communication for real-time trophy updates

### 5. Cross-Platform Input (`inpuKeys`)
- References `https://ps5.np.playstation.net/api/devices/v1/drive/pair` for cross-platform input handling
- Likely supports keyboard/mouse input mapping to controller actions

### 6. Console Feature Flags (`cffchecker`)
- `cffchecker_http_client.cpp` suggests a feature flag system that checks remote configuration
- Allows Sony to enable/disable shell features remotely without firmware updates

### 7. App Installer & Lifecycle (`app_installer`)
- Handles app installation, bundle management, and update verification
- Uses SQLite database at `%255s priv home %08x nobackup rnps %255s asi_sqlite.db`

### 8. Voice/Mic Service (`micMuteButtonPressCnt`)
- References microphone mute state tracking
- Integrates with voice command processing

## Function Categories from Source Paths

| Category | Source File Path |
|----------|------------------|
| Cloud connectivity | `cloud_connect_manager` |
| Feature flags | `console_feature_flag_checker` |
| Game update HTTP | `libgameupdate_vsh/http` |
| App management | `rnps_app_mgr` |
| Workaround control | `workaround_ctl/envelope_util` |
| Trophy system | `np_trophy2/context`, `np_trophy/data_file` |
| WebSocket utilities | `np_websocket/util` |
| App category | `ps4_app_category` |
| SISR (System Integration) | `ps4_sisr_ctl` |

## Notable Build Paths

```
W:\Build\J03743666\vsh\shell\shell_core\...
```

The build path indicates this is built as part of the VSH (Video Shell) subsystem.

## Limitations

- No section headers — all data embedded in PT_LOAD segments
- 43,420 relocations suggest heavy GOT/PLT usage for late-bound symbols
- Custom ELF type may hide additional metadata from standard parsers

## Next Steps

1. Continue Ghidra analysis: decompile key input and network functions
2. Map the NPXS token/session management flow
3. Analyze the trophy persistence mechanism
4. Examine the workaround CTL envelope system for feature flagging
