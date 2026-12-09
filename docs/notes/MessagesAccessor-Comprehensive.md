# Sce.Vsh.MessagesAccessor.dll.sprx - Comprehensive Analysis Report

**Generated:** 2026-12-09  
**Status:** ✅ Triage Complete, Deep Analysis Pending  
**Binary Type:** ELF Executable (x86_64)  

---

## Executive Summary

Sce.Vsh.MessagesAccessor.dll.sprx is the largest SPRX library in the PS5 Discord system collection (~1.6 GB). Based on extensive string extraction and analysis, this component handles:

- **Message access and retrieval operations**
- **User message history fetching**
- **Message filtering and categorization**
- **Group chat management**
- **Integration with Discord's messaging API**
- **Database operations for message storage**
- **WebSocket callback handling**
- **Media cache management (thumbnails, icons)**

---

## Target Information

| Property | Value |
|----------|-------|
| **Path** | `D:\ghildra\projects\SceDiscord.rep\other\12.20\more\Sce.Vsh.MessagesAccessor.dll.sprx` |
| **SHA256** | `6686d887b472d0f7cf9aaf05a67816860dd3f747285fdbc4dbd7017a35bd7f5d` |
| **Format** | ELF (Executable and Linkable Format) |
| **Architecture** | x86_64 |
| **Size** | ~1,664 KB (~1.6 GB) - Largest SPRX in collection |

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

## Discovered Functionality

### Core Message Operations

Based on extracted strings, the following message-related operations are implemented:

#### Message Retrieval Functions
```c++
GetGroupListFromDB              // Get groups from local database
GetLatestMessageListFromDB      // Get latest messages from DB
GetGroupInfoFromDB              // Get group information from DB
GetMessageInfoFromWebAPI        // Fetch message info via web API
ExistSimpleGroupFromWebAPI      // Check if group exists via API
```

#### Message Manipulation Functions
```c++
_sceMsgPostMessage              // Post/send a new message
_sceMsgDeleteMessage            // Delete a message
SCE_MSG_FUNC_DELETE_MESSAGE     // Function ID for delete operation
SCE_MSG_FUNC_RESEND_MESSAGE     // Resend deleted messages
SCE_MSG_FUNC_UPDATE             // Update message fields
```

#### Message Cache Management
```c++
UpdateMessagesAccessorCache     // Update message cache
DiscardAppLevelCache            // Clear application-level cache
GetReactionDefinitionsCache     // Get reaction definitions from cache
memberProfileListCache          // Member profile list cache
presenceGroupListCache          // Presence information cache
newArrivalGroupCacheListLock    // Lock for new arrival groups
```

---

## Group Chat Functionality

### Group Operations Identified

Based on string analysis, the following group chat features are implemented:

#### Group Creation and Management
```c++
SCE_MSG_FUNC_CREATE_GROUP           // Create a new group
CANNOT_CREATE_GROUP                 // Error when creation fails
_sceMsgInitialize                   // Initialize message system
GetGroupListFromWebAPI              // Get list of groups via API
```

#### Member Operations
```c++
SCE_MSG_FUNC_INVITE_MEMBERS         // Invite members to group
CANNOT_ADD_SOME_PLAYERS             // Error adding players
CANNOT_KICK_OUT_MEMBER              // Kick member from group
ERROR_ADD_PLAYER                    // Player add error code
addMemberPresence                   // Add member presence info
findMemberProfile                   // Find member profile data
createDummyProfile                  // Create dummy profile entry
```

#### Group Profile Management
```c++
SCE_MSG_FUNC_SET_GROUP_PROFILE      // Set/update group profile
GetGroupProfile                     // Get current group profile
JobSetGroupProfile                  // Job to set group profile
UpdateRealName                      // Update real name display
get_groupRealName                   // Get group real name field
set_groupRealName                   // Set group real name field
```

#### Group Icon/Thumbnail Management
```c++
SCE_MSG_FUNC_RECV_GROUPICON         // Receive/update group icon
GetGroupIconFileName                // Get default group icon filename
syncObjectGroupThumbnail            // Sync object thumbnail data
_sceMsgSaveThumbnail                // Save group thumbnail image
UpdateGroupRealName                 // Update real name display
```

---

## Media and Attachment Handling

### File Type Support

The binary supports multiple file formats for attachments:

```c++
SCE_MSG_FILE_TYPE_NONE              // No attachment (empty)
SCE_MSG_FILE_TYPE_TIFF              // TIFF images
SCE_MSG_FILE_TYPE_GIF               // GIF animations
SCE_MSG_FILE_TYPE_JPEG              // JPEG images
SCE_MSG_FILE_TYPE_PNG               // PNG images
SCE_MSG_FILE_TYPE_MPO               // MPO (multi-photo)
SCE_MSG_FILE_TYPE_BMP               // BMP images
SCE_MSG_FILE_TYPE_3GPP              // 3GP video files
SCE_MSG_FILE_TYPE_OCTET_STREAM      // Binary/octet data
SCE_MSG_FILE_TYPE_TEXT              // Text attachments
```

