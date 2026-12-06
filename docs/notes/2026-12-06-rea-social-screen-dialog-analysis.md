# REA analysis: libSceSocialScreenDialog.sprx (12.20)

Date: 2026-12-06  
Artifact path: `other/12.20/libSceSocialScreenDialog.sprx`  
SHA-256: `accf56b3a011dae5e45e273c0d6e66a64120cbc3c2ad963cb14bacdc6e9aaeeb`  
Size: 69,500 bytes  
Format/architecture: ELF, x86-64  
Provider/profile: Ghidra 12.1.3; profile digest `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`

## Summary

This artifact is a small Social Screen dialog client module. Its 48 Ghidra-defined strings expose the names `SceCdlgSocialScr` and `SceSocialScreenDialog`, plus opaque identifiers and common dialog/runtime dependencies. The first named string references a constructor-like routine at `0x610`; the second references an initialization helper at `0x580`. Their decompiled bodies show object/context setup and helper calls, but the helper identities, ABI contract and dialog request semantics are unresolved.

No endpoint, request schema, party/message operation or custom-server behavior was established. This module appears to be a local dialog/client boundary, not evidence of a particular network service.

## Inventory and focused code

- 48 provider-defined strings and 99 Ghidra procedures. Binary overview: 10 observed regions, image base `0x0`, 99 procedures, 48 strings (Evidence `ev_7e3`).
- The type-like string `SceCdlgSocialScr` at `0x441c` references `0x61e`, inside procedure `0x610`. Xref Evidence: `ev_767f5294fa9fb3636e392f2ad232403c0e7e62aa39f6e891768cece5e3289932`.
- The class/library string `SceSocialScreenDialog` at `0x442d` references `0x5bb`, inside procedure `0x580`.
- `0x610` (function Evidence `ev_ea1fa971a8d67be732f552bc43b41a56909a1576782c2f8bf5b87e969bb1d81c`) creates or initializes an object using helper calls and constants, writes a vtable-like pointer into the supplied object, then initializes a subobject at a later field offset. One call uses constant `0x13` and another `0x78`; their meaning is not recovered. The string cross-reference is evidence of association, not a complete class-to-method map.
- `0x580` (function Evidence `ev_081ecb1307bca59669764a1174805a4043b4301b3bb873abfa0101c2b824935f`) prepares a small local object, invokes helpers with a mode-like constant `2`, references the SocialScreenDialog name, initializes a global/resource block of size `0xc000`, and has a stack-check failure path. Exact runtime purpose remains unknown.
- Export enumeration is unsupported: ELF section headers are absent and dynamic-segment export enumeration is not implemented (summary Evidence `ev_d26f5d415b40d6c2c950728c49131dfb8d6e4c6091878360c8910de8766dd8af`). This is not a verified zero-export result.

## Probe candidates

After static module mapping and once the project’s hook-integrity gate has passed, possible bounded status-only observations are:

1. object/context initialization success or failure;
2. subobject initialization and mode selection outcomes;
3. resource allocation/registration success and cleanup counts;
4. dialog request dispatch and completion categories, once the request path is statically resolved.

Do not treat these Ghidra coordinates as live hook offsets. Confirm exact firmware/module identity, load mapping and instruction boundaries first. Do not log dialog payloads, account data, credentials, opaque identifiers or user-visible content. No probe was added or run.

## Limitations and relevance

- Static artifact only: no console, dialog invocation, IPC capture or network behavior observed.
- The binary has many opaque procedure names; only named-string cross-references were prioritized.
- Calls and helper operations are decompiler-derived, with exact object types and semantics unknown.
- Exports are unsupported, not verified absent.
- No custom-service endpoint or party/messaging contract was recovered. Relevance to the first Game Base vertical slice is low/adjacent.

## REA evidence and snapshot

- String inventory: `ev_2f92f38d76fdbbfb37e8aa24bd85458a0c17acbe9be28368324499f4fff24580` (48 strings).
- Procedure inventory: `ev_d4a60a5b30c708af9e80e1de7277028a2cc5fe798e6a8d0f2de931b6600eb68e` (99 procedures).
- Focused xref/function and export Evidence IDs listed above.
- Snapshot: `rea-snapshots/libSceSocialScreenDialog-12.20.rea`, 293,106 bytes, 18 Evidence records, 3 primitive entries, 1 workflow entry. Reloaded against the same SHA-256, then closed cleanly.
- Snapshot remains local and is not committed to GitHub.
