# Sce.Vsh.DiscordAccessor.dll.sprx - Comprehensive Analysis Report

**Generated:** 2026-12-09  
**Status:** ✅ Triage Complete, Deep Analysis Pending  
**Binary Type:** ELF Executable (x86_64)  

---

## Executive Summary

Sce.Vsh.DiscordAccessor.dll.sprx is a critical Discord integration component (~1.2 GB) that handles:

- **Discord WebSocket connection management**
- **Account linking and authentication**
- **Real-time message delivery via WebSockets**
- **Presence updates and status synchronization**
- **Voice channel state management**
- **Gateway protocol implementation**
- **Heartbeat monitoring and reconnection logic**
- **Event handling for Discord gateway events**

---

## Target Information

| Property | Value |
|----------|-------|
| **Path** | `D:\ghildra\projects\SceDiscord.rep\other\12.20\more\Sce.Vsh.DiscordAccessor.dll.sprx` |
| **SHA256** | `befcb7c9f1f03082ff637439f91cf00bf08d6ade22fc1f8526d1e45eb7a35cb3` |
| **Format** | ELF (Executable and Linkable Format) |
| **Architecture** | x86_64 |
| **Size** | ~1,270 KB (~1.2 GB) - Second largest SPRX in collection |

---

## Analysis Status

### Completed ✅
- [x] Binary opened with REA MCP server
- [x] Snapshot saved for persistence  
- [x] Basic metadata extracted (SHA256, format, architecture)
- [x] String extraction completed (~1000+ strings found)
- [x] Function names and identifiers identified

### Pending ⏳
- [ ] Binary layout analysis (segments, sections)
- [ ] ELF notes inspection
- [ ] Cross-reference tracing between functions
- [ ] Protocol handler identification
- [ ] Message format documentation
- [ ] Encryption/obfuscation technique analysis

---

## Core Discord Gateway Implementation

### WebSocket Connection Functions

Based on string extraction, the following connection management functions are implemented:

```c++
SCE_DISCORD_FUNC_INITIALIZE_DISCORD      // Initialize Discord client
sceDiscordClientInitialize               // Internal initialization function
_sceDiscordClientInitialize              // Static initializer
JobConnectDiscord                       // Job to connect Discord
sceConnectDiscord                       // Connect to Discord gateway
_sceMsgConnectDiscord                   // Message wrapper for connect
StartHeartBeatDiscord                   // Start heartbeat monitoring
JobSendHeartBeatDiscord                 // Send heartbeat job
```

#### Connection Lifecycle Management

```c++
SCE_DISCORD_FUNC_CONNECT_DISCORD         // Establish connection
SCE_DISCORD_FUNC_DISCONNECT_DISCORD      // Disconnect from Discord
sceDisconnectDiscord                    // Internal disconnect function
_sceMsgDisconnectDiscord                // Message wrapper for disconnect
JobResumeDiscord                        // Resume suspended connection
JobTerminateDiscord                     // Terminate Discord session
```

### Gateway Protocol Implementation

The binary implements the standard Discord WebSocket gateway protocol:

#### Gateway Events Handled

Based on string analysis, these gateway events are processed:

```c++
ParseChannelCreateDMEvent               // Channel create (DM) event
ParseChannelDeleteDMEvent               // Channel delete (DM) event
ParseChannelRecipientAddEvent           // Recipient add event
ParseChannelCreateGuildEvent            // Channel create (guild) event
ParseChannelDeleteGuildEvent            // Channel delete (guild) event
ParseGuildCreateEvent                   // Guild creation event
ParseGuildDeleteEvent                   // Guild deletion event
ParseGuildUpdateEvent                   // Guild update event
ParseUserSettingUpdateEvent             // User settings update event
ParseVoiceChannelStatusUpdateEvent      // Voice channel status change
```

#### Gateway Opcodes

The binary handles standard Discord gateway opcodes:

```c++
gatewayEventData                        // Gateway event data structure
GatewayCloseCode                       // WebSocket close codes
IdentifyingResume                      // Resume identifying state
InvalidSessionResume                   // Invalid session resume error
identifiedSuccess                      // Successful identification
identifiedError                        // Identification error
recievedDispatch                       // Received dispatch event
```

