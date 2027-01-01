#include "paths.h"
#include <windows.h>

namespace mxb::paths {
static std::filesystem::path g_root;
const std::filesystem::path& root() { return g_root; }
void init(void* loader_module) {
    wchar_t buffer[MAX_PATH * 4];
    const DWORD n = GetModuleFileNameW(static_cast<HMODULE>(loader_module), buffer, static_cast<DWORD>(std::size(buffer)));
    g_root = std::filesystem::path(std::wstring(buffer, n)).parent_path() / L"mxbsdk";
    std::error_code ec;
    for (auto* dir : {L"mods", L"config", L"cache"}) std::filesystem::create_directories(g_root / dir, ec);
}
}
