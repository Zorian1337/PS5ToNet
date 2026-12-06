# libSceVoiceQoS static analysis — PS5 firmware 12.20

## Scope and identity

- Artifact: `libSceVoiceQoS.sprx`
- Size: 74,648 bytes
- SHA-256: `d9d78dc06438d0299e39a75f428fc9f2075e7e705a4826fd149bb099ddb615f9`
- Format / architecture: ELF / x86-64
- Analysis: Ghidra 12.1.3 through REA; profile digest `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`
- Inventory: 66 defined strings, 126 procedures, 10 memory regions.
- Native functions: 34 non-external, non-thunk procedures; batch decompilation succeeded for all 34 (17 + 17, zero failures).
- Exports: unsupported because the ELF has no section headers; dynamic-symbol enumeration from the dynamic segment is unavailable.
- Snapshot: `rea-snapshots/libSceVoiceQoS-12.20.rea`, 234,583 bytes, 8 Evidence records, 1 primitive entry, 3 workflows. Reopened against the same SHA, overview reloaded as 66 strings / 126 procedures, and the session closed.

## String-first map

No readable voice protocol, service endpoint, or high-level exported method name appears in the 66 defined strings. The pool is mostly short opaque generated labels corresponding to procedures/thunks. Readable module/dependency labels include:

- `libSceVoiceQoS` at 0x1550f and `libSceVoice.prx` / `libSceVoice` at 0x154b1 / 0x154c1.
- `libSceLibcInternal`, `libkernel`, and an embedded build path ending with `libSceVoiceQoS.prx`.

Most procedure labels are opaque. That limits caller/API naming and makes cross-artifact correlation more useful than trying to infer names from generated symbols.

## Native behavior observed

### Mode-dependent initialization and teardown

- 0x2d0 initializes one global QoS state only when an inactive guard, non-null handle, expected size/mode arguments, and synchronization check all pass. It stores a mode at 0xc040, resets state fields and per-slot tables, and initializes timing values from a monotonic clock helper.
- The accepted call shape includes size argument 0x40000 and mode 0x10000000 or 0x20000000. Multiple table dimensions depend on a mode bit; observed slot-count expressions resolve to 7 or 15 entries (expression: 7 plus 8 when the mode flag is set).
- 0x5a0 initializes another state variant with arguments 0xc0000 and 0x80000. It resets per-slot/per-peer records and shared flags under the same lock.
- 0x8b0 walks configured slots, releases active per-slot resources, resets shared state, invokes cleanup helpers and clears the initialized flag. Its counterpart is the mode-specific setup path.
- The table uses repeated records with observed strides 0x160 and 0x844. The structure names and exact meaning of each record are unavailable.

### Slot and resource management

- 0x9c0 validates that the QoS state is active, the slot index is within the mode-selected bound, and associated indices are valid. It serializes updates under a mutex, coordinates matching secondary slots, resets or releases prior slot state, and initializes record storage.
- 0xbf0 releases/reset slot resources and linked records, clears per-slot buffers and state flags, and updates related slot entries. Some control flow uses computed indirect calls; those targets remain unresolved.
- 0xec0 clears a shared state and releases associated resources when the requested state matches.
- 0x1080 scans the available slots for a suitable free/eligible record and writes a result index. Slot selection policy is derived from control flow only; it is not given a semantic name.
- 0x14c0 is a small predicate used in slot matching.
- Several later functions around 0x1520–0x1c10 manipulate state/metrics under the global mutex, including numeric mode/value mappings.

### QoS values and per-slot reporting

- 0x1b50 maps an integer input through a series of bounded numeric breakpoints; observed values include 0x0f0a, 0x122a, 0x1644, 0x1c84, 0x3840, 0x5805, 16,000, 24,000, 28,000, 32,000, 36,000, 40,000, 44,000 and 48,000. The function's units and whether these are rates, bitrates, levels or thresholds are not established; do not call them sample rates.
- 0x1ce0 reads one of five indexed per-slot properties (selectors 0–4) and includes a 120-second age check. If the value is stale it clears state and sets an observed state code of 7. The underlying properties are unnamed.
- 0x1e80 maps selectors 0xc8–0xd2 to fields of a per-slot record. The values are raw getters, not documented semantics.
- 0x19e0 clamps selected numeric values against mode-dependent maxima and stores a normalized result in a slot record; 0x1c10 reads selected values.
- 0x3300 and 0x33e0 implement bidirectional mapping between mode-specific accepted numeric values and compact selector codes. This reinforces that the file contains a negotiation/quality-value translation layer, but not what each code means.
- 0x2820 performs a large per-slot update over runtime state and timestamped measurements. It applies input, slot and mode guards, compares state with related records, updates counters/markers and timing values. The interpretation as a QoS observation/update routine is plausible from its module context and data flow, but exact metric definitions are unknown.

### Locking and errors

The routines consistently guard global mutable state with a lock at 0x15110 and return status constants for inactive state, invalid arguments/indexes, duplicate/busy conditions, and resource failures. No symbolic error table was recovered in this pass. Global timing values are derived from a monotonic clock helper. These findings are static analysis, not measured runtime behavior.

## Custom-service relevance

This artifact is a local voice-quality/state-management lead. It can help place passive probes around mode selection, slot allocation/release, update acceptance/rejection, stale-measurement handling, and initialization/teardown outcomes. Good telemetry would record only bounded slot-class/count outcomes and numeric reason categories, not participant identities, audio or packet contents.

It contains no server hostname, socket endpoint, remote request schema, authentication material or wire framing. The observed numeric quality values and slot tables describe a local implementation surface; they must not be treated as a custom service protocol or as evidence that Sony's voice backend can be redirected.

## Evidence and limitations

- Overview: `ev_c4ed3192e7e3c682b9e8b794e72d9303b45825b074feda6c13a5c7e608c54018`
- String inventory: `ev_144f6dad3e1b891aff03db209ae2426d3ade10e1bf59400c0880f20a90073a83`
- Procedure inventory: `ev_bbf03fb74f9c6b9328abb809e99d10e0f02113ae966db293fb5adf610204ff97`
- Decompilation batches (17/17 each): `ev_00597dcc1e132470943a94f5012ac7abba4ec3ae8e41cf9c0860a685ab76cd00` and `ev_87c71f3347f04d828a9fafcc3fbe1db37eaca42791fddc9e1d9afaba5eade07b`.
- Export inspection: unsupported because ELF section headers are absent and dynamic-segment enumeration is not implemented.
- Reloaded overview: `ev_1b8536087253ddc7610a6403f887da442c7078c8076a647f68a0274fe5287735`.

Ghidra's string count includes defined strings only; packed or undefined text may be absent. Decompiled code is provider output, not original source. Indirect/computed calls without resolved targets remain unknown. No live console, runtime or network behavior was observed.
