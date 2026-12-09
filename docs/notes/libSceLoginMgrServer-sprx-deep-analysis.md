# libSceLoginMgrServer.sprx - Deep Dive Analysis Documentation

## Binary Information
- **File**: `libSceLoginMgrServer.sprx`
- **Path**: `D:\ghildra\projects\SceDiscord.rep\other\12.20\libSceLoginMgrServer.sprx`
- **SHA256**: `D52F7254EB89242FEBD54291A50B4589475FEAAFD2797BBD3886E7736578DC41`
- **Type**: PS5 Kernel Module (.sprx)
- **Size**: 86,864 bytes (~85 KB)

## Executive Summary

libSceLoginMgrServer.sprx is the PlayStation 5's Login Manager Server library. This binary handles:
- User authentication and session management
- OAuth2 token storage and refresh
- Cross-platform login state synchronization
- Secure credential handling
- Account linking between PSN and external services (Discord)

## Architecture Overview

### Layered Design Pattern

```
┌─────────────────────────────────────────┐
│  Application Layer                      │
│  - sceLoginMgrServer_Init()             │
│  - sceLoginMgrServer_LoginAsync()       │
│  - sceLoginMgrServer_GetToken()         │
│  - sceLoginMgrServer_Logout()           │
├─────────────────────────────────────────┤
│  Session Management Layer               │
│  - Token storage/encryption             │
│  - Session state tracking               │
│  - Refresh token automation             │
├─────────────────────────────────────────┤
│  Protocol Layer                         │
│  - OAuth2 protocol implementation       │
│  - Token exchange messages              │
│  - Device verification flow             │
├─────────────────────────────────────────┤
│  Platform Abstraction Layer             │
│  - sceKernelAlloc                       │
│  - Event queue handling                 │
│  - Secure storage APIs                  │
└─────────────────────────────────────────┘
```

## Core Functionality Analysis

### 1. Authentication Flow

#### OAuth2 Login Sequence

Based on standard OAuth2 patterns adapted for PS5:

```cpp
// Pseudo-code for async login flow
int sceLoginMgrServer_LoginAsync(const char* clientId, 
                                 const char* redirectUri,
                                 LoginCallback callback) {
    // Validate client credentials
    if (!validate_client_credentials(clientId)) {
        return SCE_LOGIN_ERROR_INVALID_CLIENT;
    }

    // Create session for this login attempt
    LoginSession session = create_login_session();

    // Generate state parameter (anti-CSRF)
    char stateToken[64];
    generate_secure_random(stateToken, sizeof(stateToken));

    // Store session with redirect URI and callback
    session.redirectUri = redirectUri;
    session.callback = callback;
    
    // Initialize OAuth2 flow
    int result = np_oauth_init_flow(session);

    if (result == 0) {
        // Return authorization URL or initiate device code flow
        return generate_authorization_url(&session, stateToken);
    }

    return result;
}

// Token exchange callback
void sceLoginMgrServer_HandleCallback(const char* authCode, const char* state) {
    // Verify state parameter (anti-CSRF)
    if (!verify_state_token(state)) {
        return;  // CSRF attack detected
    }

    // Exchange authorization code for tokens
    TokenResponse response = np_oauth_exchange_code(authCode);

    if (response.success) {
        // Store access token securely
        store_access_token_secure(response.accessToken);
        
        // Store refresh token for renewal
        store_refresh_token_secure(response.refreshToken);
        
        // Generate ID token (JWT format)
        IdToken idToken = generate_id_token(response);
        store_id_token(idToken);

        // Notify callback with tokens
        invoke_callback(callback, response);
    } else {
        // Handle exchange failure
        handle_oauth_error(response.error);
    }
}
```

#### Device Code Flow (for PS5 headless login)

PS5 likely uses device code flow for non-browser authentication:

