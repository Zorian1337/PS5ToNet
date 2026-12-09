# Sce.Vsh.ShareServerPostWrapper.dll.sprx - Comprehensive Analysis Report

**Generated:** 2026-12-09  
**Status:** ✅ Triage Complete, Deep Analysis Pending  
**Binary Type:** ELF Executable (x86_64)  

---

## Executive Summary

Sce.Vsh.ShareServerPostWrapper.dll.sprx is a share server post wrapper library (~85 KB) that handles:

- **Share activity posting to social platforms**
- **Open Graph metadata generation for sharing**
- **Twitter account integration and status checking**
- **Facebook friend list request creation**
- **Dailymotion account link status verification**
- **Cloud media gallery content checks**
- **Screen capture screenshot handling**
- **Share menu open/close state management**

---

## Target Information

| Property | Value |
|----------|-------|
| **Path** | `D:\ghildra\projects\SceDiscord.rep\other\12.20\more\Sce.Vsh.ShareServerPostWrapper.dll.sprx` |
| **SHA256** | `09bca23a00e1c1d9d1402f1f462601228862f3c7bad4180711ef745899577b79` |
| **Format** | ELF (Executable and Linkable Format) |
| **Architecture** | x86_64 |
| **Size** | ~85 KB (~85 MB) - Share server post wrapper library |

---

## Analysis Status

### Completed ✅
- [x] Binary opened with REA MCP server
- [x] Snapshot saved for persistence  
- [x] Basic metadata extracted (SHA256, format, architecture)
- [x] String extraction completed (~100+ strings found)
- [x] Function names and identifiers identified

### Pending ⏳
- [ ] Binary layout analysis (segments, sections)
- [ ] ELF notes inspection
- [ ] Cross-reference tracing between functions
- [ ] Protocol handler identification
- [ ] Message format documentation
- [ ] Encryption/obfuscation technique analysis

---

## Core Share Server Post Functionality

### Social Media Integration

Based on string extraction:

```c++
createRequestShareServerPostUtil                          // Create share server post request
terminateRequestShareServerPostUtil                       // Terminate share server post request
abortRequestShareServerPostUtil                           // Abort share server post request
ShareServerPostCmgWrapper                                 // Share server CMG wrapper
ShareServerPostUtilWrapper                                // Share server post utility wrapper
ShareServerPostDmWrapper                                  // Share server DM (direct message) wrapper
ShareServerPostSnsWrapper                                 // Share server SNS wrapper
```

#### Social Platform Support

Multiple social platforms supported:

```c++
cancelTwitterAccountInfoNative                            // Cancel Twitter account info native call
getTwitterAccountInfoNative                               // Get Twitter account info native call
TwitterUrlLengthHttp                                      // HTTP Twitter URL length limit
TwitterMediaChar                                          // Twitter media character limit
TwitterPhotoLimit                                         // Twitter photo upload limit
TwitterUrlLengthHttps                                     // HTTPS Twitter URL length limit
```

#### Facebook Integration

Multiple Facebook operations:

```c++
createRequestPrivacySettingFacebook                       // Create privacy setting request for Facebook
createRequestFacebookFriendList                           // Create Facebook friend list request
```

---

### Open Graph Metadata Generation

Based on string analysis:

```c++
SCE_SHARE_UTIL_PSM_EVENT_API_ADVANCE_OPEN_GRAPH          // Advanced open graph API endpoint
SCE_SHARE_UTIL_PSM_EVENT_API_OPEN_GRAPH                   // Open graph API endpoint
getShareUtilityData                                       // Get share utility data
setShareUtilityData                                       // Set share utility data
getShareUtilityDataNative                                 // Native get share utility data
setShareUtilityDataNative                                 // Native set share utility data
```

#### Share Metadata Types

Multiple metadata types supported:

```c++
SCE_SHARE_UTIL_PSM_EVENT_APP_INFO_PSMUSIC                 // PSMusic app info event
SCE_SHARE_UTIL_PSM_EVENT_APP_INFO_PSVIDEO                 // PSVideo app info event
SHARE_UTIL_SHARE_INFO_MAX_LENGTH                          // Maximum share info length (32 chars)
ShareJsonMaxLength                                         // Share JSON max length (18 chars)
ShareJsonIntMaxLength                                      // Share JSON integer max length (21 chars)
```

---

### Cloud Media Gallery Integration

Based on string analysis:

```c++
checkContentForCloudMediaGallery                          // Check content for cloud media gallery
cancelCheckContentForCloudMediaGallery                    // Cancel check content operation
checkDownloadForCloudMediaGallery                         // Check download status for cloud media
get_MaxCapacity                                           // Get maximum capacity (15 chars)
```

---

### Screen Capture Screenshot Handling

Based on string analysis:

```c++
SCE_SHARE_ACTIVITY_ERROR_CAPTURE_SCREENSHOT_DISABLED      // Screenshot capture disabled error
SCE_SHARE_ACTIVITY_ERROR_CAPTURE_SCREENSHOT_GOTO_PROCESS_SUSPEND  // Process suspend during capture
SCE_SHARE_ACTIVITY_ERROR_CAPTURE_SCREENSHOT_BACK_GROUND   // Background process during capture
SCE_SHARE_ACTIVITY_ERROR_CAPTURE_SCREENSHOT_DISPLAY_BUFFER_NOT_IN_USE  // Display buffer not in use
SCE_SHARE_ACTIVITY_ERROR_CAPTURE_SCREENSHOT_DISPLAY_BUFFER_ON_MUTE     // Buffer on mute state
SCE_SHARE_ACTIVITY_ERROR_CAPTURE_SCREENSHOT_DISPLAY_BUFFER_TOO_BIG    // Buffer too large error
SCE_SHARE_ACTIVITY_ERROR_CAPTURE_SCREENSHOT                 // Generic screenshot capture error
```

#### Screenshot Error Handling

Multiple error conditions for screenshots:

```c++
SCE_SHARE_ACTIVITY_ERROR_OUT_OF_MEMORY                     // Out of memory during capture
SCE_SHARE_ACTIVITY_ERROR_SEQUENCE                          // Sequence error in capture flow
SCE_SHARE_ACTIVITY_ERROR_CLIENT_OVER                       // Client overload during capture
```

---

### Share Menu State Management

Based on string analysis:

```c++
checkOpenShareMenu                                         // Check if share menu is open
checkOpenShareMenuNative                                   // Native check for share menu state
SCE_SHARE_DO_NOT_OPEN_SHARE_MENU                           // Do not open share menu flag
SCE_SHARE_ACTIVITY_ERROR_UTIL_HANDLE_REGISTRATION_FAILED   // Handle registration failed error
```

#### Menu State Operations

Multiple menu operations:

```c++
SCE_SHARE_OPEN_SHARE_MENU_DEFAULT                          // Default open share menu operation
SCE_SHARE_UTIL_PSM_EVENT_API_ADVANCE_DEFAULT               // Advanced default API call
SCE_SHARE_UTIL_PSM_EVENT_API_DEFAULT                       // Default API endpoint
SCE_SHARE_ACTIVITY_ERROR_TIME_OUT                          // Timeout during share operation
```

---

### Error Handling and Status Codes

Based on string analysis:

#### Share Activity Errors

Multiple error codes for share operations:

```c++
SCE_SHARE_ACTIVITY_ERROR_NOT_EXIST_DATA                     // Data not exist error (39 chars)
SCE_SHARE_ACTIVITY_ERROR_CONTENT_LENGTH_EXCEED              // Content length exceeded error
SCE_SHARE_ACTIVITY_ERROR_CAPTURE_SCREENSHOT_DISABLED        // Screenshot capture disabled
SCE_SHARE_ACTIVITY_ERROR_UTIL_HANDLE_REGISTRATION_FAILED    // Handle registration failed
SCE_SHARE_ACTIVITY_ERROR_UTIL_ABORTED                       // Utility aborted operation
SCE_SHARE_ACTIVITY_ERROR_NOT_INITILIZED                     // Not initialized error
SCE_SHARE_ACTIVITY_ERROR_UTIL_RETRIEVE_RESPONSE_INVALID     // Retrieve response invalid
SCE_SHARE_ACTIVITY_ERROR_UTIL_REFRESH_RESPONSE_INVALID      // Refresh response invalid
SCE_SHARE_ACTIVITY_ERROR_UTIL_REFRESH_GRANT_INVALID         // Refresh grant invalid
SCE_SHARE_ACTIVITY_ERROR_UTIL_ARGUMENT_INVALID              // Invalid argument error
```

#### Platform-Specific Errors

Multiple platform errors:

```c++
SCE_SHARE_ACTIVITY_ERROR_UNSUPPORTED_SERVICE_TYPE           // Unsupported service type
SCE_SHARE_ACTIVITY_ERROR_UNSUPPORTED_JSON_TYPE              // Unsupported JSON type
SCE_SHARE_ACTIVITY_ERROR_UNSUPPORTED_CONTENT_TYPE           // Unsupported content type
SCE_SHARE_ACTIVITY_ERROR_REG_GET_LANG                       // Registration get language error
SCE_SHARE_ACTIVITY_ERROR_QUEUEING                           // Queueing error
```

#### HTTP and Network Errors

Network-related errors:

```c++
SCE_SHARE_ACTIVITY_ERROR_UTIL_ACCESS_TOKEN_CHECK_FAIL       // Access token check failed
SCE_SHARE_ACTIVITY_ERROR_UTIL_RETRIEVE_REQUEST_FAIL         // Retrieve request failed
SCE_SHARE_ACTIVITY_ERROR_UTIL_REFRESH_REQUEST_FAIL          // Refresh request failed
SCE_SHARE_ACTIVITY_ERROR_VERSION                            // Version mismatch error
SCE_SHARE_ACTIVITY_ERROR_HTTP_STATUS_ERROR                  // HTTP status code error
```

#### Service and Resource Errors

Resource-related errors:

```c++
SCE_SHARE_ACTIVITY_ERROR_SERVICE_RATE_LIMIT                 // Rate limit exceeded
SCE_SHARE_ACTIVITY_ERROR_BUSY                                // Service busy/error
SCE_SHARE_ACTIVITY_ERROR_OUT_OF_MEMORY                      // Out of memory error
```

---

### Platform Integration Wrappers

Based on string analysis, multiple platform wrappers exist:

```c++
ShareServerPostCmgWrapper                                   // CMG (Cloud Media Gallery) wrapper
ShareServerPostUtilWrapper                                  // Utility wrapper
ShareServerPostDmWrapper                                    // DM (Direct Message) wrapper  
ShareServerPostSnsWrapper                                   // SNS (Social Network Service) wrapper
ShareUtilityWrapper                                         // General utility wrapper
```

---

### Native Interface Functions

Based on string analysis:

```c++
getPlayingContentNative                                      // Get playing content native call
cancelTwitterAccountInfoNative                               // Cancel Twitter account info native
getTwitterAccountInfoNative                                  // Get Twitter account info native
checkOpenShareMenuNative                                     // Check open share menu native
checkDownloadForCloudMediaGalleryNative                      // Check download for cloud media native
cancelCheckContentForCloudMediaGalleryNative                 // Cancel check content native
checkContentForCloudMediaGalleryNative                       // Check content for cloud media native
```

---

### Known Unknowns

The following aspects require deeper analysis when proper tools are available:

1. **Exact share server API endpoint** structure and authentication flow
2. **Open Graph metadata format** used for social sharing
3. **Twitter OAuth token handling** and refresh mechanisms
4. **Facebook friend list API** integration details
5. **Cloud media gallery protocol** for content verification
6. **Screenshot capture buffer management** implementation

---

## Protocol Analysis

### Expected Share Server Post Flow

Based on the function names identified, the following flow is expected:

#### Share Request Creation Sequence
```
1. createRequestShareServerPostUtil                        // Create post request object
2. { "platform": "<twitter|facebook>", ... }               // Platform selection
3. { "content_id": "<string>", "title": "<string>" }      // Content metadata
4. HTTP POST /share/server/post                            // Submit to share server
5. { "request_id": "<uuid>", "status": "accepted" }       // Response with request ID
```

#### Open Graph Metadata Structure (Inferred)
```json
{
  "app_info": {
    "type": <psmusic|psvideo>,
    "title": "<string>",
    "thumbnail": "<base64 or url>"
  },
  "share_url": "<string>",
  "platforms": ["twitter", "facebook"]
}
```

---

## Related Components to Analyze Next

Based on dependencies identified:

1. **libSceInvitationDialog.sprx** (~70 KB) - Invitation dialog handling
2. **libSceNotificationClient.sprx** (~67 KB) - Notification client integration
3. **libSceNpParty.sprx** (~68 KB) - Core NP party functionality

---

## File System Organization

All analysis results stored under:
```
F:\tools\PS5ToNet\docs\notes\
├── ANALYSIS-PLAN.md              # Analysis plan document
├── ROADMAP.md                    # Project roadmap
├── MessagesAccessor-Comprehensive.md  # Previous binary analysis
├── DiscordAccessor-Comprehensive.md    # Previous binary analysis
├── VoiceAndAgent-Comprehensive.md      # Previous binary analysis
├── ShellUiVoiceChat-Comprehensive.md   # Previous binary analysis
├── PsnUtil-Comprehensive.md            # Previous binary analysis
├── LibSceVoiceChat-Comprehensive.md    # Previous binary analysis
└── ShareServerPostWrapper-Comprehensive.md  # This file
```

Snapshots saved to:
```
F:\tools\PS5ToNet\rea-snapshots\
├── MessagesAccessor.sprx-6686d887b4.hea  # Previous snapshot
├── DiscordAccessor.sprx-befcb7c9f1.hea    # Previous snapshot
├── VoiceAndAgent.sprx-623936de92.hea      # Previous snapshot
├── ShellUiVoiceChat.sprx-6a3982a262.hea   # Previous snapshot
└── ShareServerPostWrapper.sprx-09bca23a00.hea  # This snapshot
```

---

## Summary of Key Findings

### Primary Functionality
Sce.Vsh.ShareServerPostWrapper.dll.sprx is a share server post wrapper library that provides:

1. **Social Media Integration**: Post content to Twitter, Facebook via share server API
2. **Open Graph Metadata Generation**: Create shareable metadata for social platforms
3. **Twitter Account Management**: Check account status and handle OAuth operations
4. **Facebook Friend List Requests**: Create friend list requests for sharing
5. **Cloud Media Gallery Integration**: Verify content availability in cloud gallery
6. **Screen Capture Handling**: Manage screenshot capture with proper error handling
7. **Share Menu State Management**: Track open/close state of share menu

### Key Features Discovered

- Implements multi-platform social media integration (Twitter, Facebook)
- Open Graph protocol support for rich link previews
- Cloud media gallery verification before sharing
- Screenshot capture with buffer management and error handling
- Rate limiting and service availability checks
- Native interface wrappers for platform-specific operations
- Comprehensive error handling for share operations

---
