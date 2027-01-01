#include "log.h"
#include <windows.h>
#include <cstdarg>
#include <cstdio>

namespace mxb::log {
namespace {
FILE* g_file = nullptr;
std::deque<std::string> g_recent;
}

void open(const std::wstring& path) { g_file = _wfsopen(path.c_str(), L"w", _SH_DENYWR); }

void close() {
    if (g_file) fclose(g_file);
    g_file = nullptr;
}

void write(int level, const char* who, const char* fmt, ...) {
    char text[1024];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof text, fmt, args);
    va_end(args);

    SYSTEMTIME t;
    GetLocalTime(&t);
    char line[1200];
    snprintf(line, sizeof line, "%02d:%02d:%02d.%03d %-5s [%s] %s", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds,
             level == 2 ? "ERROR" : level == 1 ? "WARN" : "INFO", who, text);
    if (g_file) {
        fputs(line, g_file);
        fputc('\n', g_file);
        fflush(g_file); // the log must survive a crash
    }
    g_recent.emplace_back(line);
    if (g_recent.size() > 200) g_recent.pop_front();
}

const std::deque<std::string>& recent() { return g_recent; }
}
