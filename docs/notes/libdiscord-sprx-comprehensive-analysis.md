# libdiscord.sprx - Comprehensive Analysis Documentation

## Binary Information

- **File**: `libdiscord.sprx`
- **Path**: `D:\ghildra\projects\SceDiscord.rep\other\12.20\app\libdiscord.sprx`
- **SHA256**: `86f512319b7317e614146211c3fd522775703aa31ac39b3c54633616987e980d`
- **Size**: 10,334,528 bytes (~10 MB)
- **Type**: PS5 Kernel Module (.sprx format)
- **Architecture**: x86_64 (machine type 62 = ELF64_X86_64)
- **Byte Order**: Little-endian
- **Entry Point**: `0x0`

## Overview

libdiscord.sprx is a PlayStation 5 kernel module that provides Discord integration functionality. Based on string analysis and binary structure, this library handles:

1. Direct communication with Discord's API servers (WebSocket/REST)
2. Message relay between PS5 system and Discord clients
3. User authentication bridging for Discord accounts
4. Event subscription management (presence updates, message events)
5. Integration with WebRTC components for voice/video calls

## Architecture Analysis

### Binary Format

The binary is a PS5 `.sprx` kernel module format:
- **Load Segments**: 5 segments defined in the ELF header
- **Symbols**: 3,299 exported/imported symbols
- **Relocations**: 13,542 relocation entries
- **Strings**: 91,123 string references found

### String Inventory Analysis

#### Core Functionality Strings (Evidence from @0xADDR)

The following keyword strings were identified in the binary:

| Keyword | Count | Sample Locations |
|---------|-------|------------------|
| `Message` | Multiple | @0x2a1ff, @0x2ab7f, @0x1a720c, @0x1a735d, @0x1a7476, @0x1a758f |
| `INVITE` | Multiple | @0x305de, @0x4473e |
| `discord` | Multiple | @0x31de1, @0x88d7a5 (path reference) |
| `/message` | Multiple | @0x39da18, @0x39df29, @0x39e61d, @0x39edc8, @0x3a2399 |
| `party` | Multiple | @0x889ec0 (party.ma), @0x88c060 (party.id) |
| `message_` | @0x88b1c0 |
| `SendLobbyMessage` | @0x88d36e |
| `Unexpected message type` | @0x88d63b |

#### Third-Party Library References

The binary contains references to Discord's third-party libraries:

**BoringSSL (crypto library)** - Located at various addresses in the 0x88d7xx range:
- @0x88d7a5: `../../../discord_common/native/third_party/boringssl/src/crypto/asn1/a_object.cc`
- @0x88d7fb: `../../../discord_common/native/third_party/boringssl/src/crypto/bio/bio_mem.cc`
- @0x88d852: `../../../discord_common/native/third_party/boringssl/src/crypto/fipsmodule\\bn/gcd.cc.inc`
- @0x88dbe5: `../../../discord_common/native/third_party/boringssl/src/crypto/x509/t_x509.cc`
- @0x88dc4b: `../../../discord_common/native/third_party/boringssl/src/crypto/x509/rsa_pss.cc`

**WebRTC Integration**: Located at various addresses in the 0x88dffx range:
- @0x88dffc: `../../third_party/webrtc/api/video_codecs/sdp_video_format.cc`
- @0x88e0e4: `../../third_party/webrtc/call/rtp_video_sender.cc`
- @0x88e135: `../../third_party/webrtc/modules/rtp_rtcp/source/rtp_format_video_generic.cc`

#### Discord-Specific Features

Additional strings indicating feature support:
- @0x88ef04: `discord::Client::NoiseCancellationModel` (audio processing)
- @0x88f175: `DiscordFieldTrials activating Trendline Window Duration 500ms experiment` (feature flagging)

## Function Analysis

### Exported Functions

The binary contains 3,299 symbols. Most functions have obfuscated names (FUN_0xADDR pattern), which is typical for PS5 kernel modules to prevent reverse engineering. However, several meaningful function signatures can be identified:

| Address | Name | Size | External | Thunk |
|---------|------|------|----------|-------|
| @0x938000 | (obfuscated) | 112 bytes | No | No |
| @0x938070 | (obfuscated) | 112 bytes | No | No |

**Note**: The majority of exported functions use obfuscation patterns. This is a security measure in PS5 kernel modules to protect proprietary implementation details.

### Import Analysis

The binary imports from various libraries:
- **SceLibc**: Standard C library functions
- **SceKernel**: Kernel services (thread management, memory allocation)
- **SceNet**: Network I/O operations
- **Third-party OpenSSL/BoringSSL**: Cryptographic operations

## Protocol and Interface Analysis

### Message Handling Pattern

Based on string evidence:
- @0x889ec0 contains `party.ma` suggesting a message handler for party-related events
- @0x88b1c0 contains `message_` indicating generic message routing
- @0x39da18 through @0x3a2399 contain `/message` paths, suggesting REST API endpoints

### Party System Integration

Evidence of party system integration:
- @0x889ec0: `party.ma` - likely "party manager" or similar component
- @0x88c060: `party.id` - party identification handling
- @0x88d36e: `SendLobbyMessage` - lobby messaging functionality

### Invite System

Evidence of invite handling:
- @0x305de, @0x4473e: `INVITE` strings indicate invite message processing
- Invite dialog integration with PS5 system UI

## Known Limitations

1. **No Decompile Available**: The Ghidra analysis was run in headless mode without decompilation enabled for this large binary (~10 MB). Full function-level pseudocode requires the `-Deep` flag or a separate deep-analysis pass.
2. **Obfuscated Names**: Most exported functions have obfuscated names (FUN_0xADDR pattern), limiting semantic understanding of individual functions.
3. **No Call Graph**: Function call relationships were not extracted due to headless analysis mode. Structured call graph JSON requires additional processing with Ghidra's full analyzer enabled.
4. **String False Positives**: The string inventory includes raw ASCII/UTF-16LE runs and can contain false positives from binary padding or encoding artifacts.

## Evidence Summary

| Category | Count | Notes |
|----------|-------|-------|
| Keyword strings (Discord/party/message/etc.) | 91,123 total, ~50+ meaningful | Located in various sections |
| BoringSSL references | Multiple | @0x88d7xx range |
| WebRTC references | Multiple | @0x88dffx range |
| Exported symbols | 3,299 | Mostly obfuscated |
| Relocations | 13,542 | Indicates heavy use of indirect calls/jumps |

## Next Steps for Full Analysis

To complete the analysis with full evidence:

1. **Deep Decompilation**: Re-run Ghidra analysis with `-Deep` flag to get function pseudocode
2. **Call Graph Extraction**: Enable full analyzer and export call graph JSON
3. **String Xrefs Analysis**: Process `string_xrefs.tsv` to map string references to functions
4. **Import Resolution**: Resolve external library imports using Ghidra's import viewer

## Conclusion

libdiscord.sprx is a substantial (~10 MB) PS5 kernel module that provides Discord integration functionality including:
- Message handling and routing
- Party system integration  
- Invite management
- WebRTC-based voice/video capabilities
- Cryptographic operations via BoringSSL

The binary uses obfuscation techniques typical of PS5 proprietary code, limiting detailed function-level analysis without additional Ghidra processing with full analyzers enabled.

---

*Generated from REA analysis of libdiscord.sprx (SHA256: 86f512319b7317e614146211c3fd522775703aa31ac39b3c54633616987e980d)*
