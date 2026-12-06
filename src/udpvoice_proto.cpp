#include "udpvoice_proto.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>

namespace uv::proto {
namespace {

void write_u16_le(uint8_t* dst, uint16_t v) {
    dst[0] = static_cast<uint8_t>(v & 0xffu);
    dst[1] = static_cast<uint8_t>((v >> 8) & 0xffu);
}

void write_u32_le(uint8_t* dst, uint32_t v) {
    for (int i = 0; i < 4; ++i) {
        dst[i] = static_cast<uint8_t>((v >> (8 * i)) & 0xffu);
    }
}

void write_u64_le(uint8_t* dst, uint64_t v) {
    for (int i = 0; i < 8; ++i) {
        dst[i] = static_cast<uint8_t>((v >> (8 * i)) & 0xffu);
    }
}

uint16_t read_u16_le(const uint8_t* src) {
    return static_cast<uint16_t>(src[0]) |
           (static_cast<uint16_t>(src[1]) << 8);
}

uint32_t read_u32_le(const uint8_t* src) {
    uint32_t v = 0;
    for (int i = 0; i < 4; ++i) {
        v |= static_cast<uint32_t>(src[i]) << (8 * i);
    }
    return v;
}

uint64_t read_u64_le(const uint8_t* src) {
    uint64_t v = 0;
    for (int i = 0; i < 8; ++i) {
        v |= static_cast<uint64_t>(src[i]) << (8 * i);
    }
    return v;
}

int hex_nibble(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
    if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
    return -1;
}

bool parse_hex_byte(char hi, char lo, uint8_t& out) {
    int a = hex_nibble(hi);
    int b = hex_nibble(lo);
    if (a < 0 || b < 0) return false;
    out = static_cast<uint8_t>((a << 4) | b);
    return true;
}

void append_json_escaped(std::string& out, std::string_view s) {
    out.push_back('"');
    for (unsigned char c : s) {
        switch (c) {
        case '"':  out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\b': out += "\\b";  break;
        case '\f': out += "\\f";  break;
        case '\n': out += "\\n";  break;
        case '\r': out += "\\r";  break;
        case '\t': out += "\\t";  break;
        default:
            if (c < 0x20u) {
                char buf[7];
                std::snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned>(c));
                out += buf;
            } else {
                out.push_back(static_cast<char>(c));
            }
            break;
        }
    }
    out.push_back('"');
}

size_t skip_ws(std::string_view s, size_t i) {
    while (i < s.size() && (s[i] == ' ' || s[i] == '\t' || s[i] == '\r' || s[i] == '\n')) {
        ++i;
    }
    return i;
}

bool parse_json_string(std::string_view s, size_t& pos, std::string& out) {
    if (pos >= s.size() || s[pos] != '"') return false;
    ++pos;
    out.clear();
    while (pos < s.size()) {
        char c = s[pos++];
        if (c == '"') return true;
        if (c == '\\') {
            if (pos >= s.size()) return false;
            char esc = s[pos++];
            switch (esc) {
            case '"':  out.push_back('"');  break;
            case '\\': out.push_back('\\'); break;
            case '/':  out.push_back('/');  break;
            case 'b':  out.push_back('\b'); break;
            case 'f':  out.push_back('\f'); break;
            case 'n':  out.push_back('\n'); break;
            case 'r':  out.push_back('\r'); break;
            case 't':  out.push_back('\t'); break;
            case 'u': {
                if (pos + 4 > s.size()) return false;
                uint32_t cp = 0;
                for (int k = 0; k < 4; ++k) {
                    int n = hex_nibble(s[pos++]);
                    if (n < 0) return false;
                    cp = (cp << 4) | static_cast<uint32_t>(n);
                }
                if (cp < 0x80u) {
                    out.push_back(static_cast<char>(cp));
                } else if (cp < 0x800u) {
                    out.push_back(static_cast<char>(0xC0u | (cp >> 6)));
                    out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
                } else {
                    out.push_back(static_cast<char>(0xE0u | (cp >> 12)));
                    out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
                    out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
                }
                break;
            }
            default:
                return false;
            }
        } else {
            out.push_back(c);
        }
    }
    return false;
}

bool skip_json_value(std::string_view s, size_t& pos) {
    pos = skip_ws(s, pos);
    if (pos >= s.size()) return false;
    char c = s[pos];
    if (c == '"') {
        std::string tmp;
        return parse_json_string(s, pos, tmp);
    }
    if (c == '{' || c == '[') {
        char open = c;
        char close = (c == '{') ? '}' : ']';
        int depth = 1;
        ++pos;
        while (pos < s.size() && depth > 0) {
            if (s[pos] == '"') {
                std::string tmp;
                if (!parse_json_string(s, pos, tmp)) return false;
                continue;
            }
            if (s[pos] == open) ++depth;
            else if (s[pos] == close) --depth;
            ++pos;
        }
        return depth == 0;
    }
    while (pos < s.size() && s[pos] != ',' && s[pos] != '}' && s[pos] != ']' &&
           !std::isspace(static_cast<unsigned char>(s[pos]))) {
        ++pos;
    }
    return true;
}

} // namespace

