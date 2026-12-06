# libSceNpGameIntent static analysis — PS5 firmware 12.20

## Scope and identity

- Artifact: `libSceNpGameIntent.sprx`
- Size: 71,136 bytes
- SHA-256: `4bb040a701afb7d2b09afb52419a8ca0701ebbb3e19776aeafff510587f20ff4`
- Format / architecture: ELF / x86-64
- Analysis: Ghidra 12.1.3 through REA; profile digest `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`
- Inventory: 79 Ghidra-defined strings, 187 procedures, 10 memory regions.
- Native functions: 92 non-external, non-thunk procedures were batch-decompiled across five complete batches (92 successful, 0 failed). Focused dossiers examined service initialization, IPC wrappers, callback lifecycle and map/list helpers.
- Exports: unsupported. The ELF has no section headers and REA's export inspector cannot enumerate dynamic symbols from the dynamic segment.
- Snapshot: `rea-snapshots/libSceNpGameIntent-12.20.rea`, 1,908,137 bytes, 53 Evidence records, 8 primitive entries, 16 workflow entries. Reopened against the same SHA; inventory reloaded as 79 strings / 187 procedures, then the session was closed.

## String-first map

The meaningful defined ASCII strings are concentrated in a small metadata cluster:

- `SceNpGameIntentLibObject` at 0x5474
- `map/set too long` at 0x548e
- `SceNpSessionService` at 0x549f and 0x5521
- `SceNpGameIntent` at 0x54b3 and 0x5508
- `SceNpGameIntentIpcCallback` at 0x54c3
- `string too long` at 0x54de
- Module/dependency/build-path labels include `libSceNpCommon`, `libSceNpGameIntent`, `libSceNpAppLauncher`, `libSceNpSessionService`, and an embedded build path ending in `libSceNpGameIntent.prx`.

The other 64 defined strings are short opaque generated-looking labels, many matching procedure labels and external thunk names. They were not decoded into source-level API names. They are preserved in the local snapshot; the report does not reproduce the full opaque list.

String references establish native anchors:
- `SceNpGameIntentLibObject` → 0x2d0b (inside 0x2ce0)
- `map/set too long` → 0x1a84 (inside 0x1a80)
- `SceNpSessionService` → 0x38cb (inside 0x38b0)
- `SceNpGameIntent` → 0x2dab (inside 0x2d90), and 0x220d (inside 0x21a0)
- `SceNpGameIntentIpcCallback` → 0xe19, 0xed4, 0xef2 (inside 0xdd0 and 0xe80)
- `string too long` → 0x14e4 (inside 0x14e0)
- Dependency/build-path strings had no native data xrefs in the current Ghidra view.

## Native structure and behavior observed

### GameIntent IPC context

- 0x2ce0 initializes a global object at 0xc100, sets a vtable-like pointer, initializes a synchronization/object field, names the object `SceNpGameIntentLibObject`, then registers lifecycle cleanup.
- 0x2d90 creates/connects a client context using `SceNpGameIntent`, requests a 0x10000-size parameter, and tears down partially created state on error.
- 0x21a0 performs additional client/registration setup when a context field is empty. It constructs a descriptor containing `SceNpGameIntent`, invokes generated helper thunks, stores a returned handle, registers/attaches another object, and then calls an indirect vtable method with arguments including a 10,000,000 value. On failure it destroys and clears owned handles. The exact SDK calls and timeout units are not resolved.
- 0x2c00 / 0x2c60 implement reference-count-like start/stop coordination: the first acquisition initializes both the client and the 0x21a0 context; the final release tears them down. These details are static interpretation of the pseudocode, not runtime validation.

### SessionService IPC context

- 0x38b0 opens a separate service using the string `SceNpSessionService` and a 0x10000-sized parameter; 0x3970 is its matching close/clear path.
- 0x3160 initializes a companion client descriptor. Ghidra reconstructs the split literal as `SceNpSessionService`; the descriptor also contains constants 0x1434, 4 and 0x1000. It registers/attaches the handle and performs the same style of indirect vtable call with a 10,000,000 argument. Exact external call semantics are opaque.
- 0x37c0 / 0x3820 coordinate startup and cleanup for this context, parallel to the GameIntent lifecycle path.

### Request wrappers and command IDs

The binary contains thin request-building wrappers around indirect client-vtable dispatch. Observed command IDs include:

- 0x30000, 0x30001, 0x30002, 0x30003, 0x30004, 0x30005, 0x30006, 0x30007, 0x30008, 0x30009 and 0x3000a.
- For the wrapper family at 0x1e0–0x5f0, IDs 0x30002 through 0x30009 appear in request records; payload fields are assembled as pointer/length pairs and scalar values.
- Other wrappers around 0x24c0–0x2910 issue IDs 0x30000, 0x30001 and further requests in the 0x30000 range.
- At 0x3420, 0x3440, 0x3460 and 0x3480, SessionService-side wrappers issue IDs 0x30000 through 0x30003. They package scalar and pointer/length fields and return an output/error value through caller-provided storage.

