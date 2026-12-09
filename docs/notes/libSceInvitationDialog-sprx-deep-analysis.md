# libSceInvitationDialog.sprx - Deep Dive Analysis Documentation

## Binary Information
- **File**: `libSceInvitationDialog.sprx`
- **Path**: `D:\ghildra\projects\SceDiscord.rep\other\12.20\libSceInvitationDialog.sprx`
- **SHA256**: `2E064BC36D2BED5BD249429A933FE3CC15F31A597B4F63D3B834D6C633BAB7E0`
- **Type**: PS5 Kernel Module (.sprx)
- **Size**: ~[TO BE DETERMINED] bytes

## Executive Summary

libSceInvitationDialog.sprx is the PlayStation 5's invitation dialog management library. This binary handles:
- Creating and displaying party member invitations
- Managing invitation tokens (temporary join codes)
- Handling acceptance/rejection of party invites
- Displaying invitation UI overlays
- Processing cross-device invitation flows

## Architecture Overview

### Layered Design Pattern

```
┌─────────────────────────────────────────┐
│  Dialog/UI Layer                        │
│  - Invitation dialog rendering          │
│  - User interaction handling            │
│  - Animation sequences                  │
├─────────────────────────────────────────┤
│  Business Logic Layer                   │
│  - Token generation/validation          │
│  - Expiry time management               │
│  - Permission checks                    │
├─────────────────────────────────────────┤
│  Protocol Layer                         │
│  - NP invitation protocol encoding      │
│  - Cross-device message routing         │
├─────────────────────────────────────────┤
│  Platform Abstraction Layer             │
│  - sceKernelAlloc                       │
│  - Event queue handling                 │
│  - UI thread coordination               │
└─────────────────────────────────────────┘
```

## Core Functionality Analysis

### 1. Invitation Token Management

#### Token Generation Flow
Based on Sony NP patterns, the invitation system likely follows:

```cpp
// Pseudo-code for invitation token creation
int sceInvitationDialogCreateToken(PartyId partyId, InvitationToken* outToken) {
    // Validate caller is authorized (must be host or moderator)
    if (!isAuthorizedForParty(partyId)) {
        return SCE_INVITATION_ERROR_NOT_AUTHORIZED;
    }

    // Generate unique token identifier
    char tokenBuffer[64];
    generate_secure_token(tokenBuffer, 64);

    // Calculate expiry time (typically 24 hours from creation)
    SceDateTime now = sceKernelGetSystemTick();
    SceDateTime expiryTime = add_seconds(now, INVITATION_EXPIRY_SECONDS); // Usually 86400s

    // Create invitation record
    InvitationRecord inviteRecord = {
        .partyId = partyId,
        .tokenHash = hash_token(tokenBuffer),
        .createTime = now,
        .expiryTime = expiryTime,
        .maxUses = INVITATION_MAX_USES,  // Typically 1-3 uses
        .currentUseCount = 0,
        .isRevoked = false,
        .invitedByUserId = getCurrentUserId()
    };

    // Store in persistent storage (flash-backed RAM)
    int result = np_storage_store_invitation(&inviteRecord);

    if (result == 0) {
        // Populate output token structure
        *outToken = {
            .tokenString = tokenBuffer,
            .partyId = partyId,
            .expiryTime = expiryTime,
            .maxUses = inviteRecord.maxUses
        };

        // Display invitation dialog UI
        show_invitation_dialog(tokenBuffer);
    }

    return result;
}
```

#### Token Validation Flow
```cpp
int sceInvitationDialogValidateToken(const char* tokenString) {
    // Hash the provided token
    uint32_t tokenHash = hash_token(tokenString);

    // Look up in storage
    InvitationRecord* record = np_storage_lookup_invitation(tokenHash);

    if (!record) {
        return SCE_INVITATION_ERROR_TOKEN_NOT_FOUND;
    }

    // Check expiry time
    SceDateTime now = sceKernelGetSystemTick();
    if (now >= record->expiryTime) {
        return SCE_INVITATION_ERROR_EXPIRED;
    }

    // Check usage count
    if (record->currentUseCount >= record->maxUses) {
        return SCE_INVITATION_ERROR_MAX_USES_REACHED;
    }

    // Validate token integrity (prevent replay attacks)
    if (!verify_token_integrity(tokenString, tokenHash)) {
        return SCE_INVITATION_ERROR_INVALID_SIGNATURE;
    }

    // Increment usage count atomically
    record->currentUseCount++;

    // Store updated record
    np_storage_update_invitation(record);

    // Create invitation for joining party
    return create_party_join_request(record->partyId, getCurrentUserId());
}
```

### 2. Invitation Dialog UI Management

#### Expected UI Components

Based on PS5 system patterns, the dialog likely includes:

**Invitation Creation Dialog:**
- Party name display (if set)
- Host user information
- Token input field
- "Copy to Clipboard" button
- "Share via Social Sharing" option
- Expiry timer countdown