GuidBytes make_guid_v4(std::span<const uint8_t, 16> random_bytes) {
    GuidBytes g{};
    std::copy(random_bytes.begin(), random_bytes.end(), g.begin());
    // In .NET Guid layout: Data3 high byte is at index 7, Data4[0] is at index 8.
    g[7] = static_cast<uint8_t>((g[7] & 0x0Fu) | 0x40u);
    g[8] = static_cast<uint8_t>((g[8] & 0x3Fu) | 0x80u);
    return g;
}

std::string guid_to_string(const GuidBytes& g) {
    char buf[37];
    std::snprintf(
        buf, sizeof(buf),
        "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
        g[3], g[2], g[1], g[0],
        g[5], g[4],
        g[7], g[6],
        g[8], g[9],
        g[10], g[11], g[12], g[13], g[14], g[15]);
    return std::string(buf);
}

std::optional<GuidBytes> guid_from_string(std::string_view text) {
    if (text.size() != 36) return std::nullopt;
    if (text[8] != '-' || text[13] != '-' || text[18] != '-' || text[23] != '-') {
        return std::nullopt;
    }
    std::array<uint8_t, 16> be{};
    constexpr int offsets[16] = {
        0, 2, 4, 6, 9, 11, 14, 16, 19, 21, 24, 26, 28, 30, 32, 34
    };
    for (int i = 0; i < 16; ++i) {
        if (!parse_hex_byte(text[offsets[i]], text[offsets[i] + 1], be[i])) {
            return std::nullopt;
        }
    }
    GuidBytes g{
        be[3], be[2], be[1], be[0],
        be[5], be[4],
        be[7], be[6],
        be[8], be[9],
        be[10], be[11], be[12], be[13], be[14], be[15]
    };
    return g;
}

std::vector<uint8_t> serialize_packet(const PacketHeader& hdr,
                                      std::span<const uint8_t> payload) {
    std::vector<uint8_t> buf(kHeaderLength + payload.size(), 0u);
    write_u16_le(buf.data() + 0x00, hdr.magic);
    buf[0x02] = hdr.version;
    buf[0x03] = hdr.header_length;
    write_u32_le(buf.data() + 0x04, static_cast<uint32_t>(static_cast<int32_t>(payload.size())));
    write_u64_le(buf.data() + 0x08, static_cast<uint64_t>(hdr.sent_at_ms));
    write_u64_le(buf.data() + 0x10, hdr.packet_id);
    buf[0x18] = static_cast<uint8_t>(hdr.type);
    buf[0x19] = static_cast<uint8_t>(hdr.action);
    buf[0x1A] = static_cast<uint8_t>(hdr.encoding);
    buf[0x1B] = static_cast<uint8_t>(hdr.encryption);
    buf[0x1C] = static_cast<uint8_t>(hdr.route);
    std::memcpy(buf.data() + 0x1D, hdr.origin_peer_id.data(), 16);
    std::memcpy(buf.data() + 0x2D, hdr.last_hop_id.data(), 16);
    std::memcpy(buf.data() + 0x3D, hdr.recipient_peer_id.data(), 16);
    buf[0x4D] = hdr.ttl;
    if (!payload.empty()) {
        std::memcpy(buf.data() + kHeaderLength, payload.data(), payload.size());
    }
    return buf;
}