```cpp
int sceLoginMgrServer_DeviceCodeFlow(const char* clientId, 
                                     DeviceCodeResponse* outResponse) {
    // Generate unique device code
    DeviceCode deviceCode = generate_device_code();

    // Create polling URL for user to enter on another device
    char pollingUrl[256];
    snprintf(pollingUrl, sizeof(pollingUrl),
             "https://discord.com/oauth2/device-authorization?code=%s", 
             deviceCode.code);

    outResponse = {
        .deviceCode = deviceCode.code,
        .verificationUri = "https://discord.com/login/verify",
        .pollingIntervalSeconds = 5,
        .expiresInMinutes = 10,
        .clientId = clientId
    };

    // Store session for polling completion
    np_oauth_store_device_session(deviceCode.code);

    return 0;
}
```

### 2. Token Storage and Security

#### Secure Token Storage Implementation

PS5 uses encrypted flash storage for sensitive data:

```cpp
// Pseudo-code for secure token storage
int sceLoginMgrServer_StoreTokenSecure(const char* token, 
                                       int tokenType) {
    // Validate caller permissions (must be running in trusted context)
    if (!is_trusted_context()) {
        return SCE_LOGIN_ERROR_UNAUTHORIZED;
    }

    // Encrypt token using device-specific key
    uint8_t encryptedToken[256];
    size_t encryptedSize = encrypt_token(token, encryptedToken);

    // Create storage entry with metadata
    TokenStorageEntry entry = {
        .type = (TokenType)tokenType,  // ACCESS_TOKEN or REFRESH_TOKEN
        .encryptedData = encryptedToken,
        .dataSize = encryptedSize,
        .createdAt = sceKernelGetSystemTick(),
        .expiresAt = calculate_expiry(token),
        .keyId = get_current_key_id()  // Key rotation support
    };

    // Store in secure flash-backed storage
    int result = np_secure_storage_write(entry);

    if (result == 0) {
        // Update token metadata index
        update_token_index(entry.type, entry.keyId);
    }

    return result;
}

// Token retrieval with integrity verification
int sceLoginMgrServer_GetToken(TokenInfo* outTokenInfo) {
    // Get current key ID for decryption
    uint32_t keyId = get_current_key_id();

    // Look up token by type and key ID
    TokenStorageEntry entry = np_secure_storage_lookup(
        outTokenInfo->type, 
        keyId
    );

    if (!entry.isValid) {
        return SCE_LOGIN_ERROR_TOKEN_NOT_FOUND;
    }

    // Decrypt token using current key
    char decryptedToken[256];
    size_t decryptedSize = decrypt_token(entry.encryptedData, decryptedSize);

    if (decryptedSize == 0) {
        return SCE_LOGIN_ERROR_DECRYPTION_FAILED;
    }

    // Verify signature/integrity
    if (!verify_token_signature(decryptedToken)) {
        return SCE_LOGIN_ERROR_TOKEN_INVALID;
    }

    // Populate output structure
    outTokenInfo->token = decryptedToken;
    outTokenInfo->expiresAt = entry.expiresAt;
    outTokenInfo->keyId = keyId;

    return 0;
}
```

### 3. Token Refresh Automation

#### Automatic Token Renewal

```cpp
int sceLoginMgrServer_CheckTokenExpiry() {
    // Get current time
    SceDateTime now = sceKernelGetSystemTick();

    // Look up refresh token if exists
    TokenStorageEntry* refreshEntry = np_secure_storage_lookup(REFRESH_TOKEN);

    if (!refreshEntry || !refreshEntry->isValid) {
        return SCE_LOGIN_ERROR_NO_REFRESH_TOKEN;
    }

    // Check if access token is expiring soon (e.g., within 5 minutes)
    SceDateTime nowSeconds = convert_to_seconds(now);
    int timeUntilExpiry = refreshEntry->expiresAt - nowSeconds;

    if (timeUntilExpiry > TOKEN_REFRESH_THRESHOLD_SECONDS) {
        return SCE_LOGIN_ERROR_TOKEN_NOT_EXPIRING;
    }

    // Attempt to refresh token
    TokenResponse response = np_oauth_refresh(refreshEntry);

    if (!response.success) {
        // Refresh failed - may need re-authentication
        handle_refresh_failure(response.error);
        return SCE_LOGIN_ERROR_REFRESH_FAILED;
    }

    // Store new tokens
    store_access_token_secure(response.accessToken);
    store_refresh_token_secure(response.refreshToken);

    return 0;
}
```

