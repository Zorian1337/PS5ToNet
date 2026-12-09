#include "log.hpp"

#include <cerrno>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <mutex>
#include <sys/stat.h>

#if defined(UV_PS5)
#include <ps5/klog.h>
#endif

namespace uv {
namespace {
std::mutex g_log_mtx;
FILE* g_log_fp = nullptr;
char g_log_err[192] = {};
} // namespace

bool log_init(const char* path, bool truncate) {
    std::lock_guard<std::mutex> lock(g_log_mtx);
    g_log_err[0] = '\0';
    if (g_log_fp) {
        std::fclose(g_log_fp);
        g_log_fp = nullptr;
    }
    if (path) {
        ::mkdir("/data/udpvoice", 0755);
        g_log_fp = std::fopen(path, truncate ? "wb" : "ab");
        if (g_log_fp) {
            std::setvbuf(g_log_fp, nullptr, _IOLBF, 0);
        } else {
            const int err = errno;
            std::snprintf(g_log_err, sizeof(g_log_err), "%s: %s (errno=%d)",
                          path, std::strerror(err), err);
        }
    }
    return g_log_fp != nullptr;
}

const char* log_open_error() {
    return g_log_err;
}

void log_close() {
    std::lock_guard<std::mutex> lock(g_log_mtx);
    if (g_log_fp) {
        std::fclose(g_log_fp);
        g_log_fp = nullptr;
    }
}

void log_printf(const char* fmt, ...) {
    char msg[768];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(msg, sizeof(msg), fmt, ap);
    va_end(ap);

    struct timespec ts {};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    long sec = static_cast<long>(ts.tv_sec);
    long ms = ts.tv_nsec / 1000000L;

    std::lock_guard<std::mutex> lock(g_log_mtx);
    if (g_log_fp) {
        std::fprintf(g_log_fp, "[%05ld.%03ld] %s\n", sec, ms, msg);
    }
    std::printf("[%05ld.%03ld] [udpvoice] %s\n", sec, ms, msg);
#if defined(UV_PS5)
    klog_printf("[udpvoice] %s\n", msg);
#endif
}

} // namespace uv
