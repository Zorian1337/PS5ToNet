#pragma once

#include <cstdint>
#include <string>

namespace uv {

struct AppConfig {
    std::string server_host = "192.168.68.40";
    uint16_t server_port = 4203;
    std::string nickname;
    int32_t vad_threshold = 300;
    uint32_t vad_hangover_ms = 300;
    bool unlock_party = true;
};

AppConfig load_config(const char* path);

} // namespace uv
