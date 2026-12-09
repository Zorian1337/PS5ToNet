#pragma once

namespace uv {

// Opens the log sink. `truncate` starts a fresh file instead of appending,
// which the one-shot probe build uses so each run is a clean report.
// Returns true only when the file actually opened; on failure the reason is
// available from log_open_error() (mirrored to klog/stdout by the caller).
bool log_init(const char* path, bool truncate = false);

// Human-readable reason the last log_init() call failed to open its file.
// Empty when the last call succeeded.
const char* log_open_error();

void log_close();
void log_printf(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

} // namespace uv