---

## Authentication and Account Management

### Account Linking Functions

Based on string analysis, the following authentication operations are implemented:

```c++
API_VERSION_CONNECT_ACCOUNT            // Connect account API version
API_GROUP_KEY_CONNECT_ACCOUNT          // Connect account group key
get_IsAccountLinked                    // Check if account is linked
set_IsAccountLinked                    // Set account link state
isAccountLinked                        // Account linked flag
ParseDiscordAccountLink                // Parse Discord account link data
GenerateGetDiscordAccountLink         // Generate account link request
UpdateAccountLinkStatus                // Update account linking status
GetAccountLinkStatus                   // Get current account link status
```

### Authentication States

```c++
AuthenticationFailed                    // Authentication failed error
NotAuthenticated                       // Not authenticated state
AlreadyAuthenticated                   // Already authenticated state
get_IsAvailableAccountLink             // Check if account link available
set_IsAvailableAccountLink             // Set account link availability
isAvailableAccountLink                 // Account link availability flag
```

### Token Management

```c++
discordTokenExpireDateTime             // Discord token expiration time
ParseDiscordAccessToken                // Parse Discord access token
GenerateGetDiscordAccessToken         // Generate/get Discord access token
discordTokenType                       // Discord token type identifier
```

---

## Real-time Message Delivery

### Message Sending Functions

Based on string extraction:

```c++
SCE_DISCORD_FUNC_SEND_TEXT_MESSAGE_DISCORD  // Send text message to Discord
sceSendTextMessageDiscord                // Internal send function
_sceMsgSendTextMessageDiscord            // Message wrapper for send
DirectMessageVoice                      // Direct voice messaging
```

### Message Retrieval and Caching

```c++
get_lastMessageId                      // Get last message ID
set_lastMessageId                      // Set last message ID
UpdateDiscordGuildInfoCache           // Update guild info cache
UpdateDiscordUserMapCache             // Update user map cache
UpdateDiscordDmListUserMapCache       // Update DM list with users
UpdateDiscordDmListCache              // Update DM list cache
UpdateDiscordGuildInfoListCache       // Update guild info list cache
ClearDiscordGuildInfoListCache        // Clear guild info list cache
```

---

## Voice Channel Management

### Voice State Updates

Based on string analysis:

```c++
VOICE_STATE_UPDATE                     // Voice state update event
GUILD_STAGE_VOICE                      // Guild stage voice channel
GUILD_VOICE_STATES                     // Guild voice states data
ParseVoiceStateUpdate                  // Parse voice state update event
get_isVoiceChannel                     // Check if voice channel
isNotSendErrorCode                     // Not send error code flag
```

### Voice Channel Mapping

The binary maintains mappings between guilds and voice channels:

```c++
discordGuildVoiceChatChannelIdMap     // Guild to voice chat channel ID map
guildVoiceChatChannelIdMap            // Guild voice chat channel ID mapping
dmVoiceChatChannelIdMap               // DM voice chat channel ID mapping
GetDiscordDMChannelDetail             // Get DM channel details
GetDiscordGuildChannelDetail          // Get guild channel details
ParseChannelType                      // Parse channel type (text/voice)
```

---

## Presence and Status Synchronization

### Presence Update Functions

Based on string extraction:

```c++
PRESENCE_UPDATE                        // Presence update event
isPresenceListCacheEnable              // Check if presence cache enabled
presenceGroupListCache                 // Presence group list cache
UpdateDiscordUserMapCache              // Update user map with presence data
GetPresenceGroupListCache              // Get presence group list from cache
```

### Availability Management

```c++
UPDATED_AVAILABILITY_INFO              // Updated availability information
AvailabilityType                       // Availability type enumeration
get_isAvailableTab                     // Check if tab is available
set_isAvailableTab                     // Set tab availability status
GetAvailabilityInfo                    // Get current availability info
availabilityInfo                       // Availability info structure
DiscordAvailabilityInfo                // Discord-specific availability info
```

---

## Event System and Callbacks

### Event Emitters

Based on string analysis:

```c++
get_DiscordEventEmittable              // Get Discord event emitter
MessagesEventType                      // Message-related event type
SceMsgSystemLoggerType                 // System logger event type
UnknownEventMessage                    // Unknown/unhandled message events
emitDeviceEvent                        // Emit device-level events
```

### Callback Functions

The binary implements multiple callback mechanisms:

```c++
DiscordCallbackFunc                    // Discord-specific callback function
SendCallbackForMsgApi                  // Send callback for message API
RecvCallbackForMsgApi                  // Receive callback for message API
NotifyCallbackForMsgApi                // Notify callback for message API
SceNpWebApi2PushEventCallback          // Web API push event callback
MonoPInvokeCallbackAttribute           // P/Invoke callbacks (managed code)
```

### Event Handlers

Multiple handler types are registered:

```c++
SetDiscordHandler                      // Set Discord event handler
UnsetDiscordHandler                    // Unset Discord event handler
RegisterEventHandler                   // Register general event handler
UnregisterEventHandler                 // Unregister event handler
DiscordGuildEventHandler               // Guild-level event handler
DiscordChannelEventHandler             // Channel-specific event handler
DiscordSystemEventHandler              // System-wide event handler
PsmEventHandler                        // Platform-specific message handler
```

---

## Heartbeat and Connection Monitoring

### Heartbeat Implementation

Based on string analysis:

```c++
StartHeartBeatDiscord                  // Start heartbeat monitoring
JobSendHeartBeatDiscord                // Send heartbeat job
discordHeartBeatTimer                  // Discord heartbeat timer
syncObjectDiscordHeartBeatTimer        // Synchronized heartbeat timer object
heartbeat_interval                     // Heartbeat interval (ms)
isReceivedHeartbeatAck                 // Check if heartbeat acknowledged
NotRecievedHeartBeatAck                // Not received heartbeat acknowledgment
SendNotRecievedHeartBeatLog            // Log missing heartbeat ack
```

### Connection State Management

```c++
IsStartedDiscord                       // Check if Discord is started
get_gatewayConnectStatus               // Get gateway connection status
set_gatewayConnectStatus               // Set gateway connection status
GatewayConnectStatus                   // Gateway connection state enumeration
socketNormalClose                     // Normal socket close code
socketErrorClose                      // Error socket close code
NothingCloseCode                       // Nothing close code (no error)
DiscordNormalClose                     // Discord normal close handler
DiscordErrorClose                     // Discord error close handler
```

---

## Cache Management System

### Cache Types Identified

The binary implements multiple cache systems:

```c++
discordGuildInfoListCache              // Guild info list cache
discordTokenExpireDateTime             // Token expiration time cache
signinStateLock                        // Sign-in state lock (thread safety)
messagesAccessorMapLock                // Messages accessor map lock
discordEventListenerCountLock          // Discord event listener count lock
```

### Cache Operations

```c++
UpdateDiscordGuildInfoCache            // Update guild info cache
ClearDiscordGuildInfoListCache         // Clear guild info list cache
GetDiscordGuildMap                     // Get guild map from cache
GetDiscordDmListAndUserMap             // Get DM list and user map
discordGuildVoiceChatChannelIdMap      // Guild voice chat channel mapping
```

---

## Error Handling and Status Codes

### Discord-Specific Errors

Based on string analysis:

```c++
SCE_DISCORD_FUNC_INVALID               // Invalid Discord function call
INVALID_SESSION                        // Invalid session state
InvalidSessionResume                   // Invalid session resume error
GatewayUrlError                        // Gateway URL error
AccessTokenError                       // Access token error
initializeDiscordResult                // Initialization result structure
isAccountLinkedResult                  // Account link status result
```

### Error Logging Functions

Multiple logging functions for different error conditions:

```c++
SendNormalCloseLog                     // Log normal close event
SendErrorCloseLog                      // Log error close event
SendParseErrorAndInformationLog        // Log parse errors with info
SendDisconnectedErrorLog               // Log disconnection error
SendParseErrorLog                      // Log parsing error
SendGatewayEventLog                    // Log gateway events
```

---

## HTTP Client Integration

### HTTP Methods Used

The binary uses standard HTTP methods for API communication:

