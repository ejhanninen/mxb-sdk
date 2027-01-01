#include "writes.h"
#include "code.h"
#include "game.h"
#include "log.h"
#include "looks.h"
#include "memory.h"
#include "mods.h"
#include "session.h"
#include <windows.h>
#include <algorithm>
#include <cstring>
#include <map>
#include <vector>

namespace mxb::writes {
namespace {
// One stretch of memory that a mod wrote. They never overlap.
struct Stretch { MxMod* mod; std::vector<uint8_t> stock, written; };
std::map<uint8_t*, Stretch> g_written;
constexpr int MOST = 16 << 20;

const uint8_t* image() { return session::image(); }
const mem::Image& game_image() { static const mem::Image i = mem::main_image(); return i; }
bool in_game(const uint8_t* p) { const auto& g = game_image(); return p >= g.base && p < g.base + g.size; }
bool in_code(const uint8_t* p) { const auto& t = game_image().text; return p >= t.data() && p < t.data() + t.size(); }

bool put(uint8_t* p, const uint8_t* data, size_t size) {
    if (!in_game(p)) return mem::write(p, data, size);
    MEMORY_BASIC_INFORMATION m;
    if (!VirtualQuery(p, &m, sizeof m)) return false;
    if (m.Protect & (PAGE_READWRITE | PAGE_WRITECOPY)) return mem::write(p, data, size);
    DWORD old, now;
    if (!VirtualProtect(p, size, in_code(p) ? PAGE_EXECUTE_READWRITE : PAGE_READWRITE, &old)) return false;
    memcpy(p, data, size);
    VirtualProtect(p, size, old, &now);
    if (in_code(p)) FlushInstructionCache(GetCurrentProcess(), p, size);
    return true;
}
// What the lock itself goes by, and code that stays shut.
bool off_limits(const uint8_t* p, size_t size) {
    if (!in_game(p)) return false;
    const auto at = static_cast<uint32_t>(p - image());
    const auto* b = session::build();
    for (const uint32_t cell : {b->transport, b->session_mode}) if (at < cell + 4 && at + size > cell) return true;
    return in_code(p) && (code::closed(at, static_cast<uint32_t>(size)) || code::hooked(at, static_cast<uint32_t>(size)));
}
// Makes sure a stretch begins exactly at p, by cutting the one p lies in.
void cut(uint8_t* p) {
    auto it = g_written.upper_bound(p);
    if (it == g_written.begin()) return;
    --it;
    Stretch& s = it->second;
    const size_t from = p - it->first;
    if (!from || from >= s.stock.size()) return;
    Stretch rest{s.mod, {s.stock.begin() + from, s.stock.end()}, {s.written.begin() + from, s.written.end()}};
    s.stock.resize(from);
    s.written.resize(from);
    g_written.emplace(p, std::move(rest));
}
// Puts back what still is as the mod left it. What the game wrote there since is the game's.
bool give_back(uint8_t* p, const Stretch& s) {
    std::vector<uint8_t> now(s.written.size());
    if (!mem::read_anywhere(p, now.data(), now.size())) return true; // that memory is gone
    if (now != s.written) return false;
    put(p, s.stock.data(), s.stock.size());
    return true;
}
template <class F> void end(F which) {
    for (auto it = g_written.begin(); it != g_written.end();) {
        if (which(it->first, it->second)) { give_back(it->first, it->second); it = g_written.erase(it); }
        else ++it;
    }
}
}

MxResult write(MxMod* mod, void* address, const void* data, int size) {
    auto* const p = static_cast<uint8_t*>(address);
    if (!mod || !p || !data || size < 1 || size > MOST) return MX_BAD_ARGUMENT;
    if (!session::supported()) return MX_UNSUPPORTED;
    looks::refresh();
    if (!looks::may(looks::field(p, size))) return MX_LOCKED;
    MEMORY_BASIC_INFORMATION m;
    if (!VirtualQuery(p, &m, sizeof m) || m.State != MEM_COMMIT) return MX_NOT_FOUND;
    if (!in_game(p) && m.Type == MEM_IMAGE) return MX_READ_ONLY; // Windows, the driver, the SDK, other mods
    if (off_limits(p, size)) return MX_UNSUPPORTED;
    std::vector<uint8_t> now(size);
    if (!mem::read_anywhere(p, now.data(), now.size())) return MX_NOT_FOUND;
    const auto* const bytes = static_cast<const uint8_t*>(data);
    cut(p);
    cut(p + size);
    if (!put(p, bytes, size)) return MX_READ_ONLY;
    // Where something was written before, the first content is kept, unless the game has changed it since.
    uint8_t* at = p;
    for (auto it = g_written.lower_bound(p); at < p + size;) {
        const bool here = it != g_written.end() && it->first == at;
        const size_t n = here ? it->second.stock.size() : (it != g_written.end() ? std::min(it->first, p + size) : p + size) - at;
        const auto *old = now.data() + (at - p), *next = bytes + (at - p);
        if (here) {
            Stretch& s = it->second;
            for (size_t i = 0; i < n; ++i) if (old[i] != s.written[i]) s.stock[i] = old[i];
            s.written.assign(next, next + n);
            s.mod = mod;
            ++it;
        } else g_written.emplace_hint(it, at, Stretch{mod, {old, old + n}, {next, next + n}});
        at += n;
    }
    return MX_OK;
}
MxResult restore(MxMod* mod, void* address, int size) {
    auto* const p = static_cast<uint8_t*>(address);
    if (!mod || (p && size < 1)) return MX_BAD_ARGUMENT;
    if (p) { cut(p); cut(p + size); }
    const size_t before = g_written.size();
    end([&](uint8_t* at, const Stretch& s) { return s.mod == mod && (!p || (at >= p && at < p + size)); });
    return before == g_written.size() && p ? MX_NOT_FOUND : MX_OK;
}

size_t count() { return g_written.size(); }
size_t matter() { return static_cast<size_t>(std::count_if(g_written.begin(), g_written.end(), [](const auto& w) { return !looks::field(w.first, w.second.stock.size()); })); }
void sync() { // when the session is no longer offline for sure, all of it goes back but the looks; and those too when there is none
    if (g_written.empty()) return;
    looks::refresh();
    if (!looks::unlocked()) end([](uint8_t* p, const Stretch& s) { return !looks::open() || !looks::field(p, s.stock.size()); });
}
void release(MxMod* mod) { end([&](uint8_t*, const Stretch& s) { return s.mod == mod; }); }
void clear() {
    for (const auto& [at, s] : g_written) give_back(at, s);
    g_written.clear();
}
}
