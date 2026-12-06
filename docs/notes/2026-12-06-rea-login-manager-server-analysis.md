# REA analysis: libSceLoginMgrServer.sprx (12.20)

Date: 2026-12-06  
Artifact: `D:/ghildra/projects/SceDiscord.rep/other/12.20/libSceLoginMgrServer.sprx`  
SHA-256: `d52f7254eb89242febd54291a50b4589475feaafd2797bbd3886e7736578dc41`  
Size: 86,864 bytes; ELF x86-64  
Provider: Ghidra 12.1.3 via REA  
Analysis profile: `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`

## Scope and saved state

REA reported 134 Ghidra-defined strings, 197 procedures and 10 memory regions. The inventory is complete for provider-defined records, not packed or undefined string bytes. Full procedure decompilation wrote 177 pseudocode files, skipped 20 external procedures, and had zero failures.

Local artifacts:
- Snapshot: `rea-snapshots/libSceLoginMgrServer-12.20.rea` (5,655,766 bytes; 40 primitive bindings, 1 workflow binding, 93 Evidence records). It reopened against the same SHA and a cached overview returned 197 procedures and 134 strings without Ghidra reanalysis.
- Full pseudocode and index: `rea-snapshots/LoginMgrServer-decompilation/` and `decompile-index.json`.
- Evidence bundle: `rea-snapshots/libSceLoginMgrServer-evidence.json` (2,982,250 bytes; 93 records).
- Firmware, snapshots, and generated pseudocode remain local; do not commit binary or large generated artifacts.

Key Evidence: overview `ev_0a17304a26251f3dae5910b8b46cd116f85ce85feba29d7ed1fffdf04cd5081e`; strings `ev_8e6420b2ba1aec8b10e1f762ebba60d2ba8785b004559038da61d99be5eff1a3`; procedure inventory `ev_cec754b5381e2acc7a59b030dceca13da719dd73e96313848e1e350596fa3551`; decompile manifest `ev_172a072334c07f606110bcdad737cd3ea7918a9145e406493d65db080131d88a`; export reader `ev_6665ba15bbf107b3a7f476fb9383f156cee5868d817257a8ebadd3e4c5d01a8e`.

## String-first inventory

The named strings are local API or state labels. Representative entries and addresses:
- Module/synchronization: `LoginMgrServer` 0x98ce; `SceLoginMgrServerClientMutex` 0x9d33; `SceLoginMgrSharePlayEventFlag` 0x99ab.
- Login service: `connect` 0x9cf0; `loginServiceGetRequestParam` 0x9af9; `loginServiceNotifyRequestFinished` 0x990a; `setLoginFlag` 0x9cac; `getLogoutInfo` 0x9cca.
- User and mapping: `createUser` 0x9cf8; `destroyUser` 0x9dd4; `convertToUserId` 0x9964; `updateUserIdRalatedToPadUniqueId` 0x9c49 (spelling preserved from artifact); `setUserStatus` 0x9bf6.
- Dialog: `dialogGetOpenParam` 0x98f7; `dialogGetAppId` 0x9d50; `dialogSetResult` 0x9c39; `dialogNotifyOpenFinished` 0x9c04; `dialogNotifyCloseFinished` 0x9b62.
- Child and reserved Online ID state: `setCookieOfChild` 0x983c; `isThereCookieOfChild` 0x9b15; `addReserveOnlineIdEntry` 0x9bde; `getReserveOnlineIdEntry` 0x984d; `clearReserveOnlineIdEntry` 0x9a41.
- Store-device and partial-update: `addStoreDevice` 0x98bf; `updateStoreDeviceParams` 0x9d03; `tryGetStoreDeviceParams` 0x9d1b; `sessionEndStoreDevice` 0x9974; `setPartialUpdateOccurredStatus` 0x9865; `isPartialUpdateOccurred` 0x9cd8.
- SharePlay/headset: `sharePlayInitializeAllowPadOperation` 0x992c; `sharePlayGetAllowPadOperation` 0x9aad; `sharePlaySetMode` 0x9cb9; `notifyShellUIState` 0x9951; `notifyHmdConnectInfo` 0x9ae4; `getAppSessionId` 0x98af.
- Safety/Morpheus: normal and Gen2 VR safety-notice names at 0x9b2a, 0x9da0, 0x998a and 0x9b42; Morpheus required-user and assignment flag accessors at 0x98dd, 0x9a77, 0x9a93 and 0x9db7.
- Easy sign-in and telemetry: `notifyEasySignInUserCode` 0x9acb; `notifyEasySignInFinished` 0x9bc5; `sendTelemetryOfCreateUser` 0x9c6a.