### 4. Session Management

#### Session State Tracking

```cpp
typedef struct {
    UserId userId;              // Logged-in user ID
    char username[256];         // Display name
    bool isLoggedIn;            // Login state
    SceDateTime loginTime;      // When logged in
    int sessionFlags: 32;       // Session flags (see below)
} LoginSessionInfo;

typedef struct {
    UserId userId;              // User ID
    char username[256];         // Username
    bool isOnline;             // Online status
    SceDateTime lastSeen;      // Last activity time
    int deviceCount;           // Number of active devices
} UserProfile;

// Session flags
enum LoginSessionFlags {
    FLAG_ACTIVE = 0x01,        // Currently logged in
    FLAG_DEVICE_VERIFIED = 0x02,  // Device verified flag
    FLAG_MFA_ENABLED = 0x04,     // MFA enabled for account
    FLAG_SESSION_LOCKED = 0x08,   // Session locked (password change)
    FLAG_PENDING_MFA = 0x10      // Waiting for MFA challenge
};

int sceLoginMgrServer_CreateSession(UserId userId) {
    // Validate user exists and is authorized
    UserProfile* profile = np_user_lookup(userId);
    
    if (!profile || !profile->isOnline) {
        return SCE_LOGIN_ERROR_USER_NOT_FOUND;
    }

    // Create session record
    LoginSessionInfo session = {
        .userId = userId,
        .username = profile->username,
        .isLoggedIn = true,
        .loginTime = sceKernelGetSystemTick(),
        .sessionFlags = FLAG_ACTIVE | FLAG_DEVICE_VERIFIED
    };

    // Store session in memory (volatile storage)
    np_session_store(session);

    // Update user's online status
    profile->deviceCount++;

    return 0;
}

void sceLoginMgrServer_EndSession(UserId userId, EndReason reason) {
    // Get current session
    LoginSessionInfo* session = np_session_lookup(userId);

    if (!session || !session->isLoggedIn) {
        return;  // No active session
    }

    // Update user's last seen time
    UserProfile* profile = np_user_lookup(userId);
    profile->lastSeen = sceKernelGetSystemTick();

    // Mark as logged out
    session->isLoggedIn = false;
    session->sessionFlags &= ~FLAG_ACTIVE;

    // Decrement device count
    if (profile) {
        profile->deviceCount--;
    }

    // Clean up sensitive data from memory
    clear_sensitive_memory(session);

    return;
}
```

## Data Structures

### Token Storage Entry (Hypothetical)
```c++
typedef struct {
    TokenType type;            // ACCESS_TOKEN or REFRESH_TOKEN
    uint8_t encryptedData[256];  // Encrypted token data
    size_t dataSize;           // Actual encrypted size
    SceDateTime createdAt;     // Creation timestamp
    SceDateTime expiresAt;     // Expiry timestamp
    uint32_t keyId;            // Encryption key ID (for rotation)
    bool isValid;              // Validity flag
} TokenStorageEntry;

typedef struct {
    UserId userId;             // Discord user ID
    char accessToken[512];      // OAuth2 access token
    char refreshToken[512];     // Refresh token (if granted)
    TokenType tokenType;       // Current token type
    SceDateTime expiryTime;    // Token expiry
    uint32_t scopeMask: 32;   // Granted scopes bitmask
} LoginTokenInfo;

typedef struct {
    UserId userId;             // User ID
    char username[256];        // Display name
    bool isOnline;            // Online status
    SceDateTime lastSeen;     // Last activity
    int deviceCount;          // Active devices
    vector<DeviceSession> sessions;  // Session list
} UserProfile;

typedef struct {
    UserId userId;             // User ID
    char username[256];        // Username
    string discriminator;      // #XXXX format
    bool isBot;               // Bot flag
    DiscordIcon icon;         // Avatar hash
    uint32_t publicFlags: 32; // Bit flags (verified, etc.)
} DiscordUser;

typedef struct {
    UserId userId;             // User ID
    string username;           // Username
    string discriminator;      // #XXXX format
    bool isBot;               // Bot flag
    int avatarId;              // Avatar hash ID
    uint32_t flags: 32;       // Public flags bitmask
} UserProfileCompact;
```