std::optional<DecodedPacket> parse_packet(std::span<const uint8_t> datagram) {
    if (datagram.size() < kHeaderLength) return std::nullopt;
    const uint8_t* p = datagram.data();
    PacketHeader hdr{};
    hdr.magic = read_u16_le(p + 0x00);
    hdr.version = p[0x02];
    hdr.header_length = p[0x03];
    if (hdr.magic != kMagic || hdr.version != kVersion || hdr.header_length != kHeaderLength) {
        return std::nullopt;
    }
    hdr.payload_length = static_cast<int32_t>(read_u32_le(p + 0x04));
    if (hdr.payload_length < 0 ||
        static_cast<size_t>(hdr.payload_length) > datagram.size() - kHeaderLength) {
        return std::nullopt;
    }
    hdr.sent_at_ms = static_cast<int64_t>(read_u64_le(p + 0x08));
    hdr.packet_id = read_u64_le(p + 0x10);
    hdr.type = static_cast<PacketType>(p[0x18]);
    hdr.action = static_cast<PacketAction>(p[0x19]);
    hdr.encoding = static_cast<PacketEncoding>(p[0x1A]);
    hdr.encryption = static_cast<PacketEncryption>(p[0x1B]);
    hdr.route = static_cast<PacketRoute>(p[0x1C]);
    std::memcpy(hdr.origin_peer_id.data(), p + 0x1D, 16);
    std::memcpy(hdr.last_hop_id.data(), p + 0x2D, 16);
    std::memcpy(hdr.recipient_peer_id.data(), p + 0x3D, 16);
    hdr.ttl = p[0x4D];

    return DecodedPacket{
        hdr,
        datagram.subspan(kHeaderLength, static_cast<size_t>(hdr.payload_length)),
    };
}

std::vector<uint8_t> build_ping_packet(const GuidBytes& origin_peer_id,
                                       uint64_t packet_id,
                                       int64_t sent_at_ms) {
    PacketHeader hdr{};
    hdr.sent_at_ms = sent_at_ms;
    hdr.packet_id = packet_id;
    hdr.type = PacketType::Control;
    hdr.action = PacketAction::Ping;
    hdr.route = PacketRoute::None;
    hdr.origin_peer_id = origin_peer_id;
    hdr.ttl = kDefaultTtl;
    std::span<const uint8_t> payload(
        reinterpret_cast<const uint8_t*>(kPingPayload.data()), kPingPayload.size());
    return serialize_packet(hdr, payload);
}

bool is_pong_packet(const DecodedPacket& pkt) {
    return pkt.header.type == PacketType::Data &&
           pkt.header.action == PacketAction::Pong &&
           pkt.header.encryption == PacketEncryption::None &&
           pkt.header.payload_length == 0;
}

std::string base64_encode(std::span<const uint8_t> data) {
    static constexpr char kAlphabet[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    out.reserve(((data.size() + 2) / 3) * 4);
    for (size_t i = 0; i < data.size(); i += 3) {
        uint32_t v = static_cast<uint32_t>(data[i]) << 16;
        bool has_b = (i + 1) < data.size();
        bool has_c = (i + 2) < data.size();
        if (has_b) v |= static_cast<uint32_t>(data[i + 1]) << 8;
        if (has_c) v |= static_cast<uint32_t>(data[i + 2]);
        out.push_back(kAlphabet[(v >> 18) & 0x3Fu]);
        out.push_back(kAlphabet[(v >> 12) & 0x3Fu]);
        out.push_back(has_b ? kAlphabet[(v >> 6) & 0x3Fu] : '=');
        out.push_back(has_c ? kAlphabet[v & 0x3Fu] : '=');
    }
    return out;
}

std::optional<std::vector<uint8_t>> base64_decode(std::string_view text) {
    auto decode_char = [](unsigned char c) -> int {
        if (c >= 'A' && c <= 'Z') return c - 'A';
        if (c >= 'a' && c <= 'z') return 26 + (c - 'a');
        if (c >= '0' && c <= '9') return 52 + (c - '0');
        if (c == '+') return 62;
        if (c == '/') return 63;
        return -1;
    };

    std::vector<uint8_t> out;
    out.reserve((text.size() / 4) * 3);
    uint32_t accum = 0;
    int bits = 0;
    bool seen_pad = false;

    for (unsigned char c : text) {
        if (std::isspace(c)) continue;
        if (c == '=') {
            seen_pad = true;
            continue;
        }
        if (seen_pad) return std::nullopt;
        int v = decode_char(c);
        if (v < 0) return std::nullopt;
        accum = (accum << 6) | static_cast<uint32_t>(v);
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            out.push_back(static_cast<uint8_t>((accum >> bits) & 0xFFu));
        }
    }
    return out;
}

