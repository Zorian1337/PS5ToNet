# REA analysis: Sce.Vsh.VoiceMsg.VoiceMsgWrapper.dll.sprx (12.20)

Date: 2026-12-06  
Artifact path: `other/12.20/more/Sce.Vsh.VoiceMsg.VoiceMsgWrapper.dll.sprx`  
SHA-256: `1cac094ce104fd79292b2b227fc2635c11f110025079d6a28ba3b4eb25866fcf`  
Size: 70,640 bytes  
Format/architecture: ELF, x86-64  
Provider/profile: Ghidra 12.1.3; profile digest `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`

## Summary

This is a Shell UI voice-message wrapper surface. Its strings name Sony voice-message record/play/stop operations, callback registration, microphone-audio initialization/termination and show/hide controls, task states/types, an AAC-file field, and a detailed error vocabulary. The artifact appears to bind managed/UI code to native voice-message APIs, but REA's managed parser rejects the ELF wrapper and the native function names are opaque indirect-call stubs. No function-to-P/Invoke mapping, voice-message payload format, message-service endpoint, or remote upload/download behavior was recovered.

## Inventories and coverage

- Binary overview: `ev_2f3d35173b4bba768eca5bb4060f3656c0985104449ce12c5c5250231c7dafca` (reloaded receipt `ev_ac2c9261869befe561cd4816a81f58c2e687d204d1a8948b972d7000f4eb18ce)): 10 regions, 37 procedures, 161 defined strings.
- String inventory: `ev_729355e7aca9a4c8df4c8268ba9019c56ec33c60f7c91ef94081551ce9999dcc`.
- Procedure inventory: `ev_dace9a3eea4882252564999a18e07ba8e83e4956865e3e80e2c9ae96f63b306c`.
- Batch decompilation: `ev_fba6341b521bccc02410e61faa5d912e704846115edc344cd72a18d95643c680`; all 34 non-external entries returned pseudocode. Three external/import entries were excluded.
- Native export enumeration: `ev_b1baf0ad60e83859bc9df4c143ecf1b04443acbfc2bebf1227e89fba966980bb`; unsupported because the ELF has no section headers and dynamic-segment symbol enumeration is not implemented. This does not establish zero exports.
- Managed PE/CLI inspection rejected the ELF outer format. Embedded managed metadata and method bodies were not parsed.
- Exact Ghidra xrefs for the named P/Invoke-like strings and callback type (including `_RecordVoiceMsg`, `sceRecordVoiceMsg`, `_SetCallbackVoiceMsg`, `scePlayVoiceMsg`, and `VoiceMsgCallbackWithMimeWrapper`) returned empty. Representative receipts: `ev_4d9fd07eb817da5279aafd8a94a2e8ce50911815a39f1a9431f212566c8353f0`, `ev_151e47bfffb149f64b8245d3d92db515073b5f34a7a5c20998c037b42bd122d2`, `ev_6ef6952540aeaad5e0a0b851b9575b4af9cd1b1c61010f1caf11bba433517240`, `ev_92e5db5403d8b797a8309ecc3a43bb44eb22b7ebc61886657f7396a596a8ec54`, and `ev_080b572898e048db2db607b1ac1e90babe6db76c1bed3485f8dee48b0b0c0f70`.

## Named API and data vocabulary

The string table includes these P/Invoke-style name pairs. Their association is inferred by naming convention; the rejected managed-container analysis means exact metadata binding was not verified:

| Managed/import name | Native/API name |
|---|---|
| `_RecordVoiceMsg` | `sceRecordVoiceMsg` |
| `_SetCallbackVoiceMsg` | `sceSetCallbackVoiceMsg` |
| `_HideRecAudioInVoiceMsg` | `sceHideRecAudioInVoiceMsg` |
| `_ShowRecAudioInVoiceMsg` | `sceShowRecAudioInVoiceMsg` |
| `_TermAudioInVoiceMsg` | `sceTermAudioInVoiceMsg` |
| `_InitAudioInVoiceMsg` | `sceInitAudioInVoiceMsg` |
| `_StopVoiceMsg` | `sceStopVoiceMsg` |
| `_PlayVoiceMsg` | `scePlayVoiceMsg` |

Other observed names include `Sce.Vsh.VoiceMsg`, `Sce.Vsh.VoiceMsg.VoiceMsgWrapper`, `VoiceMsgCallbackWithMimeWrapper`, `aacFile`, `ErrorCode`, `TaskState`, and `SCE_VOICEMSG_FILEPATH_MAX`. These are names only: argument layouts, MIME semantics, file-path handling, and native-call relationships were not recovered.

The task vocabulary lists `RECORD`, `PLAY`, `ENTIRETY`, `RECORD_PROGRESS`, and `PLAY_PROGRESS`; state labels include `RUNNING` and `PAUSED`. The defined error strings include `OK`, `CANCELED`, `DIRECTORY_CREATE_FAILED`, `DIRECTORY_NOT_FOUND`, `MIC_DISCONNECTED`, `MIC_MUTE`, `SPARK_MUTE`, `NOT_INITIALIZED`, `UNKNOWN_TASK`, `INVALID_PARAM`, `BUSY`, `ALREADY`, `FILE_IO`, `OUT_OF_MEMORY`, `FATAL`, `INTERNAL`, and lower-level FF4 return labels for not-defined, not-found, file, state, internal, no-memory, arguments, format, and overflow errors. No numeric values or return mapping were recovered.

## Native procedure observations

- Ghidra reports 37 total procedures: loader/runtime scaffolding, opaque generated symbols, indirect-call wrappers, and three external/import entries.
- Twenty-five small in-image wrappers span `0x14b0`–`0x1750` at `0x1c`-byte intervals. Each decompiles to one unresolved indirect call through consecutive global slots beginning at `DAT_0000c408` and advancing by eight bytes. Example wrapper at `0x14b0`: `ev_3ee0ed66df1e2fb0d8bd07c550f4fd8fb34c8e8cc9fda43f27d08ed9a524bd07`.
- `_DT_INIT` at `0x10` is ELF initializer-array iteration; `_DT_FINI` at `0x17a0` uses a guard and calls an unresolved trampoline. These do not identify voice-message operation bodies.
- `FUN_000000e0` checks a global byte and calls `FUN_00000100`; that routine invokes an unresolved pointer at `DAT_0000c2f0`. This is startup/dispatch scaffolding, not a mapped voice API.
- The named operation strings live in metadata/data, without Ghidra native xrefs. Do not map any opaque wrapper slot to a named operation based on table order or nearby strings.

## Probe candidates

After the exact firmware/module identity and the hook-integrity gate are established, passive observation could record:

1. native library initialization/termination result category and mic availability state;
2. record/play/stop task start, completion, cancellation, and error categories;
3. callback registration and callback invocation counts, including whether MIME is present;
4. the show/hide microphone-audio UI action result.

Do not log microphone samples, AAC bytes, voice-message contents, account/participant IDs, callback pointers, or filesystem paths. The artifact was not executed; no runtime, console, memory, or network probe and no source change was made.

This is a useful lead for Sony's existing voice-message UI/API lifecycle. It does not show how messages are addressed, stored remotely, uploaded, retrieved, authenticated, or routed through a PSN backend.

## Limitations

- Static analysis only. No console/runtime behavior or message payload was observed.
- ELF export coverage is unsupported; managed method parsing is unavailable for this ELF wrapper.
- The 161-string inventory is Ghidra-defined text and may omit packed/undefined strings.
- Opaque names and indirect calls prevent mapping the eight named API pairs to native addresses.
- Static Ghidra coordinates are not live module offsets and must not be used as hook addresses.

## REA evidence and snapshot

- Snapshot: `rea-snapshots/more-VoiceMsg-12.20.rea`, 258,850 bytes, 27 Evidence records, 23 primitive entries, 2 workflow entries.
- Reopened against the same SHA-256. Reload returned 37 procedures/161 strings and the `0x14b0` indirect-call stub Evidence; session then closed cleanly.
- Snapshot remains local. The firmware binary and snapshot blob were not committed.
