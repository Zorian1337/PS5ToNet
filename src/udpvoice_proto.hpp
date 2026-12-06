#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace uv::proto {

inline constexpr uint16_t kMagic = 0x4E43u;
inline constexpr uint8_t kVersion = 2u;
// Offsets 0x00..0x4D inclusive = 78 bytes (0x4E), matching C# PacketHeader.cs.
inline constexpr uint8_t kHeaderLength = 78u;
inline constexpr uint8_t kDefaultTtl = 7u;
inline constexpr uint16_t kDefaultPort = 4203u;
inline constexpr std::string_view kPingPayload = "<PING>";

enum class PacketType : uint8_t {
    None = 0,
    Control = 1,
    Peer = 2,
    Data = 3,
};

enum class PacketAction : uint8_t {
    None = 0,
    Syn = 1,
    SynAck = 2,
    Ack = 3,
    Ready = 4,
    Join = 5,
    Leave = 6,
    Ping = 7,
    Pong = 8,
    Voice = 9,
};

enum class PacketEncoding : uint8_t {
    None = 0,
};

enum class PacketEncryption : uint8_t {
    None = 0,
};

enum class PacketRoute : uint8_t {
    None = 0,
    Direct = 1,
    Broadcast = 2,
    Gossip = 3,
};

enum class ChatContentType : int32_t {
    Message = 0,
    Voice = 1,
    Video = 2,
};

// 16-byte .NET Guid in mixed-endian layout:
// Data1 (4B LE), Data2 (2B LE), Data3 (2B LE), Data4 (8B BE).
using GuidBytes = std::array<uint8_t, 16>;

struct PacketHeader {
    uint16_t magic = kMagic;
    uint8_t version = kVersion;
    uint8_t header_length = kHeaderLength;
    int32_t payload_length = 0;
    int64_t sent_at_ms = 0;
    uint64_t packet_id = 0;
    PacketType type = PacketType::None;
    PacketAction action = PacketAction::None;
    PacketEncoding encoding = PacketEncoding::None;
    PacketEncryption encryption = PacketEncryption::None;
    PacketRoute route = PacketRoute::None;
    GuidBytes origin_peer_id{};
    GuidBytes last_hop_id{};
    GuidBytes recipient_peer_id{};
    uint8_t ttl = kDefaultTtl;
};

struct DecodedPacket {
    PacketHeader header;
    std::span<const uint8_t> payload;
};

struct ChatMessagePacket {
    std::string peer_id;
    std::string nickname;
    ChatContentType content_type = ChatContentType::Voice;
    std::optional<std::string> message;
    std::optional<std::string> voice_base64;
};

GuidBytes make_guid_v4(std::span<const uint8_t, 16> random_bytes);
std::string guid_to_string(const GuidBytes& guid);
std::optional<GuidBytes> guid_from_string(std::string_view text);

std::vector<uint8_t> serialize_packet(const PacketHeader& hdr,
                                      std::span<const uint8_t> payload);
std::optional<DecodedPacket> parse_packet(std::span<const uint8_t> datagram);

std::vector<uint8_t> build_ping_packet(const GuidBytes& origin_peer_id,
                                       uint64_t packet_id,
                                       int64_t sent_at_ms);

bool is_pong_packet(const DecodedPacket& pkt);

std::string base64_encode(std::span<const uint8_t> data);
std::optional<std::vector<uint8_t>> base64_decode(std::string_view text);

std::string serialize_chat_voice_json(std::string_view peer_id,
                                      std::string_view nickname,
                                      std::span<const uint8_t> pcm16_le);

std::optional<ChatMessagePacket> parse_chat_message_json(std::string_view json);

std::vector<uint8_t> build_chat_voice_packet(const GuidBytes& origin_peer_id,
                                             std::string_view peer_id_str,
                                             std::string_view nickname,
                                             uint64_t packet_id,
                                             int64_t sent_at_ms,
                                             std::span<const uint8_t> pcm16_le);

} // namespace uv::proto
