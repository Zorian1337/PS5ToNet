#pragma once

#include "audio_dsp.hpp"
#include "udp_client.hpp"

#include <atomic>
#include <cstdint>
#include <mutex>
#include <span>
#include <thread>
#include <vector>

namespace uv {

class Ps5Audio {
public:
    Ps5Audio(UdpClient& client, int32_t vad_threshold, uint32_t vad_hangover_ms);
    ~Ps5Audio();

    Ps5Audio(const Ps5Audio&) = delete;
    Ps5Audio& operator=(const Ps5Audio&) = delete;

    bool start();
    void stop();
    void push_playback_pcm(std::span<const uint8_t> pcm_data);

private:
    void capture_loop();
    void playback_loop();

    UdpClient& client_;
    int32_t vad_threshold_;
    uint32_t vad_hangover_ms_;
    std::atomic<bool> running_{false};
    std::thread capture_thread_;
    std::thread playback_thread_;

    int32_t audio_in_handle_ = -1;
    int32_t audio_out_handle_ = -1;

    std::mutex rx_mutex_;
    std::vector<uint8_t> rx_queue_;
};

} // namespace uv
