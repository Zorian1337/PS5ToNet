# SessionService static analysis — PS5 firmware 12.20

## Scope and identity

- Artifact: `more/Sce.Vsh.Np.SessionService.dll.sprx`
- Size: 70,972 bytes
- SHA-256: `45ece73e145c2c80f3df2ccf5a4a28c344157791d11a11f0c690d6c18a18c9ad`
- Format / architecture: ELF / x86-64
- Analysis: Ghidra 12.1.3 through REA; profile digest `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`
- Snapshot: `rea-snapshots/more-SessionService-12.20.rea`; loaded from snapshot and inventory verified against the same SHA. The previous close response was truncated at the client, but session status showed closed and snapshot import succeeded.

## Inventory and method

The retained Ghidra inventory contains 123 defined strings, 41 procedures and 10 memory regions. The native procedure batch covered 38 non-external procedures; all 38 decompilations completed. ELF export inspection is unsupported for this file because it has no section headers. The managed-artifact inspector requires a PE/CLI input and rejected this ELF wrapper, so the visible managed-looking names could not be mapped to managed metadata members or method bodies.

The inventory is limited to strings Ghidra defined as string data; packed or otherwise undefined string bytes may be absent. Procedure names and pseudocode are Ghidra output, not source code.

## String-first findings

The defined strings include a coherent session-oriented vocabulary:

- Identifier and size labels: `SCE_NP_SESSION_SERVICE_TITLE_ID_MAX_SIZE`, `SCE_NP_SESSION_SERVICE_SESSION_ID_MAX_SIZE`, `SCE_NP_SESSION_SERVICE_GROUP_ID_MAX_SIZE`, `SCE_NP_SESSION_SERVICE_APP_NAME_MAX_SIZE`, `SCE_NP_SESSION_SERVICE_APP_VERSION_MAX_SIZE`, `SCE_NP_SESSION_SERVICE_SESSION_DATA_JSON_MAX_SIZE`, and `SCE_NP_SESSION_SERVICE_PLAYER_SESSION_INVITEES_MAX`.
- Fields and type names: `gameTitleId`, `titleId`, `sessionId`, `groupId`, `groupIdList`, `accountIdList`, `groupIdListSize`, `accountIdListSize`, `sessionDataJson`, `sessionInfo`, `sessionInf`, `SceNpSessionServiceGroupId`, `SceNpSessionServicePlayerSessionInfo`, `SceNpSessionServicePartySessionInfo`, and `SceNpSessionServiceAppInfo`.
- API-like names: `_sceNpSessionServiceSendPlayerSessionRequestToJoin` (string address 0x6350), `_sceNpSessionServiceGetRunningGamePlayerSession` (0x6397), `_sceNpSessionServiceGetJoinedPartySession` (0x63c7), and `_sceNpSessionServiceSendPlayerSessionInvitations` (0x64e2).
- Other module strings include `Sce.Vsh.Np.SessionService`, `Sce.Vsh.Np.Common`, `UserService`, `NpSessionServiceApi`, and `get_ForegroundUserId`.

The names support a cautious inference that this component exposes player/party session operations, including join requests, lookup of a running-game player session, joined-party session lookup, invitations, and structured session metadata. They do not establish parameter signatures, exact semantics, availability rules, or a network API. The numeric values behind the max-size labels were not recovered.

## References and functions

Address xrefs queried for the four API-like strings and selected session data/type strings returned no references. This means the current native analysis did not connect those defined strings to native code; it does not prove the strings are unused or that a managed/runtime binding is absent.

All 38 non-external procedures decompiled successfully in the batch. Most are short opaque indirect-call wrappers at approximately 0x1d30–0x2024, alongside loader initialization/finalization and helper code. The function at 0xe00 is a small field-copy/marshalling-like routine: it copies a 32-bit value and invokes an opaque helper on fields at source offsets around +0x10, +0x29, and +0x33, storing results into destination offsets around +0x10, +0x18, and +0x28 and updating a metadata/barrier-like table. No callers were identified, and the fields cannot be named from the available evidence. It is not safe to assign this helper to a specific session API.

## Custom-service relevance

This is a useful lead for a future session/presence vertical slice because its strings identify player-session, party-session, join, invitation, title, group, and JSON-data concepts. It is not evidence that these operations are routed directly to a remote host, that a PSN endpoint can be replaced, or that the data labels form a server wire schema. The current result exposes no endpoint, authentication flow, serialized request/response, or remote protocol.

## Evidence and limitations

Key retained REA evidence from the source session:

- Overview: `ev_1f910074625356aab742c655dacc39fd903b030ee6790a0cd3e603c7eecb4b9b` (inventory 123 strings / 41 procedures; later reloaded overview `ev_7cc14643b0670856fa6e6aaa9a9ab0306281f83985cc40a428c20a79f794f956`)
- String inventory: `ev_29008e848176750674638c41b9ecf72fdffe3fbf09aca260c8229a1452201000`
- Procedure inventory: `ev_71b4eb8bbb08ac0058d9a7c5245b4ca50966d23e9c260d4a619cc4c3050dff78`
- Batch decompilation (38 procedures): `ev_a5861529592b12245137db80448eb4b0e368bfe083a0f6b372abb3fd093f8356`
- Helper pseudocode: `ev_9dec18730c0be47db2ceb87edd4bf227f039eed6d4b4e89552df9910c34054c0`
- Helper function info: `ev_64e301501b316860cb1ab2e9947fcc347b7a47ecce9388823b70d1b32e7744ff`
- Managed-string xref queries returned empty for API names and selected data labels; see the durable analysis snapshot for their individual Evidence IDs.

## Next work

Continue the smallest-first queue with `libSceNpGameIntent.sprx` (71,136 bytes). Later correlate its findings with Party IPC, Invitation Dialog, SessionService and the Discord/Game Base caller path. Any live probing should begin with passive, redacted outcome telemetry after hook integrity and build validation; do not infer runtime offsets from these static addresses.
