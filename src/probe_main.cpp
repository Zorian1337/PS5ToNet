// ps5_udpvoice_probe: read-only firmware offset verifier.
//
// Resolves the 13.60 module bases and dumps each candidate offset's bytes,
// then exits. It never calls kernel_mprotect, writes a detour, or injects a
// cave: every one of those paths is compiled out by PS5TONET_PROBE_ONLY.

#include "kmem_lock.h"
#include "log.hpp"
#include "party_unlock.hpp"

#include <cstdio>
#include <sys/stat.h>

namespace {

// Report locations, tried in order. /data is the handoff's requested path;
// the rest are fallbacks for consoles where /data is read-only or unmounted.
struct LogSink {
    const char* dir;
    const char* file;
};

constexpr LogSink kSinks[] = {
    {"/data/ps5tonet", "/data/ps5tonet/probe_1360.log"},
    {"/data", "/data/probe_1360.log"},
    {"/user/data/ps5tonet", "/user/data/ps5tonet/probe_1360.log"},
    {"/user/data", "/user/data/probe_1360.log"},
    {"/tmp", "/tmp/probe_1360.log"},
};

} // namespace

int main() {
    kmem_lock_enable();

    // Open the first writable report sink and say plainly where it went. A
    // silent fopen failure previously looked like "the probe wrote nothing".
    const char* sink = nullptr;
    for (const auto& s : kSinks) {
        ::mkdir(s.dir, 0755);
        if (uv::log_init(s.file, /*truncate=*/true)) {
            sink = s.file;
            break;
        }
    }

    uv::log_printf("ps5_udpvoice_probe: read-only offset probe starting\n");
    if (sink) {
        uv::log_printf("ps5_udpvoice_probe: report file %s\n", sink);
    } else {
        uv::log_printf("ps5_udpvoice_probe: WARNING no writable report file; "
                       "klog/stdout only\n");
    }

    const bool ok = uv::run_offset_probe();
    uv::log_printf("ps5_udpvoice_probe: %s\n",
                   ok ? "probe complete: all candidates verified"
                      : "probe complete: problems reported above");
    if (sink) {
        uv::log_printf("ps5_udpvoice_probe: report saved to %s\n", sink);
    }
    uv::log_close();
    return ok ? 0 : 2;
}
