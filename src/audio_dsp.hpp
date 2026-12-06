#pragma once

#include <cstddef>
#include <cstdint>
#include <mutex>
#include <span>
#include <vector>

namespace uv::dsp {

inline constexpr uint32_t kWireSampleRate = 16000u;
inline constexpr uint32_t kPs5OutSampleRate = 48000u;
inline constexpr int32_t kDefaultVadThreshold = 300;
inline constexpr uint32_t kDefaultVadHangoverMs = 300u;
inline constexpr size_t kFadeSamples16k = 80u; // 5 ms at 16 kHz

class VoiceActivityDetector {
public:
    explicit VoiceActivityDetector(int32_t threshold = kDefaultVadThreshold,
                                   uint32_t hangover_ms = kDefaultVadHangoverMs,
                                   uint32_t sample_rate = kWireSampleRate);

    bool process(std::span<const int16_t> samples);
    void reset();
    bool is_active() const { return hangover_remaining_ > 0; }

private:
    int32_t threshold_;
    size_t hangover_samples_;
    size_t hangover_remaining_ = 0;
};

// 5 ms linear fade-in/fade-out on 16 kHz mono playback chunks to eliminate boundary clicks.
void apply_fade_in_out(std::span<int16_t> samples, size_t fade_samples = kFadeSamples16k);

// Downsamples 48 kHz mono S16 PCM to 16 kHz mono S16 PCM (3:1 boxcar decimation).
void downsample_48k_mono_to_16k_mono(std::span<const int16_t> in48k,
                                     std::vector<int16_t>& out16k);

// Upsamples 16 kHz mono S16 PCM to 48 kHz interleaved stereo S16 PCM.
void upsample_16k_mono_to_48k_stereo(std::span<const int16_t> in16k,
                                     std::vector<int16_t>& out48k_stereo,
                                     int16_t& prev_sample);

// Thread-safe ring buffer for S16 stereo frames (2 int16_t samples per frame).
class StereoRingBuffer {
public:
    explicit StereoRingBuffer(size_t capacity_frames = 24000u); // 500 ms @ 48 kHz

    void push_frames(std::span<const int16_t> interleaved_stereo);
    size_t pop_frames_or_silence(std::span<int16_t> out_interleaved_stereo);
    size_t available_frames() const;
    void clear();

private:
    mutable std::mutex mtx_;
    std::vector<int16_t> buf_;
    size_t cap_frames_;
    size_t read_idx_ = 0;
    size_t write_idx_ = 0;
    size_t count_frames_ = 0;
};

} // namespace uv::dsp
