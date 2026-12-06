# REA analysis: libSceNpParty.sprx (12.20)

Date: 2026-12-06  
Artifact path: `other/12.20/libSceNpParty.sprx`  
SHA-256: `6b27815269b964de64553c9ab76b3edc56154b8c8de53e581ed75c4b90929c48`  
Size: 70,588 bytes  
Format/architecture: ELF, x86-64  
Provider/profile: Ghidra 12.1.3; profile digest `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`

## Summary

This artifact exposes an NP Party client that initializes the named local service `ScePartyIpcService`, sends a family of numbered requests through a common client vtable, and processes an event stream. The strings and request paths establish a local IPC boundary. They do not reveal a remote host, network protocol, authentication exchange, wire format, or replacement-server contract.

Ghidra enumerated 73 defined strings and 117 procedures. A batch decompilation completed for all 97 non-external procedures; the other 20 entries are external import stubs. Much of the implementation has opaque generated function names, but the native IPC command IDs, argument-buffer constants, shared state checks, event dispatcher, and several callback registration paths are visible.

## Artifact inventories

- Binary overview: `ev_e786e7615a07ed004e901eb9478b45976a3152daa3b842d8e5e00968702e0e06`: 10 regions, 117 procedures, 73 strings.
- Defined strings: `ev_ee44aad02d33f653dab40d4f96d49ebc02299cf12afb6a9ed585fa78636aaa6c`; an additional full-list receipt is `ev_31c85346a98459eac9e0e3ac99561b6803f93e6f467f2f5a54be94baab7493f8`.
- Procedures: `ev_88ba816ab0e59bf6e3965bcd0931b7951db5a6dca2d72fc09740e5c8b900339a`.
- Batch decompile of 97 non-external procedures: `ev_930bd1961e5a87b0bde423ab3b507c735e2c3dd82ee7666950cedc1435676ca4`; all 97 returned pseudocode successfully.
- Name inventory summary: 504 retained provider rows; discovery coverage is unknown. Summary receipt: `ev_2fa593d32ffb60c8e4d133242dc2410a1e6e4ab2cd5f04ec09c012e8161ea722`.
- Native export inspection: `ev_abf37a183cfa4ff88d589de3f0201450fa4f7e978968c40233c5decd8de19875`; unsupported because the ELF lacks section headers and REA does not enumerate dynamic symbols from its dynamic segment. This is not proof of zero exports.
- Managed PE/CLI inspection rejected the ELF outer format. No managed member bodies were extracted.
- Exact string-reference results: `SceNpParty` at `0x4a04` points into `FUN_00000ce0` (`0xcf8`, `0xd21`), xref Evidence `ev_9eced785b44c9560dfef0585e7737fc80efe5ed67925afece33649c82bd15bf8`. `ScePartyIpcService` at `0x4a0f` points into the function beginning at `0xe10` (xref Evidence `ev_d153c272663eb3925675d1e4c0cb861980e8e3f839dbe7d663ebc026f04ddbea`; containing procedure Evidence `ev_1dd98ecf99c1bbe6d117864b996d915c3ca64094f549565190a33afb75354a16`).

Other readable strings identify dependencies such as `libSceNpManager`, `libSceNpCommon`, `libSceNpCommonCompat`, `libSceIpmi`, and `libSceSysUtil`, plus the Party module name and a build path. The remaining symbols are mostly opaque generated names. Full string/procedure evidence is preserved in the local snapshot; the report omits opaque identifiers.

## Initialization and local service connection

### Party module initialization at 0xce0

Pseudocode Evidence: `ev_3aef85286583c8dc5f2d1725175d9e5b333b8116e2f1e566067fb5649e8d750a`.

The function stores an incoming value in global `DAT_0000c030`, calls a helper with version-like constant `3` and module name `SceNpParty`, and then resolves/starts a module-associated object. On failure it conditionally releases a handle, clears global state, and returns `0x80552505`. Exact helper semantics and status-code definitions are unknown.

### Service attach and initial request at 0xe10

Pseudocode Evidence: `ev_e3964f6486fb763af47a40df89a5f6fac77b1abe732a225e6b14943bd93878bd`; focused function dossier summary `ev_d0571db52dc21ba896915c8ebc2bd88ceb1bd1e459872dc31e88f8c4df279630`.

Observed sequence:

1. Reject a null input pointer, a zero first value, or an already-set initialized flag `DAT_0000c018`.
2. Call a helper to obtain a 16-byte local state and check its first byte; another helper processes a local name buffer initially containing `NpParty`.
3. Copy the caller's first integer and pass it to a helper; initialize the global state block beginning at `DAT_0000c018` using `FUN_00002bb0`.
4. Replace the local name with `ScePartyIpcService`; set descriptor-like fields including `1`, `0x180`, and `0x200`. A helper-derived value above `0x44000` takes an error path.
5. Call an initializer with `0x44000`, then create/open the IPC client using the service-name buffer, mode-like zero, and global `DAT_0000c048`.
6. Invoke client vtable slot `+0x10` with value `3`, then call `FUN_000000d0` to issue the initial command.
7. On success set `DAT_0000c018 = 1`. On failures, release the client and clear the initialized state. Static return constants include `0x80552501`, `0x80552502`, and `0x80552504`; names/meanings are not present.

The initial IPC request at `0xd0` sends command `0x210000` through the common client vtable at offset `+0x58`. Its wrapper constructs a 0x10-sized local descriptor, passes an input count of 2, and a local result slot. Exact structure-field meanings are unknown. Wrapper Evidence: `ev_15c7359d66d14d3dd333c5e4f10d652f18c245590c7b6d01baf2941366a1e694`.

### Request command surface

All 25 wrapper functions call the same indirect vtable slot `+0x58`, with sequential command IDs `0x210000` through `0x210018`. This confirms a broad local IPC request family, but the IDs are not named in this artifact. Do not assign operation semantics from the ordinal alone.

| Command | Wrapper entry | Observed marshaling constants |
|---|---:|---|
| `0x210000` | `0xd0` | Descriptor `0x10`, companion `4`, count `2` |
| `0x210001` | `0x150` | No input pointer/count; 4-byte local result |
| `0x210002` | `0x1b0` | Descriptor `0x28`, count `1` |
| `0x210003` | `0x220` | No input pointer/count; 2-byte local field and output count `1` |
| `0x210004` | `0x290` | Descriptor `0x24`, count `1`; output descriptor `2` |
| `0x210005` | `0x310` | Output descriptor `0x134`, count `1` |
| `0x210006` | `0x380` | Input descriptor `2`, count `1`; output descriptor `0xaa` |
| `0x210007` | `0x400` | Input descriptor `4`, count `1`; output descriptor `1` |
| `0x210008` | `0x490` | Input descriptor `2`, count `1`; output descriptor `0x36` |
| `0x210009` | `0x510` | Three input entries; local fields `0x10` and `0x100` |
| `0x21000a` | `0x5b0` | Input descriptor `8`, count `2`; local field `0x94c` |
| `0x21000b` | `0x640` | Input descriptor `2`, count `2`; local field `0x94c` |
| `0x21000c` | `0x6c0` | Output descriptor `0x10`, count `1` |
| `0x21000d` | `0x730` | Input descriptor `2`, count `2`; local field `0x802` |
| `0x21000e` | `0x7b0` | Output descriptor `4`, count `1` |
| `0x21000f` | `0x820` | Input descriptor `4`, count `1` |
| `0x210010` | `0x8a0` | No input pointer/count; 4-byte local result |
| `0x210011` | `0x900` | No input pointer/count; 4-byte local result |
| `0x210012` | `0x960` | Output descriptor `0x148`, count `1` |
| `0x210013` | `0x9d0` | Input descriptor `2`, count `1`; output descriptor `0x28` |
| `0x210014` | `0xa50` | Input descriptor `4`, count `1`; output descriptor `1` |
| `0x210015` | `0xad0` | Input descriptor `0x28`, count `1` |
| `0x210016` | `0xb40` | Input descriptor `8`, count `2`; local field `0x890` |
| `0x210017` | `0xbd0` | Input descriptor `2`, count `2`; local field `0x890` |
| `0x210018` | `0xc50` | Local descriptor `0x34`, multiple stack arguments |

The raw wrapper map and pseudocode are retained in batch Evidence `ev_063531f1f86c351ab3d65509a893f56ea500449a9e3bf8734e9dc0a8b2d7b0d0`. The words “input” and “output” above describe the argument positions visible in the decompiler call; they are not recovered protocol schemas. Local stack sizes and constants do not establish field meanings.

## Event receive and callback dispatch

The function at `0x2050` (Evidence `ev_395725ffc8312bca5d5c34cb07f54ba7a1b5a377906c7a93997f603d18431cb5`) is the largest decompiled procedure (about 16 KB of pseudocode). It gates on the initialized flag and client pointer, then reads an event through client vtable slot `+0x38` into a `0x180`-sized local result. A returned field drives a switch over event codes `0x00` through `0x18`.

Observed effects, with event meanings intentionally left unnamed:

