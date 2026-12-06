# REA analysis: libSceNotificationClient.sprx (12.20)

Date: 2026-12-06  
Artifact path: `other/12.20/more/libSceNotificationClient.sprx`  
SHA-256: `c3db2fe4106f5900ca63ac7266273466f1150b5307fc91ff17b2af75a449aa1f`  
Size: 69,500 bytes  
Format/architecture: ELF, x86-64  
Provider/profile: Ghidra 12.1.3; profile digest `07bc342c072de5802bde3fe6af22f16637477553bf3c011ec84d73c25263f6f9`

## Summary

The artifact exposes useful static leads for the console notification-client boundary. Strings include the native API names `sceNotificationSend`, `sceNotificationSendById`, `sceNotificationShowPsButtonPersistentBanner`, and `sceNotificationHidePsButtonPersistentBanner`, plus a log-format string naming `sce::NotificationClient::Notify::InitializeCsharp()` and `RegisterPInvokeCallTable()`. These name a notification and persistent-banner surface and suggest P/Invoke registration, but the message contents, ID meanings, managed/native signatures and runtime behavior are not recovered.

The API-name string xrefs resolve to pointer/data slots in the image (`0x8020`, `0x8030`, `0x8040`, `0x8050`). That is useful evidence of a registration/dispatch table association, but does not alone prove those addresses are callable exports or show the table's consumer. ELF export enumeration is unsupported because section headers are absent. Ghidra found only 20 procedures, mostly loader/stub/thunk artifacts; managed member inspection is unavailable for the ELF target.

## Inventory and reference map

- 65 Ghidra-defined strings and 20 procedures; binary overview Evidence: `ev_d654fd0ee96490bf98de1d62f0c2ded35652ea6081ba50e49046a2b8b97f2819`.
- Strings: `sceNotificationSend` at `0x4107` → `0x8020`; `sceNotificationSendById` at `0x4160` → `0x8030`; `sceNotificationShowPsButtonPersistentBanner` at `0x4178` → `0x8040`; `sceNotificationHidePsButtonPersistentBanner` at `0x411b` → `0x8050`.
- The format string at `0x40ac` mentions C# notification initialization/PInvoke call-table registration; Ghidra reported no direct xref to the string object.
- A data reference from slot `0x8020` leads to `0x8008`; the other three slots had no recorded incoming xrefs. Data/reference coverage is not a code call graph. Evidence for first API string xref: `ev_7c7d47fcae8d` (see xref Evidence records in snapshot) — exact per-address results were returned inline and retained in the local snapshot.
- The procedure inventory includes a zero-return helper at `0x100` (Evidence `ev_69521b344500c5494dcceed1cb7f7fe7a89b75a084e8e916b361d649363f7486`) and a tiny stub at `0x150` whose decompile contains an indirect call through a null-like unresolved value (Evidence `ev_2a33c1c8d4ca9188180b8f8e6ff6cad029a967fa4ab96669b743f257798f637e`). These are not mapped to notification behavior and should not be used as hook candidates.
- Export enumeration is unsupported: no ELF section headers and dynamic-segment symbol enumeration is not implemented (summary Evidence `ev_58b697700202d944fa12336bf00470b65818052c72e2e32c1ec272cbef522e22`).

## Probe candidates

Once API signatures and registration-table ownership are recovered, consider passive bounded status categories at:

1. C# P/Invoke registration success/failure;
2. notification send vs send-by-ID invocation and result category;
3. persistent banner show/hide invocation and result category.

Do not log notification bodies, title text, IDs that may identify users/content, or arbitrary parameter structures. The addresses above are analysis coordinates/data slots, not verified hook entrypoints. First map table consumers and method signatures in a supported artifact or runtime-safe static source. No probe was implemented or executed.

## Limits and relevance

- No console/runtime behavior, notification payloads, account data, or network activity was observed.
- ELF export enumeration is unsupported, not evidence that no exports exist.
- The artifact is 69.5 KB with sparse native function coverage; method names appear without recovered native wrapper bodies.
- Exact P/Invoke signatures and whether banner functions relate to Game Base are unknown.
- This is an adjacent UI notification boundary, not evidence for PSN replacement, party/messaging contracts, or the primary Discord/Game Base service path.

## REA evidence and snapshot

- Strings: `ev_28012f47679317b5ca6c96e605c3b7fe7b28e427b2c719cec4f0bbc770a48a36` (65 defined strings).
- Procedures: `ev_25386af026c83940d2af313f2e9ec6190630f36cd615b622bb5c645ebd693259` (20 procedures).
- Function dossiers, API xrefs, overview and export-summary Evidence are retained in the snapshot.
- Snapshot: `rea-snapshots/more-libSceNotificationClient-12.20.rea`, 198,176 bytes, 26 Evidence records, 3 primitive entries, 1 workflow entry. Reopened against the same source hash and closed cleanly.
- Snapshot remains local and is not committed to GitHub.
