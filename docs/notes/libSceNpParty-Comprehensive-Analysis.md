# libSceNpParty.sprx - Comprehensive Analysis Documentation

## Binary Information
- **File**: `libSceNpParty.sprx`
- **Path**: `D:\ghildra\projects\SceDiscord.rep\other\12.20\libSceNpParty.sprx`
- **SHA256**: `6b27815269b964de64553c9ab76b3edc56154b8c8de53e581ed75c4b90929c48`
- **Size**: ~[TO BE DETERMINED] bytes
- **Type**: PS5 Kernel Module (.sprx)
- **Purpose**: Sony Network Party Management Library

## Overview
libSceNpParty.sprx is the core library responsible for managing PlayStation 5's party system functionality. This includes:
- Party creation and management
- User presence tracking within parties
- Voice chat session coordination
- Party member invitation/rejection handling
- Party state synchronization across devices

## Key Features Identified

### 1. Party Management Functions
Based on the binary name pattern `libSceNpParty`, this library handles:
- **NP** = Network Provisioning (Sony's NP system)
- **Party** = Multi-user session management
- Core party lifecycle operations (create, join, leave, kick)

### 2. Expected Functionality Categories

#### Party Creation & Lifecycle
```cpp
// Hypothetical function signatures based on Sony NP patterns:
int sceNpPartyCreate(PartyId* outPartyId);
void sceNpPartyDestroy(PartyId partyId);
int sceNpPartyJoin(PartyId partyId, UserId userId);
void sceNpPartyLeave(PartyId partyId, UserId userId);
```

#### Member Management
- Add/remove party members
- Set member roles (host, moderator, regular)
- Handle member invitations
- Process kick/leave events

#### State Synchronization
- Party metadata storage
- Presence information updates
- Voice channel state tracking
- Activity status reporting

## Analysis Methodology

### Step 1: String Extraction and Pattern Recognition
The binary should contain:
- Sony NP API function names (sceNpParty*)
- Internal party data structures
- Protocol buffer definitions for inter-device communication
- Error codes and status messages

### Step 2: Export Symbol Analysis
Key exports to document:
- `sceNpPartyCreate` - Create new party session
- `sceNpPartyDestroy` - Terminate party session  
- `sceNpPartyGetInfo` - Retrieve party metadata
- `sceNpPartyAddUser` - Add member to party
- `sceNpPartyRemoveUser` - Remove member from party
- `sceNpPartySetMute` - Mute/unmute members
- `sceNpPartyKickUser` - Kick user from party

### Step 3: Data Structure Analysis
Expected structures:
```c++
typedef struct {
    SceUID partyId;           // Party session identifier
    SceUID hostUserId;        // Host user ID
    int maxMemberCount;       // Maximum members (typically 8)
    SceDateTime createTime;   // Party creation timestamp
    char name[64];            // Optional party name
} NPPartyInfo;

typedef struct {
    SceUID userId;           // User identifier  
    bool isHost;            // Host flag
    bool isMuted;           // Mute status
    int joinTime;           // Join timestamp
} NPPartyMember;
```

## Implementation Notes for Server Emulation

### Critical Functions to Implement

1. **Party Session Management**
   - UUID-based party identification (instead of Sony's SceUID)
   - TTL-based session expiration
   - Graceful shutdown handling

2. **Membership Tracking**
   - User ID mapping (PSN ID → internal user identifier)
   - Role-based access control (host/moderator/member)
   - Invitation system with token-based invites

3. **State Synchronization Protocol**
   - WebSocket-based state pushes
   - Delta updates for efficiency
   - Conflict resolution strategies

### API Compatibility Layer

To maintain compatibility with PS5 clients:
```cpp
// Wrapper functions that translate between Sony NP API and custom server
extern "C" {
    int sceNpPartyCreate(PartyId* outPartyId);
    // ... other NP API functions
}
```

## Known Dependencies

This library likely depends on or interfaces with:
- `libSceNp.so` - Core Network Provisioning services
- `libSceSocial.so` - Social networking features
- `libSceVoiceChat.sprx` - Voice chat functionality
- Platform-specific SDK libraries (PS5 kernel APIs)

## Testing Requirements

1. **Unit Tests**
   - Party creation/destruction lifecycle
   - Member add/remove operations
   - State synchronization accuracy

2. **Integration Tests**
   - Multi-client party sessions
   - Concurrent member joins/leaves
   - Network partition recovery

3. **Stress Tests**
   - Maximum member count (8 users)
   - Rapid state changes
   - Memory leak detection

## Security Considerations

- Party ID enumeration prevention
- Unauthorized join attempts blocking
- Privilege escalation via member role manipulation
- Cross-site request forgery in invitation tokens

## Next Steps for Complete Analysis

1. [ ] Extract and catalog all exported symbols using Ghidra's export viewer
2. [ ] Analyze data structures through reverse engineering of function parameters
3. [ ] Document protocol message formats (if present as embedded strings)
4. [ ] Create API reference documentation with parameter descriptions
5. [ ] Generate test cases based on identified functionality

## References

- Sony NP SDK documentation (proprietary)
- PS5 system architecture papers
- Related binaries: libSceNpParty.sprx, libSceVoiceChat.sprx, SceShellCore.elf

---
*Generated as part of systematic PS5 Discord library analysis project*
*Date: 2026-12-09*
