# libSceNpPartnerSubscription static analysis — PS5 firmware 12.20

## Scope and identity

- Artifact: `libSceNpPartnerSubscription.sprx`
- Size: 85,772 bytes
- SHA-256: `7cd20722ca394198e5c5d7e359bf3451b22a28d5a313428befc29ce8099f1063`
- Format / architecture: ELF / x86-64
- Analysis: Ghidra 12.1.3 through REA; profile digest `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`
- Inventory: 57 defined strings, 71 procedures, 10 memory regions.
- Native functions: 27 non-external, non-thunk procedures batch-decompiled successfully (27 succeeded, 0 failed).
- Exports: unsupported because the ELF has no section headers; dynamic-symbol enumeration from the dynamic segment is unavailable.
- Snapshot: `rea-snapshots/libSceNpPartnerSubscription-12.20.rea`, 127,136 bytes, 11 Evidence records, 1 primitive entry, 2 workflows. Reopened against the same SHA, inventory reloaded as 57 strings / 71 procedures, then closed.

## String-first results

The meaningful strings include:

- `UBISOFT_PLUS` at 0x442c. Its native reference at 0x8ac is within wrapper function 0x8a0.
- `SceNpPartnerSubsUtilIpcFacade` at 0x4439 → facade initializer at 0x4a0.
- `SceNpPartnerSubs` at 0x4457 → service-name construction inside the same initializer.
- `libSceNpPartnerSubscription`, a matching embedded build path, and dependency labels for system, network, HTTP/SSL, IPMI, RTC, user service and telemetry components.
- Most other strings are opaque generated procedure/thunk labels.

The wrapper at 0x8a0 explicitly passes `UBISOFT_PLUS` into the generic service request path. This is observed metadata in this binary; the surrounding code does not define what the identifier means beyond its role as a string argument.

## Function map

### Facade lifetime and setup

- 0x4a0 atomically increments a shared reference count. On the first reference it initializes a synchronized object, names the facade `SceNpPartnerSubsUtilIpcFacade`, constructs a service descriptor with the literal `SceNpPartnerSubs`, uses two observed descriptor fields of 0x200, opens/attaches the client handle, and calls an indirect initializer.
- 0x590 decrements the refcount and, on final release, stops/destroys the IPC client and clears associated fields.
- 0x400 / 0x410 are acquire/release wrappers. The opaque wrappers around 0x420–0x460 call internal subscription operations using the shared singleton.

### Local command protocol

The wrapper routines dispatch through a client vtable using local IPC IDs:

- 0x00020000: one 32-bit input value; used by 0x600 after an opaque helper supplies that value. A successful result sets the initialized flag.
- 0x00020001: no input record; returns a status/output value.
- 0x00020002: packages a scalar, a string with a computed length, and another pointer/value into a local request descriptor.
- 0x00020003: polls the request with the stored context and output pointer.
- 0x00020004: cleanup/finalization call after the poll path.
- 0x00020005: dispatches using the stored request/context and one further value.

The operation at 0x6e0 sends 0x20002, then loops on 0x20003 while the returned status equals 1. It invokes an opaque wait helper with argument 500,000 between polls. On completion it returns an output field and sends 0x20004 to finish the transaction. The unit for 500,000 is not established. The operation wrapper at 0x8a0 forwards the literal `UBISOFT_PLUS` with its arguments into this generic request path.

This is evidence of a local IPC request/poll/cleanup interface, not a remote network protocol. Payload field semantics, command names, response structure, authorization and transport remain unknown.

## Custom-service and probe relevance

This sibling module is useful for mapping subscription-related UI/client boundaries and comparing them with the generic Partner001 facade. It demonstrates a named provider/category string passing through a local request wrapper and a polling lifecycle. Future passive probes could record facade state, request category as a fixed allowlisted label, poll count, terminal status category and cleanup result, while excluding all user-specific payload fields.

The presence of HTTP/network/SSL dependency labels does not establish that this module directly contacts those services. No hostname, endpoint, socket setup, authentication object, request serialization, or wire schema was recovered. The local command IDs must not be treated as remote opcodes.

## Evidence and limitations

- Overview: `ev_5f814fd01266373cfc144ff553cdb910ee172aa94ec23ddcf5983fe0a7ae9ee1`
- String inventory: `ev_644aee3e079c7c42d328613494e29ef148ea246670719ade65d8443e8da9c9fe`
- Procedure inventory: `ev_8ce1a89cc9749f285648262ac8b0732bc411f312e7df87c261a21f2a58237b50`
- Complete local decompilation (27/27): `ev_eb63897eed29b6cf91d17d18b44a0009b672a998428de71e34c9aac87177743e`
- String xrefs: Ubisoft label `ev_d483c7ef47292859e1c734ba8b61e9e997fac079202bda244036321a65ddd4d6`; facade `ev_f0258528c41be681d6bafc646b2d72a797f480d2540784279d946c66ccb5080d`; local service name `ev_9107a4fc8dd4e53d55fd7ba7d3ba15cd0bb6784ebb3a10963e972ee015c6449b`.
- Export inspection: unsupported due absent ELF section headers and unavailable dynamic-symbol enumeration.
- Reloaded overview: `ev_cd7337ddf9d89818d9347e145c8a38432371d913bddaca928c38ca16b057aca3`.

The string inventory covers only Ghidra-defined text. Pseudocode is decompiler output, not original source. Generated thunks and indirect calls obscure API meanings. No runtime or network behavior was observed.
