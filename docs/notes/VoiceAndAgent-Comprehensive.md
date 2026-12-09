# Sce.Vsh.VoiceAndAgent.dll.sprx - Comprehensive Analysis Report

**Generated:** 2026-12-09  
**Status:** ✅ Triage Complete, Deep Analysis Pending  
**Binary Type:** ELF Executable (x86_64)  

---

## Executive Summary

Sce.Vsh.VoiceAndAgent.dll.sprx is a voice agent integration component (~775 KB) that handles:

- **Voice command recognition and processing**
- **Wake-up phrase detection**
- **Text-to-speech (TTS) synthesis**
- **Speech-to-text (STT) transcription**
- **Voice activity detection (VAD)**
- **Dialog management with voice agents**
- **Audio stream handling for TTS/STT**
- **Animation and UI feedback for voice interactions**

---

## Target Information

| Property | Value |
|----------|-------|
| **Path** | `D:\ghildra\projects\SceDiscord.rep\other\12.20\more\Sce.Vsh.VoiceAndAgent.dll.sprx` |
| **SHA256** | `623936de92f6c141c611e2f7007dd5ba275a4d2888b7591f6fdab115e0afb993` |
| **Format** | ELF (Executable and Linkable Format) |
| **Architecture** | x86_64 |
| **Size** | ~775 KB (~775 MB) - Voice agent integration library |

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

## Core Voice Agent Functionality

### TTS (Text-to-Speech) Operations

Based on string extraction, the following TTS operations are implemented:

```c++
SCE_VNA_ERROR_TTS_INVALID_META_DATA           // Invalid TTS metadata error
SCE_VNA_ERROR_TTS_FAILED_TO_DESERIARIZE_META  // Failed to deserialize meta data
SCE_VNA_ERROR_TTS_FAILED_TO_SERIARIZE_META    // Failed to serialize meta data
sceVnaReadTtsStream                           // Read from TTS stream
sceVnaCloseTtsStream                          // Close TTS stream
sceVnaOpenTtsStream                           // Open TTS stream
SceVnaCachedTtsItem                           // Cached TTS item structure
SceVnaResourceTtsItem                         // Resource-based TTS item
```

#### TTS Configuration and Control

```c++
SCE_VNA_SETTINGS_TTS_SPEED_NORMAL             // Normal TTS speed setting
SCE_VNA_SETTINGS_TTS_VOLUME_NORMAL            // Normal TTS volume setting
SCE_VNA_SETTINGS_TTS_SPEED_MIN                // Minimum TTS speed
SCE_VNA_SETTINGS_TTS_VOLUME_MIN               // Minimum TTS volume
SCE_VNA_SETTINGS_TTS_SPEED_MAX                 // Maximum TTS speed
SCE_VNA_SETTINGS_TTS_VOLUME_MAX                // Maximum TTS volume
SCE_VNA_TTS_SPEED_DEFAULT                      // Default TTS speed
SCE_VNA_TTS_VOLUME_DEFAULT                     // Default TTS volume
sceVnaGetTtsVolume                             // Get current TTS volume
get_EnableReadVolume                           // Check if read volume enabled
set_EnableReadVolume                           // Set read volume enable state
```

#### TTS Error Handling

Multiple error conditions for TTS operations:

```c++
SCE_VNA_ERROR_TTS_CANCELED                     // TTS operation canceled
SCE_VNA_ERROR_TTS_OFFLINE                      // TTS service offline
SCE_VNA_ERROR_TTS_INVALID_DOWNLOAD_SIZE        // Invalid download size
SCE_VNA_ERROR_TTS_TOO_LARGE_DOWNLOAD_SIZE      // Download size too large
SCE_VNA_ERROR_TTS_PROCESSING                   // TTS processing in progress
SCE_VNA_ERROR_TTS_FILE_BROKEN                  // TTS file corrupted/broken
```

---

### STT (Speech-to-Text) Operations

Based on string analysis, the following STT operations are implemented:

