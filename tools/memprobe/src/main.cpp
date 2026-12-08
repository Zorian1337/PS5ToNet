// ps5_memprobe - bounded, read-only memory inspection payload for PS5 research.
//
// Safety model:
//   * read-only: no copyin, no patch, no mprotect
//   * token-authenticated (token in /data/ps5_memprobe.token, chmod 0600)
//   * every read is bounded (<=256 bytes), every scan is bounded
//     (<=16 MiB, <=32-byte pattern, <=64 hits)
//   * addresses are validated against the target's vmmap before reading
//   * logs metadata only, never memory contents
//
// Protocol: newline-delimited text over TCP (default 9022). See README.md.

#include <algorithm>
#include <cerrno>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/param.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/sysctl.h>
#include <sys/types.h>
#include <sys/user.h>
#include <unistd.h>

#include <ps5/klog.h>
#include <ps5/mdbg.h>

namespace {

constexpr int kPort = 9022;
constexpr size_t kMaxRead = 256;
constexpr uint64_t kMaxScanRange = 16ull * 1024 * 1024;
constexpr size_t kMaxPattern = 32;
constexpr int kMaxHits = 64;
constexpr size_t kMaxLine = 512;
constexpr int kIoTimeoutSec = 10;
constexpr int kAuthTimeoutSec = 5;
constexpr size_t kMaxListEntries = 1024;

char g_token[33];

void logf(const char* fmt, ...) {
    char msg[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof(msg), fmt, ap);
    va_end(ap);
    klog_printf("[memprobe] %s\n", msg);
}

bool read_line(FILE* f, std::string& out) {
    char buf[kMaxLine];
    if (!fgets(buf, sizeof(buf), f)) {
        return false;
    }
    size_t n = strlen(buf);
    while (n > 0 && (buf[n - 1] == '\n' || buf[n - 1] == '\r')) {
        buf[--n] = '\0';
    }
    out.assign(buf, n);
    return true;
}

void reply(FILE* c, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vfprintf(c, fmt, ap);
    va_end(ap);
    fflush(c);
}

bool parse_u64(const std::string& s, uint64_t* out, int base = 10) {
    if (s.empty()) {
        return false;
    }
    errno = 0;
    char* end = nullptr;
    unsigned long long value = strtoull(s.c_str(), &end, base);
    if (errno != 0 || end == s.c_str() || *end != '\0') {
        return false;
    }
    *out = static_cast<uint64_t>(value);
    return true;
}

bool parse_pid(const std::string& s, pid_t* out) {
    uint64_t value = 0;
    if (!parse_u64(s, &value) || value == 0 || value > 0x7fffffff) {
        return false;
    }
    *out = static_cast<pid_t>(value);
    return true;
}

bool parse_hex_bytes(const std::string& s, std::vector<uint8_t>& out) {
    if (s.empty() || (s.size() % 2) != 0) {
        return false;
    }
    auto nibble = [](char ch) -> int {
        if (ch >= '0' && ch <= '9') return ch - '0';
        if (ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
        if (ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
        return -1;
    };
    out.clear();
    out.reserve(s.size() / 2);
    for (size_t i = 0; i < s.size(); i += 2) {
        const int hi = nibble(s[i]);
        const int lo = nibble(s[i + 1]);
        if (hi < 0 || lo < 0) {
            return false;
        }
        out.push_back(static_cast<uint8_t>((hi << 4) | lo));
    }
    return true;
}

bool get_vmmap(pid_t pid, std::vector<uint8_t>& out) {
    int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_VMMAP, pid};
    size_t len = 0;
    if (sysctl(mib, 4, nullptr, &len, nullptr, 0) != 0 || len == 0) {
        return false;
    }
    out.resize(len);
    if (sysctl(mib, 4, out.data(), &len, nullptr, 0) != 0) {
        return false;
    }
    out.resize(len);
    return true;
}

bool get_procs(std::vector<uint8_t>& out) {
    int mib[3] = {CTL_KERN, KERN_PROC, KERN_PROC_PROC};
    size_t len = 0;
    if (sysctl(mib, 3, nullptr, &len, nullptr, 0) != 0 || len == 0) {
        return false;
    }
    out.resize(len);
    if (sysctl(mib, 3, out.data(), &len, nullptr, 0) != 0) {
        return false;
    }
    out.resize(len);
    return true;
}

template <typename Fn>
void for_each_vmentry(const std::vector<uint8_t>& buf, Fn fn) {
    size_t off = 0;
    while (off + sizeof(struct kinfo_vmentry) <= buf.size()) {
        const auto* v = reinterpret_cast<const struct kinfo_vmentry*>(buf.data() + off);
        if (v->kve_structsize == 0) {
            break;
        }
        if (!fn(v)) {
            break;
        }
        off += static_cast<size_t>(v->kve_structsize);
    }
}

bool addr_is_mapped(pid_t pid, uint64_t addr, uint64_t len) {
    std::vector<uint8_t> buf;
    if (!get_vmmap(pid, buf)) {
        return false;
    }
    bool found = false;
    for_each_vmentry(buf, [&](const struct kinfo_vmentry* v) {
        if (v->kve_start <= addr && addr + len <= v->kve_end) {
            found = true;
            return false;
        }
        return true;
    });
    return found;
}

std::string vme_path(const struct kinfo_vmentry* v) {
    return std::string(v->kve_path, strnlen(v->kve_path, sizeof(v->kve_path)));
}

std::string base_name(const std::string& path) {
    const size_t slash = path.find_last_of('/');
    return slash == std::string::npos ? path : path.substr(slash + 1);
}

bool find_comm(pid_t pid, std::string& comm) {
    std::vector<uint8_t> buf;
    if (!get_procs(buf)) {
        return false;
    }
    size_t off = 0;
    while (off + sizeof(struct kinfo_proc) <= buf.size()) {
        const auto* kp = reinterpret_cast<const struct kinfo_proc*>(buf.data() + off);
        if (kp->ki_structsize == 0) {
            break;
        }
        if (kp->ki_pid == pid) {
            comm.assign(kp->ki_comm, strnlen(kp->ki_comm, sizeof(kp->ki_comm)));
            return true;
        }
        off += static_cast<size_t>(kp->ki_structsize);
    }
    return false;
}

bool token_matches(const std::string& candidate) {
    const size_t a = strlen(g_token);
    const size_t b = candidate.size();
    unsigned diff = (a == b) ? 0u : 1u;
    const size_t n = a < b ? a : b;
    for (size_t i = 0; i < n; ++i) {
        diff |= static_cast<unsigned char>(g_token[i] ^ candidate[i]);
    }
    return diff == 0;
}

bool load_or_create_token() {
    const char* path = "/data/ps5_memprobe.token";
    FILE* fp = fopen(path, "rb");
    if (fp) {
        char buf[64] = {0};
        if (fgets(buf, sizeof(buf), fp)) {
            size_t n = strlen(buf);
            while (n > 0 && (buf[n - 1] == '\n' || buf[n - 1] == '\r' || buf[n - 1] == ' ')) {
                buf[--n] = '\0';
            }
            if (n >= 16 && n <= 32) {
                memcpy(g_token, buf, n + 1);
            }
        }
        fclose(fp);
        if (strlen(g_token) >= 16) {
            return true;
        }
    }

    uint8_t raw[16];
    arc4random_buf(raw, sizeof(raw));
    static const char hex[] = "0123456789abcdef";
    for (size_t i = 0; i < sizeof(raw); ++i) {
        g_token[i * 2] = hex[raw[i] >> 4];
        g_token[i * 2 + 1] = hex[raw[i] & 0x0f];
    }
    g_token[32] = '\0';

    fp = fopen(path, "wb");
    if (!fp) {
        return false;
    }
    fprintf(fp, "%s\n", g_token);
    fclose(fp);
    chmod(path, 0600);
    logf("generated token in %s", path);
    return true;
}

void cmd_pids(FILE* c) {
    std::vector<uint8_t> buf;
    if (!get_procs(buf)) {
        reply(c, "ERR procs\n");
        return;
    }
    std::vector<std::pair<pid_t, std::string>> rows;
    size_t off = 0;
    while (off + sizeof(struct kinfo_proc) <= buf.size() && rows.size() < kMaxListEntries) {
        const auto* kp = reinterpret_cast<const struct kinfo_proc*>(buf.data() + off);
        if (kp->ki_structsize == 0) {
            break;
        }
        rows.emplace_back(kp->ki_pid,
                          std::string(kp->ki_comm, strnlen(kp->ki_comm, sizeof(kp->ki_comm))));
        off += static_cast<size_t>(kp->ki_structsize);
    }
    reply(c, "OK count=%zu\n", rows.size());
    for (const auto& row : rows) {
        reply(c, "PID %d %s\n", row.first, row.second.c_str());
    }
    reply(c, "END\n");
}

void cmd_info(FILE* c, pid_t pid) {
    std::string comm;
    if (!find_comm(pid, comm)) {
        reply(c, "ERR notfound\n");
        return;
    }
    reply(c, "OK pid=%d comm=%s\n", pid, comm.c_str());
}

void cmd_maps(FILE* c, pid_t pid) {
    std::vector<uint8_t> buf;
    if (!get_vmmap(pid, buf)) {
        reply(c, "ERR vmmap\n");
        return;
    }
    size_t count = 0;
    for_each_vmentry(buf, [&](const struct kinfo_vmentry*) {
        if (++count >= kMaxListEntries) {
            return false;
        }
        return true;
    });
    reply(c, "OK count=%zu\n", count);
    size_t emitted = 0;
    for_each_vmentry(buf, [&](const struct kinfo_vmentry* v) {
        if (emitted++ >= kMaxListEntries) {
            return false;
        }
        const std::string path = vme_path(v);
        reply(c, "MAP 0x%llx 0x%llx %d %s\n",
              static_cast<unsigned long long>(v->kve_start),
              static_cast<unsigned long long>(v->kve_end),
              v->kve_protection,
              path.empty() ? "-" : path.c_str());
        return true;
    });
    reply(c, "END\n");
}

struct ModuleRange {
    std::string path;
    uint64_t start;
    uint64_t end;
};

void cmd_modules(FILE* c, pid_t pid) {
    std::vector<uint8_t> buf;
    if (!get_vmmap(pid, buf)) {
        reply(c, "ERR vmmap\n");
        return;
    }
    std::vector<ModuleRange> mods;
    for_each_vmentry(buf, [&](const struct kinfo_vmentry* v) {
        const std::string path = vme_path(v);
        if (path.empty()) {
            return true;
        }
        if (!mods.empty() && mods.back().path == path && v->kve_start <= mods.back().end + 0x1000) {
            mods.back().end = std::max(mods.back().end, v->kve_end);
        } else {
            mods.push_back({path, v->kve_start, v->kve_end});
        }
        return mods.size() < kMaxListEntries;
    });
    reply(c, "OK count=%zu\n", mods.size());
    for (const auto& mod : mods) {
        reply(c, "MOD 0x%llx 0x%llx %s\n",
              static_cast<unsigned long long>(mod.start),
              static_cast<unsigned long long>(mod.end - mod.start),
              mod.path.c_str());
    }
    reply(c, "END\n");
}

void cmd_read(FILE* c, pid_t pid, uint64_t addr, uint64_t len, bool as_string) {
    if (len == 0 || len > kMaxRead) {
        reply(c, "ERR len (max %zu)\n", kMaxRead);
        return;
    }
    if (!addr_is_mapped(pid, addr, len)) {
        reply(c, "ERR unmapped\n");
        return;
    }
    std::vector<uint8_t> buf(static_cast<size_t>(len));
    if (mdbg_copyout(pid, static_cast<intptr_t>(addr), buf.data(), buf.size()) != 0) {
        reply(c, "ERR read\n");
        return;
    }
    if (!as_string) {
        reply(c, "OK ");
        for (uint8_t byte : buf) {
            reply(c, "%02x", byte);
        }
        reply(c, "\n");
        return;
    }
    reply(c, "OK \"");
    for (uint8_t byte : buf) {
        if (byte == '"' || byte == '\\') {
            reply(c, "\\%c", byte);
        } else if (byte >= 32 && byte < 127) {
            reply(c, "%c", byte);
        } else {
            reply(c, ".");
        }
    }
    reply(c, "\"\n");
}

int scan_range(FILE* c, pid_t pid, uint64_t start, uint64_t end,
               const std::vector<uint8_t>& pattern, int* hits, int* skipped) {
    if (end <= start || pattern.empty()) {
        return -1;
    }
    const size_t plen = pattern.size();
    const size_t chunk = 64 * 1024;
    std::vector<uint8_t> buf(chunk + plen);
    uint64_t addr = start;
    while (addr < end && *hits < kMaxHits) {
        const size_t want = static_cast<size_t>(std::min<uint64_t>(chunk, end - addr));
        const size_t extra = static_cast<size_t>(
            std::min<uint64_t>(plen - 1, end - (addr + want)));
        const size_t read_len = want + extra;
        if (mdbg_copyout(pid, static_cast<intptr_t>(addr), buf.data(), read_len) != 0) {
            ++(*skipped);
            addr += want;
            continue;
        }
        const size_t searchable = read_len >= plen ? read_len - plen + 1 : 0;
        for (size_t i = 0; i < searchable && *hits < kMaxHits; ++i) {
            if (memcmp(buf.data() + i, pattern.data(), plen) == 0) {
                reply(c, "HIT 0x%llx\n", static_cast<unsigned long long>(addr + i));
                ++(*hits);
                i += plen - 1;
            }
        }
        addr += want;
    }
    return 0;
}

void cmd_scan(FILE* c, pid_t pid, uint64_t start, uint64_t end,
              const std::vector<uint8_t>& pattern) {
    if (end <= start || end - start > kMaxScanRange) {
        reply(c, "ERR range (max %llu bytes)\n",
              static_cast<unsigned long long>(kMaxScanRange));
        return;
    }
    if (pattern.empty() || pattern.size() > kMaxPattern) {
        reply(c, "ERR pattern (max %zu bytes)\n", kMaxPattern);
        return;
    }
    if (!addr_is_mapped(pid, start, end - start)) {
        reply(c, "ERR unmapped\n");
        return;
    }
    int hits = 0;
    int skipped = 0;
    scan_range(c, pid, start, end, pattern, &hits, &skipped);
    reply(c, "OK count=%d skipped=%d\n", hits, skipped);
    reply(c, "END\n");
}

void cmd_scanmod(FILE* c, pid_t pid, const std::string& module,
                 const std::vector<uint8_t>& pattern) {
    if (pattern.empty() || pattern.size() > kMaxPattern) {
        reply(c, "ERR pattern (max %zu bytes)\n", kMaxPattern);
        return;
    }
    std::vector<uint8_t> buf;
    if (!get_vmmap(pid, buf)) {
        reply(c, "ERR vmmap\n");
        return;
    }
    int hits = 0;
    int skipped = 0;
    uint64_t scanned = 0;
    bool matched = false;
    for_each_vmentry(buf, [&](const struct kinfo_vmentry* v) {
        if (base_name(vme_path(v)) != module) {
            return true;
        }
        if ((v->kve_protection & 1) == 0) { // not readable
            return true;
        }
        matched = true;
        if (scanned >= kMaxScanRange || hits >= kMaxHits) {
            return false;
        }
        uint64_t end = v->kve_end;
        if (end - v->kve_start > kMaxScanRange - scanned) {
            end = v->kve_start + (kMaxScanRange - scanned);
        }
        scan_range(c, pid, v->kve_start, end, pattern, &hits, &skipped);
        scanned += end - v->kve_start;
        return scanned < kMaxScanRange && hits < kMaxHits;
    });
    if (!matched) {
        reply(c, "ERR module notfound\n");
        return;
    }
    reply(c, "OK count=%d skipped=%d\n", hits, skipped);
    reply(c, "END\n");
}

void handle_client(FILE* c) {
    std::string line;
    while (read_line(c, line)) {
        if (line.empty()) {
            continue;
        }
        std::vector<std::string> args;
        size_t pos = 0;
        while (pos < line.size()) {
            const size_t space = line.find(' ', pos);
            if (space == std::string::npos) {
                args.push_back(line.substr(pos));
                break;
            }
            args.push_back(line.substr(pos, space - pos));
            pos = space + 1;
            while (pos < line.size() && line[pos] == ' ') {
                ++pos;
            }
        }
        if (args.empty()) {
            continue;
        }
        const std::string& cmd = args[0];

        if (cmd == "PING") {
            reply(c, "OK pong\n");
        } else if (cmd == "QUIT") {
            reply(c, "OK bye\n");
            return;
        } else if (cmd == "PIDS") {
            cmd_pids(c);
        } else if (cmd == "INFO" && args.size() == 2) {
            pid_t pid = 0;
            if (!parse_pid(args[1], &pid)) {
                reply(c, "ERR pid\n");
            } else {
                cmd_info(c, pid);
            }
        } else if (cmd == "MAPS" && args.size() == 2) {
            pid_t pid = 0;
            if (!parse_pid(args[1], &pid)) {
                reply(c, "ERR pid\n");
            } else {
                cmd_maps(c, pid);
            }
        } else if (cmd == "MODULES" && args.size() == 2) {
            pid_t pid = 0;
            if (!parse_pid(args[1], &pid)) {
                reply(c, "ERR pid\n");
            } else {
                cmd_modules(c, pid);
            }
        } else if ((cmd == "READ" || cmd == "READSTR") && args.size() == 4) {
            pid_t pid = 0;
            uint64_t addr = 0;
            uint64_t len = 0;
            if (!parse_pid(args[1], &pid) ||
                !parse_u64(args[2], &addr, 16) ||
                !parse_u64(args[3], &len, 10)) {
                reply(c, "ERR args\n");
            } else {
                cmd_read(c, pid, addr, len, cmd == "READSTR");
            }
        } else if (cmd == "SCAN" && args.size() == 5) {
            pid_t pid = 0;
            uint64_t start = 0;
            uint64_t end = 0;
            std::vector<uint8_t> pattern;
            if (!parse_pid(args[1], &pid) ||
                !parse_u64(args[2], &start, 16) ||
                !parse_u64(args[3], &end, 16) ||
                !parse_hex_bytes(args[4], pattern)) {
                reply(c, "ERR args\n");
            } else {
                cmd_scan(c, pid, start, end, pattern);
            }
        } else if (cmd == "SCANMOD" && args.size() == 4) {
            pid_t pid = 0;
            std::vector<uint8_t> pattern;
            if (!parse_pid(args[1], &pid) || !parse_hex_bytes(args[3], pattern)) {
                reply(c, "ERR args\n");
            } else {
                cmd_scanmod(c, pid, args[2], pattern);
            }
        } else {
            reply(c, "ERR unknown\n");
        }
    }
}

bool authenticate(FILE* c) {
    std::string line;
    if (!read_line(c, line)) {
        return false;
    }
    const std::string prefix = "AUTH ";
    if (line.compare(0, prefix.size(), prefix) != 0) {
        return false;
    }
    return token_matches(line.substr(prefix.size()));
}

} // namespace

int main() {
    logf("starting (read-only, port %d)", kPort);
    if (!load_or_create_token()) {
        logf("token init failed; refusing to start");
        return 1;
    }

    const int server = socket(AF_INET, SOCK_STREAM, 0);
    if (server < 0) {
        logf("socket failed");
        return 1;
    }
    int one = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(kPort);
    if (bind(server, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
        logf("bind failed");
        close(server);
        return 1;
    }
    if (listen(server, 4) != 0) {
        logf("listen failed");
        close(server);
        return 1;
    }
    logf("listening on 0.0.0.0:%d", kPort);

    for (;;) {
        sockaddr_in peer{};
        socklen_t peer_len = sizeof(peer);
        const int fd = accept(server, reinterpret_cast<sockaddr*>(&peer), &peer_len);
        if (fd < 0) {
            if (errno == EINTR) {
                continue;
            }
            logf("accept failed");
            break;
        }
        timeval tv{};
        tv.tv_sec = kIoTimeoutSec;
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
        setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));

        FILE* c = fdopen(fd, "r+");
        if (!c) {
            close(fd);
            continue;
        }
        setvbuf(c, nullptr, _IOLBF, 0);

        timeval auth_tv{};
        auth_tv.tv_sec = kAuthTimeoutSec;
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &auth_tv, sizeof(auth_tv));

        const char* peer_ip = inet_ntoa(peer.sin_addr);
        if (!authenticate(c)) {
            reply(c, "ERR auth\n");
            logf("auth failure from %s", peer_ip);
            fclose(c);
            continue;
        }
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
        reply(c, "OK memprobe ready\n");
        logf("client %s authenticated", peer_ip);
        handle_client(c);
        fclose(c);
    }

    close(server);
    return 0;
}