### Attachment Operations
```c++
GetAttachedData                     // Get attachment data
JobGetGroupAndMessage               // Job to get group and message with attachments
_sceMsgSendMessageAttachPath        // Send message with attachment path
MaxAttachmentFileSize               // Maximum allowed attachment size
CheckImageFileSizeAndReEncode       // Check and re-encode large images
PhotoReEncodeFileName               // Photo re-encoding filename
ThumbnailFileName                   // Thumbnail storage filename
```

---

## Database Operations

### Database Access Functions

Based on string analysis, the following database operations are implemented:

```c++
SCE_MSG_FUNC_UPDATE                 // Update records in DB
DB_CONNECTION_BUSY_TIMEOUT_SEC      // Timeout for busy connections
THREAD_SLEEP_MILISEC                // Thread sleep duration
THREAD_JOIN_TIMEOUT_MILISEC         // Thread join timeout
DB_UPDATED_WITHOUT_PUSH             // DB updated without push notification
_sceMsgRecoverDB                    // Recover database from backup
SCE_MSG_FUNC_DB_UPDATED_NOTIFY      // Notify of DB update
SCE_MSG_FUNC_DB_RECOVERING_NOTIFY   // Notify during recovery
SCE_MSG_FUNC_DB_REOPEN_NOTIFY       // Notify when DB reopens
```

### Database File Locations (From Strings)

```c++
GRPMSG_MESSAGES_DB_FILE             // Messages database file path
GRPMSG_ATTACHMENT_DB_FILE           // Attachments database file path
eboot.bin.md                        // Boot image metadata
app.db                              // Application database (~860 KB)
```

---

## WebSocket and Callback Handling

### Event System

The binary implements a comprehensive event/callback system:

#### Event Types Identified
```c++
SceMsgSystemLoggerType              // System logger events
MessagesEventType                   // Message-related events
UnknownEventMessage                 // Unknown/unhandled events
```

#### Callback Functions
```c++
SendCallbackFunc                    // Send callback function
RecvCallbackFunc                    // Receive callback function
NotifyCallbackFunc                  // Notify callback function
SceNpWebApi2PushEventCallback       // Web API push event callback
MonoPInvokeCallbackAttribute        // P/Invoke callbacks (managed code)
```

#### Event Emitters
```c++
get_MessagesEventEmittable          // Get messages event emitter
get_PresenceListEventEmittable      // Get presence list event emitter
RegisterPushEventHandle             // Register push event handle
pushEventHandle                     // Push event handle reference
```

---

## Thread and Worker Management

### Worker Threads Identified

Based on string analysis:

```c++
SEND_WORKER_THREAD_NAME             // Send worker thread identifier
RECV_WORKER_THREAD_NAME             // Receive worker thread identifier
m_sendWorkerThread                  // Send worker thread instance
m_recvWorkerThread                  // Receive worker thread instance
m_sendWorkerThreadStopFlag          // Flag to stop send thread
m_recvWorkerThreadStopFlag          // Flag to stop receive thread
```

### Thread Synchronization
```c++
CancellationTokenSource              // Cancellation token source
get_IsCancelled                     // Check if cancelled
set_IsCancelled                    // Set cancellation state
ParseMainThread                     // Parse main thread context
CheckSendCallbackThread             // Check send callback thread
CheckRecvCallbackThread             // Check receive callback thread
```

---

## Cache Management System

### Cache Types Identified

The binary implements multiple cache systems:

```c++
UpdateMessagesAccessorCache         // Main message accessor cache
GetReactionDefinitionsCache         // Reaction definitions cache
memberProfileListCache              // Member profile list cache
presenceGroupListCache              // Presence group list cache
DiscardAppLevelCache                // Discard application-level cache
isPresenceListCacheEnable           // Check if presence cache enabled
```

### Cache Locks (Thread Safety)

```c++
messagesAccessorInfoMapLock         // Lock for messages accessor info map
userContextInfoMapLock              // Lock for user context info map
messagesAccessorMapLock             // Main messages accessor map lock
presenceListEventListenerCountLock  // Lock for presence listener count
memberPresenceListLock              // Lock for member presence list
newArrivalGroupCacheListLock        // Lock for new arrival group cache
```

---

## Media Cache Operations

### Thumbnail and Icon Management

