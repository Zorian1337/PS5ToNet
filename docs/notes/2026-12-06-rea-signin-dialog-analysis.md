# REA analysis: libSceSigninDialog.sprx (12.20)

Date: 2026-12-06  
Authority: user-supplied shipped artifact; static analysis only.  
Artifact path: `other/12.20/libSceSigninDialog.sprx`  
SHA-256: `bc163ee1c542b55ece2695e0cfbcae635d84256a216cd76f5144056deb0f2d43`  
Format/architecture: ELF, x86-64  
Provider/profile: Ghidra 12.1.3; profile digest `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`

## Summary

This small sign-in UI module contains a native path that acquires/uses a Login Manager Server context, prepares a request, dispatches through an interface method and handles pending/error/cleanup outcomes. Its names and control flow suggest coordination with the sign-in dialog response. This does **not** reveal the protocol or prove behavior of any external service. It is primarily a UI/service bridge and is not direct evidence for a custom party or messaging endpoint.

String inventory found 47 provider-reported strings. Relevant visible strings identify the sign-in dialog, Login Manager Server, a dialog-response object name, and a named client mutex. Other opaque high-entropy string values are intentionally omitted from this report. Procedure inventory contained 84 Ghidra-defined procedures. Name search yielded no useful semantic symbols; useful functions were located by string cross-references and request-path calls.

## String-to-code map

- The dialog-response name at address `0x4ca4` references `0x1c42`, contained in `FUN_00001b90`. Evidence: `ev_85d75d1c580e1dae136fc86a924993a5c8fe45714e98ec10d44c656b10bd7357`.
- The Login Manager Server string at `0x4d5f` references `0x1bda`, also in `FUN_00001b90`. Evidence: `ev_4c5e30494d49b4a4ddd6579e751c65c53986147479638be8a01accfb2f72d5bd`.
- The dialog class/name at `0x4d22` is referenced from `0x198f`, `0x19cc`, and `0x1a07`; these fall around the module's initialization/coordination logic. Evidence: `ev_36c1bb16f85f70d8fdaab1739c63ed7e04880fc5f87a1d7eea3d7f5465a831de`.
- The mutex name at `0x4ce5` is referenced at `0x19e9`. Mutex error messages also have references around `0x19a0`, `0x19dd`, and `0x1a17`. Exact mutex/message values are not needed to understand the path. Evidence: `ev_70862626cc57d61bb0e2c1f2985348c606ac5a7e7cdaaff24fe037b6ae844582`, `ev_5531dff5d253bae716d9a591770b2661100f6f025f95249c2b7d7eaa99c98f7e`, `ev_fef9d79ebe779b40e6e0af4d1134c65b41b110ff19f72e4d69ab060a0f844609`, `ev_221f4a19a36d6561cc6baeb5894f296fa6f50f772919cb85996d94b9cb109298`.
- Regex string search for `SigninDialog|SceLoginMgrServer|Mutex` returned ten matching strings (Evidence `ev_3629101c66f8d5810b0817d1679de261392b429faad0728524aa7aaadfd8cef`).

## Function observations

### `FUN_00001b90` — Login Manager Server context/response path

The function uses the Login Manager Server context string, ensures or retrieves a service object, then invokes an unresolved virtual method at vtable offset `+0x10` with zero-valued arguments and a status/result output. If the returned status is acceptable, it queries/compares the dialog-response identifier and reports success. Error handling enters a lock/cleanup path that invokes unresolved virtual operations at offsets `+0x18` and `+0x0`, clears context state, and unlocks. A stack-check failure path is present. The exact service methods and response object semantics remain unresolved.

Evidence: full dossier `ev_04206de016a1b63f8e1573d3b53c88fb05ed759076caec8150ee0ec66a250278`; response-string xref above. Dossier reported ten provider limitations, including unresolved indirect calls and decompiler-only types.

### `FUN_00001df0` — request lifecycle

