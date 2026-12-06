#include "ps5_audio.hpp"
#include "log.hpp"

#include <chrono>
#include <cstring>

#ifdef __PROSPERO__
extern "C" {
__attribute__((weak)) int32_t sceAudioInOpen(int32_t user_id, int32_t type, int32_t index, uint32_t len, uint32_t freq, uint32_t param);
__attribute__((weak)) int32_t sceAudioInInput(int32_t handle, void* ptr);
__attribute__((weak)) int32_t sceAudioInClose(int32_t handle);
int32_t sceAudioOutOpen(int32_t user_id, int32_t type, int32_t index, uint32_t len, uint32_t freq, uint32_t param);
int32_t sceAudioOutOutput(int32_t handle, const void* ptr);
int32_t sceAudioOutClose(int32_t handle);
}
#endif

namespace uv {

namespace {
constexpr uint32_t kFrameSamples = 256;
constexpr uint32_t kSampleRate = 48000;
} // namespace

Ps5Audio::Ps5Audio(UdpClient& client, int32_t vad_threshold, uint32_t vad_hangover_ms)
    : client_(client)
    , vad_threshold_(vad_threshold)
    , vad_hangover_ms_(vad_hangover_ms) {}

Ps5Audio::~Ps5Audio() {
    stop();
}

bool Ps5Audio::start() {
    if (running_.load()) {
        return true;
    }

#ifdef __PROSPERO__
    audio_in_handle_ = sceAudioInOpen(0, 0, 0, kFrameSamples, kSampleRate, 0);
    if (audio_in_handle_ < 0) {
        log_printf("ERROR: Ps5Audio: sceAudioInOpen failed: 0x%x\n", audio_in_handle_);
        return false;
    }
    audio_out_handle_ = sceAudioOutOpen(0, 0, 0, kFrameSamples, kSampleRate, 0);
    if (audio_out_handle_ < 0) {
        log_printf("ERROR: Ps5Audio: sceAudioOutOpen failed: 0x%x\n", audio_out_handle_);
        sceAudioInClose(audio_in_handle_);
        audio_in_handle_ = -1;
        return false;
    }
#endif

    running_.store(true);
    capture_thread_ = std::thread(&Ps5Audio::capture_loop, this);
    playback_thread_ = std::thread(&Ps5Audio::playback_loop, this);
    log_printf("Ps5Audio: started capture & playback\n");
    return true;
}

void Ps5Audio::stop() {
    running_.store(false);
    if (capture_thread_.joinable()) {
        capture_thread_.join();
    }
    if (playback_thread_.joinable()) {
        playback_thread_.join();
    }
#ifdef __PROSPERO__
    if (audio_in_handle_ >= 0) {
        sceAudioInClose(audio_in_handle_);
        audio_in_handle_ = -1;
    }
    if (audio_out_handle_ >= 0) {
        sceAudioOutClose(audio_out_handle_);
        audio_out_handle_ = -1;
    }
#endif
}

void Ps5Audio::push_playback_pcm(std::span<const uint8_t> pcm_data) {
    std::lock_guard<std::mutex> lock(rx_mutex_);
    if (rx_queue_.size() > kFrameSamples * sizeof(int16_t) * 32) {
        rx_queue_.clear();
    }
    rx_queue_.insert(rx_queue_.end(), pcm_data.begin(), pcm_data.end());
}

void Ps5Audio::capture_loop() {
    std::vector<int16_t> pcm(kFrameSamples, 0);
    (void)vad_threshold_;
    (void)vad_hangover_ms_;
    while (running_.load()) {
#ifdef __PROSPERO__
        if (sceAudioInInput(audio_in_handle_, pcm.data()) == 0) {
            std::span<const uint8_t> bytes(reinterpret_cast<const uint8_t*>(pcm.data()),
                                           pcm.size() * sizeof(int16_t));
            client_.send_voice(bytes);
        }
#else
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
#endif
    }
}

void Ps5Audio::playback_loop() {
    const size_t frame_bytes = kFrameSamples * sizeof(int16_t);
    std::vector<uint8_t> frame(frame_bytes, 0);
    while (running_.load()) {
        bool has_data = false;
        {
            std::lock_guard<std::mutex> lock(rx_mutex_);
            if (rx_queue_.size() >= frame_bytes) {
                std::memcpy(frame.data(), rx_queue_.data(), frame_bytes);
                rx_queue_.erase(rx_queue_.begin(), rx_queue_.begin() + frame_bytes);
                has_data = true;
            }
        }
        if (has_data) {
#ifdef __PROSPERO__
            sceAudioOutOutput(audio_out_handle_, frame.data());
#endif
        } else {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
    }
}

} // namespace uv
