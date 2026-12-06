# SceShellCore 12.20 fast triage

## Scope and reproducibility

- Input: `D:\ghildra\projects\SceDiscord.rep\other\12.20\SceShellCore.elf`
- SHA-256: `ce3ce15a6db21f055e5314b65b97db8d7c42fd844b91732f7234cf992338c1af`
- Format observed by REA: ELF, x86-64. REA `open_binary` returned successfully for `/mnt/d/ghildra/projects/SceDiscord.rep/other/12.20/SceShellCore.elf` with the same SHA.
- Fast local pass: `tools/rea/fast_elf_triage.py`; Python standard library only; completed in approximately four seconds on the 34,093,492-byte file.
- Output is local/ignored under `rea-work/SceShellCore.elf-ce3ce15a6db2/fast-triage/` (`summary.json`, `sections.tsv`, `symbols.tsv`, `relocations.tsv`, `strings.tsv`).
- REA Ghidra provider: version 12.1.3 available on the Linux analysis host. The session opened, but the first procedure-inventory operation was cancelled after taking several minutes. No completed REA inventory, function dossier, or new REA snapshot is claimed. The old `rea-snapshots/SceShellCore-12.20.rea` is 2,002 bytes and is an empty checkpoint, not usable analyzed state.

## Structural observations

- ELF class 64, little-endian, machine 62 (x86-64), OS/vendor-specific ELF type `0xfe10` (decimal `65040`), entry `0x80`. This is not the standard `ET_CORE` value; preserve the raw type until the platform meaning is verified.
- The image has no section-header table (`e_shoff=0`, section count 0). This explains why tools that depend on section names and conventional symbol tables can miss content; file-to-virtual mapping must use `PT_LOAD` segments.
- Five load segments were present. The fast parser maps file offsets through each segment's `p_offset`/`p_vaddr` range; it does not infer virtual addresses for bytes outside file-backed load ranges.
- Dynamic-table parsing found 2,577 symbol records and 43,420 relocation entries. Those counts are parser observations, not verified Ghidra function counts; stripped/obfuscated names and format-specific dynamic tables may limit interpretation.
- Raw scanning found 243,670 printable ASCII/UTF-16LE runs and 8,010 keyword matches. These deliberately favor recall; code bytes, short fragments, and false positives are included. The local TSV is authoritative for individual offsets; do not treat the keyword count as meaningful API count.

## Candidate custom-service seams from embedded strings

The following strings occur in the image. They are static observations only: no xrefs/call ownership, network use, authentication behavior, environment selection, or runtime reachability have yet been established.

### Messaging and group data

- `/v1/groups/%s/threads/%s/messages` (file offset `0x1c22811`).
- `/v1/members/me/groups/%s` (`0x1c3ae30`), `/v1/members/me/groups/%s/threads/%s` (`0x1c6abc9`).
- `/v1/members/me/groups/%s/threads/%s/messages?before=%s&limit=%d&includeFields=sharedUrlInfo&sharedTypes=playerSession,profile,party%s` (`0x1c46a16`); the matching `after=%s` route is at `0x1d3ece6`.
- `/v1/members/me/groups/newArrival?timestamp=%s` (`0x1ce0ec0`) and `/v1/members/me/groups/%s/newArrival?timestamp=%s` (`0x1d1bfe8`).
- `/v1/members/me/groups?includeFields=groupName,groupIcon,members,mainThread,joinedTimestamp,modifiedTimestamp,messageModifiedTimestamp,totalGroupCount,isFavorite,existsNewArrival,notificationSetting%s&limit=%d` (`0x1ce0f02`).
- `/v1/members/me/groups/%s/threads/%s/messages/%s?includeFields=sharedUrlInfo&sharedTypes=playerSession,profile,party` (`0x1cd4d33`); `/v2/members/me/groups/%s/threads/%s/messages/%s` (`0x1ce0e90`).
- `/v1/groups/%s/invitees` (`0x1cc8f12`), `/v1/groups/%s/icon` (`0x1c76d9c`), `/v1/groups/%s/resources` (`0x1c8ece7`), `/v1/groups/%s/resources/%s` (`0x1c83503`).
- Local persistence schemas include `GroupInfo`, `TmpGroupInfo`, `MessageInfo`, `TmpMessageInfo`, `MessageBlockInfo`, `TmpMessageBlockInfo`, `MediaCacheGroupInfo`, `MediaCacheMessageInfo`, `Attachment`, and `Thumbnail`. These suggest ShellCore has a local group/message cache model, but schema strings alone do not establish which service implementation owns each table.
- Source-like strings name `sceMediaAppSharedStorageIpc::sendMessage`, `readMessage`, `deleteMessage`, buffer conversion, and client/event methods. These are high-value candidates for tracing UI → IPC/shared storage → network synchronization.

### Party/session/presence

- `/v1/playerSessions` (`0x1cfaf37`) and `/v1/playerSessions/` (`0x1c3dc68`).
- Embedded session query text includes `sessionId`, `creatorNpTitleId`, `npCommunicationId`, member/player/spectator fields, `joinDisabled`, `joinableUserType`, `invitableUserType`, caller privilege and `supportedPlatforms`.
- Service/thread names include `PartyCommonClient`, `PartyCommonNative`, and `PartyCommonClientInvite`; API-like identifiers include `sceNpPartyCommonChangeAudioMixBalance` and `sceNpPartyCommonPsNowMuteProprietaryChat`.
- `/v1/internal/users/me/basicPresence/gameTitleInfo` (`0x1cef1e9`).
- Initialization/log strings mention `sceNpSessionManagementVshInitialize`, `sceNpAsmClientServiceInitialize`, and termination paths for NP services. These are useful xref probes but not proof that ShellCore itself performs each operation.

## Interpretation and probe queue

Best current hypothesis: the existing Sony UI/server compatibility boundary is likely reached through NP/WebAPI clients and party/session/message service modules, while ShellCore's shared-storage IPC and local DB mediate message/group cache state. The strings point to distinct REST-like route families and data models that an own-service implementation would need to satisfy. They do not prove a single replaceable host, route remapping mechanism, auth scheme, request headers, response schemas, or that the strings belong to the Discord panel path.

1. Once local Ghidra auto-analysis reaches the post-script, capture the string→address xrefs and function names for every route and `sceMediaAppSharedStorageIpc::*` string.
2. Resolve the containing procedures, caller/callee graph, and local data flow for `sendMessage`, group/thread fetch, new-arrival polling, invitation list, player-session query, and presence routes.
3. Compare those functions against the already analyzed DiscordAccessor, MessagesAccessor, `libSceNpParty`, SessionService, and service-checker artifacts. Separate shared common code from the Discord integration.
4. Record endpoint construction and environment/base-URL selection at the call sites; do not infer a global server switch from route strings.
5. For controlled console validation, add only bounded event counters and response-result categories. Keep credentials, tokens, message bodies, user IDs, and raw memory out of logs.

## Runtime-value suggestion boundary

The present tools analyze the supplied on-disk artifact; they do not read a running PS5 process. A future runtime reader should accept a caller-selected process/module identity, firmware/build SHA, and a narrowly defined address/structure from prior static evidence; return only requested typed fields and read status; and avoid broad memory dumps or credential/content capture. No PS5 process-memory support is implemented or verified by this triage.

