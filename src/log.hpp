#pragma once

namespace uv {

void log_init(const char* path);
void log_close();
void log_printf(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

} // namespace uv