The 835-byte routine validates its request pointer, expected structure size (`0x10`), flags and a user/index range. It checks object state at offset `+0x4010` and has distinct unavailable/in-progress/error returns. It prepares a request using caller data plus a runtime flag and invokes `FUN_00000700`. Two specific returned codes (`0x80020048`, `0x80020003`) take cleanup/retry paths that reacquire the manager context through `FUN_00001b90`. Other paths can invoke an event/timeout-style callback with constant `5,000,000`; the unit and meaning of this value are unknown. Success sets an internal state value to 2. Several indirect callbacks remain unresolved.

Evidence: `ev_c4c6c72a031fbfca28a0fb724e7a89c3ac1b4153d135ad31e7d645ba64a411de`. This is a decompiler-derived static interpretation, not a runtime trace.

### `FUN_00000700` — interface dispatch adapter

The helper builds a small call/result frame containing the caller value and a `0x48`-byte result area, then invokes a virtual method at object vtable offset `+0x58`, passing operation identifier `0x3000d`. If dispatch returns zero, the helper returns the output status; otherwise it returns the dispatch status. Stack-cookie validation and its failure path are present. The operation identifier and output format have no recovered public semantic name.

Evidence: `ev_709c25bbb259996173aa46b3f2030e39c1694ab628ca461f47c7bd97c33b2489`; pseudocode view `ev_b1a97fecb7483d259a466205ac846569268f8c149f4404dea11952f7fa566def`.

### `0x18f0` wrapper

A 15-byte wrapper forwards a static context object and its argument to `FUN_00001df0`, then returns. Ghidra reports the terminal call flow; this is not evidence of a runtime non-returning routine. Evidence: `ev_e976add71b6ab8bdedfbd015d5c8525cca80fb6e64550e77755f84be7457af94`; pseudocode view `ev_207a4dcbf5f40beb88fd9a703cc90e8f70d6a1571ef03f7f36f235cf2bea4252`.

## Static probe candidates

For a future controlled, read-only console trace, correlate only bounded counters/status categories at already-established boundaries:

1. Sign-in dialog request entry and argument validation result.
2. Login Manager Server context acquisition success/failure.
3. Interface dispatch operation result category (do not log request contents).
4. Pending/in-progress state checks and retry/cleanup branch counts.
5. Response-object match/mismatch category and completion outcome.
6. Timeout/event callback invocation and return category; first establish the callback's unit and contract statically or with a controlled trace.

Do not hook these addresses directly from this Ghidra image: they are analysis addresses, not validated live module offsets. Avoid collecting account IDs, credentials, tokens, message data, or raw request structures. Confirm exact firmware/module identity, load mapping, prologues, and hook safety before any implementation.

## Limits and relevance

- Static firmware only; no console runtime, network, custom endpoint, or user-account behavior was observed.
- No server hostname, route, schema, authentication contract, or party/message behavior was recovered.
- Native export inspection may be limited by ELF section metadata and should be checked separately if needed.
- The provider's unresolved indirect/virtual calls prevent assigning exact API semantics.
- Therefore this artifact is useful for identifying a sign-in UI-to-service request lifecycle and future status probes, but is low direct relevance to the initial Game Base custom-service vertical slice.

## REA evidence and snapshot

Primary Evidence IDs: `ev_64d2d2dd25a7977dd7fecf682b8d33bb30259e35630423303db63be47aa71bc5` (string inventory), `ev_75338a48a9787e0ec3d366f313fa9cb629819cdedef5926f49926dfa4d249d25` (47-string summary), `ev_eb84f079959332e9ba1e1f4a3062b67ee48a8df7fa03ad0de21fa1d3cb16768e` (procedure inventory), `ev_4bce418a472e3865985fa8306738818135cc5462e6ca021df359d476d592ab8d` (84-procedure summary), and the function/xref evidence listed above.

Local provider-neutral snapshot: `rea-snapshots/libSceSigninDialog-12.20.rea`  
Snapshot size: 1,224,463 bytes; 23 Evidence records; 4 primitive entries; 0 workflows.  
Reload verification: reopened using the same source artifact and snapshot; REA reported matching SHA-256 `bc163ee1c542b55ece2695e0cfbcae635d84256a216cd76f5144056deb0f2d43`, then closed cleanly.

The binary snapshot is local and not committed to GitHub. Do not commit supplied firmware binaries or snapshot blobs without checking repository size policy.
