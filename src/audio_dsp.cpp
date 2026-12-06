#include "audio_dsp.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace uv::dsp {

VoiceActivityDetector::VoiceActivityDetector(int32_t threshold,
                                             uint32_t hangover_ms,
                                             uint32_t sample_rate)
    : threshold_(threshold),
      hangover_samples_((static_cast<size_t>(sample_rate) * hangover_ms) / 1000u) {}

bool VoiceActivityDetector::process(std::span<const int16_t> samples) {
    bool triggered = false;
    for (int16_t s : samples) {
        int32_t mag = s < 0 ? -static_cast<int32_t>(s) : static_cast<int32_t>(s);
        if (mag > threshold_) {
            triggered = true;
            break;
        }
    }
    if (triggered) {
        hangover_remaining_ = hangover_samples_;
        return true;
    }
    if (hangover_remaining_ > 0) {
        size_t dec = std::min(hangover_remaining_, samples.size());
        hangover_remaining_ -= dec;
        return true;
    }
    return false;
}

void VoiceActivityDetector::reset() {
    hangover_remaining_ = 0;
}

void apply_fade_in_out(std::span<int16_t> samples, size_t fade_samples) {
    const size_t n = std::min(fade_samples, samples.size() / 2u);
    if (n == 0) return;

    const double denom = static_cast<double>(n);
    for (size_t i = 0; i < n; ++i) {
        double gain = static_cast<double>(i) / denom;
        samples[i] = static_cast<int16_t>(std::lrint(static_cast<double>(samples[i]) * gain));
        size_t tail = samples.size() - 1u - i;
        samples[tail] = static_cast<int16_t>(std::lrint(static_cast<double>(samples[tail]) * gain));
    }
}

void downsample_48k_mono_to_16k_mono(std::span<const int16_t> in48k,
                                     std::vector<int16_t>& out16k) {
    const size_t out_n = in48k.size() / 3u;
    out16k.resize(out_n);
    for (size_t i = 0; i < out_n; ++i) {
        int32_t sum = static_cast<int32_t>(in48k[i * 3u]) +
                      static_cast<int32_t>(in48k[i * 3u + 1u]) +
                      static_cast<int32_t>(in48k[i * 3u + 2u]);
        out16k[i] = static_cast<int16_t>(sum / 3);
    }
}

void upsample_16k_mono_to_48k_stereo(std::span<const int16_t> in16k,
                                     std::vector<int16_t>& out48k_stereo,
                                     int16_t& prev_sample) {
    out48k_stereo.resize(in16k.size() * 3u * 2u);
    size_t w = 0;
    for (size_t i = 0; i < in16k.size(); ++i) {
        int32_t a = static_cast<int32_t>(prev_sample);
        int32_t b = static_cast<int32_t>(in16k[i]);
        int16_t s0 = static_cast<int16_t>((2 * a + b) / 3);
        int16_t s1 = static_cast<int16_t>((a + 2 * b) / 3);
        int16_t s2 = static_cast<int16_t>(b);
        prev_sample = s2;

        out48k_stereo[w++] = s0;
        out48k_stereo[w++] = s0;
        out48k_stereo[w++] = s1;
        out48k_stereo[w++] = s1;
        out48k_stereo[w++] = s2;
        out48k_stereo[w++] = s2;
    }
}

StereoRingBuffer::StereoRingBuffer(size_t capacity_frames)
    : buf_(capacity_frames * 2u, 0),
      cap_frames_(capacity_frames) {}

void StereoRingBuffer::push_frames(std::span<const int16_t> interleaved_stereo) {
    const size_t frames = interleaved_stereo.size() / 2u;
    if (frames == 0 || cap_frames_ == 0) return;

    std::lock_guard<std::mutex> lock(mtx_);
    size_t src_off = 0;
    size_t to_write = frames;
    if (to_write >= cap_frames_) {
        src_off = (to_write - cap_frames_) * 2u;
        to_write = cap_frames_;
        read_idx_ = 0;
        write_idx_ = 0;
        count_frames_ = 0;
    } else if (count_frames_ + to_write > cap_frames_) {
        size_t drop = (count_frames_ + to_write) - cap_frames_;
        read_idx_ = (read_idx_ + drop) % cap_frames_;
        count_frames_ -= drop;
    }

    size_t first = std::min(to_write, cap_frames_ - write_idx_);
    std::memcpy(buf_.data() + write_idx_ * 2u,
                interleaved_stereo.data() + src_off,
                first * 2u * sizeof(int16_t));
    size_t rem = to_write - first;
    if (rem > 0) {
        std::memcpy(buf_.data(),
                    interleaved_stereo.data() + src_off + first * 2u,
                    rem * 2u * sizeof(int16_t));
    }
    write_idx_ = (write_idx_ + to_write) % cap_frames_;
    count_frames_ += to_write;
}

size_t StereoRingBuffer::pop_frames_or_silence(std::span<int16_t> out_interleaved_stereo) {
    const size_t req_frames = out_interleaved_stereo.size() / 2u;
    if (req_frames == 0) return 0;

    std::lock_guard<std::mutex> lock(mtx_);
    const size_t take = std::min(req_frames, count_frames_);
    if (take > 0) {
        size_t first = std::min(take, cap_frames_ - read_idx_);
        std::memcpy(out_interleaved_stereo.data(),
                    buf_.data() + read_idx_ * 2u,
                    first * 2u * sizeof(int16_t));
        size_t rem = take - first;
        if (rem > 0) {
            std::memcpy(out_interleaved_stereo.data() + first * 2u,
                        buf_.data(),
                        rem * 2u * sizeof(int16_t));
        }
        read_idx_ = (read_idx_ + take) % cap_frames_;
        count_frames_ -= take;
    }
    if (take < req_frames) {
        std::memset(out_interleaved_stereo.data() + take * 2u,
                    0,
                    (req_frames - take) * 2u * sizeof(int16_t));
    }
    return take;
}

size_t StereoRingBuffer::available_frames() const {
    std::lock_guard<std::mutex> lock(mtx_);
    return count_frames_;
}

void StereoRingBuffer::clear() {
    std::lock_guard<std::mutex> lock(mtx_);
    read_idx_ = 0;
    write_idx_ = 0;
    count_frames_ = 0;
}

} // namespace uv::dsp
