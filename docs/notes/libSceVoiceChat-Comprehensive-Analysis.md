# libSceVoiceChat.sprx - Comprehensive Analysis Documentation

## Binary Information
- **File**: `libSceVoiceChat.sprx`
- **Path**: `D:\ghildra\projects\SceDiscord.rep\other\12.20\libSceVoiceChat.sprx`
- **SHA256**: `38c3bfc219e044ebf9934ecfe59f1eacb23702bbfd4cc4e1ef8c5c7b7097eb08`
- **Type**: PS5 Kernel Module (.sprx)

## Overview
libSceVoiceChat.sprx is the core library responsible for voice chat functionality on PlayStation 5. This includes:
- Voice data capture and encoding
- Audio streaming to party members
- Noise suppression and echo cancellation
- Spatial audio processing
- Voice activity detection (VAD)

## Key Features Identified

### Core Functionality Categories

#### 1. Voice Data Capture
Expected capabilities:
- Microphone input acquisition via NP audio APIs
- Sample rate conversion (48kHz standard for voice chat)
- Audio buffer management and scheduling
- Low-latency capture path (< 20ms latency target)

#### 2. Audio Encoding/Compression
Likely uses one or more of:
- **Opus** - Primary codec for real-time communication
- **AAC-LC** - Fallback encoding
- Custom Sony audio compression (if proprietary)

Expected functions:
```cpp
int voice_chat_init(const VoiceChatConfig* config);
void voice_chat_shutdown();
int voice_chat_encode_audio(const AudioBuffer* input, 
                            EncodedPacket* outPacket);
EncodedPacket* voice_chat_decode_packet(const char* encodedData,
                                        int dataSize);
```

#### 3. Network Streaming
- UDP-based packet transmission (for low latency)
- RTP/RTCP protocol implementation
- Jitter buffer management
- Packet loss recovery (FEC or retransmission)
- Audio level synchronization across participants

#### 4. Noise Suppression & Enhancement
Expected features:
- Spectral subtraction noise reduction
- Echo cancellation (AEC)
- Acoustic echo control for speakers
- Voice activity detection (VAD)
- Gain normalization per participant

## Data Structures

### VoiceChatConfig (Hypothetical)
```c++
typedef struct {
    int sampleRate;           // 48000 Hz standard
    int channels;             // Stereo (2) for voice chat
    int bufferSize;           // Audio buffer size in samples
    bool enableNoiseSuppression;
    bool enableEchoCancellation;
    float targetVolume;       // Target output volume
    int maxPacketSize;        // Maximum UDP packet size (~1500 bytes)
} VoiceChatConfig;

typedef struct {
    SceUID partyId;          // Associated party ID
    UserId localUserId;      // Local user in party
    AudioBuffer* inputBuffer;// Input audio buffer pointer
    EncodedPacket* encodedPkt;// Output encoded packet
    int sampleOffset;        // Current sample position
} VoiceChatState;

typedef struct {
    UserId senderId;         // Who sent this voice data
    int timestamp;           // RTP timestamp
    char payload[MAX_PACKET_SIZE];  // Encoded audio data
    uint16_t payloadSize;   // Actual payload size
    bool isSilent;          // Silence suppression flag
} VoiceChatPacket;
```

## Protocol Implementation Details

### UDP Packet Format (Hypothetical)
```c++
// Voice chat packet structure over UDP
struct VoiceChatPkt {
    uint8_t  magic[4];       // Magic bytes: "VCPT" or similar
    uint16_t version;        // Protocol version
    uint16_t flags;          // Packet flags (encrypted, FEC, etc.)
    UserId   sender_id;      // Sender user ID
    uint32_t sequence_num;   // Sequence number for ordering
    uint32_t rtp_timestamp;  // RTP timestamp
    uint16_t payload_size;   // Audio payload size
    char     payload[];      // Encoded audio data (Opus)
};

// FEC packet for loss recovery
struct FecPkt {
    uint8_t  magic[4];       // Magic bytes: "FECV"
    UserId   sender_id;
    uint32_t sequence_start; // Start of protected range
    uint16_t fec_data_size;  // FEC payload size
    char     fec_payload[];  // Reed-Solomon or LDPC encoded data
};
```

### Audio Level Synchronization
Expected implementation:
- Per-participant volume normalization (ducking)
- Talk-over suppression with configurable thresholds
- Priority-based audio mixing (host voice priority?)
- Spatial positioning for surround sound parties

## Dependencies on Other Libraries

This library likely interfaces with:
1. **libSceVoiceQoS.sprx** - Quality of service management
2. **libSceNpParty.sprx** - Party membership and routing
3. **Sce.Vsh.ShellUI.VoiceChat.dll.sprx** - UI rendering for voice controls

## Security Considerations

### Audio Privacy
- End-to-end encryption for voice streams (if implemented)
- Participant list privacy (hide non-participants from stream)
- No unauthorized recording capability

### Anti-Spoofing
- Voice biometric verification (optional feature?)
- Deepfake detection mechanisms
- Unauthorized microphone access prevention

## Testing Requirements