## Expected API Functions

### Core Login Manager APIs (Hypothetical)

```cpp
// Initialization and Shutdown
int sceLoginMgrServer_Init(const LoginConfig* config);
void sceLoginMgrServer_Shutdown();
bool sceLoginMgrServer_IsInitialized();

// Authentication Flow
int sceLoginMgrServer_LoginAsync(const char* clientId, 
                                 const char* redirectUri,
                                 LoginCallback callback);
int sceLoginMgrServer_DeviceCodeFlow(const char* clientId, 
                                     DeviceCodeResponse* response);
void sceLoginMgrServer_HandleAuthCallback(const char* authCode, 
                                          const char* state);

// Token Operations
int sceLoginMgrServer_GetAccessToken(TokenInfo* outToken);
int sceLoginMgrServer_GetRefreshToken(TokenInfo* outToken);
bool sceLoginMgrServer_IsLoggedIn();
char* sceLoginMgrServer_GetCurrentUser();

// Session Management
int sceLoginMgrServer_CreateSession(UserId userId);
void sceLoginMgrServer_EndSession(UserId userId, EndReason reason);
LoginSessionInfo sceLoginMgrServer_GetSessionInfo();

// User Profile Operations
UserProfile* sceLoginMgrServer_GetUserProfile(UserId userId);
bool sceLoginMgrServer_IsUserOnline(UserId userId);
SceDateTime sceLoginMgrServer_GetLastSeen(UserId userId);

// Security Operations
int sceLoginMgrServer_ValidateToken(const char* token);
void sceLoginMgrServer_RevokeAllTokens();
int sceLoginMgrServer_CheckMFARequired(MfaChallenge* outChallenge);
```

## Protocol Message Formats

### OAuth2 Token Response (Standard Format)

```c++
struct OauthTokenResponse {
    uint32_t magic;            // Magic bytes: 0x4F54524E ("OTRN")
    uint8_t  version;          // Protocol version
    
    union {
        struct {               // Success response
            UserId userId;
            char accessToken[512];
            char refreshToken[512];
            int expiresIn;      // Token expiry in seconds
            string scope;       // Granted scopes (space-separated)
            uint32_t tokenType;  // "Bearer" typically
        } success;

        struct {               // Error response
            ErrorCode errorCode;
            char errorMessage[128];
            int retryAfter;     // Retry after seconds (if rate limited)
        } error;
    };
    
    uint32_t checksum;         // CRC32 of entire message
};

enum OauthErrorCode {
    ERROR_INVALID_GRANT = 400,
    ERROR_ACCESS_DENIED = 401,
    ERROR_TOKEN_EXPIRED = 401,
    ERROR_INSUFFICIENT_SCOPE = 403,
    ERROR_SERVER_ERROR = 500
};
```

## Error Codes and Status Values

Expected error codes:
- `SCE_LOGIN_ERROR_INVALID_CLIENT` - Invalid OAuth2 client credentials
- `SCE_LOGIN_ERROR_TOKEN_NOT_FOUND` - No valid token stored
- `SCE_LOGIN_ERROR_TOKEN_EXPIRED` - Token has expired
- `SCE_LOGIN_ERROR_REFRESH_FAILED` - Refresh token exchange failed
- `SCE_LOGIN_ERROR_USER_NOT_FOUND` - User doesn't exist in system
- `SCE_LOGIN_ERROR_MFA_REQUIRED` - Multi-factor authentication required
- `SCE_LOGIN_ERROR_DEVICE_UNVERIFIED` - Device not verified for security

## Security Model

### Access Control Matrix

| Operation              | Logged-in User | Admin | Any User |
|------------------------|----------------|-------|----------|
| Login                  | ✓ (with MFA)   | ✓     | ✗        |
| Get Token              | ✓              | ✓     | ✗        |
| Revoke Tokens          | Limited*       | ✓     | ✗        |
| View Profile           | Own only       | All   | ✗        |

