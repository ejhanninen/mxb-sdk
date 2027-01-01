#include "engine.h"
#include "cost.h"
#include "game.h"
#include "log.h"
#include "looks.h"
#include "memory.h"
#include "mods.h"
#include "render.h"
#include "session.h"
#include <windows.h>
#include <algorithm>
#include <cstdarg>
#include <cstring>
#include <utility>
#include <vector>

namespace mxb::engine {
namespace {
struct Message { int id; const char *arguments, *module; bool open; };
constexpr bool open = true, shut = false;
constexpr Message g_messages[] = {
#define X(id, arguments, module, name, access, used) {id, arguments, module, access},
#include "messages.inc"
#undef X
};
constexpr int ID_COUNT = g_messages[std::size(g_messages) - 1].id + 1;

struct Hook { MxMod* mod; MxMessageFn fn; void* user; };
std::vector<Hook> g_hooks[ID_COUNT];
int g_hook_count = 0;
void* g_original = nullptr; // set while we stand in front of the engine

// Thousands of messages pass per frame, so the lock is not worked out for each one. It is worked out
// again in sync(), which runs every frame and on every plugin callback, and after every network message.
constexpr int NETWORK_FIRST = 785, NETWORK_LAST = 906;

const Message* lookup(int id) {
    const auto it = std::lower_bound(std::begin(g_messages), std::end(g_messages), id, [](const Message& m, int v) { return m.id < v; });
    return it != std::end(g_messages) && it->id == id ? &*it : nullptr;
}

// Is it one that stays open online? Asked for every message that passes.
bool harmless(int id) {
    static const auto all = [] { std::vector<bool> v(ID_COUNT); for (const auto& m : g_messages) v[m.id] = m.open && looks::module(m.module); return v; }();
    return id >= 0 && id < ID_COUNT && all[id];
}

// The engine is a function with a variable argument list: every argument is one 8-byte slot.
template <size_t> using Slot = uint64_t;
template <size_t... I> uint64_t invoke(void* target, int id, const uint64_t* a, std::index_sequence<I...>) {
    return reinterpret_cast<uint64_t (*)(int, Slot<I>...)>(target)(id, a[I]...);
}
uint64_t invoke(void* target, int id, const uint64_t* args) { return invoke(target, id, args, std::make_index_sequence<MX_SLOTS>()); }

void** cell() {
    const auto* b = session::build();
    return b ? reinterpret_cast<void**>(const_cast<uint8_t*>(session::image()) + b->dispatcher) : nullptr;
}
uint64_t forward(int id, ...);

// The engine's function, or nullptr when it is not the one we know.
void* target() {
    if (g_original) return g_original;
    void *now, **c = cell();
    if (!c || !mem::read(c, now)) return nullptr;
    return now == session::image() + session::build()->dispatch_code ? now : nullptr;
}

void run_hooks(MxMessage& m) {
    const auto hooks = g_hooks[m.id]; // a handler may add or remove some, and a mod that crashes is unloaded
    for (size_t i = 0; i < hooks.size(); ++i) {
        const auto& h = hooks[m.after ? hooks.size() - 1 - i : i]; // afterwards the last one first: each puts back what it found
        const auto& now = g_hooks[m.id];
        if (std::any_of(now.begin(), now.end(), [&](const Hook& o) { return o.mod == h.mod && o.fn == h.fn && o.user == h.user; }))
            mods::call_message(h.mod, h.fn, h.user, &m);
    }
}

uint64_t forward(int id, ...) {
    // Copies more slots than most messages have; the rest is whatever the caller has on its stack.
    uint64_t args[MX_SLOTS];
    va_list list;
    va_start(list, id);
    for (auto& a : args) a = va_arg(list, uint64_t);
    va_end(list);

    void* const engine = g_original ? g_original : target();
    const bool watched = id >= 0 && id < ID_COUNT && !g_hooks[id].empty(), render = id == game::render_message && render::wanted();
    if (id >= NETWORK_FIRST && id <= NETWORK_LAST) {
        const uint64_t result = invoke(engine, id, args);
        const bool was = looks::unlocked();
        looks::refresh();
        if (was && !looks::unlocked() && closed) closed();
        return result;
    }
    if ((!watched && !render) || !looks::may(harmless(id))) return invoke(engine, id, args);

    MxMessage m{id, 0, args, 0, 0};
    if (watched) run_hooks(m);
    if (!m.handled) {
        if (render) { const cost::Running running(&cost::sdk()); render::before(); }
        { const cost::Running running(nullptr); m.result = invoke(engine, id, args); }
        if (render) { const cost::Running running(&cost::sdk()); render::after(); }
    }
    m.after = 1;
    if (watched) run_hooks(m);
    return m.result;
}

void step_in() {
    void** c = cell();
    void* stock = target();
    if (!c || !stock) return;
    // Our code may still be on the stack when the game unloads plugins, so stay in memory until it exits.
    static HMODULE self = nullptr;
    if (!self) GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, reinterpret_cast<LPCWSTR>(&forward), &self);
    void* ours = reinterpret_cast<void*>(&forward);
    if (self && mem::write(c, &ours, sizeof ours)) { g_original = stock; LOG_INFO("engine hook on"); }
}
void step_out() {
    void *now, **c = cell();
    if (!mem::read(c, now) || now != reinterpret_cast<void*>(&forward)) return; // someone hooked after us: stay, forwarding only
    if (mem::write(c, &g_original, sizeof g_original)) { g_original = nullptr; LOG_INFO("engine hook off"); }
}

MxResult check(const MxMod* mod, int message) {
    const Message* m = lookup(message);
    if (!mod || !m) return MX_BAD_ARGUMENT;
    if (!m->open || !target()) return MX_UNSUPPORTED;
    looks::refresh();
    return looks::may(harmless(message)) || (looks::menu() && std::string_view(m->module) == "menus") ? MX_OK : MX_LOCKED;
}
}