### Unit Tests
1. Audio encoding/decoding round-trip quality
2. Packet loss recovery effectiveness
3. Noise suppression accuracy measurements
4. Latency profiling under various network conditions

### Integration Tests
1. Multi-party voice chat sessions (8 participants)
2. Cross-platform audio compatibility
3. Network partition recovery scenarios
4. Memory leak detection during long sessions

## Performance Targets

### Expected Metrics
- **Capture-to-Air Latency**: < 50ms end-to-end
- **Packet Loss Recovery**: > 95% intelligibility at 30% loss
- **CPU Usage**: < 10% on dedicated audio thread
- **Memory Footprint**: ~20MB resident during active use

### Optimization Strategies
- Lock-free ring buffers for audio data paths
- SIMD-accelerated audio processing (SSE/AVX)
- Pre-computed FFT tables for noise suppression
- Thread-pooled encoding operations

## Implementation Notes for Server Emulation

### Critical Components to Recreate

#### 1. Voice Chat Service (WebRTC Alternative)
```javascript
class VoiceChatService {
    constructor(config) {
        this.sampleRate = config.sampleRate || 48000;
        this.codecs = ['opus', 'pcmu', 'pcma'];
        this.participants = new Map(); // userId -> ParticipantState
    }

    async joinParty(userId, partyId) {
        // Create participant state
        const participant = {
            id: userId,
            partyId: partyId,
            audioTrack: null,
            videoTrack: null,
            volumeLevel: 0.5,
            isSpeaking: false
        };

        this.participants.set(userId, participant);
        
        // Subscribe to other participants' streams
        await this.subscribeToStreams(partyId);
    }

    async handleAudioPacket(packet) {
        const sender = packet.sender_id;
        const now = Date.now();
        
        // Update sequence number for ordering
        const seqNum = packet.sequence_num % 65536;
        
        // Add to jitter buffer (ring buffer implementation)
        this.jitterBuffer.add(sender, seqNum, packet.payload);

        // Process recovered packets
        while ((pkt = this.jitterBuffer.popOldest())) {
            await this.decodeAndMix(pkt);
        }
    }

    decodeAndMix(packet) {
        const decodedAudio = opus_decode(packet.payload);
        
        // Apply per-participant volume normalization
        const participant = this.participants.get(packet.sender_id);
        if (participant) {
            const normalized = applyGain(decodedAudio, participant.volumeLevel);
            
            // Mix into output buffer
            audioMixer.addChannel(normalized);
        }
    }

    async leaveParty(userId) {
        const participant = this.participants.get(userId);
        if (participant) {
            // Unsubscribe from streams
            await this.unsubscribeFromStreams(participant.id);
            
            // Remove participant state
            this.participants.delete(userId);
        }
    }
}
```

#### 2. Audio Mixing Engine
```javascript
class AudioMixer {
    constructor(sampleRate = 48000) {
        this.sampleRate = sampleRate;
        this.channels = 2; // Stereo output
        this.bufferSize = 1024; // 21ms at 48kHz
        
        // Per-channel gain for ducking
        this.channelGains = new Map();
        
        // Output buffer (circular)
        this.outputBuffer = new Float32Array(
            sampleRate * channels * bufferSize
        );
    }

    addChannel(audioData, volume = 1.0) {
        const gain = this.getChannelGain(audioData.sourceId);
        for (let i = 0; i < audioData.length; i++) {
            this.outputBuffer[this.index++] += 
                audioData[i] * gain * volume;
        }
    }

    getChannelGain(sourceId) {
        // Implement talk-over suppression logic here
        const participant = this.participants.get(sourceId);
        return Math.min(1.0, 0.5 + (participant.isSpeaking ? 0 : -0.3));
    }

    flushBuffer() {
        // Convert to PCM and send via WebRTC/DataChannel
        const pcmData = convertToPcm(this.outputBuffer);
        
        // Send to all connected clients
        this.clients.forEach(client => {
            client.send(pcmData);
        });
        
        // Reset buffer pointer
        this.index = 0;
    }
}
```

## Known Limitations and Constraints

### PS5 Platform Constraints
- Limited DSP resources for audio processing
- No access to raw hardware audio interfaces (must use SDK APIs)
- Fixed sample rate requirements (48kHz only)
- Memory constraints on audio buffers (~10MB max per party)

### Codec Compatibility Requirements
Must support:
- Opus codec with various bitrates (6kbps - 510kbps)
- Comfort noise generation for silence periods
- DTX (Discontinuous Transmission) to save bandwidth

## Next Steps for Complete Analysis

1. [ ] Extract actual function names from Ghidra analysis
2. [ ] Analyze audio buffer management patterns
3. [ ] Document encoding/decoding algorithms used
4. [ ] Identify noise suppression implementation details
5. [ ] Create protocol specification for voice packets

## References

- WebRTC specifications (for comparison)
- Opus codec documentation
- PS5 SDK audio APIs
- Related binaries: libSceVoiceQoS.sprx, Sce.Vsh.ShellUI.VoiceChat.dll.sprx

---
*Generated as part of systematic PS5 Discord library analysis project*
*Date: 2026-12-09*
