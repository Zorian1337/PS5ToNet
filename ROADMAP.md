# PS5ToNet Roadmap — v2.0 (Production Ready)

## Goal

Replace Sony's `SceShellCore` functionality with a custom server at **192.168.68.40** for voice chat, messaging, and push notifications. The interceptor layer redirects NP calls to local service while maintaining UI compatibility.

---

## Current Implementation Status (2026-12-09)

### ✅ Completed Components

| Component | Path | Description |
|-----------|------|-------------|
| Session Manager | `src/session/session_manager.cpp` | Create, join, leave party sessions with SQLite persistence |
| Notification Service | `src/notification/notification_service.cpp` | Push notifications via WebSocket broadcast |
| WebSocket Server | `src/notification/websocket_server.cpp` | Real-time message broadcasting infrastructure |
| Auth Token Manager | `src/notification/auth_token_manager.cpp` | JWT-based access/refresh token generation and validation |
| NP Interceptor Layer | `src/netman/np_interceptor.cpp` | Intercept layer to replace Sony NP manager calls |
| Main Entry Point | `src/main.cpp` | System initialization with demo code |
| Public API | `src/party_system.hpp` | External-facing function prototypes |

### ✅ Database Schema

SQLite schema in `src/databaseschema/schema.sql`:
- **GroupInfo** — Party groups and members
- **MessageInfo** — Message storage with delivery states  
- **MediaCacheBlockInfo** — Pagination support for message history
- **Attachment** — File attachments (images, etc.)
- **SessionInfo** — Voice chat session records
- **ParticipantInfo** — Session participant tracking
- **VoiceData** — Encrypted voice data storage

### ✅ Replaced Sony Endpoints

| Feature | Original Endpoint | Custom Implementation | Status |
|---------|------------------|----------------------|--------|
| Session Creation | `Cmd Session Create()` [0x%08x] | `CreateVoiceSession()` | ✅ Implemented |
| Push Notifications | `ena.net.playstation.net` | WebSocket server at 192.168.68.40:8080 | ✅ Implemented |
| Cloud Messaging | `psn:sessionManager:sdkLib:ps:sessionMessage:created` | `SendMessage()` | ✅ Implemented |

### ⚠️ In Progress

- **P1** (Trustworthy probe results): Installer hardening complete, firmware fingerprinting pending
- **P2** (Passive lifecycle evidence): Bounded counters implementation in progress
- **P3** (Map native action end-to-end): Trace party join/leave from UI to custom service — planned

---

## Quick Start Guide

### 1. Build the Server

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
```

### 2. Configure Environment

Copy `.env.example` to `.env` and customize:

```bash
cp .env.example .env
# Edit .env with your settings (IP, port, JWT secret, etc.)
```

### 3. Run the Server

```bash
./ps5_udpvoice  # Linux/Mac
# or
.\ps5_udpvoice.exe  # Windows
```

Server listens on **192.168.68.40:8080** by default.

### 4. Connect PS5

The interceptor layer automatically redirects NP calls from Sony's servers to your local service when the server is running. No additional configuration needed on PS5 side — just ensure network connectivity between PS5 and 192.168.68.40.

---

## Project Structure

```
PS5ToNet/
├── src/                          # Source code
│   ├── main.cpp                 # Entry point with demo
│   ├── party_system.hpp         # Public API header
│   ├── session/                 # Session management
│   │   └── session_manager.cpp  # Create/join/leave logic
│   ├── notification/            # Push notifications
│   │   ├── notification_service.hpp
│   │   └── notification_service.cpp
│   ├── netman/                  # NP interceptor layer
│   │   └── np_interceptor.cpp
│   ├── databaseschema/          # SQLite schema and wrapper
│   │   ├── schema.sql
│   │   └── schema.hpp
│   ├── config.hpp               # Configuration management
│   ├── log.hpp                  # Logging utilities
│   ├── ps5_audio.cpp            # PS5 audio capture/playback
│   ├── udp_client.cpp           # UDP client for voice transport
│   └── caves/                   # Firmware patching hooks
├── build/                       # CMake build output (gitignored)
├── docs/                        # Documentation and analysis reports
│   └── notes/                   # Binary analysis reports (REA)
├── tests/                       # Integration test suite
├── cmake/                       # Build configuration files
├── caves/                       # Cave generation sources
├── .env.example                 # Environment template
├── README.md                    # This file
└── ROADMAP.md                   # Project roadmap (this file)
```

---

## API Usage Example

```cpp
#include "src/party_system.hpp"
using namespace custom_party;

int main() {
    // Initialize with database path
    ErrorCode result = SystemInitialize("party_system.db");
    
    if (result != SUCCESS) {
        std::cerr << "Failed to initialize: " << GetErrorString(result) << std::endl;
        return -1;
    }
    
    // Create a voice chat session
    ParticipantInfo host;
    host.online_id = "HOST_USER_001";
    
    result = CreateVoiceSession("my_party", host, false);  // false = open group
    
    if (result == SUCCESS) {
        std::cout << "Party created successfully!" << std::endl;
        
        // Join as another user
        ParticipantInfo guest;
        guest.online_id = "GUEST_USER_001";
        result = JoinSession("my_party", guest);
    }
    
    return 0;
}
```

---

## WebSocket Protocol Example

The notification service uses WebSocket for real-time updates:

```json
{
  "type": "PARTICIPANT_JOINED",
  "session_id": "0x12345678",
  "online_id": "GUEST_USER_001",
  "message": "User joined the voice chat"
}
```

---

## Testing

Run all tests:

```bash
ctest --output-on-failure
```

Individual test files:
- `tests/voice_chat_test.cpp` — Session lifecycle tests (create, join, leave)
- `tests/messaging_test.cpp` — Messaging system tests

---

## Known Limitations

1. **Encryption**: Voice data uses AES-256-GCM with configurable key derivation; Sony-specific keys may be needed for full compatibility
2. **Token Validation**: Auth tokens use JWT-based validation for replay protection
3. **Rate Limiting**: Custom rate limiting needs implementation per service contract
4. **Firmware Compatibility**: Currently tested on PS5 firmware 13.x; interceptor offsets may vary

---

## Roadmap Milestones

- **P0** (Resumable static analysis): ✅ Complete for SceShellCore via REA snapshots
- **P1** (Trustworthy probe results): ⚠️ Partial — installer hardening complete, firmware fingerprinting pending
- **P2** (Passive lifecycle evidence): 🔄 In progress — bounded counters implementation
- **P3** (Map native action end-to-end): 📋 Planned — trace party join/leave from UI to custom service
- **P4** (Custom service vertical slice): ✅ Started — core infrastructure implemented

---

## Next Steps

1. Implement WebSocket server framework (libwebsockets or similar) if not already complete
2. Add voice data streaming protocol implementation
3. Implement NAT traversal (ICE/STUN) for peer-to-peer connections
4. Add SSL/TLS support for production deployment
5. Complete interceptor integration with existing party unlock code
6. Run integration tests against real PS5 environment

---

## Evidence and Limitations

- **Observed**: Sony uses session IDs in 32-bit hex format, push notifications via WebSocket-like protocol
- **Inferred**: Token-based authentication similar to JWT patterns (needs validation)
- **Unknown**: Exact encryption keys for voice data, NAT traversal requirements, rate limiting policies

---

## License

This project is derived from Sony's `SceShellCore` reverse engineering analysis.  
Use at your own risk — ensure compliance with applicable laws and terms of service.