std::string serialize_chat_voice_json(std::string_view peer_id,
                                      std::string_view nickname,
                                      std::span<const uint8_t> pcm16_le) {
    std::string b64 = base64_encode(pcm16_le);
    std::string out;
    out.reserve(96 + peer_id.size() + nickname.size() + b64.size());
    out += "{\"PeerId\":";
    append_json_escaped(out, peer_id);
    out += ",\"Nickname\":";
    append_json_escaped(out, nickname);
    out += ",\"ContentType\":1,\"Message\":null,\"Voice\":";
    append_json_escaped(out, b64);
    out += "}";
    return out;
}

std::optional<ChatMessagePacket> parse_chat_message_json(std::string_view json) {
    size_t pos = skip_ws(json, 0);
    if (pos >= json.size() || json[pos] != '{') return std::nullopt;
    ++pos;

    ChatMessagePacket pkt{};
    bool has_content_type = false;

    while (true) {
        pos = skip_ws(json, pos);
        if (pos >= json.size()) return std::nullopt;
        if (json[pos] == '}') {
            ++pos;
            break;
        }

        std::string key;
        if (!parse_json_string(json, pos, key)) return std::nullopt;
        pos = skip_ws(json, pos);
        if (pos >= json.size() || json[pos] != ':') return std::nullopt;
        pos = skip_ws(json, pos + 1);
        if (pos >= json.size()) return std::nullopt;

        if (key == "PeerId" || key == "peerId") {
            if (json.substr(pos, 4) == "null") {
                pos += 4;
            } else if (!parse_json_string(json, pos, pkt.peer_id)) {
                return std::nullopt;
            }
        } else if (key == "Nickname" || key == "nickname") {
            if (json.substr(pos, 4) == "null") {
                pos += 4;
            } else if (!parse_json_string(json, pos, pkt.nickname)) {
                return std::nullopt;
            }
        } else if (key == "ContentType" || key == "contentType") {
            bool neg = false;
            if (json[pos] == '-') {
                neg = true;
                ++pos;
            }
            if (pos >= json.size() || !std::isdigit(static_cast<unsigned char>(json[pos]))) {
                return std::nullopt;
            }
            int32_t val = 0;
            while (pos < json.size() && std::isdigit(static_cast<unsigned char>(json[pos]))) {
                val = val * 10 + (json[pos++] - '0');
            }
            pkt.content_type = static_cast<ChatContentType>(neg ? -val : val);
            has_content_type = true;
        } else if (key == "Message" || key == "message") {
            if (json.substr(pos, 4) == "null") {
                pos += 4;
                pkt.message.reset();
            } else {
                std::string m;
                if (!parse_json_string(json, pos, m)) return std::nullopt;
                pkt.message = std::move(m);
            }
        } else if (key == "Voice" || key == "voice") {
            if (json.substr(pos, 4) == "null") {
                pos += 4;
                pkt.voice_base64.reset();
            } else {
                std::string v;
                if (!parse_json_string(json, pos, v)) return std::nullopt;
                pkt.voice_base64 = std::move(v);
            }
        } else {
            if (!skip_json_value(json, pos)) return std::nullopt;
        }

        pos = skip_ws(json, pos);
        if (pos < json.size() && json[pos] == ',') {
            ++pos;
        } else if (pos < json.size() && json[pos] == '}') {
            continue;
        } else {
            return std::nullopt;
        }
    }

    if (!has_content_type) return std::nullopt;
    return pkt;
}

std::vector<uint8_t> build_chat_voice_packet(const GuidBytes& origin_peer_id,
                                             std::string_view peer_id_str,
                                             std::string_view nickname,
                                             uint64_t packet_id,
                                             int64_t sent_at_ms,
                                             std::span<const uint8_t> pcm16_le) {
    std::string json = serialize_chat_voice_json(peer_id_str, nickname, pcm16_le);
    PacketHeader hdr{};
    hdr.sent_at_ms = sent_at_ms;
    hdr.packet_id = packet_id;
    hdr.type = PacketType::Data;
    hdr.action = PacketAction::None;
    hdr.route = PacketRoute::Broadcast;
    hdr.origin_peer_id = origin_peer_id;
    hdr.ttl = kDefaultTtl;
    std::span<const uint8_t> payload(
        reinterpret_cast<const uint8_t*>(json.data()), json.size());
    return serialize_packet(hdr, payload);
}

} // namespace uv::proto
