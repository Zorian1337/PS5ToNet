# REA analysis: libSceSocialScreen.sprx (12.20)

Date: 2026-12-06  
Authority: user-supplied shipped artifact; static analysis only.  
Artifact path: `other/12.20/libSceSocialScreen.sprx`  
SHA-256: `028e51a68d9ee180d57279b0ddfe084cae882b5fd240365b92adcdde0c6a6894`  
Size: 68,848 bytes  
Format/architecture: ELF, x86-64  
Provider/profile: Ghidra 12.1.3; profile digest `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`

## Summary

The module is a small Social Screen IPC client library. The provider-reported defined-string inventory includes `SceSocialScreenIpcClient` and `SceSocialScreenIpc`; xrefs lead into an initialization routine that appears to allocate a context/buffer, construct the IPC service name, acquire a service connection, issue a virtual/interface request, and clean up on error. A wrapper obtains a singleton-like context and calls this initialization routine.

This makes the artifact a useful boundary for future Social Screen UI/IPC exploration, but the observed strings and call flow do not identify the IPC command schema, panel actions, PSN endpoint, or custom-service behavior. No messaging/party contract was established.

## Inventory

- Ghidra-defined strings: 44. Relevant named strings: `SceSocialScreenIpcClient` at `0x4884`, `SceSsLibRes_Rwlk` at `0x489d`, and `SceSocialScreenIpc` at `0x48ae`. Thirty-two opaque identifier-like strings are omitted/redacted; dependency/build metadata remains in REA evidence rather than copied into this report.
- Ghidra-defined procedures: 96. Most procedure names are opaque/default labels, so prioritization used the named string cross-reference and caller graph.
- Binary overview: image base `0x0`, ten observed memory regions, 96 procedures and 44 defined strings (Evidence `ev_a01344da8b519fe11b520ab190bc33799c771a7b13d1a6eab579e76c3f493b15`).
- Export enumeration: unsupported. The ELF has no section headers and REA's dynamic-segment symbol enumeration is not implemented; zero exports examined is not proof of zero exports (summary Evidence `ev_16874a4a959fac4422c0b10e4887918520ae98abb1cddd2ca7147f6a837ffdf7`).

## Focused code map

### `0x490` — initialization wrapper

This 18-byte function calls the singleton/context helper at `0x790`, passes its result to `0xa00`, and returns. Evidence: `ev_4291237d64ae259ffdd8626bc635a6e5de90dd6f18b2b2eb3ec255a5cda3729d`.

### `0x790` — singleton-like context helper

The routine checks a global state/pointer and returns an existing value when set. Otherwise it performs initialization under a synchronization/helper call, clears or initializes global fields, constructs a small named object (exact opaque identifier redacted), initializes a larger `0xc000`-sized resource/state object, and returns the stored pointer. Ghidra reports 528 pseudocode code units, five basic blocks, four resolved callees and twelve callers. This is static decompiler output; exact object types and synchronization semantics are not established. Evidence: `ev_40e0dbe2aa238c962e1e60ac219d439f0d0ec6b0c7a2b9af1451f25d8f2e8a7b`.

### `0xa00` — Social Screen IPC client initialization

The caller-provided context is validated and any prior resource/connection is conditionally released. The routine allocates a `0x1800`-sized region, constructs the `SceSocialScreenIpcClient` service name, obtains/creates an IPC client/connection, then invokes a virtual method at vtable offset `+0x80`. The request includes a small command/result structure; one visible command-like byte sequence is `@KL`, but its meaning is unknown. A successful path updates an internal state field to 2. Failure paths release connection/object/buffer resources and clear the stored pointers. These names and structure sizes are only Ghidra decompiler observations; API signatures and exact IPC semantics remain unresolved.

The function is 2,834 pseudocode code units, with 30 basic blocks, 12 resolved callees, three unresolved call destinations, and three referenced strings. The directly relevant string xrefs from `0x4884` lead to `0xa8c` within this function; the Social Screen IPC name is referenced at `0xa7c` and `0xa84`. Evidence: function dossier `ev_aafca02d3fd4c27fc44ea0571df090bccae3889e196b193a76f54d3b2d171481`; string xref `ev_a995ccd1e402c47a1c9986f2491baaa01adcd27115082308ac708daa1a6dd131`; referenced strings view `ev_cd837181e7699bbff94a95f142776490a67313056ce980056ea556ea3dd1de03`.

The request boundary is valuable for future static mapping, but its vtable operation and command/result meanings are not named. Do not infer it routes to PSN or the custom backend.

## Probe candidates

For a later controlled, passive system trace, first map the IPC interface and module load identity statically. If safe and supported by the project’s hook-integrity gate, consider bounded status-only observations at:

1. singleton initialization: existing vs newly initialized state;
2. Social Screen client allocation and connection acquisition outcomes;
3. interface call return category and state transition;
4. cleanup path/resource release counts.

Do not log request buffers, account identifiers, UI content, credentials, or opaque IPC payloads. These Ghidra addresses are analysis coordinates, not live hook offsets. Confirm firmware/build identity, mapping and instruction boundaries before any hook work. No probe was added or run in this analysis.

## Limitations and relevance

- Static artifact only; no console runtime, IPC trace, network capture, or endpoint behavior was observed.
- Ghidra inventory covers defined strings and discovered procedures only; packed/undefined strings and unidentified code may be missed.
- Three call destinations in `0xa00` are unresolved.
- Export enumeration is unsupported because section headers are absent.
- Pseudocode, guessed local types, and opaque procedure labels are decompiler/provider artifacts.
- Direct relevance to the first Game Base custom-service vertical slice is low-to-medium: this identifies an adjacent Social Screen IPC setup boundary, not an action contract or service endpoint.

## REA evidence and snapshot

- String inventory parent: `ev_2cbef8524b05c9b708b0111ab3d933573ee1c3c67caba9c1659566e399debe49`; summary: `ev_b4a2659ff434c490fa3a096661ef13c4f3240c9f689e0e7eb8a3f605381de7a1`.
- Procedure inventory parent: `ev_128dbe62b72df81d1f165297fcdb88d89ddb9aef1afdef06774ea52e96b8abdb`; summary: `ev_d2704e72db5199e688531387cccde23d51b1bffecdcc111171d3a43e25943b9f`.
- Focused functions and binary/export Evidence IDs are cited above.
- Snapshot: `rea-snapshots/libSceSocialScreen-12.20.rea`, 967,662 bytes, 27 Evidence records, 4 primitive entries, 1 workflow entry.
- Reloaded from the saved snapshot against the same source; REA reported the same SHA-256, then closed cleanly. Snapshot remains local and is not committed to GitHub.