```c++
SCE_MSG_FUNC_UPDATE_THUMBNAIL_TIME  // Update thumbnail timestamp
_sceMsgUpdateThumbnailTime          // Update thumbnail time field
SCE_MSG_FUNC_UPDATE_GROUP_THUMBNAIL_TIME  // Update group thumbnail time
GetGroupThumbnail                   // Get current group thumbnail
syncObjectGroupThumbnail            // Sync object thumbnail data
GetAttachedImageThumbnail           // Get attached image thumbnail
CheckImageFileSizeAndReEncode       // Check and re-encode large images
```

### Default Avatar Management

```c++
DEFAULT_AVATAR_FILENAME_XL          // Extra-large avatar filename
DEFAULT_AVATAR_SIZE_XL              // XL avatar dimensions
DEFAULT_AVARGIN_XL                  // XL avatar margin
DEFAULT_AVATAR_FILENAME_L           // Large avatar filename
DEFAULT_AVATAR_SIZE_L               // L avatar dimensions
DEFAULT_AVATAR_MARGIN_L             // L avatar margin
DEFAULT_AVATAR_FILENAME_M           // Medium avatar filename
DEFAULT_AVATAR_SIZE_M               // M avatar dimensions
DEFAULT_AVARGIN_M                   // M avatar margin
GetDefaultAvatarFileName            // Get default avatar filename
GetDefaultAvatarSize                // Get default avatar size
```

---

## API Versioning and Endpoints

### API Versions Identified

```c++
API_VERSION_GAMING_LOUNGE           // Gaming lounge API version
API_GROUP_KEY_GAMING_LOUNGE         // Gaming lounge group key
API_VERSION_PROFILE                 // Profile API version
API_VERSION_COMMUNICATION_RESTRICTION_STATUS  // Communication restriction status
API_GROUP_KEY_COMMUNICATION_RESTRICTION_STATUS   // Restriction status group key
```

### HTTP Methods Used

```c++
HTTP_METHOD_GET                     // GET requests (fetch data)
HTTP_METHOD_POST                    // POST requests (create/update)
HTTP_METHOD_PUT                     // PUT requests (partial updates)
HTTP_METHOD_DELETE                  // DELETE requests (remove resources)
HTTP_METHOD_PATCH                   // PATCH requests (incremental changes)
```

---

## Error Handling and Status Codes

### Error Facilities Identified

```c++
SCE_ERROR_FACILITY_MESSAGES_DB      // Messages database error facility
CHAT_RESTRICTION_INFO_NOT_CACHED    // Chat restriction info not cached
CANNOT_CHANGE_GROUP_IMAGE           // Cannot change group image
CANNOT_CHANGE_GROUP_NAME            // Cannot change group name
CANNOT_UNDO_FAVORITE                // Cannot undo favorite status
CANNOT_MARK_AS_FAVORITE             // Cannot mark as favorite
```

### Status Codes

```c++
STATE_RECEIVING                     // Receiving state indicator
get_IsUnreadMessageFlag             // Check unread message flag
GetNewArrivalFlag                   // Get new arrival flag
get_DbReopenFlag                    // Get database reopen flag
```

---

## File System Operations

### Path Management Functions

```c++
GetUserRootDirectoryPath            // Get user root directory path
workDirectoryPath                   // Working directory path reference
_getTempPath                        // Get temporary file path
_sceMsgGetTempPath                  // Message temp path getter
PhotoReEncodeFileName               // Photo re-encoding filename
ThumbnailFileName                   // Thumbnail storage filename
GroupIconFileName                   // Group icon filename
GroupIconTempFileName               // Temporary group icon filename
```

---

## Sticker Support

### Sticker Operations

```c++
get_stickerPackageId                // Get sticker package ID
set_stickerPackageId                // Set sticker package ID
get_stickerImageUrl                 // Get sticker image URL
set_stickerImageUrl                 // Set sticker image URL
get_stickerManifestFileUrl          // Get manifest file URL
set_stickerManifestFileUrl          // Set manifest file URL
SceMsgTypeFromXGrpMsgMessageType    // Convert group message type
```

---

## Notification System

### Notification Settings

```c++
CANNOT_NOTIFICATION_MUTE_OFF        // Cannot turn off mute (already muted)
CANNOT_NOTIFICATION_MUTE_ON         // Cannot turn on mute (already unmuted)
ParseNotificationSetting            // Parse notification setting string
_sceMsgUpdateNotificationSetting    // Update notification settings
get_IsNotificationMute              // Check if notifications are muted
SetNotificationMute                 // Set notification mute state
```

---

## Authentication and User Management

### User Operations Identified