MxResult call(MxMod* mod, int message, const uint64_t* args, int n, uint64_t* result) {
    if (n < 0 || n > MX_SLOTS || (n && !args)) return MX_BAD_ARGUMENT;
    if (const auto r = check(mod, message); r != MX_OK) return r;
    if (n < static_cast<int>(strlen(lookup(message)->arguments))) return MX_BAD_ARGUMENT; // it would read garbage
    uint64_t slots[MX_SLOTS]{};
    std::copy_n(args, n, slots);
    const uint64_t value = invoke(target(), message, slots);
    if (result) *result = value;
    return MX_OK;
}

MxResult hook(MxMod* mod, int message, MxMessageFn fn, void* user) {
    if (!fn) return MX_BAD_ARGUMENT;
    if (const auto r = check(mod, message); r != MX_OK && r != MX_LOCKED) return r; // may be set up early; runs only while unlocked
    g_hooks[message].push_back({mod, fn, user});
    ++g_hook_count;
    sync();
    return MX_OK;
}

static void drop(MxMod* mod, int message) {
    g_hook_count -= static_cast<int>(std::erase_if(g_hooks[message], [&](const Hook& h) { return h.mod == mod; }));
}
MxResult unhook(MxMod* mod, int message) {
    if (!mod || !lookup(message)) return MX_BAD_ARGUMENT;
    drop(mod, message);
    sync();
    return MX_OK;
}
void release(MxMod* mod) {
    if (g_hook_count) for (int i = 0; i < ID_COUNT; ++i) drop(mod, i);
    sync();
}

void (*closed)() = nullptr;

void sync() {
    looks::refresh();
    const bool all = looks::unlocked();
    bool some = all && g_hook_count > 0;
    if (!some && g_hook_count > 0) for (int id = 0; id < ID_COUNT && !some; ++id) some = !g_hooks[id].empty() && harmless(id);
    const bool wanted = looks::open() && (some || render::wanted());
    if (wanted && !g_original) step_in();
    if (!wanted && g_original) step_out();
}
}
