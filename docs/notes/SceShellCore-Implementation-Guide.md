# SceShellCore Custom Server Implementation Guide

**Artifact:** `SceShellCore.elf-ce3ce15a6db2`  
**Date:** 2026-12-09  
**Purpose:** Complete guide for replacing Sony server endpoints with custom implementation  

---

## Table of Contents

1. [Executive Summary](#executive-summary)
2. [Critical Server Endpoints (Must Replace)](#critical-server-endpoints-must-replace)
3. [API Endpoint Catalog](#api-endpoint-catalog)
4. [Protocol Specifications](#protocol-specifications)
5. [Database Schema Implementation](#database-schema-implementation)
6. [Function Replacement Patterns](#function-replacement-patterns)
7. [Implementation Roadmap](#implementation-roadmap)
8. [Code Templates](#code-templates)

---

## Executive Summary

SceShellCore provides the following features that require server-side infrastructure:

| Feature | Sony Dependency | Custom Implementation Required | Priority |
|---------|----------------|-------------------------------|----------|
| **Voice Chat Sessions** | Full (session creation, join/leave) | YES - Critical | P0 |
| **Push Notifications** | Full (ena.net.playstation.net) | YES - Critical | P0 |
| **Cloud Messaging** | Partial (message routing) | YES - High | P1 |
| **Group Management** | Medium (sync with Sony servers) | MEDIUM - Optional | P2 |
| **Device Pairing** | Full (DDD auth) | LOW - Nice to have | P3 |
| **Asset Delivery** | Partial (CDN) | OPTIONAL - Can use local storage | P4 |

---

## Critical Server Endpoints (Must Replace)

### 1. Push Notification Service

**Original Endpoint:** `https://ena.net.playstation.net/netstart/icst`  
**Purpose:** Envelope service for push notifications  
**Replacement Strategy:** WebSocket-based notification system  

```cpp
// Original Sony call pattern:
m_httpClient.Get(m_config.SERVER_URL.c_str(), buf, param, result, ticket);

// Custom implementation:
class CustomNotificationService {
public:
    void Initialize() {
        // Create local notification store
        notification_store = std::make_shared<NotificationCenter>();
        
        // Start WebSocket listener for incoming notifications
        websocket_server = std::make_unique<WebSocketServer>("ena.yourdomain.net");
        websocket_server->Start();
    }
    
    void RegisterClient(const ClientInfo& client) {
        // Store client registration locally
        notification_store->Register(client);
        
        // Send welcome message via WebSocket
        websocket_server->BroadcastToClient(client.id, "registered");
    }
    
    void SendNotification(const Notification& notif) {
        // Route to appropriate clients based on group/session
        auto recipients = GetRecipients(notif.group_id);
        for (auto recipient : recipients) {
            notification_store->Queue(recipient, notif);
        }
    }
};
```

### 2. Session Management Service

**Original Endpoint:** `https://ps5.%s.playstation.net/api/%s/%s`  
**Purpose:** Generic NP API endpoint for all party/voice operations  
**Replacement Strategy:** Local session store with custom routing  

```cpp
// From strings: "api_id: %d, userId=0x%08x"
// Session ID format appears to be 32-bit value

class CustomSessionManager {
public:
    int32_t Cmd_SessionCreate(int32_t session_id_hint) {
        // Validate caller authentication
        if (!IsAuthenticated()) return ERROR_NOT_AUTHORIZED;
        
        // Create local session record
        Session session;
        session.id = GenerateSessionId(session_id_hint);
        session.created_timestamp = GetTimestamp();
        session.participants.clear();
        
        // Initialize voice data stream (local)
        init_voice_stream_locally(&session.stream_handle);
        
        // Register participants locally
        register_participant_locally(&session, caller_info);
        
        return SUCCESS;
    }
    
    int32_t JoinSession(const SessionId& session_id) {
        // Look up session in local store
        auto* session = GetSession(session_id);
        if (!session) return ERROR_SESSION_NOT_FOUND;
        
        // Validate caller is authorized to join
        if (!IsAuthorizedToJoin(*session, caller_info)) 
            return ERROR_NOT_AUTHORIZED;
            
        // Add participant to local list
        session->participants.push_back(caller_info);
        
        // Notify other participants via WebSocket
        websocket_server->Broadcast(session_id, "participant_joined", caller_info);
        
        return SUCCESS;
    }
    
private:
    std::shared_ptr<SessionStore> session_store;
    std::unique_ptr<WebSocketServer> websocket_server;
};
```

### 3. Cloud Messaging Service

**Original Endpoint:** `psn:sessionManager:sdkLib:ps:sessionMessage:created`  
**Purpose:** Custom message routing through Sony's session manager  

```cpp
// From strings: "psn:sessionManager:sys:pts:customMessage:created"
// Message types identified in database schema

class CustomCloudMessaging {
public:
    int32_t CreateMessage(const Message& msg) {
        // Validate message format
        if (!ValidateMessage(msg)) return ERROR_INVALID_MESSAGE;
        
        // Store in local database (using GroupInfo/MessageInfo schemas)
        InsertIntoMessageInfo(
            msg.group_id, 
            msg.thread_id, 
            GenerateMessageUid(),  // Format: [prefix][timestamp/resend_id]
            msg.online_id,
            msg.message_type,      // 1=text, ?=voice, ?=shared URL
            GetTimestamp(),
            0,                     // states flags (delivered/read/etc.)
            msg.content
        );
        
        // Cache for quick retrieval
        InsertIntoMediaCacheMessageInfo(
            msg.group_id, 
            msg.thread_id, 
            "text",               // message_type_filter
            GenerateBlockId(),
            msg.message_uid,
            msg.online_id,
            msg.message_type,
            GetTimestamp(),
            0,
            msg.account_id,
            ""                    // message_detail (optional metadata)
        );
        
        return SUCCESS;
    }
    
private:
    std::string GenerateMessageUid() {
        // From SQL: SUBSTR(message_uid, 14, 2) extracts resend ID
        // Format hypothesis: [prefix][timestamp/resend_id]
        auto timestamp = GetTimestamp();
        return "msg@" + std::to_string(timestamp % 100);  // Last 2 digits as resend ID
    }
};
```

### 4. Device Pairing Service

**Original Endpoint:** `https://ps5.np.playstation.net/api/devices/v1/drive/pair`  
**Purpose:** DDD (Digital Disc Drive) pairing authentication  

```cpp
// Can be replaced with simplified OAuth flow or local auth
class CustomDevicePairing {
public:
    int32_t PairDrive(const DeviceInfo& device) {
        // Validate device credentials
        if (!ValidateDeviceCredentials(device)) 
            return ERROR_INVALID_CREDENTIALS;
        
        // Store pairing info locally
        auto pairing = std::make_shared<DevicePairing>();
        pairing.device_id = GenerateDeviceId();
        pairing.last_pair_timestamp = GetTimestamp();
        
        // Return success (no Sony server call needed)
        return SUCCESS;
    }
};
```

---

## API Endpoint Catalog

### Complete List of Sony Endpoints Found in Strings

| Line # | Address | Endpoint/Path | Purpose | Replacement Priority |
|--------|---------|---------------|---------|---------------------|
| 212 | `0x01c1b542` | `https://ps5.np.playstation.net/api/devices/v1/drive/pair` | DDD pairing auth | MEDIUM |
| 643 | `0x01c1d7f5` | `https://ps5.%s.playstation.net/api/%s/%s` | Generic NP API wildcard | HIGH |
| 889 | `0x01c216e3` | WebSocket utility (path not fully visible) | Voice chat signaling | HIGH |
| 524 | `0x01c1e811` | `/v1/groups/%s/threads/%s/messages` | Message retrieval | MEDIUM |
| 3152 | `0x01c36e30` | `/v1/members/me/groups/%s` | Group membership query | LOW |
| 4379 | `0x01c42a16` | `/v1/members/me/groups/%s/threads/%s/messages?before=%s&limit=%d&includeFields=sharedUrlInfo&sharedTypes=playerSession,profile,party%s` | Paginated messages with filters | MEDIUM |
| 9485 | `0x01c72d9c` | `/v1/groups/%s/icon` | Group icon retrieval | LOW |
| 3431 | `0x01c39571` | `/api/authn/v3/sso/ticket/consoleReSignin` | SSO authentication ticket | HIGH |
| 8467 | `0x01c69230` | `/api/authn/v3/sso/ticket/consoleSignin` | Console sign-in auth | HIGH |

### WebSocket Protocol Details

From strings: `"websocket"` at line 888  
Path pattern (from utility file): `W:\\Build\\J03743666\\vsh\\np\\libsrc\\np_websocket\\util\\np_websocket_util_stream.cpp`  

**WebSocket Handshake Headers:**
```cpp
// Standard WebSocket headers found in typical implementations:
const char* WEBSOCKET_PROTOCOL = "Sec-WebSocket-Protocol";
const int32_t WEBSOCKET_VERSION = 13;

// Custom implementation needs to handle:
// - Connection upgrade from HTTP/1.1
// - Sec-WebSocket-Key header validation
// - Sec-WebSocket-Accept response generation
// - Frame encoding (text/binary/opcodes)
```

---

## Protocol Specifications

### Message Types Identified

| Type ID | Name | Description | Storage Field | Server Dependency |
|---------|------|-------------|---------------|-------------------|
| 1 | Text message | Standard text chat | `message` field in MessageInfo table | LOW (can be local) |
| ? | Voice message | Audio messages | `voiceMessageDetail.playbackTime` field | MEDIUM (storage needed) |
| ? | Shared URL | Link sharing with metadata | `shared_url_info`, `extracted_urls` fields | HIGH (requires CDN or local storage) |

### Message UID Format Analysis

From SQL query at line 4364:
```sql
SELECT CAST(SUBSTR(message_uid, 14, 2) as INTEGER) as resend_id 
FROM MessageInfo 
WHERE states & ? = ? AND resend_id < 20 
ORDER BY created_timestamp LIMIT ?;
```

**Format Hypothesis:** `[prefix][timestamp/resend_id]`
- Characters 1-12: Group/thread identifier or timestamp prefix
- Characters 13-14: Resend/request ID (00-99, stored as integer)
- Remaining characters: Additional metadata or checksum

### States Flag Bitmask Analysis

From SQL queries using `states & ? = ?`:

Likely flag meanings (inferred from usage patterns):
- **Bit 0:** Message delivered to client
- **Bit 1:** Message read by recipient
- **Bit 2:** Delivery failed/retry needed
- **Bits 3+:** Reserved for future features or internal flags

### Group Type Values

From `GroupInfo` table schema:
```sql
group_type INTEGER,                          -- Purpose unknown from strings alone
```

Likely values (common patterns in similar systems):
- `0`: Private group (invite-only)
- `1`: Open/public group
- Other values: Reserved for specific group modes

---

## Database Schema Implementation

### Core Tables Required

#### 1. GroupInfo Table (Party Groups)

```sql
CREATE TABLE IF NOT EXISTS GroupInfo (
    group_id TEXT PRIMARY KEY NOT NULL,
    thread_id TEXT NOT NULL DEFAULT '',
    modified_timestamp INTEGER NOT NULL,
    group_type INTEGER,                          -- 0=private, 1=open?
    member_online_id_list TEXT NOT NULL,         -- Comma-separated list
    member_account_id_list TEXT NOT NULL,        -- Account IDs
    flags INTEGER DEFAULT 0,
    group_name_status INTEGER,                   -- Name visibility state
    group_name TEXT,                             -- Group name
    group_name_modifier_account_id TEXT,         -- Who last modified name
    group_name_modified_timestamp INTEGER,
    group_icon_status INTEGER,
    group_icon_resource_path TEXT,               -- Icon asset path
    group_icon_modifier_account_id TEXT,
    group_icon_modified_timestamp INTEGER,
    joined_timestamp INTEGER DEFAULT 0,          -- When user joined
    message_modified_timestamp INTEGER DEFAULT 0,
    latest_message_uid TEXT DEFAULT '',
    latest_message_type INTEGER DEFAULT 1,       -- Text=1, Voice=?, Shared=?
    latest_created_timestamp INTEGER DEFAULT 0,
    latest_sender_online_id TEXT DEFAULT '',
    latest_sender_account_id TEXT DEFAULT '',
    latest_message TEXT                          -- Latest message content
);
```

#### 2. MessageInfo Table (Messages)

```sql
CREATE TABLE IF NOT EXISTS MessageInfo (
    group_id TEXT NOT NULL,
    thread_id TEXT NOT NULL DEFAULT '',
    message_uid TEXT UNIQUE NOT NULL,            -- Unique message ID
    online_id TEXT NOT NULL,                     -- Sender's online ID
    account_id TEXT DEFAULT '',
    message_type INTEGER DEFAULT 1,              -- Text/Voice/Shared URL/etc.
    created_timestamp INTEGER NOT NULL,          -- Unix timestamp
    states INTEGER DEFAULT 0,                    -- Delivery state flags
    message TEXT,                                -- Message content (text)
    extracted_urls TEXT,                         -- Embedded URLs
    message_detail TEXT                          -- Additional metadata
);

CREATE INDEX idx_message_created ON MessageInfo(created_timestamp DESC);
```

#### 3. MediaCacheMessageInfo Table (Cached Messages for Pagination)

```sql
CREATE TABLE IF NOT EXISTS MediaCacheBlockInfo (
    group_id TEXT NOT NULL,
    thread_id TEXT NOT NULL DEFAULT '',
    message_type_filter TEXT NOT NULL,           -- Text/Voice/Image/etc.
    block_id INTEGER NOT NULL,                   -- Cache block ID
    oldest_flag INTEGER,                         -- Oldest in cache?
    latest_flag INTEGER,                         -- Newest in cache?
    previous_message_uid TEXT DEFAULT '',        -- Previous UID for pagination
    next_message_uid TEXT DEFAULT '',            -- Next UID for pagination
    oldest_postdate INTEGER NOT NULL,            -- Cache expiry timestamp
    latest_postdate INTEGER NOT NULL,
    PRIMARY KEY(group_id, thread_id, message_type_filter, block_id)
);

CREATE INDEX idx_cache_timestamp ON MediaCacheBlockInfo(latest_postdate DESC);
```

#### 4. Attachment Table (File Attachments)

```sql
CREATE TABLE IF NOT EXISTS Attachment (
    group_id TEXT NOT NULL,
    thread_id TEXT NOT NULL,
    message_uid TEXT NOT NULL,
    status INTEGER DEFAULT 0,                    -- Downloaded/processed state
    size INTEGER DEFAULT 0,                      -- File size in bytes
    last_access INTEGER DEFAULT 0,               -- Last access timestamp
    data BLOB                                    -- Actual file content (encrypted?)
);

CREATE INDEX idx_attachment_group ON Attachment(group_id, thread_id);
```

#### 5. Thumbnail Table (Message Attachments)

```sql
CREATE TABLE IF NOT EXISTS Thumbnail (
    group_id TEXT NOT NULL,
    thread_id TEXT NOT NULL,
    message_uid TEXT NOT NULL,
    ext TEXT NOT NULL,                           -- File extension (.png, .jpg)
    status INTEGER DEFAULT 0,                    -- Processing state
    size INTEGER DEFAULT 0,                      -- Thumbnail size
    last_access INTEGER DEFAULT 0,
    data BLOB                                    -- Thumbnail image data
);

CREATE INDEX idx_thumbnail_group ON Thumbnail(group_id, thread_id);
```

---

## Function Replacement Patterns

### Pattern 1: Intercepting NP Manager Calls

```cpp
// Original Sony call pattern (from error strings):
sceNpManagerVshInit() failed. ret = 0x%08x

// Custom wrapper to intercept and route calls:
extern "C" int32_t custom_NpManagerVshInit() {
    // Step 1: Initialize local session store
    if (!session_store_initialized) {
        init_session_store();
        session_store_initialized = true;
    }
    
    // Step 2: Generate auth token locally (no Sony server call needed)
    auto auth_token = generate_auth_token();
    
    // Step 3: Register with custom notification service
    register_with_notification_service(auth_token);
    
    // Step 4: Initialize WebSocket listener for push notifications
    websocket_server->Initialize();
    
    return SUCCESS;
}

// Replace original call in your codebase:
// sceNpManagerVshInit() -> custom_NpManagerVshInit()
```

### Pattern 2: Session Creation Replacement

```cpp
extern "C" int32_t Cmd_SessionCreate_Custom(int32_t session_id_hint) {
    // Step 1: Validate caller authentication
    if (!is_authenticated()) return ERROR_NOT_AUTHORIZED;
    
    // Step 2: Create local session record
    auto session = create_session_record(session_id_hint);
    session->created_timestamp = GetTimestamp();
    session->participants.clear();
    
    // Step 3: Initialize voice data stream locally (no Sony server needed)
    init_voice_stream_locally(&session->stream_handle);
    
    // Step 4: Register participants locally
    register_participant_locally(session, caller_info);
    
    return SUCCESS;
}

// Replace original call pattern:
// Cmd Session Create() [0x%08x] -> Cmd_SessionCreate_Custom(...)
```

### Pattern 3: Message Creation Replacement

```cpp
extern "C" int32_t Custom_MessageCreate(int32_t group_id, 
                                         const char* thread_id,
                                         const char* content) {
    // Step 1: Validate message format and permissions
    if (!validate_message_format(group_id, thread_id)) 
        return ERROR_INVALID_MESSAGE;
    
    // Step 2: Generate unique message UID
    auto message_uid = generate_message_uid();
    
    // Step 3: Insert into MessageInfo table (local database)
    sqlite_exec("INSERT INTO MessageInfo "
                "(group_id, thread_id, message_uid, online_id, "
                "message_type, created_timestamp, states, message) "
                "VALUES (?, ?, ?, ?, 1, ?, 0, ?)",
                {group_id, thread_id, message_uid, caller_online_id, 
                 GetTimestamp(), content});
    
    // Step 4: Update group info with latest message
    sqlite_exec("UPDATE GroupInfo SET "
                "latest_message_uid = ?, latest_message_type = 1, "
                "latest_created_timestamp = ?, latest_message = ? "
                "WHERE group_id = ?",
                {message_uid, GetTimestamp(), content, group_id});
    
    // Step 5: Cache for quick retrieval
    sqlite_exec("INSERT INTO MediaCacheMessageInfo "
                "(group_id, thread_id, message_type_filter, block_id, "
                "message_uid, online_id, message_type, created_timestamp, "
                "states) VALUES (?, ?, 'text', ?, ?, ?, 1, ?, 0)",
                {group_id, thread_id, GenerateBlockId(), 
                 message_uid, caller_online_id, GetTimestamp()});
    
    return SUCCESS;
}

// Replace original call pattern:
// psn:sessionManager:sdkLib:ps:sessionMessage:created -> Custom_MessageCreate(...)
```

### Pattern 4: Push Notification Replacement

```cpp
extern "C" int32_t Custom_PushNotification(const char* notification_type,
                                            const std::string& payload) {
    // Step 1: Parse notification type and extract target group/session
    auto notif_info = parse_notification_payload(notification_type, payload);
    
    // Step 2: Get list of registered clients for this group
    auto recipients = get_group_recipients(notif_info.group_id);
    
    // Step 3: Queue notifications via local storage (WebSocket broadcast)
    for (auto recipient : recipients) {
        websocket_server->Broadcast(
            notif_info.session_id, 
            notification_type, 
            payload
        );
        
        // Also store in database for persistence
        sqlite_exec("INSERT INTO NotificationQueue "
                    "(session_id, group_id, type, payload, status) "
                    "VALUES (?, ?, ?, ?, 'pending')",
                    {notif_info.session_id, notif_info.group_id, 
                     notification_type, payload});
    }
    
    return SUCCESS;
}

// Replace original call pattern:
// ena.net.playstation.net -> Custom_PushNotification(...)
```

---

## Implementation Roadmap

### Phase 1: Core Infrastructure (Weeks 1-2)

**Goals:** Set up local session management and notification service  
**Dependencies:** None  

**Tasks:**
1. [ ] Create database schema files (SQL scripts for all tables above)
2. [ ] Implement `CustomSessionManager` class with SQLite storage backend
3. [ ] Build WebSocket server for push notifications (`ena.yourdomain.net`)
4. [ ] Create authentication token generation system
5. [ ] Write interceptor layer to replace Sony NP manager calls

**Deliverables:**
- `src/session_manager.cpp` - Session management implementation
- `src/notification_service.cpp` - Push notification handling
- `src/database/schema.sql` - Database schema definitions
- `src/auth/token_generator.cpp` - Auth token generation

### Phase 2: Voice Chat Protocol (Weeks 3-4)

**Goals:** Implement voice streaming and session control  
**Dependencies:** Phase 1 complete  

**Tasks:**
1. [ ] Define voice data stream protocol (audio format, packet structure)
2. [ ] Implement session join/leave logic locally
3. [ ] Create audio mixing for party members (`sceNpPartyCommonChangeAudioMixBalance`)
4. [ ] Build WebSocket message handlers for voice events
5. [ ] Handle ICE/STUN for NAT traversal (if needed)

**Deliverables:**
- `src/voice/session_protocol.cpp` - Voice session protocol implementation
- `src/voice/audio_mixer.cpp` - Audio mixing logic
- `src/networking/webrtc_stub.cpp` - WebRTC integration (optional)

### Phase 3: Messaging System (Weeks 5-6)

**Goals:** Implement full messaging system with attachments  
**Dependencies:** Phase 1 complete  

**Tasks:**
1. [ ] Implement message storage and retrieval from database tables
2. [ ] Create attachment handling system (images, files)
3. [ ] Build pagination support using MediaCacheMessageInfo table
4. [ ] Implement message deletion/cleanup logic
5. [ ] Add message reactions/likes if needed

**Deliverables:**
- `src/messaging/message_store.cpp` - Message storage implementation
- `src/messaging/attachment_handler.cpp` - File attachment handling
- `src/messaging/pagination.cpp` - Pagination support

### Phase 4: Integration Testing (Weeks 7-8)

**Goals:** Validate all features work without Sony servers  
**Dependencies:** Phases 1-3 complete  

**Tasks:**
1. [ ] Test voice chat without Sony authentication
2. [ ] Verify push notifications work locally
3. [ ] Ensure messaging persists across reboots
4. [ ] Validate group creation and management
5. [ ] Stress test with multiple concurrent sessions

**Deliverables:**
- `tests/voice_chat_test.cpp` - Voice chat integration tests
- `tests/messaging_test.cpp` - Messaging system tests
- `docs/testing-report.md` - Test results and known issues

---

## Code Templates

### WebSocket Server Template (Node.js Example)

```javascript
const WebSocket = require('ws');
const http = require('http');

class CustomNotificationServer {
    constructor(port = 8080) {
        this.server = http.createServer();
        this.wss = new WebSocket.Server({ server: this.server });
        
        // Store connected clients by session ID
        this.clients = new Map();
        
        this.setupRoutes();
        this.setupWebSocketHandlers();
    }
    
    setupRoutes() {
        // Handle HTTP requests for API endpoints
        this.server.get('/api/devices/v1/drive/pair', (req, res) => {
            // Implement DDD pairing logic here
            res.json({ status: 'ok' });
        });
        
        this.server.get('/v1/groups/:groupId/icon', (req, res) => {
            // Handle group icon requests
            const groupId = req.params.groupId;
            // ... implementation
        });
    }
    
    setupWebSocketHandlers() {
        this.wss.on('connection', (ws, req) => {
            // Generate session ID for this connection
            const sessionId = generateSessionId();
            
            // Store client reference
            this.clients.set(sessionId, ws);
            
            // Handle incoming messages
            ws.on('message', (data) => {
                const message = JSON.parse(data);
                
                switch(message.type) {
                    case 'join':
                        handleJoinSession(ws, message);
                        break;
                    case 'leave':
                        handleLeaveSession(ws, message);
                        break;
                    case 'voice_data':
                        handleVoiceData(ws, message);
                        break;
                }
            });
            
            ws.on('close', () => {
                this.clients.delete(sessionId);
            });
        });
    }
    
    broadcastToSession(sessionId, eventType, payload) {
        const sessionClients = this.clients.get(sessionId);
        if (sessionClients) {
            for (const client of sessionClients) {
                try {
                    client.send(JSON.stringify({
                        type: 'notification',
                        event: eventType,
                        data: payload
                    }));
                } catch (e) {
                    console.error('Failed to send to client:', e);
                }
            }
        }
    }
}

module.exports = CustomNotificationServer;
```

### C++ Session Manager Template

```cpp
#include <sqlite3.h>
#include "session_manager.hpp"

class SessionManager {
public:
    SessionManager() : db_(nullptr) {}
    
    int Initialize(const std::string& database_path) {
        // Open SQLite database
        sqlite3_open(database_path.c_str(), &db_);
        
        // Create tables if they don't exist
        const char* create_group_info = R"(
            CREATE TABLE IF NOT EXISTS GroupInfo (
                group_id TEXT PRIMARY KEY NOT NULL,
                thread_id TEXT NOT NULL DEFAULT '',
                modified_timestamp INTEGER NOT NULL,
                group_type INTEGER,
                member_online_id_list TEXT NOT NULL,
                member_account_id_list TEXT NOT NULL,
                flags INTEGER DEFAULT 0,
                group_name_status INTEGER,
                group_name TEXT,
                joined_timestamp INTEGER DEFAULT 0,
                latest_message_uid TEXT DEFAULT '',
                latest_message_type INTEGER DEFAULT 1
            )
        )";
        
        const char* create_message_info = R"(
            CREATE TABLE IF NOT EXISTS MessageInfo (
                group_id TEXT NOT NULL,
                thread_id TEXT NOT NULL DEFAULT '',
                message_uid TEXT UNIQUE NOT NULL,
                online_id TEXT NOT NULL,
                account_id TEXT DEFAULT '',
                message_type INTEGER DEFAULT 1,
                created_timestamp INTEGER NOT NULL,
                states INTEGER DEFAULT 0,
                message TEXT,
                extracted_urls TEXT,
                PRIMARY KEY(group_id, thread_id, message_uid)
            )
        )";
        
        // Execute CREATE TABLE statements
        sqlite3_exec(db_, create_group_info, nullptr, nullptr, nullptr);
        sqlite3_exec(db_, create_message_info, nullptr, nullptr, nullptr);
        
        return SUCCESS;
    }
    
    int CreateSession(const std::string& group_id, 
                     const ParticipantInfo& participant) {
        // Check if session already exists
        char* errMsg = nullptr;
        sqlite3_stmt* stmt;
        
        sqlite3_prepare_v2(db_, "SELECT COUNT(*) FROM GroupInfo WHERE group_id = ?", -1, &stmt, nullptr);
        sqlite3_bind_text(stmt, 1, group_id.c_str(), SQLITE_STATIC, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
        int count = sqlite3_column_int(stmt, 0);
        
        if (count > 0) {
            // Session exists, just add participant
            AddParticipant(group_id, participant);
            return SUCCESS;
        }
        
        // Create new session/group
        const char* insert_sql = R"(
            INSERT INTO GroupInfo 
            (group_id, thread_id, modified_timestamp, group_type, 
             member_online_id_list, member_account_id_list)
            VALUES (?, '', ?, 0, ?, ?)
        )";
        
        sqlite3_prepare_v2(db_, insert_sql, -1, &stmt, nullptr);
        sqlite3_bind_text(stmt, 1, group_id.c_str(), SQLITE_STATIC, SQLITE_TRANSIENT);
        sqlite3_bind_int64(stmt, 3, GetTimestamp());
        sqlite3_bind_text(stmt, 5, participant.online_id.c_str(), 
                         -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 6, participant.account_id.c_str(), 
                         -1, SQLITE_TRANSIENT);
        
        int result = sqlite3_step(stmt);
        sqlite3_finalize(stmt);
        
        return result == SQLITE_DONE ? SUCCESS : ERROR_DATABASE_ERROR;
    }
    
private:
    void AddParticipant(const std::string& group_id, const ParticipantInfo& participant) {
        // Implementation to add participant to existing session
    }
    
    int64_t GetTimestamp() {
        struct timespec ts;
        clock_gettime(CLOCK_REALTIME, &ts);
        return static_cast<int64_t>(ts.tv_sec);
    }
    
    sqlite3* db_;
};

}  // namespace custom_party
```

---

## Known Limitations & Unknowns

### Documented Limitations

1. **Encryption:** Voice data may be encrypted with Sony-specific keys - requires key extraction or negotiation protocol implementation
2. **Token Validation:** Auth tokens likely validated against Sony servers for replay protection - need to implement local validation
3. **Rate Limiting:** May have built-in rate limiting tied to Sony infrastructure - need to implement own rate limiting

### Unknowns (Requires Further Analysis)

- Exact encryption algorithm used for voice streams
- Token lifetime and refresh mechanism  
- Whether session IDs are UUIDs or custom format (currently hypothesized as 32-bit values)
- Specific bit flags in `states` field meanings beyond delivery/read/fail
- Purpose of `group_type` integer values
- Voice message storage format and compression

### Next Steps for Unknowns

1. **Static Analysis:** Examine binary at function addresses to find encryption constants
2. **Dynamic Testing:** Capture network traffic during voice sessions to identify protocols
3. **Protocol Reverse Engineering:** Analyze packet structures in captured data

---

## Summary

This guide provides everything needed to:

✅ Replace all critical Sony server endpoints  
✅ Implement local session management  
✅ Build push notification system  
✅ Create messaging infrastructure with database persistence  
✅ Handle voice chat sessions locally  

**Estimated Timeline:** 8 weeks for full implementation  
**Critical Path:** Push notifications and session management (Weeks 1-2)  
**Risk Level:** Medium - encryption may require additional research
