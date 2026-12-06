# REA analysis: Sce.Vsh.Np.ServiceChecker.dll.sprx (12.20)

Date: 2026-12-06  
Artifact path: `other/12.20/more/Sce.Vsh.Np.ServiceChecker.dll.sprx`  
SHA-256: `74de178eb0ea980024bffb28d8d6843da3b9495614686582bbf6aff0b2eec509`  
Size: 70,428 bytes  
Format/architecture: ELF, x86-64  
Provider/profile: Ghidra 12.1.3; profile digest `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`

## Summary

This small module has an NP service-availability vocabulary and native dispatch scaffolding. Its 93 defined strings include managed-looking type/member names for `NpServiceCheckerApi`, `isAvailable`, `isCached`, request creation/abort/destruction, and availability queries. The 33-procedure inventory is dominated by opaque generated names and short indirect-call wrappers. The request/service names have no native xrefs in the analyzed image, and the managed parser cannot inspect this ELF container. This identifies a candidate availability boundary; it does not recover request fields, service identifiers, response semantics, endpoint, or a custom-service contract.

## Identity and inventories

- Binary overview: Evidence `ev_3390355862cd268e1a964f63234fd601df01bb0a93850a96bd7130d041d4b5be` (10 regions, 33 procedures, 93 defined strings).
- String inventory: `ev_0e40871e11a465a12d51e6a1d809e5c3a3dd2227a5a82c1438199f42410d9242`.
- Procedure inventory: `ev_8ec39447b3fbee8a9d8328caf96504cefa2bc6aa9804b6638358a6196840c17f`.
- Name inventory: 119 provider-reported rows, with discovery coverage unknown (summary Evidence `ev_e850714f95dcf81fdb26af5acf052d81950f4717e1af74f8e15eda223e643942)).
- ELF exports: `ev_c4fc23839f89de31d47c314bbb0996a732145f13ba5764cc9d03c92997af17e5`; unsupported because the ELF has no section headers and dynamic-segment enumeration is not implemented. This is not evidence of zero exports.
- Managed inspection rejected the outer ELF format. Names such as `mscorlib`, `Sce.Vsh.Np.Common`, framework attributes, `NpServiceCheckerApi`, and the embedded PDB/build-path strings are leads only; the PE/CLI metadata and method bodies were not recovered by that parser.
- A request for binary-layout analysis could not run because the optional REA pwntools Python environment is not configured. Ghidra's own overview remains available and is cited above.

## Named service-checker vocabulary

The defined string inventory contains these relevant names (names are preserved as observed; no inferred signatures are assigned):

- Types/modules: `Sce.Vsh.Np.ServiceChecker`, `Sce.Vsh.Np.Common`, `NpServiceCheckerApi`, `NpServiceChecker`, `SceVshNpServiceChecker`.
- API-like members: `_sceNpServiceCheckerIntCreateRequest`, `_sceNpServiceCheckerIntAbortRequest`, `_sceNpServiceCheckerIntDestroyRequest`, `_sceNpServiceCheckerIntGetAvailabilityList`, `_sceNpServiceCheckerIntGetAvailability`.
- Field/property-like members: `isCached`, `isAvailable`, `serviceName`, `serviceNamesNum`.
- Related data names: `SceNpOnlineId`, `onlineId`.

The remaining 93-string inventory contains framework/build metadata and opaque generated identifiers. Opaque identifiers are intentionally omitted from this report; no user account or online-ID values were observed.

## Native procedure observations

The complete 33-procedure inventory was batch-decompiled (Evidence `ev_8372db1433d672e5f29f6a17ecf62c642b8d829303463840cb03b5a517da1001`). Most relevant observations:

- `FUN_00000000` at `0x0` contains a Ghidra-decoded software interrupt/call sequence. Ghidra reports a terminal call with no resolved callee; the no-return basis is unknown. Do not treat it as an application API.
- `_DT_INIT` at `0x10` walks an initializer-pointer area beginning at `DAT_00008040`, calls non-sentinel entries, and has an unresolved indirect dispatch path. This is loader initialization scaffolding.
- `FUN_000000e0` at `0xe0` checks byte-like global `DAT_0000c288`; when nonzero it calls `FUN_00000100`. Evidence: `ev_ac85c4788132b99f9fd487ee2682dc2a3a5183a22d4d88f67b1b51650fd43d57`.
- `FUN_00000100` at `0x100` invokes an unresolved function pointer at `DAT_0000c2f0` and returns its input value. Evidence: `ev_00163009de1bb28324579c3030895e36073c566b897acc98f2f69d94eb312665`.
- Twenty-five short generated procedures occupy `0x1250` through `0x14f0` at 0x1c-byte intervals. Their decompilations each reduce to a call through consecutive slots beginning at `DAT_0000c410` (slot spacing 8 bytes) and return. Example at `0x1250`: Evidence `ev_b75b4e6f23f15867428458cb58c26ac2637b83a227ca48b9ab5aa8d2c7d3d3ed`; function-boundary analysis `ev_806d70f8c705314a7fb8457f981d3a61e6875c7174d469b57f96c1daf582ac27`. Their generated names line up with opaque symbol-like strings, but no service-checker operation is mapped to a slot.
- `_DT_FINI` at `0x1510` uses a guard byte, invokes a callback if supplied, then dispatches through the opaque trampoline at `0x1500` with a pointer-like value from `PTR_LOOP_0000c000`. Evidence: `ev_37546382af395fde8fd301d9e3d193d425a4f8fb8c1919b573b17a090b77a3ee`.
- Native string xrefs for the type and request/member names were empty. Representative exact-query Evidence: `ev_1dd3f56d247ab2647e6a4f3e090c6ab281684079ac19bc684d1af66782c5ad42`, `ev_fb1eeda7cfe14c05fd516da4c88b7500c489692987d0f8896a6ef9cf2c7b74bd`, `ev_3b122cf26619f77c6b91312ad26dfaf1627a1683b4622cda26b7e01fbf866f55`, `ev_d2c5c2410efc078bf342b89142949f23e704ad4b148a6948b06e8cf1469f879f`, `ev_6fa3776bfdda8b6bbd1860f779fcf9a517428fd74355276d93364ce9570d4d97`, and `ev_c1972c4b3e373f85e828a769d8bd6f2360b66d8909f3d81c49499ac1a95c4a82`.

These are Ghidra interpretations of native stubs and pointer tables, not source-level managed method bodies. The recovered signature on a stub is low-confidence decompiler output.

## Probe candidates

After exact firmware/module mapping and the project's hook-integrity gate, prioritize passive observation of:

1. service-check request create/abort/destroy lifecycle and completion status;
2. availability query/list result category and cache-hit outcome;
3. service-name/count selection and caller boundary, with all online IDs and service-specific user data redacted.

First resolve the managed metadata/P/Invoke boundary and identify the correct runtime method-to-native dispatch mapping. Do not hook the opaque Ghidra coordinates as live offsets. No runtime, console, memory, or network probe was performed; no hook or source change was made.

## Limits and relevance

- Static review only. No endpoint, wire format, authentication flow, success/error mapping, service list contents, or custom backend contract was found.
- Defined-string and procedure coverage describes Ghidra's analysis inventory, not complete discovery of packed/undefined strings or all executable logic.
- Native exports are unsupported by the available ELF metadata. The ELF outer container blocked the managed PE/CLI inspector.
- This artifact is a useful candidate for mapping availability checks that may gate existing Sony UI features, but its relationship to messaging/party or replacement server routing is not established.
- All observed addresses are static Ghidra coordinates and must not be used as runtime hook offsets.

## REA evidence and snapshot

- Snapshot: `rea-snapshots/more-ServiceChecker-12.20.rea`, 379,752 bytes, 45 Evidence records, 24 primitive entries, 4 workflow entries.
- Reopened against the same SHA-256; binary overview returned 33 procedures/93 strings and the batch-decompiled `0x1250` evidence reloaded under the same Evidence ID. Session then closed cleanly.
- Snapshot stays local; neither firmware binary nor snapshot blob was committed.
