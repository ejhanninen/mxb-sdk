#pragma once
#include <deque>
#include <string>

namespace mxb::log {
void open(const std::wstring& path);
void close();
void write(int level, const char* who, const char* fmt, ...);
const std::deque<std::string>& recent(); // newest last, for the menu
}
#define LOG_INFO(...) ::mxb::log::write(0, "sdk", __VA_ARGS__)
#define LOG_WARN(...) ::mxb::log::write(1, "sdk", __VA_ARGS__)
#define LOG_ERROR(...) ::mxb::log::write(2, "sdk", __VA_ARGS__)
