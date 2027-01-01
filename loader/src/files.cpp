#include "files.h"
#include "code.h"
#include "log.h"
#include "memory.h"
#include "mods.h"
#include "session.h"
#include <windows.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

// The game reads .cfg, .amb, .scl and the like with one function and .ini files with another. It loads a session after telling the
// plugins about it, so by then it is known whether we are offline. Everything it loaded is freed again when the session ends (0x71d00).
namespace mxb::files {
namespace {
constexpr uint32_t cfg_read = 0x156580 /* (slot, out text, name) 0 = found */, ini_read = 0x285e60; /* (file, section, key, out text, room) 0 = found */
constexpr uint32_t slots = 0x566c60, slot_size = 0x118, slot_name = 4;
constexpr uint32_t user_folder = 0x565ee0, mods_folder = 0xe54b44;
struct Hook { MxMod* mod; MxFileFn fn; void* user; };
std::vector<Hook> g_hooks;
int g_changed = 0;

std::string text(const void* from, size_t most) {
    std::string s;
    char c;
    for (const char* p = static_cast<const char*>(from); s.size() < most && mem::read(p, c) && c; ++p) s += c == '\\' ? '/' : c;
    return s;
}
bool starts(const std::string& s, const std::string& with) { return !with.empty() && s.size() >= with.size() && !_strnicmp(s.c_str(), with.c_str(), with.size()); }
// The file as mods see it. Not with the name of the person's folder in it, and nothing at all for what is kept in there: the game writes
// those files itself, so a change could outlive the session.
bool shown(std::string& file) {
    const auto folder = [](uint32_t at) { std::string s = text(session::image() + at, 259); while (!s.empty() && s.back() == '/') s.pop_back(); return s.empty() ? s : s + "/"; };
    if (const auto mods = folder(mods_folder); starts(file, mods)) { file = "mods/" + file.substr(mods.size()); return true; }
    return !starts(file, folder(user_folder));
}
bool loose(const std::string& path) { const DWORD a = GetFileAttributesA(path.c_str()); return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY); }

// How many letters the game has room for. Nearly everywhere 99 or more; names it only compares, and the letters of a font, have less.
int room(const std::string& name) {
    const std::string last = name.substr(name.find_last_of('/') + 1);
    for (const char* s : {"id", "refname", "type", "params", "settingname", "setting", "fontstring", "string", "string2"}) if (!_stricmp(last.c_str(), s)) return 15;
    if (!_stricmp(last.c_str(), "name") && (starts(name, "cam") || name.find("tyre") != std::string::npos)) return 15;
    return 99;
}
// "3", "0.5", "1, 2, 3": each times this
std::string times(const std::string& s, double factor, bool& number) {
    std::string out;
    number = false;
    for (const char* p = s.c_str(); *p;) {
        char* end;
        const double v = strtod(p, &end);
        if (end == p) { number = false; return s; }
        number = true;
        char one[40];
        snprintf(one, sizeof one, "%.9g", v * factor);
        out += one;
        while (*end == ' ' || *end == '\t') ++end;
        if (*end && *end != ',') { number = false; return s; }
        if (*end) { out += ','; ++end; }
        p = end;
    }
    return out;
}

// Gives back whether the game gets something else, in now.
bool ask(std::string file, const std::string& name, bool found, const std::string& stock, int most, std::string& now) {
    const std::string path = file;
    if (!shown(file)) return false;
    const bool packed = !loose(path);
    now = stock;
    bool changed = false;
    const auto all = g_hooks; // a mod may take its own away meanwhile
    for (const auto& h : all) {
        MxFileValue v{sizeof(MxFileValue), file.c_str(), name.c_str(), found || changed, packed && !changed, most, 0, 1, {}};
        if (!v.packed) strncpy_s(v.text, now.c_str(), _TRUNCATE);
        mods::call_file(h.mod, h.fn, h.user, &v);
        v.text[sizeof v.text - 1] = 0;
        if (v.set) {
            bool number;
            times(v.text, 1, number);
            if (static_cast<int>(strlen(v.text)) > (number ? (std::max)(most, 99) : most)) { LOG_ERROR("%s: \"%s\" is too long for %s in %s, which has room for %d letters", mods::name(h.mod), v.text, name.c_str(), file.c_str(), most); continue; }
            now = v.text;
            changed = true;
        }
        if (v.factor != 1 && (found || changed)) {
            bool number;
            const std::string n = times(now, v.factor, number);
            if (number && n.size() < 100) { now = n; changed = true; }
        }
    }
    g_changed += changed;
    return changed;
}

void MX_CALL on_cfg(void*, MxCall* c) {
    if (!c->after || c->args[0] >= 10) return;
    char* out = reinterpret_cast<char*>(c->args[1]);
    const std::string file = text(session::image() + slots + c->args[0] * slot_size + slot_name, 259), name = text(reinterpret_cast<const char*>(c->args[2]), 200);
    if (file.empty() || name.empty() || !out) return;
    std::string now;
    if (!ask(file, name, !static_cast<int>(c->result), c->result ? "" : text(out, 1023), room(name), now)) return;
    memcpy(out, now.c_str(), now.size() + 1);
    c->result = 0;
}
void MX_CALL on_ini(void*, MxCall* c) {
    if (!c->after) return;
    char* out = reinterpret_cast<char*>(c->args[3]);
    const int capacity = static_cast<int>(c->args[4]);
    const std::string file = text(reinterpret_cast<const char*>(c->args[0]), 259), name = text(reinterpret_cast<const char*>(c->args[1]), 100) + "/" + text(reinterpret_cast<const char*>(c->args[2]), 100);
    const bool found = !(c->result & 0xff);
    if (file.empty() || !out || capacity < 2) return;
    std::string now;
    if (!ask(file, name, found, found ? text(out, static_cast<size_t>(capacity) - 1) : "", (std::min)(capacity - 1, 255), now) || static_cast<int>(now.size()) >= capacity) return;
    memcpy(out, now.c_str(), now.size() + 1);
    c->result = 0;
}
void watch() {
    static bool on = false;
    if (on == !g_hooks.empty()) return;
    on = !on;
    code::watch(cfg_read, on_cfg, on);
    code::watch(ini_read, on_ini, on);
}
}

MxResult hook(MxMod* mod, MxFileFn fn, void* user) { // may be set up early; it runs only while unlocked
    if (!mod || !fn) return MX_BAD_ARGUMENT;
    if (!session::supported()) return MX_UNSUPPORTED;
    g_hooks.push_back({mod, fn, user});
    watch();
    return MX_OK;
}
MxResult unhook(MxMod* mod, MxFileFn fn, void* user) {
    if (!mod) return MX_BAD_ARGUMENT;
    const auto gone = std::erase_if(g_hooks, [&](const Hook& h) { return h.mod == mod && (!fn || (h.fn == fn && h.user == user)); });
    watch();
    return gone ? MX_OK : MX_NOT_FOUND;
}
void release(MxMod* mod) { std::erase_if(g_hooks, [&](const Hook& h) { return h.mod == mod; }); watch(); }
bool physics_changed() { return g_changed > 0; }
void clear() { g_changed = 0; }
}