## Function observations

- `FUN_00001c40` (0x1c40–0x1d93) initializes a zeroed context, initializes pthread mutex attributes, sets type 2, creates a mutex named `SceLoginMgrServerClientMutex`, and attempts to open `SceLoginMgrSharePlayEventFlag`. It logs initialization failures under `LoginMgrServer`; on event-flag open failure the handle is reset to -1.
- `FUN_00001da0` is the cleanup routine called by startup registration. `FUN_000045e0` calls the initializer then hands initializer, cleanup, context and value 0x10000 to an opaque external registration thunk. The registration behavior is not established.
- The `LoginMgrServer` label xrefs from initialization/error logging. `connect` references at 0x1f0a, 0x1f26 and 0x1fb3 are local service/client code references, not evidence of a remote host.
- Dialog wrappers separately retrieve open parameters and app ID (0x305a/0x3095, 0x334a/0x3385), set a result (0x312a), and notify open/close completion (0x31c5/0x31f8, 0x3285/0x32b8). This maps a local dialog lifecycle, but exposes no remote response schema.
- Login request-parameter and completion names reference 0x341a/0x3455 and 0x34e5/0x3518. Easy-sign-in user-code and completion paths reference 0x373a/0x3775 and 0x3805/0x3838. Their opaque callees prevent payload or server semantics claims.
- User-facing wrappers cover create (0x38ff/0x394a), destroy (0x39dc/0x3a23), login flag (0x3adf/0x3b17), user status (0x3bdf/0x3c17), create-user telemetry (0x3cc4/0x3d09), pad/user mapping (0x366e/0x36a1), and user-ID conversion (0x35a5/0x35d9).
- Reserved Online ID add/clear/get paths reference 0x3dd8/0x3e23, 0x3ec6/0x3f0d and 0x3fb8/0x4004. Partial-update status paths reference 0x417d and 0x4216/0x4249. Child-cookie paths reference 0x2b45/0x2b78 and 0x2c0a/0x2c45.
- Store-device add, update, retrieve and session-end labels reference 0x42d5/0x4308, 0x43bf/0x4404, 0x4493/0x44dd and 0x4565/0x4598. Paired references may be caller/wrapper-side and are not separate wire operations.
- Safety-notice normal and Gen2 VR checks, SharePlay mode/allow-pad settings, HMD state, Shell UI state and Morpheus flags are represented by local wrappers. The event-flag reference establishes a synchronization object, not which runtime paths signal or wait on it.
- Imported thunks use opaque hash-like names. Direct call edges are available where Ghidra resolved them; indirect or external service routines remain opaque.

## Relevance to custom-service work

This file helps map the shell-side login/UI boundary and user/session state: dialog parameters and results, user lifecycle/mapping, request completion, sign-in updates, SharePlay and safety state. Follow-up should compare these names/call paths with SigninDialog, SessionService, Shell UI and Party Daemon, then validate callbacks through passive controlled runtime traces.

Static analysis did not recover server hostnames, request routes, PSN wire framing, TLS/authentication behavior, party or message schemas, a server-routing switch, or an authorization bypass. Names such as `connect` and `loginServiceNotifyRequestFinished` do not establish any of those.

## Export coverage and limitations

The ELF export reader returned unsupported coverage because the artifact has no section headers and the reader does not enumerate dynamic symbols from the dynamic segment. Its empty export array is not evidence of zero exports.

Ghidra string coverage excludes packed or undefined text. Pseudocode is decompiler output, not source. Static xrefs do not establish runtime reachability, event ordering, authorization or behavior. No console, process memory, live server or controlled replay was examined. One startup registration call follows Ghidra terminal-flow modeling; its true no-return behavior is unknown.

## Reproduction

Open the same artifact SHA and import `rea-snapshots/libSceLoginMgrServer-12.20.rea`. Reload verification succeeded. Use the local decompilation index and pseudocode directory for focused rereading.