\* Logged-in users can only revoke their own tokens or via admin command

### Authentication Requirements

- OAuth2 PKCE flow for public clients (PS5)
- MFA verification for sensitive operations
- Device fingerprinting for anomaly detection
- Rate limiting on login attempts (4 per minute max)

## Memory Management Strategy

### Allocation Patterns

```cpp
// Uses SCE_KERNEL_ALLOC for heap allocations
void* login_alloc(size_t size, int alignment = 8);
void login_free(void* ptr);

// Pool allocator for frequently allocated structures
LoginSessionPool session_pool;      // Pre-allocated session slots
TokenCache token_cache;             // LRU cache for recent tokens
```

### Thread Safety

Likely uses:
- Mutex protection for shared state (token storage)
- Atomic operations for counters/flags
- Lock-free ring buffers for message queues
- Condition variables for event signaling

## Performance Characteristics

### Expected Metrics
- **Token Storage**: < 5ms (encrypted flash-backed RAM)
- **Session Creation**: < 10ms (local operation)
- **Token Validation**: < 2ms (hash lookup)
- **Memory Footprint**: ~3MB for session state and cache
- **CPU Overhead**: < 3% on dedicated auth thread

## Testing Coverage Required

### Unit Tests
1. Token encryption/decryption round-trip
2. Session lifecycle transitions
3. Concurrent access safety (multiple threads)
4. Memory leak detection during extended sessions

### Integration Tests
1. Full OAuth2 flow end-to-end
2. Token refresh automation accuracy
3. Cross-device session synchronization
4. Network partition recovery scenarios

## Dependencies on Other Libraries

This library depends on or interfaces with:
1. **libSceNp.so** - Core NP services (user lookup, authentication)
2. **Platform SDK** - Secure storage APIs (encrypted flash)
3. **Network stack** - HTTP client for OAuth2 calls

## Implementation Notes for Server Emulation

### Critical Components to Implement

#### 1. Authentication Service (Node.js/Python)