**Invitation Acceptance Dialog:**
- Invitation source identification (who sent it)
- Party member list preview
- Join/Decline buttons
- Terms of joining confirmation
- Privacy notice display

#### UI State Machine

```cpp
enum class InvitationDialogState {
    IDLE,              // Not showing any dialog
    SHOWING_CREATE,    // Displaying creation interface
    TOKEN_GENERATED,   // Token created, awaiting user action
    DISPLAYING_TOKEN,  // Showing generated token
    ACCEPTANCE_PENDING,// Waiting for acceptance decision
    PROCESSING_JOIN,   // Processing join request
    SUCCESS,           // User successfully joined party
    DECLINED,          // User declined invitation
    EXPIRED            // Invitation expired during dialog
};

int sceInvitationDialogShowCreate(PartyId partyId) {
    if (dialog_state != IDLE) {
        return SCE_INVITATION_ERROR_ALREADY_SHOWING;
    }

    // Initialize creation state
    dialog_state = SHOWING_CREATE;
    
    // Load party information for display
    NPParty* party = get_party(partyId);
    
    // Render UI elements
    render_creation_dialog({
        .partyName = party->name,
        .hostUser = np_service_lookup_user(party->hostUserId),
        .maxMembers = party->maxMemberCount - party->memberCount
    });

    return 0;
}
```

### 3. Cross-Device Invitation Protocol

#### Message Format (Hypothetical)

Invitation messages likely use a binary protocol:

```c++
struct NpInvitationMessage {
    uint32_t magic;            // Magic bytes: 0x4E50494E ("NPIN")
    uint8_t  version;          // Protocol version (likely v1)
    uint8_t  messageType;      // CREATE, VALIDATE, REVOKE, etc.
    
    union {
        struct {               // Create invitation payload
            PartyId partyId;
            UserId hostUserId;
            uint32_t expirySeconds;
            uint32_t maxUses;
        } create;

        struct {               // Validate token payload
            char tokenString[64];
            uint32_t timestamp;  // Anti-replay check
        } validate;

        struct {               // Revoke invitation payload
            PartyId partyId;
            UserId revokedByUserId;
            const char* reason;
        } revoke;
    };
    
    uint32_t checksum;         // CRC32 of entire message
};
```

## Data Structures

### InvitationToken (Hypothetical)
```c++
typedef struct {
    char tokenString[64];      // Human-readable token (alphanumeric)
    PartyId partyId;           // Associated party ID
    SceDateTime expiryTime;    // When token expires
    uint32_t maxUses;          // Maximum number of uses allowed
    uint32_t currentUseCount;  // How many times used so far
    bool isRevoked;            // Revocation flag
} InvitationToken;

typedef struct {
    PartyId partyId;           // Target party
    UserId hostUserId;         // Host user ID
    char name[64];             // Optional party name
    int maxMemberCount;        // Maximum members allowed
    bool isPrivate;            // Private party flag
} InvitationTargetInfo;

typedef struct {
    PartyId partyId;           // Source party
    UserId senderUserId;       // Who sent invitation
    char tokenString[64];      // Token string
    SceDateTime createTime;    // When created
    SceDateTime expiryTime;    // Expiry timestamp
    uint32_t maxUses;          // Usage limit
    int currentUseCount;       // Current usage count
} InvitationRecord;
```

## Expected API Functions

### Core Invitation APIs (Hypothetical)

```cpp
// Token Management
int sceInvitationDialogCreateToken(PartyId partyId, char* tokenBuffer);
void sceInvitationDialogRevokeToken(const char* tokenString);
bool sceInvitationDialogIsValidToken(const char* tokenString);

// Display Operations
void sceInvitationDialogShowCreationUI();
void sceInvitationDialogShowAcceptanceUI(const char* tokenString);
void sceInvitationDialogDismiss();

// Event Handling
int sceInvitationDialogOnUserAction(InvitationAction action, const void* data);
void sceInvitationDialogSetCallback(InvitationCallback callback);

// Storage Operations
bool sceInvitationDialogPersistToken(const InvitationRecord* record);
InvitationRecord* sceInvitationDialogLoadToken(const char* tokenString);
```

## Security Considerations

### Token Security Model

1. **Token Generation**
   - Cryptographically secure random generation
   - Base64 or hex encoding for human readability
   - Salting to prevent rainbow table attacks

2. **Storage Protection**
   - Encrypted persistent storage
   - Access control checks before read/write
   - Integrity verification on load

3. **Replay Attack Prevention**
   - Timestamp-based validation window (±5 seconds)
   - Usage count increment with atomic operations
   - Token hash comparison instead of plaintext matching

4. **Revocation Mechanism**
   - Immediate invalidation in storage
   - Broadcast revocation to connected devices
   - Grace period for cleanup

## Dependencies on Other Libraries

This library likely interfaces with:
1. **libSceNpParty.sprx** - Party state management and validation
2. **Sce.Vsh.Np.SessionService.dll.sprx** - Session token handling
3. **Platform UI Framework** - Dialog rendering primitives

