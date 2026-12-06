# REA analysis: Sce.Vsh.CloudClient.dll.sprx (12.20)

Date: 2026-12-06  
Authority: user-supplied shipped artifact; static analysis only.  
Artifact path: `other/12.20/more/Sce.Vsh.CloudClient.dll.sprx`  
SHA-256: `673c9a50ca2065c48c17a2e4e7f96cdaf3fe69f22b8ef736abdfd09e8919814b`  
Size: 69,492 bytes  
Format/architecture: ELF, x86-64  
Provider/profile: Ghidra 12.1.3; profile digest `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`

## Summary

The 120-string inventory contains extensive .NET/CLI-style metadata vocabulary for a CloudClient surface, including `RequestGame`, `ReadyToStreamGame`, `TestConnection`, `Execute`, `Finish`, `Cancel`, `Reset`, status/result/queue members, and constants for session/title/game specs, launch parameters, URI fields, entitlement/product IDs, game intent, benefits, queue/context, and cloud environment. This supports a cautious interpretation that the artifact contains a managed CloudClient component or metadata layer for game-streaming/session operations. Method names alone do not establish implementation semantics or network contracts.

REA's managed metadata tools require a PE target and rejected this artifact because its container is ELF. Ghidra found only 18 procedures in the ELF view and no code xrefs from the named managed metadata strings. The reviewed native helper at `0x910` is a one-instruction-return stub. Thus we cannot map the managed names to executed native code, define argument/response structures, or infer a service endpoint from this pass. This artifact is adjacent to cloud streaming and low direct relevance to the initial Game Base custom-service vertical slice.

## String inventory

The 120 defined strings include:
- assembly/metadata indicators: `mscorlib`, `#Strings`, `Sce.Vsh.CloudClient`, `Sce.Vsh.CloudClient.pdb`, `Sce.Vsh.ShellUI.CloudClient`, `Sce.CloudClient`, `SceVshCloudClient`, and `_CorDllMain`;
- method/member names: `GetInstance`, `ReadyToStreamGame`, `RequestGame`, `Execute`, `Finish`, `Cancel`, `Reset`, `TestConnection`, `ConnectionTest`, `Status`, `Result`, `Queued`, `Finished`;
- field/property names including `VirtualizationType`, `_instance`, `get_Finished`, `set_Finished`, `get_Result`, `set_Result`;
- length constants for session data, switch/game specs, title ID/name/type, Apollo session ID, session ID, product and entitlement identifiers/lists, command, operation mode, store scheme, launch/icon/restart/post-play URIs, deep link, age level, startup/game-boot parameters, launch-spec buffer, benefits, game intent, queueing context, general context and cloud environment.

Opaque identifier-like values were not reproduced. Exact inventory is retained in the REA snapshot and referenced Evidence. Because Ghidra interpreted the artifact as ELF, the strings may be metadata or data embedded in a native wrapper; the managed format inference remains provisional until a parser can authenticate the metadata and MVID.

## Native code and reference checks

- Ghidra reports 18 procedures and 120 defined strings; binary overview Evidence: `ev_2752563adf0fd281ecf7244b934adbff41616b100acb541c0c32112261351ffe`.
- Procedure inventory parent: `ev_c8ed7965830ca0bc4529508683afde878225d69c72b00758e0c0e1215b4469ed`; summary: `ev_eb994552fdbc12c35e97e29495f1065aa53622fec1b9cea1343330dd1230e47e`.
- The `0x910` function is a trivial return stub (dossier `ev_40ad594ca8644f41b22964574667a9603aead07b315dcecd0ff8b862dbcc1918`).
- Exact-address xrefs for ten representative metadata strings (CloudClient type/namespace, request/ready methods, finish/cancel/test-connection names, and selected length constants) returned empty lists. This means Ghidra did not record native references to those string objects; it does not prove the names are unused by a managed runtime or other metadata reader.
- Export enumeration is unsupported: the ELF has no section headers and dynamic-segment enumeration is not implemented (summary Evidence `ev_036cd8e3f04ed3ca1b24807fcc8097e9d71eda31386db7cd3a1b4a8bbf2cd3ba`).
- Managed PE/CLI inspection and member decoding were attempted but rejected with “Managed static triage requires a PE target; observed elf.” No managed metadata tables, method bodies, MVID, P/Invoke map, or authenticated member-level evidence were obtained.

## Follow-up probes and research

1. Find a matching standalone PE/CLI payload or a supported extraction/mapping for this ELF wrapper, then authenticate its MVID and artifact hash before correlating method tokens.
2. If managed members become available, inspect only exact CloudClient types and decoded method IL for RequestGame, ReadyToStreamGame, TestConnection, Execute, Finish, Cancel and Reset. Trace in-module calls and field anchors; do not translate metadata tokens into native addresses without evidence.
3. Compare this CloudClient component with the separately supplied ShellUI CloudClient, SessionService, GameIntent, CloudClient-adjacent UI binaries and runtime call sites.
4. If runtime work is later authorized and the project’s instrumentation gate is satisfied, collect bounded status/queue/return categories only. Do not log session IDs, title/account identifiers, entitlements, request bodies, or launch URIs.

No runtime probe, extraction, hook or custom-service experiment was performed here. The listed method and field names are leads, not proven behavior.

## Limitations and relevance

- Static analysis only; no console, cloud-streaming session, network request, or user account was accessed.
- Managed parser support is unavailable for the ELF container; embedded CLI metadata remains an inference from strings.
- Ghidra's procedure and xref inventories do not show managed method bodies or relationships.
- ELF export coverage is unsupported, not a verified zero-export result.
- No PSN endpoint, authentication scheme, request schema, or custom-service contract was recovered.
- Overall relevance to the initial Game Base task: low; it is a separate cloud-streaming surface that may inform broader online-service work later.

## REA evidence and snapshot

- String inventory parent: `ev_6595335d44f64dbba92f2a7a8c0fbe91294551d4f745511e64f713441d5643dd`; 120 strings, Ghidra 12.1.3.
- Procedure inventory parent: `ev_c8ed7965830ca0bc4529508683afde878225d69c72b00758e0c0e1215b4469ed`; 18 procedures.
- Native overview, function, and export-summary Evidence IDs are above.
- Local snapshot: `rea-snapshots/more-CloudClient-12.20.rea`, 167,673 bytes, 23 Evidence records, 2 primitive entries, 1 workflow entry.
- Snapshot was reopened against the source and REA reported the same SHA-256; the session was then closed cleanly. Snapshot remains local and is not committed to GitHub.
