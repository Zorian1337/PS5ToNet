# libSceNpPartner001 static analysis — PS5 firmware 12.20

## Scope and identity

- Artifact: `libSceNpPartner001.sprx`
- Size: 85,376 bytes
- SHA-256: `4ef2ee2babf909af72b01b25640cac030bbea5bb8fb8c0171c2f6cafa480c6a2`
- Format / architecture: ELF / x86-64
- Analysis: Ghidra 12.1.3 through REA; profile digest `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`
- Inventory: 50 defined strings, 62 procedures, 10 memory regions.
- Native functions: 21 non-external, non-thunk procedures batch-decompiled successfully (21 succeeded, 0 failed).
- Exports: unsupported because the ELF has no section headers; dynamic-symbol enumeration from the dynamic segment is unavailable.
- Snapshot: `rea-snapshots/libSceNpPartner001-12.20.rea`, 110,203 bytes, 9 Evidence records, 1 primitive entry, 2 workflows. Reopened against the same SHA, inventory reloaded as 50 strings / 62 procedures, then closed.

## String-first results

Principal strings and native references:

- `SceNpPartner001UtilIpcFacade` at 0x437c → constructor/initializer at 0x470.
- `SceNpPartner001` at 0x4399 → same function at 0x470.
- Dependency labels include `libSceIpmi`, `libSceRtc`, `libSceNet`, `libSceNetCtl`, `libSceHttp`, `libSceSsl`, `libSceSysUtil`, `libSceUserService`, `libSceSystemService`, `libSceSystemServiceTelemetry`, libc and kernel libraries.
- One embedded build path identifies the Partner001 PRX build location.
- The remaining defined strings are mainly opaque generated procedure/thunk labels.

The dependency strings alone do not establish that this module makes a direct network request; the code reviewed here dispatches through a local service-client vtable.

## Function map

### Facade lifetime and setup

- 0x470 increments a shared reference count atomically. On the first reference it initializes a synchronized context, names the facade `SceNpPartner001UtilIpcFacade`, builds a descriptor naming service `SceNpPartner001`, sets two observed descriptor fields to 0x200, opens/attaches the service handle, and makes an indirect initialization call.
- 0x560 decrements the reference count. On the final release it stops/destroys the service object and clears associated fields under the synchronization helper.
- 0x3d0 / 0x3e0 are small wrappers that acquire/release the global facade. The generated wrappers at 0x3f0–0x430 forward other operations to internal methods.
- 0x5d0 obtains a value through an opaque helper, then sends local command 0x20000; on success it sets an initialized flag.
- 0x650 sends local command 0x20001 when the reference count and client handle indicate initialized state.

### Request, poll and completion path

- 0x6b0 checks initialized state and a required output pointer. It submits a request through local command 0x20002, then repeatedly calls command 0x20003 to poll status. When the poll returns the observed retry code 1, it waits using an opaque helper with argument 500,000 and retries. A terminal poll result is returned through a local output field. The function then calls command 0x20004 for transaction cleanup.
- 0x7d0 sends command 0x20005 using two fields from the context.
- The wrapper methods use a vtable dispatcher and local command IDs. The command table is limited to 0x20000–0x20005 in the analyzed bodies. Operation names and payload meanings remain unknown.

These observations support a local IPC request lifecycle with initialization, submission, polling, completion and cleanup. The wait helper's time unit is not proven; the code does not establish a remote request or server response format.

## Custom-service and probe relevance

This is a useful local IPC boundary for later comparison with Shell UI or NP Partner callers. If probing this path, useful passive events are facade init/refcount transitions, command category (0x20000–0x20005), poll count, wait/retry outcome, terminal status category and cleanup result. Do not log raw command payloads or user/account values.

No hostname, endpoint, HTTP request construction, authentication flow, serialized network schema or remote protocol was recovered. The linked HTTP/network/SSL library strings do not override that finding. Local IPC command numbers are not remote opcodes.

## Evidence and limitations

- Overview: `ev_7736bffa8f8f8582884ae63f60175b03c2b8937ef174fabbcc79965eb47cc814`
- String inventory: `ev_f0ea35b2465d0b36cdcd3af7f6a7988878243d25d9fbb043466c2eaa43c847c9`
- Procedure inventory: `ev_1224c47edfba6c71c738334ca780f372fa89212e829c08b340335fd33495f88c`
- Complete local decompilation (21/21): `ev_afbec5abc8e0b5560498193f541d9b60ac4cc2eeaccec80cb77ca4f03b9f25e8`
- String xrefs: facade label `ev_011acc7e08386accc5eca17bdf9f438d13dc016f623e23802177c818ea3d6b43`; service name `ev_b8f09a3eeb2bebda49a347bf18a4da31efb09aabafcab32c6fc2f2ed1cef9f72`.
- Export inspection: unsupported due absent ELF section headers and unavailable dynamic-symbol enumeration.
- Reloaded overview: `ev_9369ebf703b7e894d01345055cc81e8fc0354c9839f4a448a053053d6a6665bb`.

String coverage is limited to Ghidra-defined string data. Pseudocode is decompiler output, not original source. Generated external thunks and indirect calls obscure SDK method names. No runtime or network behavior was observed.