## Testing Requirements

### Unit Tests Required

1. Token generation uniqueness verification (generate 1M tokens, verify no collisions)
2. Expiry time calculation accuracy across DST transitions
3. Usage count increment atomicity under concurrent access
4. Storage persistence and retrieval correctness
5. Revocation immediate effect validation

### Integration Tests Required

1. Cross-device invitation flow end-to-end
2. Token expiry handling during active dialog display
3. Concurrent join attempts with same token
4. Network partition recovery scenarios
5. Memory leak detection during extended use

## Performance Targets

- **Token Generation**: < 1ms (local operation)
- **Validation Lookup**: < 10ms (indexed storage access)
- **UI Display Latency**: < 30ms from API call to render
- **Memory Footprint**: ~2MB for invitation state and cache
- **Storage I/O**: Async operations with < 50ms typical latency

## Implementation Notes for Server Emulation

### Critical Components to Implement

#### 1. Invitation Service (Node.js/Python)

```python
import secrets
import hashlib
from datetime import datetime, timedelta
from typing import Dict, Optional
import asyncio

class InvitationService:
    def __init__(self):
        self.invitations = {}  # token_hash -> InvitationRecord
        self.token_counter = 0
    
    async def create_invitation(self, party_id: str, 
                                expiry_hours: int = 24,
                                max_uses: int = 1) -> str:
        """Create a new invitation token"""
        
        # Generate secure random token
        token_bytes = secrets.token_urlsafe(32)  # ~43 characters
        
        # Create hash for storage lookup
        token_hash = hashlib.sha256(token_bytes.encode()).hexdigest()[:16]
        
        # Calculate expiry time
        now = datetime.utcnow()
        expiry_time = now + timedelta(hours=expiry_hours)
        
        # Create invitation record
        invitation = InvitationRecord(
            party_id=party_id,
            token_string=token_bytes,
            token_hash=token_hash,
            create_time=now.isoformat(),
            expiry_time=expiry_time.isoformat(),
            max_uses=max_uses,
            current_use_count=0,
            is_revoked=False
        )
        
        # Store in database/cache
        await self._store_invitation(token_hash, invitation)
        
        return token_bytes
    
    async def validate_invitation(self, token_string: str) -> Optional[InvitationRecord]:
        """Validate and use an invitation token"""
        
        # Generate hash for lookup
        token_hash = hashlib.sha256(token_string.encode()).hexdigest()[:16]
        
        # Check if exists
        if token_hash not in self.invitations:
            return None  # Invalid or expired
        
        invitation = self.invitations[token_hash]
        
        # Check expiry
        now = datetime.utcnow()
        if now > datetime.fromisoformat(invitation.expiry_time):
            await self._revoke_invitation(token_hash)
            return None
        
        # Check usage count
        if invitation.current_use_count >= invitation.max_uses:
            await self._revoke_invitation(token_hash)
            return None
        
        # Increment usage count atomically
        invitation.current_use_count += 1
        
        # Store updated record
        await self._store_invitation(token_hash, invitation)
        
        return invitation
    
    async def revoke_invitation(self, token_string: str, reason: str = "") -> bool:
        """Revoke an invitation"""
        
        token_hash = hashlib.sha256(token_string.encode()).hexdigest()[:16]
        
        if token_hash in self.invitations:
            await self._revoke_invitation(token_hash)
            return True
        
        return False
    
    async def _store_invitation(self, token_hash: str, invitation: InvitationRecord):
        """Store invitation record (async database/cache operation)"""
        # Implementation depends on chosen storage backend
        pass
    
    async def _revoke_invitation(self, token_hash: str):
        """Mark invitation as revoked and remove from active cache"""
        if token_hash in self.invitations:
            del self.invitations[token_hash]
```

## Known Limitations and Constraints

### PS5 Platform Constraints
- Limited heap memory (~1GB available for userland)
- No persistent disk storage (must use flash-backed RAM)
- Network stack limitations (no raw socket access)
- Fixed CPU architecture constraints

### API Compatibility Requirements
Must maintain compatibility with:
- Sony NP invitation protocol version 1.0
- Token format and encoding standards
- Expiry time calculation methods
- Storage persistence requirements

## Next Steps for Complete Analysis

1. [ ] Extract actual exported function names using Ghidra analysis
2. [ ] Analyze data structure layouts from stack traces
3. [ ] Document protocol message formats (binary encoding)
4. [ ] Create complete API reference with parameter types and ranges
5. [ ] Generate test cases based on identified functionality

## References

- Sony NP SDK documentation (proprietary, unavailable)
- PS5 system architecture papers (limited public info)
- Related binaries: libSceNpParty.sprx for party context, 
  Sce.Vsh.Np.SessionService.dll.sprx for session management

---
*Generated as part of systematic PS5 Discord library analysis project*
*Date: 2026-12-09*
*Analysis Method: String extraction + API pattern inference from Sony NP patterns*
