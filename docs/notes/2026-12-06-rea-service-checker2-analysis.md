# REA analysis: Sce.Vsh.Np.ServiceChecker2.dll.sprx (12.20)

Date: 2026-12-06  
Artifact path: `other/12.20/more/Sce.Vsh.Np.ServiceChecker2.dll.sprx`  
SHA-256: `d450cb28e205c5a6febc651e13ded6c34096ecd75e24932edda4683eb7a17a02`  
Size: 70,188 bytes  
Format/architecture: ELF, x86-64  
Provider/profile: Ghidra 12.1.3; profile digest `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`

## Summary

The 102-string inventory contains a strong service-availability API vocabulary:
- internal/native-looking names for `GetServiceAvailability`, `GetServiceAvailabilityA`, `IsSetServiceType`, `CreateRequest`, `AbortRequest`, and `DestroyRequest`;
- types/constants including `SceNpServiceChecker2ServiceType`, `SceNpServiceChecker2FlagArray`, `SCE_NP_SERVICE_CHECKER2_FLAG_SET_SIZE`, and `SCE_NP_SERVICE_CHECKER2_FLAG_BITS_SHIFT`;
- service labels `Youtube`, `Nicolive`, `Twitch`, `Facebook`, `Ustream`, `Dailymotion`, `Twitter`, and `Spotify`;
- data fields `onlineId`, `userId`, `serviceType`, `flags`, and `flagBits`.

These names suggest a wrapper/library that checks availability for a set of named third-party services, with request lifecycle and bitset-style service flags. They do not prove the implementation, returned semantics, endpoints, or relationship to Game Base/party/messaging. The list is not evidence that all named integrations are active on this firmware.

## Format and code coverage

- Ghidra identifies the outer artifact as ELF x86-64 with 10 observed regions, 26 procedures and 102 defined strings (overview Evidence `ev_51d43caae837cbdd71311a43122ab9fc14885879a62bafab27318806f69f35bd`).
- Strings also contain `#Strings`, `mscorlib`, `_CorDllMain`, and `mscoree.dll`, which are consistent with managed assembly metadata. This remains an inference: REA's managed-artifact parser requires a PE target and rejected this ELF container. No managed tables, method bodies, MVID, signatures, or CIL call edges were decoded.
- The native procedure inventory has 26 entries, but names are mostly opaque loader/thunk labels. One sampled function at `0x12f0` decompiles to an indirect jump through a data pointer; Ghidra warns that a jump table could not be recovered and treats it as a call. That is not enough to map the procedure to any named API. Function Evidence: `ev_18f4a90c7f7c5c25474ca87dcdb06fa0e32a467a517af57306ef30d9b563d666`.
- Exact xref queries for the six API names and the principal type/flag strings returned empty lists. Since these are in a managed-string area, lack of Ghidra native xrefs does not establish they are unused.
- ELF export enumeration is unsupported because section headers are absent and dynamic-segment enumeration is not implemented (summary Evidence `ev_af99c80811d1bc41e9c233f1e647aeaba6b18d51991c5d20352dd0d4e8b1066d`).

## Follow-up probes

1. Obtain a supported representation of the managed assembly/metadata (or a matching PE payload) and authenticate its full hash/MVID.
2. Decode exact members for the service-checker API and enum/flag types; map method signatures, request creation/abort/destroy lifecycle, result fields, and in-module calls.
3. Compare with the companion `Sce.Vsh.Np.ServiceChecker.dll.sprx`, `Sce.Vsh.Np.ServiceChecker2.dll.sprx`, `Sce.Vsh.Np.SessionService.dll.sprx`, and any shell caller.
4. Only after the contract is known, consider passive bounded outcome/status counters. Do not log online IDs, user IDs, request structures, or raw result buffers.

These are future research steps; no code hook or runtime probe was added or run.

## Relevance and limits

This artifact is relevant to Sony's service-availability integration surface and could provide comparison context for how the shell models external-service support. It is not direct evidence for an independently hosted PSN-like service, and it gives no messaging/party backend contract. Static metadata names alone are not proof of behavior.

The analysis is limited by the ELF/managed-format boundary, missing section headers, opaque native symbols, and absent native xrefs from the managed-name strings. No console, account, network or external service was contacted.

## REA evidence and snapshot

- Strings: `ev_ca505a71afd9c3337624facd8ee8cb939325b9a22e56f92e414a65624804991d` (102 defined strings).
- Procedures: `ev_a42d4ffb3c3572bbd51a89d9e8ef3219c3e58f4e47c995f1d962c95c2433e105` (26 procedures).
- Overview, sampled function and export-summary Evidence IDs are above; xref query results are retained in the local snapshot.
- Snapshot: `rea-snapshots/more-ServiceChecker2-12.20.rea`, 177,524 bytes, 25 Evidence records, 2 primitive entries, 1 workflow entry. Reopened against the same source SHA-256, then closed cleanly.
- Snapshot remains local and is not committed to GitHub.