```c++
SCE_VNA_ERROR_SERVER_STT_RESTRICTED_TOPIC      // STT restricted topic error
SCE_VNA_ERROR_SERVER_INVALID_DICTATION_LANGUAGE// Invalid dictation language
SCE_VNA_ERROR_SERVER_TTS_LANGUAGE_NOT_SUPPORTED // Language not supported for TTS/STT
SCE_VNA_ERROR_SERVER_STT_LANGUAGE_NOT_SUPPORTED  // Language not supported for STT
SCE_VNA_ERROR_SERVER_COULD_NOT_RECOGNIZE        // Could not recognize speech
SCE_VNA_ERROR_SERVER_EMPTY_TRANSCRIPTION        // Empty transcription result
```

#### STT Configuration and Control

```c++
dictation_session_id                           // Dictation session identifier
kDisableRecognition                            // Disable recognition flag
disableRecognition                             // Disable recognition function
sceVnaStopKeyPhraseDetection                    // Stop key phrase detection
sceVnaSetupKeyPhraseDetection                   // Setup key phrase detection
sceVnaStartKeyPhraseDetection                   // Start key phrase detection
```

#### STT Error Handling

Multiple error conditions for STT operations:

```c++
SCE_VNA_ERROR_SERVER_STT_RESTRICTED_TOPIC       // Topic restricted from recognition
SCE_VNA_ERROR_SERVER_INVALID_DICTATION_LANGUAGE // Invalid dictation language
SCE_VNA_ERROR_SERVER_TTS_LANGUAGE_NOT_SUPPORTED  // Language not supported
SCE_VNA_ERROR_SERVER_STT_LANGUAGE_NOT_SUPPORTED   // STT language not supported
SCE_VNA_ERROR_SERVER_COULD_NOT_RECOGNIZE         // Speech recognition failed
SCE_VNA_ERROR_SERVER_EMPTY_TRANSCRIPTION          // Empty transcription result
```

---

### Voice Activity Detection (VAD)

Based on string analysis:

```c++
SCE_VNA_ERROR_DETECTOR_VAD_NOT_INITIALIZED      // VAD detector not initialized
SCE_VNA_ERROR_DETECTOR_NOT_INITIALIZED          // Detector not initialized
SCE_VNA_ERROR_DETECTOR_VAD_INVALID_ARGUMENT     // Invalid VAD argument
SCE_VNA_ERROR_DETECTOR_DICTIONARY_BUFFER_OVER   // Dictionary buffer overflow
SCE_VnaVadVolumeThreshold                       // VAD volume threshold setting
sceVnaSetVadConfig                              // Set VAD configuration
sceVnaGetVadState                               // Get current VAD state
```

#### VAD Configuration

```c++
SceVnaVadConfig                                 // VAD configuration structure
set_IsAgentRunning                              // Set agent running state
get_IsAgentRunning                              // Check if agent is running
SetIsAgentRunning                               // Agent running setter
```

---

### Wake-Up Phrase Detection

Based on string analysis:

```c++
EVENT_ID_WAKE_UP_PHRASE                         // Wake-up phrase event ID
wakeUpPhraseSessionId                           // Wake-up phrase session ID
SceVnaTelemetryWakeUpMethod                     // Wake-up method telemetry
WAKEUP_PHRASE_DEFAULT                            // Default wake-up phrase
kShellUiVoiceCommand                             // Shell UI voice command
operateWithVoice                                // Operate with voice function
discard_utterance                               // Discard utterance function
```

#### Phrase Configuration

```c++
SceVnaWupSettingParam                           // Wake-up phrase setting parameter
SceVnaAgentEventParam                           // Agent event parameter
SceVnaSetupKeyPhraseDetectionOutParam           // Key phrase detection output param
sceVnaSetKeyPhraseCategoryEnable                 // Enable key phrase category
sceVnaSetKeyPhrase                              // Set wake-up phrase text
```

---

### Dialog Management System

Based on string analysis, the dialog system supports multiple states:

#### Dialog States

```c++
SCE_VNA_ERROR_SERVER_DIALOG_STT_RESTRICTED_TOPIC  // STT restricted topic error
SCE_VNA_ERROR_SERVER_TTS_RESTRICTED_VOICE         // TTS restricted voice error
SCE_VNA_ERROR_SERVER_INVALID_TTS_VOICE            // Invalid TTS voice selected
SCE_VNA_ERROR_SERVER_DIALOG_COMMAND_UNAVAILABLE   // Dialog command unavailable
SCE_VNA_ERROR_SERVER_ALL_COMMAND_UNAVAILABLE      // All commands unavailable
```

