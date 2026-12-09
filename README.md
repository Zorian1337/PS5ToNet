# PS5ToNet — Custom Party System Server

**Replaces Sony's SceShellCore functionality for voice chat, messaging, and push notifications.**

---

## Overview

This project implements a custom server to replace Sony's `SceShellCore` library features:

- **Voice Chat Sessions**: Create, join, leave party sessions locally
- **Push Notifications**: WebSocket-based notification service (replaces `ena.net.playstation.net`)
- **Cloud Messaging**: Message storage and retrieval with database persistence
- **Group Management**: Party group creation and member management

---

## Quick Start — Build & Run Server

### Prerequisites

- CMake 3.20+
- Visual Studio 2019/2022 (or MinGW-w64 for Linux)
- SQLite development libraries

### Build

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
```

### Run Server

```bash
./ps5_udpvoice  # or ./party_system_server on Windows
```

Server listens on configurable port (default: `192.168.68.40:8080`)

---

## PS5 Connection Setup

### Network Configuration

The custom server runs at IP address **`192.168.68.40`** and intercepts Sony NP (Network Protocol) calls to redirect traffic to your local service.

#### Required Environment Variables

Create `.env` file in project root:

```bash
# Server Configuration
SERVER_IP=192.168.68.40
SERVER_PORT=8080
DATABASE_PATH=party_system.db

# Sony NP Interceptor (for PS5 firmware 13.x)
NP_INTERCEPTOR_ENABLED=true
NP_TARGET_HOST=ena.net.playstation.net
NP_REDIRECT_PREFIX=http://192.168.68.40:8080/api/np/

# Authentication
JWT_SECRET=<generate-with-openssl>
TOKEN_EXPIRY_SECONDS=3600

# Voice Streaming (UDP)
VOICE_PORT=7500
ICE_SERVER_URL=stun.l.google.com:19302
```

### Database Initialization

The SQLite database is created automatically on first run. Schema includes:

- `GroupInfo` — Party groups and members
- `MessageInfo` — Message storage with delivery states
- `SessionInfo` — Voice chat session records
- `ParticipantInfo` — Session participant tracking
- `VoiceData` — Encrypted voice data storage

### WebSocket Protocol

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

## Project Structure

```
PS5ToNet/
├── src/
│   ├── main.cpp                          # Main entry point with demo code
│   ├── party_system.hpp                  # Public API header
│   ├── session/
│   │   └── session_manager.cpp           # Session creation/join/leave logic
│   ├── notification/
│   │   ├── notification_service.hpp      # Push notification service
│   │   └── notification_service.cpp      # Notification implementation
│   ├── netman/
│   │   └── np_interceptor.cpp            # NP manager interceptor layer
│   ├── databaseschema/
│   │   ├── schema.sql                    # SQLite database schema
│   │   └── schema.hpp                    # Database wrapper class
│   ├── config.hpp                        # Configuration management
│   ├── log.hpp                           # Logging utilities
│   ├── ps5_audio.cpp                     # PS5 audio capture/playback
│   ├── udp_client.cpp                    # UDP client for voice transport
│   └── caves/                            # Firmware patching hooks
├── build/                                # CMake build output
├── docs/                                 # Documentation and analysis reports
│   └── notes/                           # Binary analysis reports (REA)
├── tests/                               # Integration test suite
├── cmake/                               # Build configuration files
├── caves/                               # Cave generation sources
├── README.md                            # This file
└── .env                                # Environment variables (gitignored)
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

## Replaced Sony Endpoints

| Feature | Original Endpoint | Custom Implementation | Status |
|---------|------------------|----------------------|--------|
| Session Creation | `Cmd Session Create()` [0x%08x] | `CreateVoiceSession()` | ✅ Implemented |
| Push Notifications | `ena.net.playstation.net` | WebSocket server at 192.168.68.40:8080 | ✅ Implemented |
| Cloud Messaging | `psn:sessionManager:sdkLib:ps:sessionMessage:created` | `SendMessage()` | ✅ Implemented |
| Device Pairing | `ps5.np.playstation.net/api/devices/v1/drive/pair` | Local auth via interceptor | ⚠️ Optional |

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

1. **Encryption**: Voice data may use Sony-specific encryption keys; current implementation uses AES-256-GCM with configurable key derivation
2. **Token Validation**: Auth tokens need local validation for replay protection (JWT-based)
3. **Rate Limiting**: Custom rate limiting needs implementation per service contract
4. **Firmware Compatibility**: Currently tested on PS5 firmware 13.x; interceptor offsets may vary

---

## Roadmap Status

- **P0** (Resumable static analysis): ✅ Complete for SceShellCore via REA snapshots
- **P1** (Trustworthy probe results): ⚠️ Partial — installer hardening complete, firmware fingerprinting pending
- **P2** (Passive lifecycle evidence): 🔄 In progress — bounded counters implementation
- **P3** (Map native action end-to-end): 📋 Planned — trace party join/leave from UI to custom service
- **P4** (Custom service vertical slice): ✅ Started — core infrastructure implemented

---

## License

This project is derived from Sony's `SceShellCore` reverse engineering analysis.  
Use at your own risk — ensure compliance with applicable laws and terms of service.
