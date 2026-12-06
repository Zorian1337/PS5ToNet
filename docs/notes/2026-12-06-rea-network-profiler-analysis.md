# REA analysis: libSceNetworkProfiler.sprx (12.20)

Date: 2026-12-06
Status: Static analysis complete for the available Ghidra-defined inventory and identified procedures. Reusable snapshot saved and reopened with matching artifact SHA-256. No runtime or console validation.

## Artifact identity and analysis setup

- Supplied path: `D:/ghildra/projects/SceDiscord.rep/other/12.20/more/libSceNetworkProfiler.sprx`
- REA path: `/mnt/d/ghildra/projects/SceDiscord.rep/other/12.20/more/libSceNetworkProfiler.sprx`
- Size: 67,232 bytes
- Format / architecture: ELF / x86-64
- SHA-256: `7866e1321aa957f8422e10f0e20220e321b28522792989a34037746b2b610ec9`
- Provider: Ghidra 12.1.3
- Analysis profile digest: `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`
- Image base in the analyzed view: `0x0`. Addresses below are analysis-image coordinates, not validated runtime hook offsets.
- Local snapshot: `rea-snapshots/more-libSceNetworkProfiler-12.20.rea` (361,830 bytes; 17 Evidence records, 7 primitive bindings, 1 workflow binding). It was reopened against the same path and REA returned the same artifact SHA-256.

## Strings

REA retained 16 Ghidra-defined strings, covering all 16 rows in the retained view; discovery coverage remains unknown, and Ghidra may omit packed or undefined string data.

- Several literals name dependencies: `libScePubSubClientShared.prx`, `libSceSysmodule.prx`, `libSceNet.prx`, `libSceLibcInternal.prx`, and `libkernel.prx`.
- The image contains the module name `libSceNetworkProfiler` and a build-path string identifying a Prospero Release build under a network-profiler-v2 backend tree.
- One short path-like marker was also present.
- Three short random-looking literals were present in the string inventory and reused as generated symbol labels. Their exact values are intentionally redacted because their role is unknown and they resemble opaque identifiers. Do not treat them as credentials or protocol tokens without separate evidence.

These dependency names and build metadata establish neither a live network request nor a server endpoint, protocol, or feature callback.

## Procedure inventory and function observations

REA reported 7 procedures. The inventory includes loader entry/finalization code, a zero-return helper, a short unreferenced function, and thunk/external records. Procedure discovery coverage is limited to Ghidra's analyzed functions.

- `0x10` (`_DT_INIT`): 184-byte non-contiguous function body. The decompiler describes initialization-array traversal and indirect calls, then a reverse walk of a pointer table with a sentinel-controlled dynamic-loader callback path. One external thunk is involved. Indirect targets are not fully resolved, and several decompiler blocks are marked unreachable; treat this as loader/startup glue, not profiler behavior.
- `0x120` (`_DT_FINI`): 142-byte finalization routine with a one-time guard, a callback-or-fallback path, an external thunk, and a non-null function-pointer table walk. It marks the guard on completion. Two call targets remain unresolved in REA's dossier; no service semantics are established.
- `0xe0`: 3-byte helper returning zero. REA records a direct call from the finalization routine's fallback path.
- `0xf0`: 2-instruction procedure with no recorded callers, callees, or references. Its provider-generated name is redacted; the evidence does not establish a meaningful role.
- `0x110`: a 6-byte thunk performing an indirect jump through a pointer slot; Ghidra resolves it to `0xd000`. `0xd000` is a one-byte thunk whose body is not valid decoded instruction data in this mapping and whose target is an external symbol. The actual external identity and behavior remain unknown. This chain is not evidence of a profiler protocol operation.
- `0x10` and `0x120` contain indirect calls. Ghidra reports unresolved destinations for two calls in the finalizer; these remain unknown.

Ghidra pseudocode, names, calling conventions, and addresses are analysis observations, not original source or stable runtime locations.

## Exports and ELF layout limits

REA's explicit ELF export inspection found no section headers and therefore could not enumerate dynamic symbols from the dynamic segment. It reported export coverage as unsupported with zero examined entries. This is not evidence that the module has no exports.

The Ghidra overview reports image base `0x0`, 10 memory/metadata segments, 7 procedures, and 16 defined strings. Several file regions are unmapped in the provider image; preserve the loader/profile limitation when interpreting missing code or strings.

## Relevance to the custom-service goal

Current static evidence gives this artifact low priority for discovering Game Base, PSN session, messaging, party, or voice service contracts. It appears, from its dependency strings and build metadata, to be a network-profiler component with mostly loader scaffolding exposed to this analysis. No endpoint, request schema, authentication flow, user-visible action, or custom-service callback was identified.

Recommended follow-up is limited to cross-checking this module's imports and runtime load/usage from the owning ShellCore or Shell UI call sites after those artifacts are analyzed. Do not add a probe or hook based only on the module name.

## Evidence ledger

- String inventory parent: `ev_067db62cfa8cc655bd305ada763174f54c03d635a17074b8eb75588e1b12e4ca`; retained page: `ev_90a1bb99338cf8a4ccf1c4ff6b36eaeb011cd6e417276d99efafb7f5ae9af6c1`.
- Procedure inventory parent: `ev_58ac8ab3e62022c0c18a055d10bf57cfa44708e6090cdb486b35675ed0843f91`; retained page: `ev_3cc5e8bf714d73546730e14e7eb771d9c4cfa836b3d5e5e0c10303b05751a866`.
- Function dossiers: `0xe0` `ev_d58c111b0d2cb54d5961f2b296f08327cf3effd10ed180054b7680381dc6e3cc`; `0x120` `ev_b00a0b337c80999c358915ca8d963b6f3857d6f3b32e8cb2c5547a54ec9d175b`; `0x10` `ev_e782529de83250bddedf47cbee3a6941dea0993dc7b0eb9b9387d33de4b75a0a`; `0xf0` summary `ev_95ce439104a14584990d535cd2cefd101365a2d8d4a5cea82e8cc540e05f3e58`.
- ELF export inspection: `ev_28238431dabc7780f9bd2d93fba7b7b1aefd79e3145f0ef9f50f241f6926c57d`.
- Binary overview: `ev_69c066a779f12b9578648a76e5c868882faa7d0f85174fcaabc58968bd0bcee0`.
- Direct thunk dossiers: `0x110` `ev_808150602a8b2e78619d89de0f045f79a7577fec9d81a50543819eaa19aeefd9`; `0xd000` `ev_cad5ca544bd6aa68c5602cfeb6547565174344010325ecb9003bac9b3c3f8ab9`.

## Limits and next step

This was read-only static analysis. No binary bytes were changed, no code was modified, and no build, runtime, network, or console validation was performed. Next in the size-ordered queue is `libSceSigninDialog.sprx` (68,736 bytes), then the remaining artifacts by size. Resume ShellCore after the REA client timeout is increased; its earlier snapshot still contains no analysis Evidence.
