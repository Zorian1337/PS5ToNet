#include "log.hpp"

#include <cstdarg>
#include <cstdio>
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
} // namespace

void log_init(const char* path) {
    std::lock_guard<std::mutex> lock(g_log_mtx);
    if (g_log_fp) {
        std::fclose(g_log_fp);
        g_log_fp = nullptr;
    }
    if (path) {
        ::mkdir("/data/udpvoice", 0755);
        g_log_fp = std::fopen(path, "ab");
        if (g_log_fp) {
            std::setvbuf(g_log_fp, nullptr, _IOLBF, 0);
        }
    }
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