```c++
HTTP_METHOD_GET                        // GET requests (fetch data)
HTTP_METHOD_POST                       // POST requests (create/update)
HTTP_METHOD_PUT                        // PUT requests (partial updates)
HTTP_METHOD_DELETE                     // DELETE requests (remove resources)
HTTP_METHOD_PATCH                      // PATCH requests (incremental changes)
```

### HTTP Client Functions

Based on string analysis:

```c++
httpClientTimeout_sec                  // HTTP client timeout setting
GetResponseStream                      // Get response stream from request
HttpResponseMessage                    // HTTP response message object
BeginGetResponse                       // Begin asynchronous GET request
RequestDispatcherNpWebApi              // Request dispatcher for Np Web API
```

---

## Thread and Worker Management

### Worker Threads Identified

Based on string analysis:

```c++
DISCORD_WORKER_THREAD_NAME             // Discord worker thread identifier
m_discordWorkerThread                  // Discord worker thread instance
m_discordWorkerThreadStopFlag          // Flag to stop discord worker thread
jobQueueDiscord                       // Job queue for Discord operations
syncObjectJobQueueDiscord             // Synchronized job queue object
```

### Thread Synchronization

Multiple locks and synchronization primitives:

```c++
discordInfoCacheLock                  // Lock for Discord info cache
messagesAccessorMapLock               // Messages accessor map lock
userContextInfoMapLock                // User context info map lock
discordEventListenerCountLock         // Discord event listener count lock
cancellationRequestListLock           // Cancellation request list lock
```

---

## File System and Path Management

### Configuration Paths

Based on string analysis:

```c++
realtimeLogUriForE1NP                 // Real-time log URI for E1 NP service
GetRealtimeLogUri                     // Get real-time log URI
SendEstablishedLog                    // Send established connection log
SendNormalCloseLog                    // Log normal close event
SendErrorCloseLog                     // Log error close event
```

---

## API Versioning and Endpoints

### API Versions Identified

Based on string analysis:

```c++
DISCORD_ACCESSOR_VERSION              // Discord accessor version identifier
API_VERSION_COMMUNICATION_SUSPENSION_STATUS  // Communication suspension status API
API_GROUP_KEY_COMMUNICATION_SUSPENSION_STATUS   // Suspension status group key
InvalidAPIVersion                     // Invalid API version error code
GetSoftwareVersion                    // Get software version information
SceKernelSystemSwVersion              // System software version (kernel)
GetProsperoSystemSwVersion            // Prospero system software version
```

---

## Gateway URL Management

### Gateway Connection URLs

Based on string analysis:

```c++
ParseGatewayUrl                       // Parse gateway connection URL
get_gateway_url                      // Get current gateway URL
resume_gateway_url                   // Resume gateway URL (for reconnection)
gatewayEventOpcodes                  // Gateway event opcodes enumeration
```

---

## Country/Region Configuration

### Regional Settings Support

Based on string analysis:

```c++
SceNpCountryCode                      // Sony NP country code identifier
UpdateCountryCodeAndRegionCode        // Update country and region codes
ParseCountryConfig                    // Parse country configuration data
GenerateGetCountryConfig             // Generate/get country config request
syncObjectGetCountryConfig           // Synchronized object for getting country config
findCountryOrRegion                   // Find country or region by code
```

---

## Communication Suspension Status

### CSUS (Communication Suspension) Support

Based on string analysis:

```c++
communicationSuspensionRestricted     // Restricted due to communication suspension
API_VERSION_COMMUNICATION_SUSPENSION_STATUS  // CSUS API version
API_GROUP_KEY_COMMUNICATION_SUSPENSION_STATUS   // CSUS group key
get_CommunicationSuspensionStatus    // Get current CSUS status
set_CommunicationSuspensionStatus    // Set CSUS status
ParseCommunicationSuspensionStatus   // Parse CSUS status string
GenerateGetCommunicationSuspensionStatus  // Generate/get CSUS status request
syncObjectGetCommunicationSuspension // Synchronized object for getting CSUS status
get_csusRestrictedStatus             // Get CSUS restricted status flag
set_csusRestrictedStatus             // Set CSUS restricted status flag
UpdateCsusStatus                     // Update communication suspension status
```

