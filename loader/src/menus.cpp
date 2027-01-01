#include "menus.h"
#include "code.h"
#include "log.h"
#include "memory.h"
#include "paths.h"
#include "session.h"
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>

namespace mxb::menus {
namespace {
constexpr uint32_t files = 0x57acf0, file_menus = 0x108; // pointers to the layout files it has loaded, and in each to its menus
constexpr int FILES = 50;
constexpr uint32_t file_open = 0x1572b0, file_close = 0x157f90, files_add = 0x203b60; // map/functions.inc
const uint8_t* follow(const uint8_t* at) { const uint8_t* p = nullptr; return at && mem::read(at, p) ? p : nullptr; }
const uint8_t* file_at(int i) { return follow(session::image() + files + i * 8); } // from 0

// The game opens layout files by name, from its own folder and archives. For the moment it reads this one, it is given the mod's.
const std::string* g_lent = nullptr; // the path
std::string g_lent_name;
void MX_CALL on_open(void*, MxCall* c) { // (out handle, path)
    if (c->after || !g_lent) return;
    std::string asked;
    char letter;
    for (const char* p = reinterpret_cast<const char*>(c->args[1]); asked.size() < 299 && mem::read(p, letter) && letter; ++p) asked += letter;
    const size_t n = asked.size(), m = g_lent_name.size();
    if (n >= m && !_stricmp(asked.c_str() + n - m, g_lent_name.c_str())) c->args[1] = reinterpret_cast<uint64_t>(g_lent->c_str());
}
}

MxResult add(const char* path) {
    if (!path) return MX_BAD_ARGUMENT;
    if (!session::supported()) return MX_UNSUPPORTED;
    const std::filesystem::path from = path;
    const std::string whole = path, name = from.filename().string(), list = (paths::root() / L"cache" / L"menus.ui").string();
    std::error_code ec;
    if (_stricmp(from.extension().string().c_str(), ".mnu") || name.size() > 60 || name.find(' ') != std::string::npos || whole.size() > 250 || list.size() > 250) return MX_BAD_ARGUMENT;
    if (!std::filesystem::is_regular_file(from, ec)) return MX_NOT_FOUND;
    std::filesystem::create_directories(paths::root() / L"cache", ec);
    std::ofstream(paths::root() / L"cache" / L"menus.ui") << "{ addmenu " << name << " }\n";
    int slot = 0, file = 0;
    while (slot < FILES && file_at(slot)) ++slot;
    if (slot == FILES) return MX_UNSUPPORTED;
    uint64_t failed = 1;
    const uint64_t open[] = {reinterpret_cast<uint64_t>(&file), reinterpret_cast<uint64_t>(list.c_str())};
    if (!code::run(file_open, open, 2, &failed) || static_cast<int>(failed)) return MX_NOT_FOUND;
    g_lent = &whole;
    g_lent_name = name;
    code::watch(file_open, on_open, true, true);
    const uint64_t handle = static_cast<uint32_t>(file);
    const bool ran = code::run(files_add, &handle, 1, &failed);
    code::watch(file_open, on_open, false);
    g_lent = nullptr;
    code::run(file_close, &handle, 1, nullptr);
    const uint8_t* added = file_at(slot);
    if (!ran || !added || !follow(added + file_menus)) return MX_CRASHED;
    LOG_INFO("menus added: %s", name.c_str());
    return MX_OK;
}
}