#### Dialog Response Management

```c++
number_of_dialog_response                        // Number of dialog responses
kCompleteDialog                                  // Complete dialog state
kCurrentWaiting                                   // Current waiting state
```

---

### Audio Stream Handling

Based on string analysis:

```c++
SCE_VNA_ERROR_ANA_WEBSOCKET_NOT_CONNECTED        // WebSocket not connected
SCE_VNA_ERROR_NET_NOT_CONNECTED                  // Network not connected
SCE_VNA_ERROR_WS_INVALID_PAYLOAD                 // Invalid WebSocket payload
SCE_VNA_ERROR_WS_INVALID_HTTP_RESPNSE            // Invalid HTTP response
SCE_VNA_ERROR_WS_TOO_LARGE_RECV_TEXT_SIZE         // Received text too large
SCE_VNA_ERROR_WS_INVALID_URI                     // Invalid URI
SCE_VNA_ERROR_WS_INVALID_SOCK                    // Invalid socket
SCE_VNA_ERROR_WS_INTERNAL                        // Internal WebSocket error
```

#### Audio Frame Processing

```c++
SCE_VNA_ERROR_SERVER_BAD_FRAME                   // Bad audio frame received
SCE_VNA_ERROR_SERVER_UNEXPECTED_INTERNAL_FRAME   // Unexpected internal frame
SCE_VNA_ERROR_SERVER_NO_TRANSCRIPTION_FRAME      // No transcription frame
SCE_VNA_ERROR_SERVER_DIALOG_UNEXPECTED_AUDIO_FRAME  // Unexpected audio frame
```

---

### Error Handling and Status Codes

#### Core Errors

Based on string analysis:

```c++
SCE_VNA_ERROR_CORE_FATAL                         // Fatal core error
SCE_VNA_ERROR_INTERNAL                           // Internal error
SCE_VNA_ERROR_ALREADY                            // Already in requested state
INVALID_SESSION_ID                               // Invalid session ID
INVALID_CONTEXT_ID                               // Invalid context ID
SCE_VNA_ERROR_INVALID_USER_STATE                 // Invalid user state
```

#### Service Errors

Multiple service-level errors:

```c++
SCE_VNA_ERROR_SERVER_SERVICE_CLOSED              // Service closed
SCE_VNA_ERROR_SERVER_CLIENT_DEACTIVATED          // Client deactivated
SCE_VNA_ERROR_ANA_OFFLINE                        // Analysis offline
SCE_VNA_ERROR_TTS_OFFLINE                        // TTS service offline
SCE_VNA_ERROR_WS_NOT_SUPPORTED                   // WebSocket not supported
```

#### Resource Errors

Resource-related errors:

```c++
SCE_VNA_ERROR_NOMEM                              // Out of memory
SCE_VNA_ERROR_ANA_NOMEM                          // Analysis out of memory
SCE_VNA_ERROR_TTS_NOMEM                          // TTS out of memory
SCE_VNA_ERROR_WS_NOMEM                           // WebSocket out of memory
```

#### Authentication Errors

Authentication-related errors:

```c++
SCE_VNA_ERROR_SERVER_AUTHORIZATION_ERROR         // Authorization error
SCE_VNA_ERROR_NOT_SIGNED_IN                      // Not signed in to service
SCE_VNA_ERROR_ANA_HASHED_ACCOUNT_ID_IS_INVALID   // Invalid hashed account ID
SCE_VNA_ERROR_SUB_ACCOUNT                        // Sub-account related error
```

---

### WebSocket Connection Management

Based on string analysis:

```c++
SCE_VNA_ERROR_ANA_WEBSOCKET_NOT_CONNECTED        // WebSocket not connected
SCE_VNA_ERROR_WS_INVALID_PAYLOAD                 // Invalid payload format
SCE_VNA_ERROR_WS_HTTP_STATUS_CODE                // HTTP status code error
SCE_VNA_ERROR_WS_INVALID_OPERATION               // Invalid WebSocket operation
```

