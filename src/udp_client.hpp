#pragma once

#include "udpvoice_proto.hpp"

#include <atomic>
#include <cstdint>
#include <functional>
#include <span>
#include <string>
#include <thread>

namespace uv {

class UdpClient {
public:
    using VoiceCallback = std::function<void(std::span<const uint8_t> pcm_data)>;

    UdpClient() = default;
    ~UdpClient();

    UdpClient(const UdpClient&) = delete;
    UdpClient& operator=(const UdpClient&) = delete;

    bool connect(const std::string& host, uint16_t port, const std::string& nickname);
    void disconnect();

    bool is_connected() const { return connected_.load(); }
    bool send_voice(std::span<const uint8_t> pcm_data);
    void set_voice_callback(VoiceCallback cb) { voice_cb_ = std::move(cb); }

private:
    void recv_loop();
    bool send_packet(proto::PacketType type, proto::PacketAction action, std::span<const uint8_t> payload);

    int sock_fd_ = -1;
    std::atomic<bool> running_{false};
    std::atomic<bool> connected_{false};
    std::thread recv_thread_;
    uint64_t next_packet_id_ = 1;
    proto::GuidBytes peer_id_{};
    std::string nickname_;
    VoiceCallback voice_cb_;
};

} // namespace uv
