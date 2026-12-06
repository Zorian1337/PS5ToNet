#include "udp_client.hpp"
#include "log.hpp"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <array>
#include <cerrno>
#include <chrono>
#include <cstring>

namespace uv {

UdpClient::~UdpClient() {
    disconnect();
}

bool UdpClient::connect(const std::string& host, uint16_t port, const std::string& nickname) {
    disconnect();
    tx_packets_.store(0);
    tx_bytes_.store(0);
    tx_failures_.store(0);
    rx_packets_.store(0);
    rx_bytes_.store(0);
    rx_short_packets_.store(0);
    rx_bad_magic_.store(0);
    rx_voice_packets_.store(0);
    nickname_ = nickname;

    sock_fd_ = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (sock_fd_ < 0) {
        log_printf("ERROR: UdpClient: socket() failed\n");
        return false;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    if (::inet_pton(AF_INET, host.c_str(), &addr.sin_addr) <= 0) {
        log_printf("ERROR: UdpClient: invalid host %s\n", host.c_str());
        ::close(sock_fd_);
        sock_fd_ = -1;
        return false;
    }

    if (::connect(sock_fd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        log_printf("ERROR: UdpClient: connect() to %s:%u failed\n", host.c_str(), port);
        ::close(sock_fd_);
        sock_fd_ = -1;
        return false;
    }

    std::array<uint8_t, 16> rnd{};
    for (size_t i = 0; i < rnd.size(); ++i) {
        rnd[i] = static_cast<uint8_t>((i * 37 + 13) & 0xFF);
    }
    peer_id_ = proto::make_guid_v4(rnd);

    running_.store(true);
    connected_.store(true);
    recv_thread_ = std::thread(&UdpClient::recv_loop, this);

    // Initiate handshake: Syn -> Ready -> Join
    send_packet(proto::PacketType::Control, proto::PacketAction::Syn, {});
    send_packet(proto::PacketType::Control, proto::PacketAction::Ready, {});
    send_packet(proto::PacketType::Peer, proto::PacketAction::Join, {});

    log_printf("UdpClient: connected to %s:%u\n", host.c_str(), port);
    return true;
}

void UdpClient::disconnect() {
    if (connected_.exchange(false)) {
        send_packet(proto::PacketType::Peer, proto::PacketAction::Leave, {});
    }
    running_.store(false);
    if (sock_fd_ >= 0) {
        ::shutdown(sock_fd_, SHUT_RDWR);
        ::close(sock_fd_);
        sock_fd_ = -1;
    }
    if (recv_thread_.joinable()) {
        recv_thread_.join();
    }
    const uint64_t tx_packets = tx_packets_.load();
    const uint64_t rx_packets = rx_packets_.load();
    if (tx_packets != 0 || rx_packets != 0 || tx_failures_.load() != 0 ||
        rx_short_packets_.load() != 0 || rx_bad_magic_.load() != 0) {
        log_printf("probe.net: summary tx_packets=%llu tx_bytes=%llu tx_failures=%llu rx_packets=%llu rx_bytes=%llu rx_short=%llu rx_bad_magic=%llu rx_voice=%llu\n",
                   static_cast<unsigned long long>(tx_packets),
                   static_cast<unsigned long long>(tx_bytes_.load()),
                   static_cast<unsigned long long>(tx_failures_.load()),
                   static_cast<unsigned long long>(rx_packets),
                   static_cast<unsigned long long>(rx_bytes_.load()),
                   static_cast<unsigned long long>(rx_short_packets_.load()),
                   static_cast<unsigned long long>(rx_bad_magic_.load()),
                   static_cast<unsigned long long>(rx_voice_packets_.load()));
    }
}

bool UdpClient::send_voice(std::span<const uint8_t> pcm_data) {
    if (!connected_.load()) {
        return false;
    }
    return send_packet(proto::PacketType::Data, proto::PacketAction::Voice, pcm_data);
}

bool UdpClient::send_packet(proto::PacketType type, proto::PacketAction action, std::span<const uint8_t> payload) {
    if (sock_fd_ < 0) {
        return false;
    }
    proto::PacketHeader hdr{};
    hdr.type = type;
    hdr.action = action;
    hdr.route = proto::PacketRoute::Broadcast;
    hdr.origin_peer_id = peer_id_;
    hdr.last_hop_id = peer_id_;
    hdr.packet_id = next_packet_id_++;
    hdr.payload_length = static_cast<int32_t>(payload.size());
    hdr.sent_at_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    std::vector<uint8_t> buf(proto::kHeaderLength + payload.size());
    std::memcpy(buf.data(), &hdr, proto::kHeaderLength);
    if (!payload.empty()) {
        std::memcpy(buf.data() + proto::kHeaderLength, payload.data(), payload.size());
    }

    ssize_t sent = ::send(sock_fd_, buf.data(), buf.size(), 0);
    if (sent == static_cast<ssize_t>(buf.size())) {
        tx_packets_.fetch_add(1);
        tx_bytes_.fetch_add(static_cast<uint64_t>(sent));
        return true;
    }
    tx_failures_.fetch_add(1);
    log_printf("probe.net: tx_fail type=%u action=%u requested=%zu sent=%ld errno=%d\n",
               static_cast<unsigned>(type), static_cast<unsigned>(action),
               buf.size(), static_cast<long>(sent), errno);
    return false;
}

void UdpClient::recv_loop() {
    std::array<uint8_t, 4096> buf{};
    while (running_.load()) {
        ssize_t n = ::recv(sock_fd_, buf.data(), buf.size(), 0);
        if (n <= 0) {
            if (running_.load()) {
                log_printf("probe.net: recv_end result=%ld errno=%d\n", static_cast<long>(n), errno);
            }
            break;
        }
        rx_packets_.fetch_add(1);
        rx_bytes_.fetch_add(static_cast<uint64_t>(n));
        if (static_cast<size_t>(n) < proto::kHeaderLength) {
            rx_short_packets_.fetch_add(1);
            continue;
        }
        proto::PacketHeader hdr{};
        std::memcpy(&hdr, buf.data(), proto::kHeaderLength);
        if (hdr.magic != proto::kMagic) {
            rx_bad_magic_.fetch_add(1);
            continue;
        }
        std::span<const uint8_t> payload(buf.data() + proto::kHeaderLength,
                                        static_cast<size_t>(n) - proto::kHeaderLength);
        if (hdr.action == proto::PacketAction::Ping) {
            log_printf("probe.net: rx_control type=%u action=%u bytes=%zd\n",
                       static_cast<unsigned>(hdr.type), static_cast<unsigned>(hdr.action), n);
            send_packet(proto::PacketType::Control, proto::PacketAction::Pong, {});
        } else if (hdr.action == proto::PacketAction::Voice && voice_cb_) {
            rx_voice_packets_.fetch_add(1);
            voice_cb_(payload);
        } else {
            log_printf("probe.net: rx_control type=%u action=%u bytes=%zd\n",
                       static_cast<unsigned>(hdr.type), static_cast<unsigned>(hdr.action), n);
        }
    }
}

} // namespace uv