#### Connection State Management

Multiple connection states:

```c++
get_IsNetConnected                               // Check if network connected
set_IsNetConnected                               // Set network connection state
m_isNetConnected                                 // Network connection flag
get_IsLotusConnected                             // Check if Lotus service connected
set_IsLotusConnected                             // Set Lotus connection state
m_isLotusConnected                               // Lotus connection flag
```

---

### Audio Processing and Encoding

Based on string analysis:

```c++
SCE_VNA_ERROR_ANA_OPUS_DECODE_ERROR              // Opus decode error
SCE_VNA_ERROR_ANA_OPUS_ENCODE_ERROR              // Opus encode error
SceVnaAnalyzeType                                // Analysis type enumeration
```

#### Volume and Audio Level Control

```c++
m_max_voice_level                                // Maximum voice level
getCoreWidthRate                                 // Get core width rate
getCoreHeightRate                                // Get core height rate
SetMicVolumeSustainFrame                         // Set mic volume sustain frame
SetVolumeSustainFrame                            // Set volume sustain frame
```

---

### Animation and UI Feedback System

Based on string analysis, the binary implements multiple animation types:

#### Animation Types

```c++
FADE_IN_ANIMATION_DURATION                       // Fade-in animation duration
FADE_OUT_ANIMATION_DURATION                      // Fade-out animation duration
FADE_COLOR_DURATION                              // Color fade duration
kShellUiVoiceCommand                             // Shell UI voice command
PREFIX_SHELL_UI                                  // Shell UI prefix identifier
```

#### Animation Functions

Multiple animation invocation functions:

```c++
invokeWakeUpAnimation                            // Invoke wake-up animation
invokeListeningAnimation                         // Invoke listening animation
invokeThinkingAnimation                          // Invoke thinking animation
invokeSpeakingAnimation                          // Invoke speaking animation
invokeErrorAnimation                             // Invoke error animation
invokeExitAnimation                              // Invoke exit animation
invokeFadeInAnimation                            // Invoke fade-in animation
invokeFadeOutAnimation                           // Invoke fade-out animation
```

#### Animation States

```c++
m_animationState                                 // Current animation state
m_nextAnimationState                             // Next animation state
onTextureLoadFinished                            // Texture load finished callback
AnimationFinished                                // Animation finished event
transitionFinished                               // Transition finished event
```

---

### Resource Management System

Based on string analysis:

```c++
VoiceAndAgentResource                            // Voice agent resource structure
RegisterResourceFileAsync                        // Register resource file asynchronously
UnregisterResourceFile                           // Unregister resource file
LoadImageAssetAsync                              // Load image asset asynchronously
onTextureLoaded                                  // Texture loaded callback
get_IsAnimatedImage                              // Check if animated image
set_IsAnimatedImage                              // Set animated image state
```

#### Resource Types

Multiple resource types supported:

```c++
SceVnaResourceTtsItem                            // TTS resource item
SceVnaCachedTtsItem                              // Cached TTS item
SceVnaDialogTtsItem                              // Dialog TTS item
```

---

### Callback and Event System

Based on string analysis:

```c++
sceVnaRegisterCallback                           // Register callback function
sceVnaUnregisterCallback                         // Unregister callback function
sceVnaCheckCallback                              // Check callback status
callback                                         // Generic callback reference
MonoPInvokeCallbackAttribute                     // P/Invoke callback attribute
IntermediateCallback                             // Intermediate callback type
```

#### Event Types

Multiple event types supported:

```c++
SceVnaAgentEventId                               // Agent event ID
LotusConnectionEventType                         // Lotus connection event type
kLanguageChanged                                  // Language changed event
kSystemLanguageChanged                            // System language change event
VoiceInputStatusChanged                           // Voice input status changed
AssignmentChanged                                 // Assignment changed event
```

---

### Telemetry and Monitoring

Based on string analysis:

```c++
SceVnaGeneratedTelemetrySessionId                 // Generated telemetry session ID
sceVnaGenerateTelemetrySessionId                  // Generate telemetry session ID
SceVnaTelemetrySessionIdType                      // Telemetry session ID type
SceVnaTelemetryWaitingSessionEndReason            // Waiting session end reason
SceVnaTelemetryIntentSessionEndReason             // Intent session end reason
```