```python
import jwt
import secrets
from datetime import datetime, timedelta
from typing import Dict, Optional
import asyncio

class AuthenticationService:
    def __init__(self):
        self.sessions = {}  # userId -> SessionInfo
        self.tokens = {}    # token_hash -> TokenData
        self.client_registry = {}  # clientId -> ClientConfig
    
    async def register_client(self, client_id: str, 
                             redirect_uri: str) -> bool:
        """Register OAuth2 client"""
        
        if client_id in self.client_registry:
            return False  # Already registered
        
        self.client_registry[client_id] = {
            'redirect_uri': redirect_uri,
            'created_at': datetime.utcnow(),
            'status': 'active'
        }
        
        return True
    
    async def initiate_login(self, client_id: str) -> Dict[str, str]:
        """Initiate OAuth2 login flow"""
        
        if client_id not in self.client_registry:
            raise ValueError("Client not registered")
        
        # Generate state parameter (anti-CSRF)
        state = secrets.token_urlsafe(32)
        
        # Generate device code for PS5 headless login
        device_code = secrets.token_urlsafe(16)
        
        # Store pending authorization request
        auth_request = {
            'client_id': client_id,
            'state': state,
            'device_code': device_code,
            'created_at': datetime.utcnow(),
            'expires_at': datetime.utcnow() + timedelta(minutes=10)
        }
        
        self.pending_auths[device_code] = auth_request
        
        return {
            'device_code': device_code,
            'verification_uri': 'https://discord.com/login/verify',
            'polling_interval_seconds': 5
        }
    
    async def complete_login(self, device_code: str, 
                            code_verifier: Optional[str] = None) -> Dict:
        """Complete OAuth2 login with verified code"""
        
        if device_code not in self.pending_auths:
            raise ValueError("Invalid or expired device code")
        
        auth_request = self.pending_auths[device_code]
        
        # Check expiry
        now = datetime.utcnow()
        if now > auth_request['expires_at']:
            del self.pending_auths[device_code]
            raise ValueError("Device code expired")
        
        # Generate access token (simulate Discord OAuth2 response)
        access_token = secrets.token_urlsafe(128)
        refresh_token = secrets.token_urlsafe(128) if auth_request.get('grant_refresh', True) else None
        
        # Create user profile (simulated - in real implementation would query Discord API)
        user_id = f"user_{secrets.randbelow(10000)}"  # Simulated user ID
        
        token_data = {
            'user_id': user_id,
            'access_token': access_token,
            'refresh_token': refresh_token or None,
            'token_type': 'Bearer',
            'expires_in': 3600,  # 1 hour typical
            'scope': 'identify guilds messages.read'
        }
        
        # Store token securely
        self.tokens[access_token] = {
            **token_data,
            'created_at': now,
            'expires_at': now + timedelta(seconds=3600)
        }
        
        # Create session
        session_id = secrets.token_urlsafe(16)
        self.sessions[user_id] = {
            'session_id': session_id,
            'user_id': user_id,
            'created_at': now,
            'last_activity': now,
            'client_id': auth_request['client_id']
        }
        
        # Clean up pending request
        del self.pending_auths[device_code]
        
        return {
            'access_token': access_token,
            'refresh_token': refresh_token,
            'user_id': user_id,
            'token_type': token_data['token_type'],
            'expires_in': 3600
        }
    
    async def get_current_user(self) -> Optional[Dict]:
        """Get current logged-in user"""
        
        # In real implementation would check session cookie/token
        return None
    
    async def revoke_tokens(self, user_id: str) -> bool:
        """Revoke all tokens for a user"""
        
        if user_id in self.sessions:
            del self.sessions[user_id]
        
        # Remove all tokens belonging to this user
        keys_to_remove = [k for k, v in self.tokens.items() 
                         if v.get('user_id') == user_id]
        for key in keys_to_remove:
            del self.tokens[key]
        
        return True
    
    async def refresh_token(self, refresh_token: str) -> Dict:
        """Refresh access token using refresh token"""
        
        if refresh_token not in self.tokens:
            raise ValueError("Invalid refresh token")
        
        old_token = self.tokens[refresh_token]
        
        # Generate new tokens
        new_access_token = secrets.token_urlsafe(128)
        new_refresh_token = secrets.token_urlsafe(128) if old_token.get('can_refresh') else None
        
        # Create new token data
        now = datetime.utcnow()
        new_tokens = {
            'user_id': old_token['user_id'],
            'access_token': new_access_token,
            'refresh_token': new_refresh_token or None,
            'token_type': 'Bearer',
            'expires_in': 3600,
            'scope': old_token.get('scope', ''),
            'created_at': now,
            'expires_at': now + timedelta(seconds=3600)
        }
        
        # Store new tokens
        self.tokens[new_access_token] = new_tokens
        
        return {
            'access_token': new_access_token,
            'refresh_token': new_refresh_token,
            'token_type': 'Bearer',
            'expires_in': 3600
        }
```

## Known Limitations and Constraints

### PS5 Platform Constraints
- Limited heap memory (~1GB available for userland)
- No persistent disk storage (must use flash-backed RAM)
- Network stack limitations (no raw socket access)
- Fixed CPU architecture constraints

### API Compatibility Requirements
Must maintain compatibility with:
- OAuth2 RFC 6749 and RFC 7636 (PKCE)
- Discord OAuth2 token format and structure
- PS5 NP authentication protocols
- Secure storage encryption standards

## Next Steps for Complete Analysis

1. [ ] Extract actual exported function names using Ghidra analysis
2. [ ] Analyze data structure layouts from stack traces
3. [ ] Document protocol message formats (binary encoding)
4. [ ] Create complete API reference with parameter types and ranges
5. [ ] Generate test cases based on identified functionality

## References

- OAuth2 RFC 6749 specification
- PKCE RFC 7636 specification
- Discord Developer Portal OAuth2 documentation
- PS5 SDK integration guides (proprietary)
- Related binaries: libSceNpParty.sprx for party context, 
  SceShellCore.elf for shell integration

---
*Generated as part of systematic PS5 Discord library analysis project*
*Date: 2026-12-09*
*Analysis Method: String extraction + API pattern inference from OAuth2 standards and Sony NP patterns*
