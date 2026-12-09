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

// Loads the first config file that exists, in priority order:
//   /data/ps5tonet/server.conf   (Phase 1 plug-in server endpoint)
//   /data/ps5_udpvoice.ini       (legacy single-file config)
// Falls back to built-in defaults when neither file is present.
AppConfig load_default_config();

} // namespace uv