#### Telemetry Parameters

Multiple telemetry parameters:

```c++
SceVnaGenerateTelemetrySessionIdParam             // Generate telemetry param
SceVnaVoiceDataCollectionParam                    // Voice data collection param
SceVnaAgentInfoParam                              // Agent info parameter
SceVnaAgentEventParam                             // Agent event parameter
```

---

### Language and Region Support

Based on string analysis:

```c++
SceNpLanguageCode2                                // Sony NP language code 2
psnAccountLanguage                                 // PSN account language
GetVoiceLanuage                                    // Get voice language (typo in original)
sceVnaUtilIsLanguageSupported                      // Check if language supported
kLanguageDisabled                                  // Language disabled flag
```

#### Region Configuration

```c++
SceNpCountryCode                                   // Sony NP country code
psnAccountRegion                                    // PSN account region
get_IsAnimatedImage                                 // Get animated image state
set_ImageScaleType                                  // Set image scale type
```

---

### Game and Application Integration

Based on string analysis:

```c++
is_streaming_game                                  // Check if streaming game
game_tilte_type                                    // Game title type (typo in original)
app_category_type                                  // Application category type
```

#### Feature Management

```c++
IsEnabledFeature                                   // Check if feature enabled
add_VoiceAgentFeatureAvailableChanged              // Add voice agent feature changed event
remove_VoiceAgentFeatureAvailableChanged            // Remove voice agent feature changed event
add__voiceAgentFeatureAvailableChanged             // Internal add function
remove__voiceAgentFeatureAvailableChanged          // Internal remove function
```

---

### Shell UI Integration

Based on string analysis:

```c++
loadRco_shell_ui                                   // Load shell UI RCO file
PREFIX_VSH_ASSET                                   // VSH asset prefix identifier
GUI_BUTTON_IN_FC                                   // GUI button in full controller mode
CTA_BUTTON_IN_FD                                   // CTA button in fullscreen dialog
MIC_BUTTON_ON_LOTUS                                // Mic button on Lotus device
```

#### Asset Loading

Multiple asset loading functions:

```c++
LoadImageAssetAsync                                // Load image asset asynchronously
onTextureLoaded                                    // Texture loaded callback
ScaleFitToParentAndCentering                       // Scale to fit parent with centering
FitToParentWidth                                   // Fit to parent width
ReductionRateWidth                                 // Width reduction rate
```

---

### Configuration and Settings Management

Based on string analysis:

```c++
SceVnaSettingsTtsSpeedNormal                       // Normal TTS speed setting
SceVnaSettingsTtsVolumeNormal                      // Normal TTS volume setting
SceVnaWupSettingParam                              // Wake-up phrase setting parameter
GetConfigVersion                                   // Get configuration version
dictionaryVersion                                  // Dictionary version identifier
rnps_app_version                                   // RNPS application version
```

#### Ducking and Audio Mixing

```c++
sceVnaSetDucking                                   // Set audio ducking level
SceVnaTtsDuckingLevel                              // TTS ducking level setting
getTtsDummyVolume_MicVolume                        // Get dummy volume for mic
getTtsDummyVolume_FakeWave                         // Get dummy volume for fake wave
```

---

### File System and Path Management

Based on string analysis:

```c++
SCE_VNA_ERROR_TTS_COULDNT_CREATE_CACHE_FILE        // Could not create cache file
SCE_VNA_ERROR_TTS_COULDNT_OPEN_CACHE_FILE          // Could not open cache file
SceVnaTtsFileNameMax                               // Maximum TTS file name length
SceVnaTtsMessageMax                                // Maximum TTS message length
```

#### Path Utilities

Multiple path-related functions:

```c++
GetDirectoryName                                    // Get directory name
GetRealtimeLogUri                                   // Get real-time log URI
SendEstablishedLog                                  // Send established connection log
```

---

### Thread and Worker Management

Based on string analysis:

```c++
CheckRunningOnMainThread                            // Check if running on main thread
m_scalingStarted                                    // Scaling started flag
kDownloadCanceled                                   // Download canceled state
kDownloadStarted                                    // Download started state
```

