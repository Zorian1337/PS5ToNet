# REA analysis: libSceNpFriendListDialog.sprx (12.20)

Date: 2026-12-06  
Artifact path: `other/12.20/libSceNpFriendListDialog.sprx`  
SHA-256: `d41393f1ac28238bc43f7c1cf9204850819e5178c3272c67bd780d7dbf1793b0`  
Size: 70,316 bytes  
Format/architecture: ELF, x86-64  
Provider/profile: Ghidra 12.1.3; profile digest `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`

## Summary

The module is explicitly the NP Friend List Dialog client. Two named strings, `SceCdlgFriend` and `SceNpFriendListDialog`, cross-reference code in two procedures: a constructor-like object initializer and a global/context setup routine. The binary also imports common-dialog, user-service, system-service and launch-control-related modules. Static evidence here points to an in-shell friend-list dialog/client component; it does not expose friend-list request schemas, backend endpoints, or any custom-service behavior.

## Inventory and focused paths

- Ghidra reports 63 defined strings, 110 procedures and ten memory regions (overview Evidence `ev_0f28eb9b9579ea8a690479205e770cfd515e78d9f60a7fa3ea003e76d370ce93`).
- `SceCdlgFriend` at `0x43ac` references `0x10e`, inside procedure `FUN_00000100`. Xref Evidence: `ev_e6e003174e8a3c87e7b86608c32f5a68ee373088e9769b8030d1e51374334061`.
- `SceNpFriendListDialog` at `0x43ba` references `0xd4b`, inside procedure `FUN_00000d10`. Xref Evidence: `ev_a2f0a3331c7086e6210b2a09047394e6b5353534291ea2d704e51b0f55c75e94`.
- `FUN_00000100` (`ev_e32eec94d439c7ea9f7deedab151016cab023371363de80295c49517a206e0fa`) is a constructor-like initializer: helper calls receive a mode-like constant `9`, a type/name argument, and size-like value `0x6e08`; the function writes a vtable-like pointer, initializes a subobject and sets a field at offset `+0xdc7` to `0xffffffff`. Exact object layout and semantic meaning remain unknown.
- `FUN_00000d10` (`ev_76d33b377e563800db3021e149effca251fb2dcce8d003b31bddab8069cb75b6`) prepares a local object, invokes setup helpers, passes a mode-like value `2` and a `0xc000)-sized global/resource block, then checks a guard and has a stack-check failure path. This is initialization scaffolding, not a mapped request/action implementation.
- Export enumeration is unsupported: the ELF has no section headers and dynamic-segment enumeration is not implemented (summary Evidence `ev_7c9e2b2a2b0c9a933a55dfa4c313bd6798af97101cfb399a9b42d368ad1bceaf`).

## Probe candidates

After exact module mapping and the project's hook-integrity gate, passive probes could record:

1. dialog/client context initialization outcome;
2. object/resource setup status and cleanup counts;
3. dialog action dispatch and completion result categories, once the actual UI/request methods are mapped.

Do not hook these REA coordinates directly; they are not live module offsets. Confirm firmware identity, load mapping and instruction boundaries first. Avoid capturing friend identifiers, online IDs, profile data, dialog text, or request structures. No hook or runtime probe was implemented or run.

## Limits and relevance

- Static-only review; no console, friend list, account, IPC, or network behavior observed.
- Function inventory is dominated by opaque names and initialization/thunk scaffolding; only named-string cross-references were followed.
- Helper calls, object sizes, and field offsets are decompiler observations; actual object semantics are not established.
- No custom backend, message/party contract, or PSN endpoint was identified.
- This artifact is relevant as an adjacent native UI surface for friend-list workflows, but has low direct evidence for the first custom Game Base vertical slice.
- ELF export coverage is unsupported, not proof of zero exports.

## REA evidence and snapshot

- Strings: `ev_8b7ebe5057d6b45ffc4310828cce72415a0e1028ba71f2acedec255aba60a589` (63 strings).
- Procedures: `ev_90109072c473e6f1187f18a8ba2e2f3c44bc17904e6ab038f4ab98ca059f9caf` (110 procedures).
- Xref and function Evidence IDs are cited above; overview and export summary are also cited.
- Snapshot: `rea-snapshots/libSceNpFriendListDialog-12.20.rea`, 296,116 bytes, 19 Evidence records, 3 primitive entries, 1 workflow entry. Reopened against the same SHA-256, then closed cleanly.
- Snapshot remains local; no firmware binary or snapshot blob was committed.