- Codes `0x00` and `0x0f` copy payload fields into up to four global record slots beginning at `DAT_0000c090`, `DAT_0000c0c8`, `DAT_0000c100`, and `DAT_0000c138`.
- Codes `0x03` and `0x12` compare an event-associated short value with stored record keys and clear matching slot fields.
- Other cases dispatch numeric callback selectors `1` through `0x12` via callback pointers in globals such as `DAT_0000c050`, `DAT_0000c058`, `DAT_0000c060`, `DAT_0000c068`, and `DAT_0000c070`. Some dispatch branches are gated by capability/version-like global `DAT_0000c170`.
- Event code `0x08` uses the callback at `DAT_0000c060` with selector `1`, guarded by a flag in `DAT_0000c07a`; a zero callback result sets another byte there.
- A receive error equal to `-0x7ffdfffd` invokes the helper at `0x1020` and revisits four cached records for callback dispatch. A distinct value `-0x7ffdffdd` is mapped to a no-event-like zero result in this function; names are unavailable.

Function callees: `0x1020` and `0x2cd0` (Evidence `ev_002b402dfca01d8e134f5e8a5af3a617fd8d006ed733e6d07225767845fa7de0`). No caller appeared in the provider's incoming references. This is a static event-polling path, not proof of which user-visible party event each numeric code represents.

## Callback registration and validated request wrappers

- The function at `0x1e60` stores callback pointers from a caller structure into globals `DAT_0000c050`, `DAT_0000c058`, `DAT_0000c060`, and, on newer capability values, `DAT_0000c068`; it stores a callback context in `DAT_0000c088` and issues command `0x210002`. Evidence: `ev_6eb8f2bf5a7f07f457f745cabed012110eab273f5efea9490e90d2bc0a343d17`.
- The alternate path at `0x1ef0` checks that registration is not already active, writes state `0x101` into `DAT_0000c078`, stores four callback pointers and context, then calls command wrapper `0x210015`. Evidence: `ev_d06acdf9d5e4d90c298a1df56499485bbd5606ea4ce361f812f4c49fc2285df9`.
- Several opaque-named request builders validate fixed-layout caller structures before forwarding to IPC wrappers. Examples: `0x10c0` validates counts up to 16, pointers and repeated entries before calling command `0x21000a`; `0x1440` validates a count up to 16 and a size up to `0x800` before command `0x210016`; `0x1750` checks optional arrays and bounded lengths before `0x21000b`; `0x1a00` validates bounded list/buffer fields before `0x210017`; `0x2940` validates a nonzero handle/state and forwards to `0x210009`. These associations follow call edges, not recovered public API names.
- The Ghidra pseudocode and callees for these functions are retained in the snapshot and the batch-decompile Evidence. Decompiler types, names, and object offsets are observations, not source declarations.

## Probe candidates and integration relevance

After the exact module/load mapping and existing hook-integrity gate are established, passive probes could record:

1. module attach/detach result category, without copying service payloads;
2. IPC client creation result, command ID, bounded request/response lengths, and error category;
3. event code and callback selector counts, plus whether one of the four cached slots changed;
4. request-builder validation result categories for count/size guards.

Do not log party/member identifiers, online IDs, handles, callback context pointers, message bodies, voice packets, or IPC payload bytes. Static addresses above are not live hook offsets. No console/runtime/network probe or code change was performed.

This file does not reveal a socket client, DNS name, remote endpoint, wire protocol, credentials, or server replacement switch. It is high-value for understanding the Sony local party IPC contract and callback/event bridge, but a custom server integration still needs the caller above this IPC layer and the daemon/service on the other side.

## Limitations

- Static analysis only; no console, runtime, account, IPC server, or network behavior was observed.
- Twenty external function inventory rows are import stubs; 97 in-image procedures were batch-decompiled successfully.
- Function and imported-symbol labels are predominantly opaque. Numeric commands/events and struct offsets cannot be assigned semantic names from this binary alone.
- ELF export enumeration is unsupported due missing section headers. A missing xref or export in this analysis is not proof the target is absent.
- Ghidra's 10 region / 73 defined-string inventory may omit packed or undefined text.
- The binary's native function call and signature recovery is decompiler output and may be incomplete for indirect flows.

## REA evidence and snapshot

- Snapshot: `rea-snapshots/libSceNpParty-12.20.rea`, 1,496,748 bytes, 61 Evidence records, 50 primitive entries, 3 workflow entries.
- Reopened against the same SHA-256. Reloaded overview retained 117 procedures/73 strings; service initialization pseudocode for `0xe10` reloaded under a new Evidence ID. Session then closed cleanly.
- Snapshot remains local. The firmware file and snapshot blob were not committed.
