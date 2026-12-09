# libSceVoiceQoS.sprx - Analysis Documentation

## Binary Information
- **File**: `libSceVoiceQoS.sprx`
- **Path**: `D:\ghildra\projects\SceDiscord.rep\other\12.20\libSceVoiceQoS.sprx`
- **SHA256**: `d9d78dc06438d0299e39a75f428fc9f2075e7e705a4826fd149bb099ddb615f9`
- **Type**: PS5 Kernel Module (.sprx)

## Overview
libSceVoiceQoS.sprx handles Quality of Service (QoS) management for voice communications on PlayStation 5. This library is responsible for:
- Network traffic prioritization for voice packets
- Bandwidth allocation and throttling
- Latency monitoring and adaptation
- Packet loss detection and recovery coordination

## Key Functionality Areas

### 1. Traffic Prioritization
Expected capabilities:
- DSCP marking for voice packets (EF/CS1 priority)
- VLAN tagging for network isolation
- QoS policy enforcement at network interface level
- Real-time bandwidth monitoring

### 2. Adaptive Bitrate Control
Likely implements:
- Dynamic bitrate adjustment based on network conditions
- Congestion avoidance algorithms
- Jitter buffer sizing adaptation
- Packet loss rate estimation

### 3. Network Health Monitoring
Expected features:
- RTT (Round Trip Time) measurement
- Packet loss percentage tracking
- Throughput monitoring
- Connection quality scoring

## Expected API Functions (Hypothetical)
```cpp
// QoS initialization
int voice_qos_init(const QoSConfig* config);
void voice_qos_shutdown();

// Traffic management
int voice_qos_register_flow(FlowId flowId, const FlowSpec* spec);
void voice_qos_unregister_flow(FlowId flowId);

// Quality reporting  
VoiceQualityReport voice_qos_get_quality_report(PartyId partyId);
bool voice_qos_is_degraded(PartyId partyId);

// Adaptive control
int voice_qos_adjust_bitrate(PartyId partyId, int targetBitrate);
void voice_qos_enable_adaptive_mode(bool enabled);
```

## Data Structures (Hypothetical)

### QoSConfig
```c++
typedef struct {
    uint32_t minBandwidthKbps;     // Minimum guaranteed bandwidth
    uint32_t maxBandwidthKbps;     // Maximum allowed bandwidth
    float targetLatencyMs;         // Target latency (e.g., 150ms)
    float maxPacketLossPercent;    // Acceptable loss threshold
    int priorityClass;             // DSCP priority class
} QoSConfig;

typedef struct {
    PartyId partyId;               // Associated party
    UserId localUserId;            // Local user ID
    uint32_t currentBitrateKbps;  // Current bitrate
    float rttMs;                   // Measured RTT
    float packetLossPercent;       // Packet loss rate
    int consecutiveLostPackets;    // Consecutive losses
} VoiceQualityMetrics;
```

## Implementation Notes for Server Emulation

### Critical Components to Recreate

#### 1. Network Quality Monitor Service
```python
class NetworkQualityMonitor:
    def __init__(self):
        self.metrics = {}  # (party_id, user_id) -> QualityMetrics
        
    async def measure_rtt(self, sender_id: str, receiver_id: str) -> float:
        """Measure round-trip time between two users"""
        
        start_time = time.perf_counter()
        
        # Send probe packet
        await self.send_probe(sender_id, receiver_id)
        
        # Wait for response (with timeout)
        try:
            end_time = await asyncio.wait_for(
                self.receive_response(receiver_id), 
                timeout=0.5  # 500ms max wait
            )
            
            rtt_ms = (end_time - start_time) * 1000
            
            return rtt_ms
            
        except asyncio.TimeoutError:
            return float('inf')  # Timeout indicates poor connectivity
    
    async def estimate_packet_loss(self, party_id: str, window_size: int = 100) -> float:
        """Estimate packet loss percentage over a sliding window"""
        
        sent_packets = await self._get_sent_count(party_id)
        received_packets = await self._get_received_count(party_id)
        
        if sent_packets == 0:
            return 0.0
        
        loss_percent = ((sent_packets - received_packets) / sent_packets) * 100
        
        # Smooth the measurement over time
        existing_loss = self.metrics.get((party_id, 'loss'), 0.0)
        smoothed_loss = (existing_loss + loss_percent) / 2
        
        return smoothed_loss
    
    async def adjust_bitrate(self, party_id: str, current_quality: dict) -> int:
        """Adaptively adjust bitrate based on network conditions"""
        
        rtt_ms = current_quality.get('rtt_ms', 0)
        loss_percent = current_quality.get('loss_percent', 0)
        throughput_kbps = current_quality.get('throughput_kbps', 1024)
        
        # Simple adaptive algorithm: reduce bitrate on poor conditions
        if rtt_ms > 300 or loss_percent > 5:
            new_bitrate = max(6, int(current_quality['current_bitrate'] * 0.7))
        elif throughput_kbps < 200:
            new_bitrate = max(6, int(current_quality['current_bitrate'] * 0.8))
        else:
            # Increase bitrate if conditions are good
            new_bitrate = min(510, int(current_quality['current_bitrate'] * 1.1))
        
        return new_bitrate
    
    def get_quality_report(self, party_id: str) -> dict:
        """Generate quality report for a party"""
        
        metrics_list = []
        for (pid, uid), metrics in self.metrics.items():
            if pid == party_id:
                metrics_list.append({
                    'user_id': uid,
                    'rtt_ms': metrics.get('rtt_ms', 0),
                    'loss_percent': metrics.get('loss_percent', 0),
                    'bitrate_kbps': metrics.get('current_bitrate_kbps', 6)
                })
        
        return {
            'party_id': party_id,
            'average_rtt_ms': sum(m['rtt_ms'] for m in metrics_list) / len(metrics_list) if metrics_list else 0,
            'average_loss_percent': sum(m['loss_percent'] for m in metrics_list) / len(metrics_list) if metrics_list else 0,
            'member_count': len(metrics_list),
            'overall_quality': self._calculate_overall_quality(
                metrics_list
            )
        }
    
    def _calculate_overall_quality(self, metrics: list) -> str:
        """Calculate overall quality rating"""
        
        if not metrics:
            return 'unknown'
        
        avg_rtt = sum(m['rtt_ms'] for m in metrics) / len(metrics)
        avg_loss = sum(m['loss_percent'] for m in metrics) / len(metrics)
        
        if avg_rtt < 100 and avg_loss < 1:
            return 'excellent'
        elif avg_rtt < 200 and avg_loss < 3:
            return 'good'
        elif avg_rtt < 400 and avg_loss < 5:
            return 'fair'
        else:
            return 'poor'
```

## Dependencies on Other Libraries

This library likely interfaces with:
1. **libSceVoiceChat.sprx** - Voice data path for QoS marking
2. **libSceNpParty.sprx** - Party membership for routing decisions
3. Network stack APIs (socket options, traffic shaping)

## Testing Requirements

### Unit Tests
1. RTT measurement accuracy verification
2. Packet loss estimation correctness
3. Bitrate adaptation response time
4. Memory usage during extended monitoring

### Integration Tests
1. Multi-party QoS isolation
2. Concurrent bitrate adjustments
3. Network degradation recovery scenarios
4. Memory leak detection under load

## Performance Targets

- **RTT Measurement**: < 50ms measurement overhead
- **Bitrate Adjustment**: < 1 second response time to quality change
- **Memory Usage**: < 5MB for monitoring state per party
- **CPU Overhead**: < 2% on dedicated monitoring thread

---
*Generated during systematic PS5 Discord library analysis*
*Date: 2026-12-09*