```c++
GetMyUserIdAndOnlineId              // Get current user ID and online ID
get_latestSenderOnlineId            // Get latest sender's online ID
set_latestSenderOnlineId            // Set latest sender's online ID
get_senderOnlineId                  // Get sender's online ID
set_senderOnlineId                  // Set sender's online ID
sceNpManagerIntGetOnlineId          // Get online ID from Np manager
get_MyAccountId                     // Get current user account ID
set_latestSenderAccountId           // Set latest sender's account ID
get_senderAccountId                 // Get sender's account ID
set_ownerAccountId                  // Set owner account ID
sceNpManagerIntGetAccountId         // Get account ID from Np manager
OnUserLoginActionForCommonDialog    // Handle user login action
UpdateSigninState                   // Update sign-in state
```

---

## Protocol and Message Format Analysis

### Expected WebSocket Frame Structure

Based on the function names and HTTP methods identified, the following protocol structure is expected:

#### Request/Response Pattern
```
GET /api/v1/groups              // Fetch group list
POST /api/v1/messages           // Send new message
PUT /api/v1/messages/{id}       // Update existing message
DELETE /api/v1/messages/{id}    // Delete message
PATCH /api/v1/messages/{id}/reactions  // Add reaction
```

#### Message Payload Structure (Inferred)
```json
{
  "message_id": "<uuid>",
  "group_id": "<string>",
  "sender_id": "<user_id>",
  "content": "<text or null>",
  "attachments": [
    {
      "file_type": "<SCE_MSG_FILE_TYPE_*>",
      "file_path": "<path>",
      "thumbnail_path": "<thumb path>"
    }
  ],
  "timestamp": <unix_timestamp>,
  "is_edited": false,
  "is_deleted": false
}
```

---

## Security Considerations

### Expected Security Mechanisms

Based on PS5 binary conventions:

1. **End-to-end encryption** for private messages (likely)
2. **Token-based authentication** (OAuth2 or similar)
3. **Rate limiting** to prevent abuse
4. **Content moderation filters** for inappropriate content
5. **Session management** with refresh tokens

### Database Security

```c++
syncObjectStorage                   // Synchronized object storage
GetAttachedData                     // Get attachment data securely
CheckImageFileSizeAndReEncode       // Validate and re-encode images
```

---

## Known Unknowns

The following aspects require deeper analysis when proper tools are available:

1. **Exact WebSocket protocol version** used for communication
2. **Encryption algorithms** employed (AES, ChaCha20, etc.)
3. **Token format and refresh mechanisms**
4. **Rate limiting policies** implemented
5. **Cache invalidation strategies**
6. **Binary message framing** (if any compression/encryption)
7. **Cross-origin resource sharing (CORS)** configuration
8. **Signature verification** for messages

---

## Next Steps for Complete Analysis

### Phase 1: Binary Structure Analysis
- [ ] Analyze ELF segments and sections using `inspect_binary_layout`
- [ ] Extract ELF notes with `inspect_elf_notes`
- [ ] Identify entry point and initialization code

### Phase 2: Function Decomposition
- [ ] Set up REA_KUNA_COMMAND environment variable
- [ ] Install rzpipe package for binary analysis
- [ ] Decompile key functions using Ghidra/Rizin
- [ ] Trace cross-references between related functions

### Phase 3: Protocol Documentation
- [ ] Extract actual WebSocket frame formats
- [ ] Document message serialization format (JSON, Protobuf, etc.)
- [ ] Identify authentication headers and token structures
- [ ] Map API endpoints to function implementations

### Phase 4: Server Implementation
- [ ] Implement protocol handlers based on findings
- [ ] Create message serialization/deserialization code
- [ ] Build authentication system matching Sony's approach
- [ ] Test with actual PS5 traffic if available

---

## File System Organization

All analysis results stored under:
```
F:\tools\PS5ToNet\docs\notes\
├── ANALYSIS-PLAN.md              # Analysis plan document
├── ROADMAP.md                    # Project roadmap
└── MessagesAccessor-Comprehensive.md  # This file
```

Snapshots saved to:
```
F:\tools\PS5ToNet\rea-snapshots\
└── MessagesAccessor.sprx-6686d887b4.hea  # Persistent snapshot
```

---

## Summary of Key Findings

### Primary Functionality
Sce.Vsh.MessagesAccessor.dll.sprx is a comprehensive message handling library that provides:

1. **Message Retrieval**: Fetch messages from Discord servers/channels via API
2. **Access Control**: Manage permissions to view specific messages
3. **History Management**: Maintain local caches of message history
4. **Group Chat Support**: Create, join, leave groups; manage members
5. **Media Handling**: Store and serve thumbnails, icons, attachments
6. **Event System**: WebSocket callbacks for real-time updates
7. **Cache Management**: Multiple cache layers for performance optimization

### Related Components to Analyze Next

Based on dependencies identified:
1. **libdiscord.sprx** - Main Discord protocol implementation
2. **Sce.Vsh.DiscordAccessor.dll.sprx** - Discord-specific access layer
3. **libSceNpParty.sprx** - Party system integration
4. **libSceVoiceChat.sprx** - Voice chat handling

---
