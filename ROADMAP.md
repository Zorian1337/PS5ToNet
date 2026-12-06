# PS5ToNet Roadmap

## Project Goal
Connect PS5 Party Chat to our custom `udpvoice` server (`192.168.68.40:4203`) instead of PSN. We are focusing **only on party chat** for now.

---

## Current State
Implemented in the repository:
- `CMakeLists.txt` — CMake build targeting `$PS5_PAYLOAD_SDK` (`prospero.cmake`), invoking `cmake/gen_caves.py`.
- `caves/cave.ld`, `caves/party_cave.c`, `caves/shellui_cave.c` — Position-independent hook caves for `ScePartyDaemon` (including `hook_discord_join` party-join trigger) and `SceShellUI` (`Sce.Vsh.DiscordAccessor.dll.sprx`).
- `cmake/gen_caves.py` — Script to compile caves with `prospero-clang` and embed them into `caves_embed.hpp`.
- `src/party_unlock.hpp` / `src/party_unlock.cpp` — Firmware-aware offset table (13.20 / 13.60), `SceShellCore` module probing, `mdbg_copyin`/`mdbg_copyout` cave injection & x86-64 detours for `ScePartyDaemon` and `SceShellUI`, and `poll_party_joined()` / `clear_party_joined()`.
- `src/udp_client.hpp` / `src/udp_client.cpp` — `uv::UdpClient` implementing `uv::proto` v2 handshake (`Syn`, `Ready`, `Join`, `Leave`, `Ping`/`Pong`, `Voice`).
- `src/ps5_audio.hpp` / `src/ps5_audio.cpp` — `uv::Ps5Audio` capture & playback loop using `libSceAudioIn` and `libSceAudioOut`.
- `src/main.cpp` — Daemon entry point calling `kmem_lock_enable()`, loading config, initializing `PartyUnlock`, and connecting `UdpClient` + `Ps5Audio` on party join.
- `src/audio_dsp.*`, `src/config.*`, `src/kmem_lock.*`, `src/log.*`, `src/udpvoice_proto.*` — Core DSP, config, kernel memory lock, logging, and protocol modules.

---

## Remaining Goals (On-Console & Phase 2)

### 1. On-Console Build & Verification
- **Verify**: Build with `$PS5_PAYLOAD_SDK` (`prospero.cmake`), deploy via `shsrv` (`hbldr` if `sceAudioIn`/`Out` requires homebrew app context), and verify party join -> `UdpClient::connect("192.168.68.40", 4203)` -> bidirectional voice.

### 2. PS4 Parity (Phase 2)
- **How**: Reuse `src/` (`udpvoice_proto`, `udp_client`, `ps5_audio`, `audio_dsp`) unchanged with `$PS4_PAYLOAD_SDK` (`orbis.cmake`), and implement PS4-specific `ScePartyDaemon` / `SceShellUI` unlock offsets.

---

## Agent Handoff Instructions
- Always update this file **before** starting a new feature to state the goal and plan.
- **Remove** a feature from this roadmap once it is implemented and verified.
- Keep the "Current State" section accurate so any agent can immediately pick up from where the last one left off.
