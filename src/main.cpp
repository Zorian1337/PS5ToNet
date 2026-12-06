#include "config.hpp"
#include "kmem_lock.h"
#include "log.hpp"
#include "party_unlock.hpp"
#include "ps5_audio.hpp"
#include "udp_client.hpp"

#include <chrono>
#include <thread>

int main() {
    kmem_lock_enable();
    uv::log_init("/data/ps5_udpvoice.log");
    uv::AppConfig cfg = uv::load_config("/data/ps5_udpvoice.ini");
    uv::log_printf("ps5_udpvoice starting (target %s:%u)\n",
                   cfg.server_host.c_str(), cfg.server_port);

    uv::PartyUnlock unlock;
    if (cfg.unlock_party) {
        if (!unlock.init()) {
            uv::log_printf("ERROR: party_unlock init failed\n");
            return 1;
        }
    }

    uv::UdpClient client;
    uv::Ps5Audio audio(client, cfg.vad_threshold, cfg.vad_hangover_ms);
    client.set_voice_callback([&audio](std::span<const uint8_t> pcm) {
        audio.push_playback_pcm(pcm);
    });

    bool in_party = false;
    while (true) {
        if (cfg.unlock_party) {
            unlock.log_counters_if_changed();
        }
        if (cfg.unlock_party && !in_party && unlock.poll_party_joined()) {
            uv::log_printf("Party join detected! Connecting to %s:%u\n",
                           cfg.server_host.c_str(), cfg.server_port);
            if (client.connect(cfg.server_host, cfg.server_port, cfg.nickname)) {
                audio.start();
                in_party = true;
            }
            unlock.clear_party_joined();
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    return 0;
}