These are local IPC request identifiers passed through an indirect client interface. The static map does not identify their command names, request schemas, response semantics, authorization rules, or any remote network endpoint. Similar numeric ranges on distinct context handles must not be merged into one global operation table without further evidence.

### Callback registry and bounded map/list support

- 0xdd0 initializes a callback context, including a sentinel-linked-list-like structure, and labels it `SceNpGameIntentIpcCallback`.
- 0xe80 resets list state and a callback counter, then registers/starts the callback service with arguments including 700 and 0x4000. It marks the context active on a nonnegative result.
- 0xf10 marks the context inactive, stops/destroys the registered object, clears callback list state and returns the stop result.
- 0xf90 accepts a nonempty string and nonzero associated value, locks a context and calls the map insertion/update routine at 0x1500.
- 0x1020 copies a string into bounded small-string storage, performs a map lookup and inserts/updates an item when needed. Oversized strings route to a fatal-style `string too long` helper at 0x14e0.
- 0x1a80 is a fatal-style `map/set too long` helper. Related functions at 0x1500, 0x1730, 0x1940, 0x1aa0 and 0x1b50 implement map/set insertion, lookup, node and list operations. Field meaning and callback payload contents remain unresolved.
- Public-facing-looking wrapper functions at 0x700–0xd90 enforce initialized-state, null/empty-input, and bounded-count checks before forwarding into internal request helpers. Native symbols are generated/opaque, so their individual user-visible operations cannot be named reliably.

## Custom-service relevance

This artifact is a high-value local IPC lead connecting GameIntent and SessionService components, with callback registration, bounded string/map handling, lifecycle ownership, and request IDs. It can guide future passive probes at the client initialization/teardown boundary, callback registration result, request dispatch result, and callback-map changes.

It does not show a server address, DNS name, HTTPS/WebSocket/UDP contract, authentication material, packet schema, or a switch to redirect PSN traffic. It is not evidence that IDs 0x30000–0x3000a are remote protocol opcodes. They are observed local IPC command values. The custom service must be mapped at the actual caller/transport boundary before designing compatible responses.

## Evidence and qualifications

Principal source-session evidence retained in the snapshot:

- Overview: `ev_713a7f6ba2421ac9f86e187f5cfd966d372ce55f70d851fa893b4a1a4e8c3f54`
- Strings: `ev_3acf3bee849708e7fa42e70ff1b471a11c3f885ddb0c7cf32733aae1d5a340eb`
- Procedure inventory: 187 procedures; the retained complete inventory is in the snapshot.
- Batch decompilation: `ev_aaf2f1de9dbc83dda7dbf24588aa027e53b36b7837658eba87b815b98767767f`, `ev_2f2615dcf950c8f38fe907194829d796ce57a165810dcb00e8f36adc6d301a13`, `ev_d0b1d3c47b48bc0995c7ed54931740546591eed62489f293abb1c5f99667b614`, `ev_e4a5cbcee10078a210f57cd4c4dc674e691665f9d4038203e5860fda5cbbba80`, `ev_ce0127f25306e87a81cff426f44b1386bf9dadd9308725e055af24bbf7b6a9df` (each 20/20, last batch 12/12; five total 92/92 successful).
- Focused function dossiers include 0x2ce0 `ev_a8e5d652ac27a75a4c391edc43a7b24d9880b3f43ba7524f8f25c441a7da2a2c`, 0x2d90 `ev_0b474cfd6135c5c92c035a787ab1d7ea3d8688c62b0cb833249fe8e2225dc882`, 0x38b0 `ev_b96fd0d4b20e32b8c87935ad8d16056db82c9c00bde19cff7a40a29798e80e30`, 0xdd0 `ev_9222e38a3d73b8443d2af00f6489881a1664ccb35eafeaa4728d5c621a84fa99`, and 0xe80 `ev_2869d86097bfdbc3a77a1d4200aea725965510d801b7e791c5b3b8ef002aee41`.
- Native-export inspector: `ev_11504f782a79beac1be7cf9479c1a326a4efaf1d742bdf0ab58cd15b0c349ef1`; export enumeration unsupported due absent ELF section headers.
- Reloaded overview: `ev_1ef6164341fd61e41a925035181ad5335a7e307c55e8d85d008a87fdb0979728`.

Caveats: Ghidra only inventories defined string data; packed/undefined text can be missed. Decompiled pseudocode is not source. Resolved references omit computed/indirect calls without known targets. Several wrapper calls target generated thunks whose actual imported function names are unavailable. No runtime behavior was observed.
