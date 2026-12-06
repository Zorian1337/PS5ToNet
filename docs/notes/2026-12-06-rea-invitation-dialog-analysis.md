# libSceInvitationDialog static analysis — PS5 firmware 12.20

## Scope and identity

- Artifact: `libSceInvitationDialog.sprx`
- Size: 71,752 bytes
- SHA-256: `2e064bc36d2bed5bd249429a933fe3cc15f31a597b4f63d3b834d6c633bab7e0`
- Format / architecture: ELF / x86-64
- Analysis: Ghidra 12.1.3 through REA; profile digest `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`
- Inventory: 84 defined strings, 152 procedures, 10 memory regions.
- Native functions: 33 non-external, non-thunk functions batch-decompiled (33 succeeded, 0 failed; 2 batches). The procedure map contains 77 thunks and 42 external entries in addition to those 33 local functions.
- Exports: unsupported because the ELF has no section headers; dynamic-symbol enumeration from the dynamic segment is unavailable.
- Snapshot: `rea-snapshots/libSceInvitationDialog-12.20.rea`, 197,191 bytes, 15 Evidence records, 1 primitive entry, 3 workflows. Reopened against the same SHA and inventory verified (84 strings / 152 procedures), then closed.

## String-first results

The two principal defined strings are:

- `SceCdlgIvmUti` at 0x480c. Its data reference points into constructor-like routine 0x140.
- `SceInvitationDialog` at 0x481a. Its data reference points into global initializer 0x16e0.

The string pool also contains module/dependency labels for system, common-dialog, NP manager/common, HTTP/SSL/network/RTC, user-service and InvitationDialog components, an embedded build path, and many short generated-looking labels matching native thunk/procedure names. The dependency strings have no native xrefs in the current view. Their presence does not prove that each library is used on a specific execution path.

The `SceInvitationDialog` initializer at 0x16e0 prepares an object with synchronization/registration helpers, attaches that module name to a global context at 0xc020, clears the active object pointer, and registers cleanup. A separate static-initialization helper at 0x140 creates an approximately 0xa80-byte object and initializes a 0xa58-byte embedded region.

## Function and data flow

### Singleton and lifecycle

- 0xdd0 is a lazy singleton startup routine. If no context exists and a guard routine permits initialization, it allocates an approximately 0xab8-byte object, initializes it, runs setup, and stores it globally on success. Failure paths destroy the partial object and return an error.
- 0x1270 performs singleton teardown under the same global synchronization object and clears the global pointer.
- The operation wrappers at 0xe80, 0x1470 and other nearby routines acquire the global lock, check for initialized state, then release the lock on their exits.
- 0xf10 and 0xf90 return compact state/result flags derived from global state and generated helper calls. Their exact public API names are obscured.

### Structured input validation

The validators at 0xc20 and 0x12c0 are similar and inspect a structured input before dispatch:

- Null input, missing nested pointers and incorrect type/size markers return distinct error constants.
- The routines check fixed byte ranges for zero/termination, validate selector values and inspect two alternative nested data forms.
- Observed bounds include a string scan up to 0x800 bytes, a converted-string length below 0x201, a count up to 0x10 in one branch, and fixed-size arrays/records. These are structural checks in the decompiler output; the field names and documented intended units are unknown.
- The wrappers at 0xe80 and 0x1470 call a generated validation helper after these local checks before forwarding data.

Do not assign semantic names such as recipient, title, or invitee to these fields based only on offsets.

### Request construction and response handling

- 0x2b0 and 0x440 are paired setup/dispatch routines that clear a large result structure, inspect the input selector, allocate one of two local helper-object variants, copy selected fields and invoke the selected object's indirect method. One path writes a state marker of 0; the other writes 1.
- 0x410 and 0x5a0 retrieve/copy results only when the corresponding state marker is in the expected value. The result-copy helpers 0x670 and 0x780 copy a handle and a variable-length array of 0x14-byte records between caller and internal storage. The latter checks that the returned element count matches the internal count before copying.
- 0x610 and 0x720 initialize output records from the input structure and intermediate values. They include pointer/length-like fields and scalar copies, but Ghidra's types are incomplete and one routine exhibits overlapping writes, so this is not a trustworthy standalone structure definition.
- 0x11d0 makes an indirect vtable call on the initialized global object under a lock after state checks. It appears to be a completion/dispatch boundary, but its exact role is not established.
- Several generated wrappers follow the same state-guard pattern and forward to internal helpers. Their symbol labels are opaque, so user-visible operation names cannot be recovered from this file alone.

The native view exposes structured local object flow and error branches, but no explicit remote endpoint, URL, request encoding, authentication object, transport call sequence, or wire schema.

## Custom-service and probe relevance

This file is a useful candidate for the invitation-dialog UI boundary: its name, singleton lifecycle, structured request validation, paired request paths, result records, and completion dispatch can guide cross-artifact work with NP Party, SessionService and the Shell UI callers.

For future controlled passive probes, prioritize: singleton init result, input-validation category (without recording input values), selector/mode branch, dispatch return category, response-copy count/bounds outcome, and cleanup result. Keep account identifiers, recipient data, invitation contents and message text out of logs. No runtime hook offsets should be inferred from these static addresses.

This artifact does not establish how invitation data reaches Sony servers, whether operations are online or local, or how a custom server would answer. It is not evidence of a replaceable remote protocol.

## Evidence and limitations

- Overview: `ev_f97b0673ed67b8d88993d6c8b16e73efe051c29eb37c298515796e5beab821eb`
- String inventory: `ev_ffde56717a1ce4cab96a247e19d531169871f491846078eb1c1967bc6f5b2dec`
- Procedure inventory: `ev_bf73d3a41031c623c50ce63c8a03bc0fba49ed90524e531342808ac4c7e01eaa`
- Function decompilation batches (18/18 and 15/15): `ev_d89005f5500bfa620963a6ba6d870f540c929d7e1cae108e12c48d10be2560a3`, `ev_87c71f3347f04d828a9fafcc3fbe1db37eaca42791fddc9e1d9afaba5eade07b`
- String xrefs: `SceCdlgIvmUti` `ev_90025b05cd9b5309fd6f78c4809dbb911a3d44124b94af414c201b967c120cea`; `SceInvitationDialog` `ev_fbb6a4c94869d8b484da5461006aafb3b39d7f760df5d9722d2b8fa9803bc9dd`.
- Export inspection: unsupported; the retained limitation is absence of ELF section headers and unavailable dynamic-segment enumeration.
- Reloaded overview: `ev_808ea25cf207dd4cc86768c6efc12598df5d4a3bcd89170a834adce6fbb8cbbe`.

The string inventory covers Ghidra-defined strings only; packed/undefined literals may be missed. Decompiler output is not original source. Resolved references do not reveal unresolved indirect targets. No runtime behavior was observed.
