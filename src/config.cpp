#include "config.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>

namespace uv {
namespace {

std::string trim(std::string s) {
    auto not_ws = [](unsigned char c) { return !std::isspace(c); };
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), not_ws));
    s.erase(std::find_if(s.rbegin(), s.rend(), not_ws).base(), s.end());
    return s;
}

} // namespace

AppConfig load_config(const char* path) {
    AppConfig cfg{};
    if (!path) return cfg;

    std::ifstream in(path);
    if (!in.is_open()) return cfg;

    std::string line;
    while (std::getline(in, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string k = trim(line.substr(0, eq));
        std::string v = trim(line.substr(eq + 1));
        if (k == "host" && !v.empty()) {
            cfg.server_host = v;
        } else if (k == "port" && !v.empty()) {
            long p = std::strtol(v.c_str(), nullptr, 10);
            if (p > 0 && p <= 65535) cfg.server_port = static_cast<uint16_t>(p);
        } else if (k == "nickname") {
            cfg.nickname = v;
        } else if (k == "vad_threshold" && !v.empty()) {
            long t = std::strtol(v.c_str(), nullptr, 10);
            if (t >= 0 && t <= 32767) cfg.vad_threshold = static_cast<int32_t>(t);
        } else if (k == "vad_hangover_ms" && !v.empty()) {
            long h = std::strtol(v.c_str(), nullptr, 10);
            if (h >= 0 && h <= 5000) cfg.vad_hangover_ms = static_cast<uint32_t>(h);
        } else if (k == "unlock_party") {
            cfg.unlock_party = (v == "1" || v == "true" || v == "yes");
        }
    }
    return cfg;
}

AppConfig load_default_config() {
    static const char* const kPaths[] = {
        "/data/ps5tonet/server.conf",
        "/data/ps5_udpvoice.ini",
    };
    for (const char* path : kPaths) {
        std::ifstream probe(path);
        if (probe.is_open()) {
            return load_config(path);
        }
    }
    return AppConfig{};
}

} // namespace uv