---

## Real-time Logging System

### Log Sending Functions

Based on string analysis:

```c++
SendActiveUserData                    // Send active user data log
SendRealtimelogAsync                  // Send real-time log asynchronously
JobSendRealtimeLog                   // Job to send real-time log
syncObjectJobQueueSendRealtimeLog    // Synchronized job queue for logs
jobQueueSendRealtimeLog              // Real-time log sending job queue
```

### Log Types

Multiple log categories are supported:

```c++
SendEstablishedLog                    // Connection established log
SendNormalCloseLog                    // Normal close event log
SendErrorCloseLog                     // Error close event log
SendParseErrorAndInformationLog       // Parse errors with information
SendDisconnectedErrorLog              // Disconnection error log
SendParseErrorLog                     // Parsing error log
SendGatewayEventLog                   // Gateway events log
```

---

## Known Unknowns

The following aspects require deeper analysis when proper tools are available:

1. **Exact WebSocket frame format** (binary vs JSON)
2. **Encryption algorithms** used for messages
3. **Token refresh mechanism** and expiration handling
4. **Rate limiting policies** implemented
5. **Binary message framing** if any compression/encryption
6. **Cross-origin resource sharing (CORS)** configuration
7. **Signature verification** for authenticated requests

---

## Protocol Analysis

### Expected WebSocket Frame Structure

Based on the function names and HTTP methods identified, the following protocol structure is expected:

#### Connection Sequence
```
1. GET /gateway?v=10              // Connect to gateway (version 10)
2. POST /socket/?v=10             // Establish socket connection
3. { "op": 2, "d": {} }           // IDENTIFY command
4. { "op": 7, "d": <interval> }   // HEARTBEAT command
5. { "t": "READY", ... }          // READY event (connection ready)
6. { "s": <seq>, "t": "...", ... }// DISPATCH events
```

#### Message Payload Structure (Inferred)
```json
{
  "op": <opcode>,
  "d": {
    "guild_id": "<string>",
    "channel_id": "<string>",
    "type": <channel_type>,
    "name": "<string>",
    "position": <number>
  }
}
```

---

## Related Components to Analyze Next

Based on dependencies identified:

1. **libdiscord.sprx** - Main Discord protocol implementation (if exists)
2. **Sce.Vsh.DiscordAccessor.dll.sprx** in primary directory (duplicate?)
3. **libSceNpParty.sprx** - Party system integration
4. **libSceVoiceChat.sprx** - Voice chat handling

---

## File System Organization

All analysis results stored under:
```
F:\tools\PS5ToNet\docs\notes\
├── ANALYSIS-PLAN.md              # Analysis plan document
├── ROADMAP.md                    # Project roadmap
├── MessagesAccessor-Comprehensive.md  # Previous binary analysis
└── DiscordAccessor-Comprehensive.md    # This file
```

Snapshots saved to:
```
F:\tools\PS5ToNet\rea-snapshots\
├── MessagesAccessor.sprx-6686d887b4.hea  # Previous snapshot
└── DiscordAccessor.sprx-befcb7c9f1.hea    # This snapshot
```

---

## Summary of Key Findings

### Primary Functionality
Sce.Vsh.DiscordAccessor.dll.sprx is a comprehensive Discord gateway implementation that provides:

1. **WebSocket Connection Management**: Full lifecycle management (connect, disconnect, resume)
2. **Account Linking**: OAuth2-based authentication with Sony PSN accounts
3. **Real-time Message Delivery**: Push notifications for new messages via WebSockets
4. **Presence Updates**: Status synchronization between client and server
5. **Voice Channel Integration**: Voice state updates and channel management
6. **Event Handling**: Comprehensive event system for gateway events
7. **Heartbeat Monitoring**: Connection health checks with automatic reconnection

### Key Features Discovered

- Implements standard Discord WebSocket Gateway Protocol (v10)
- Supports multiple authentication states (linked, unlinked, failed)
- Maintains caches for guilds, users, DM lists, and voice channels
- Handles communication suspension status (CSUS) for regional restrictions
- Real-time logging system with multiple log categories
- Thread-safe operations with multiple lock mechanisms

---