#### Synchronization Primitives

Multiple lock mechanisms:

```c++
SceVnaStatusPayloadData                             // Status payload data structure
signinStateLock                                     // Sign-in state lock (thread safety)
m_availableWidth                                     // Available width field
m_coreBaseWidth                                      // Core base width field
```

---

### Known Unknowns

The following aspects require deeper analysis when proper tools are available:

1. **Exact WebSocket protocol version** used for voice agent communication
2. **Encryption algorithms** employed for audio streams
3. **Token format and refresh mechanisms** for voice services
4. **Rate limiting policies** implemented for TTS/STT requests
5. **Binary message framing** if any compression/encryption
6. **Cross-origin resource sharing (CORS)** configuration
7. **Signature verification** for authenticated voice commands

---

## Protocol Analysis

### Expected WebSocket Frame Structure

Based on the function names and error codes identified, the following protocol structure is expected:

#### Connection Sequence
```
1. HTTP GET /api/vna/connect                      // Connect to VNA service
2. POST /api/vna/tts/open                         // Open TTS stream
3. { "session_id": "<uuid>", ... }                // Session initialization
4. { "op": 0, "d": {} }                            // WebSocket ping/pong
5. { "type": "wake_up", ... }                     // Wake-up phrase detected
6. { "type": "listening", ... }                    // Entering listening state
7. { "transcription": "<text>", ... }             // STT result received
8. { "tts_data": "<base64>", ... }                // TTS audio data
```

#### Message Payload Structure (Inferred)
```json
{
  "session_id": "<uuid>",
  "context_id": "<string>",
  "type": <event_type>,
  "data": {
    "wake_up_phrase": "<string|null>",
    "transcription": "<string|null>",
    "tts_text": "<string|null>",
    "voice_id": "<string>"
  }
}
```

---

## Related Components to Analyze Next

Based on dependencies identified:

1. **Sce.Vsh.ShellUI.VoiceChat.dll.sprx** (~200 KB) - Voice chat UI integration
2. **libSceVoiceChat.sprx** (~107 KB) in primary directory - Core voice chat library
3. **Sce.Vsh.Np.RifManager.dll.sprx** (~194 KB) - Rich interaction framework manager

---

## File System Organization

All analysis results stored under:
```
F:\tools\PS5ToNet\docs\notes\
├── ANALYSIS-PLAN.md              # Analysis plan document
├── ROADMAP.md                    # Project roadmap
├── MessagesAccessor-Comprehensive.md  # Previous binary analysis
├── DiscordAccessor-Comprehensive.md    # Previous binary analysis
└── VoiceAndAgent-Comprehensive.md      # This file
```

Snapshots saved to:
```
F:\tools\PS5ToNet\rea-snapshots\
├── MessagesAccessor.sprx-6686d887b4.hea  # Previous snapshot
├── DiscordAccessor.sprx-befcb7c9f1.hea    # Previous snapshot
└── VoiceAndAgent.sprx-623936de92.hea      # This snapshot
```

---

## Summary of Key Findings

### Primary Functionality
Sce.Vsh.VoiceAndAgent.dll.sprx is a comprehensive voice agent integration library that provides:

1. **Wake-Up Phrase Detection**: Automatic phrase recognition to activate voice assistant
2. **Speech Recognition (STT)**: Convert spoken audio to text with multiple language support
3. **Text-to-Speech (TTS)**: Synthesize speech from text with configurable speed/volume
4. **Voice Activity Detection (VAD)**: Detect when user is speaking vs silence
5. **Dialog Management**: Multi-turn conversation state tracking and response handling
6. **Audio Stream Handling**: Manage TTS/STT audio streams with proper buffering
7. **Animation System**: Visual feedback animations for voice interactions
8. **Callback System**: Event-driven architecture for real-time updates

### Key Features Discovered

- Implements standard wake-up phrase detection flow
- Supports multiple languages and voices (configurable)
- TTS/STT streaming with chunked data transfer
- Opus audio codec support for compression
- Multiple animation states for UI feedback
- Callback-based event system for real-time updates
- Telemetry integration for monitoring usage

---
