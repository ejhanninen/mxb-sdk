#include "mods.h"
#include "code.h"
#include "cost.h"
#include "engine.h"
#include "files.h"
#include "log.h"
#include "looks.h"
#include "memory.h"
#include "menus.h"
#include "paths.h"
#include "session.h"
#include "state.h"
#include "ui.h"
#include "writes.h"
#include "mxb/piboso.h"
#include <windows.h>
#include <algorithm>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>

namespace fs = std::filesystem;

struct MxMod {
    const char* const* loading = nullptr; // its id, only while it starts
    fs::path source;               // the file the user dropped in
    fs::file_time_type stamp{};    // its write time when we loaded it
    HMODULE dll = nullptr;
    void(MX_CALL* stop)(void) = nullptr;
    std::string id, name, version, author, error;
    struct Handler { MxEventFn fn; void* user; bool operator==(const Handler&) const = default; };
    std::vector<Handler> handlers[MX_EVENT_COUNT];
    bool loaded = false;
    mxb::cost::Meter cost;
};

namespace mxb::mods {
namespace {
std::vector<std::unique_ptr<MxMod>> g_mods;
MxCore g_core{};
unsigned g_copy = 0;
ULONGLONG g_next_scan = 0;
std::map<fs::path, fs::file_time_type> g_pending; // changed files, waiting for the compiler to finish writing

// Who called whom when a mod crashed: "mod.dll+0x1234 < mxbsdk.dll+0x99". With the mod's .pdb a debugger turns that into lines.
char g_calls[600];
int note_calls(EXCEPTION_POINTERS* e, DWORD* code) {
    *code = e->ExceptionRecord->ExceptionCode;
    CONTEXT c = *e->ContextRecord;
    int used = 0;
    for (int i = 0; i < 12 && c.Rip && used < static_cast<int>(sizeof g_calls) - 60; ++i) {
        HMODULE m = nullptr;
        char path[MAX_PATH] = "?";
        GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<const char*>(c.Rip), &m);
        if (m) GetModuleFileNameA(m, path, sizeof path);
        const char* slash = strrchr(path, '\\');
        used += snprintf(g_calls + used, sizeof g_calls - used, "%s%.40s+0x%llx", i ? " < " : "", slash ? slash + 1 : path, static_cast<unsigned long long>(c.Rip - reinterpret_cast<uintptr_t>(m)));
        DWORD64 base = 0, frame = 0;
        void* data = nullptr;
        if (const auto* f = RtlLookupFunctionEntry(c.Rip, &base, nullptr)) RtlVirtualUnwind(UNW_FLAG_NHANDLER, base, c.Rip, const_cast<RUNTIME_FUNCTION*>(f), &c, &data, &frame, nullptr);
        else if (!mem::read_anywhere(reinterpret_cast<const void*>(c.Rsp), &c.Rip, 8)) break; // a jump into nowhere: the caller is on the stack
        else c.Rsp += 8;
    }
    return EXCEPTION_EXECUTE_HANDLER;
}

// A mod that crashes is switched off; the game keeps running. These helpers
// hold no C++ objects because SEH and destructors cannot share a function.
bool call_handler(MxEventFn fn, void* user, const void* data, int size, DWORD* code) {
    __try { fn(user, data, size); return true; }
    __except (note_calls(GetExceptionInformation(), code)) { return false; }
}
using StartFn = int(MX_CALL*)(const MxCore*, MxMod*, MxInfo*);
int call_start(StartFn fn, MxMod* mod, MxInfo* info, DWORD* code) {
    __try { return fn(&g_core, mod, info) != 0; }
    __except (note_calls(GetExceptionInformation(), code)) { return -1; }
}
template <class T> bool call(void(MX_CALL* fn)(void*, T*), void* user, T* what, DWORD* code) {
    __try { fn(user, what); return true; }
    __except (note_calls(GetExceptionInformation(), code)) { return false; }
}
bool call_later(void(MX_CALL* fn)(void*), void* user, DWORD* code) {
    __try { fn(user); return true; }
    __except (note_calls(GetExceptionInformation(), code)) { return false; }
}
bool call_stop(void(MX_CALL* fn)(void)) {
    __try { fn(); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

bool valid_id(const char* id) {
    if (!id || !*id || strlen(id) > 64) return false;
    return std::all_of(id, id + strlen(id), [](unsigned char c) { return isalnum(c) || c == '-' || c == '_'; });
}

struct Later { MxMod* mod; void(MX_CALL* fn)(void*); void* user; };
std::mutex g_later_mutex; // mods fill it from threads of their own
std::vector<Later> g_later;
struct Shared { MxMod* mod; const void* thing; };
std::map<std::string, Shared> g_shared; // what mods gave to each other

void unload(MxMod& mod, bool call_mod) {
    state::release(&mod); // give back everything this mod changed
    for (auto& h : mod.handlers) h.clear();
    if (call_mod && mod.stop && !call_stop(mod.stop)) LOG_ERROR("%s crashed while stopping", mod.id.c_str());
    std::erase_if(g_shared, [&](const auto& s) { return s.second.mod == &mod; });
    { const std::lock_guard lock(g_later_mutex); std::erase_if(g_later, [&](const Later& l) { return l.mod == &mod; }); }
    if (mod.dll) { // unless a function of it, put in place of one of the game's, is still being called: then it must stay
        const auto* from = reinterpret_cast<const uint8_t*>(mod.dll);
        const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(from + reinterpret_cast<const IMAGE_DOS_HEADER*>(from)->e_lfanew);
        if (!code::running(from, from + nt->OptionalHeader.SizeOfImage)) FreeLibrary(mod.dll);
    }
    mod.dll = nullptr;
    mod.stop = nullptr;
    mod.loaded = false;
}

void fail(MxMod& mod, std::string why) {
    mod.error = std::move(why);
    LOG_ERROR("%s: %s", mod.source.filename().string().c_str(), mod.error.c_str());
}

void load(MxMod& mod) {
    std::error_code ec;
    mod.error.clear();
    mod.id = mod.name = mod.source.stem().string();
    mod.stamp = fs::last_write_time(mod.source, ec);
    // Load a copy, so the original can be overwritten by the next build.
    const auto copy = paths::root() / L"cache" / (mod.source.stem().wstring() + L"." + std::to_wstring(++g_copy) + L".dll");
    fs::copy_file(mod.source, copy, fs::copy_options::overwrite_existing, ec);
    if (ec) return fail(mod, "could not copy: " + ec.message());
    // Without this, Windows shows a message box for a damaged file and the game hangs behind it.
    DWORD old_mode = 0;
    SetThreadErrorMode(SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX, &old_mode);
    mod.dll = LoadLibraryW(copy.c_str());
    const DWORD error = mod.dll ? 0 : GetLastError();
    SetThreadErrorMode(old_mode, nullptr);
    if (!mod.dll) return fail(mod, "LoadLibrary failed, error " + std::to_string(error));
    const auto start = reinterpret_cast<StartFn>(GetProcAddress(mod.dll, "mx_start"));
    if (!start) {
        const bool old = GetProcAddress(mod.dll, "mxb_mod_load") != nullptr;
        unload(mod, false);
        return fail(mod, old ? "made for the old SDK (mxbsdk.h), which is gone: see docs/guide.md" : "not a mod: mx_start is not exported");
    }
    mod.stop = reinterpret_cast<void(MX_CALL*)(void)>(GetProcAddress(mod.dll, "mx_stop"));

    MxInfo info{};
    DWORD code = 0;
    mod.loading = &info.id; // its files are kept under the id it is about to tell us
    const int ok = [&] { const cost::Running running(&mod.cost); return call_start(start, &mod, &info, &code); }();
    mod.loading = nullptr;
    if (ok < 0) { unload(mod, false); return fail(mod, "crashed while loading"); }
    if (ok == 0) { unload(mod, true); return fail(mod, info.abi ? "refused to load (see its messages above)" : "built for another SDK version: build it again"); }
    if (info.abi != MX_ABI) { unload(mod, true); return fail(mod, "built for another SDK version: build it again"); }
    if (!valid_id(info.id)) { unload(mod, true); return fail(mod, "invalid mod id"); }
    for (auto& other : g_mods)
        if (other.get() != &mod && other->loaded && other->id == info.id) {
            unload(mod, true);
            return fail(mod, "a mod with this id is already loaded");
        }
    mod.id = info.id;
    mod.name = info.name ? info.name : info.id;
    mod.version = info.version ? info.version : "";
    mod.author = info.author ? info.author : "";
    mod.loaded = true;
    LOG_INFO("loaded %s %s", mod.name.c_str(), mod.version.c_str());
}

void crashed(MxMod& mod, const char* place, uint32_t number, DWORD code) { // place: with a %u or %x for the number
    if (*g_calls) LOG_ERROR("%s, from the crash outwards: %s", mod.id.c_str(), g_calls);
    *g_calls = 0;
    unload(mod, false); // its code is in an unknown state: do not call it again
    char in[80], why[140];
    snprintf(in, sizeof in, place, number);
    snprintf(why, sizeof why, "crashed (0x%08lX) in %s and was switched off", code, in);
    fail(mod, why);
}

void dispatch(MxMod& mod, MxEvent event, const void* data, int size) {
    // Copy: a handler may subscribe to more events while running, or stop another one.
    if (mod.handlers[event].empty()) return;
    const cost::Running running(&mod.cost);
    const auto handlers = mod.handlers[event];
    for (const auto& h : handlers) {
        const auto& now = mod.handlers[event];
        if (std::find(now.begin(), now.end(), h) == now.end()) continue;
        DWORD code = 0;
        if (!call_handler(h.fn, h.user, data, size, &code)) return crashed(mod, "event %u", event, code);
    }
}

// --- What the table of mxb.h leads to, as far as it is not done in a file of its own ---
MxResult on(MxMod* m, MxEvent e, MxEventFn fn, void* user) {
    if (!m || !fn || e < 0 || e >= MX_EVENT_COUNT) return MX_BAD_ARGUMENT;
    m->handlers[e].push_back({fn, user});
    return MX_OK;
}
MxResult off(MxMod* m, MxEvent e, MxEventFn fn, void* user) {
    if (!m || !fn || e < 0 || e >= MX_EVENT_COUNT) return MX_BAD_ARGUMENT;
    return std::erase(m->handlers[e], MxMod::Handler{fn, user}) ? MX_OK : MX_NOT_FOUND;
}
// What some events carried last, until they are over.
struct Last { MxEvent event, over; std::vector<uint8_t> data; std::vector<SPluginsTrackSegment_t> segments; bool there = false; };
Last g_last[] = {{MX_EVENT_INIT, MX_EVENT_DEINIT}, {MX_RUN_INIT, MX_RUN_DEINIT}, {MX_TRACK, MX_EVENT_DEINIT}, {MX_RACE_EVENT, MX_RACE_DEINIT},
                 {MX_RACE_SESSION, MX_RACE_DEINIT}, {MX_RACE_SESSION_STATE, MX_RACE_DEINIT}};
void remember(MxEvent event, const void* data, int size) {
    for (auto& l : g_last) {
        if (event == l.over) l.there = false;
        if (event != l.event || !data || size < 1) continue;
        const auto* p = static_cast<const uint8_t*>(data);
        l.data.assign(p, p + size);
        l.there = true;
        if (event != MX_TRACK) continue;
        auto& t = *reinterpret_cast<MxTrack*>(l.data.data()); // it points at the game's own list, which is gone after the call
        const auto* first = static_cast<const SPluginsTrackSegment_t*>(t.segments);
        l.segments.assign(first, first + (first ? t.count : 0));
        t.segments = l.segments.data();
        static float marks[4];
        t.race_data = mem::read_anywhere(t.race_data, marks, sizeof marks) ? marks : nullptr;
    }
}
MxResult last(MxEvent event, const void** data, int* size) {
    if (!data) return MX_BAD_ARGUMENT;
    for (const auto& l : g_last) if (l.event == event && l.there) { *data = l.data.data(); if (size) *size = static_cast<int>(l.data.size()); return MX_OK; }
    return MX_NOT_FOUND;
}
int folder(MxMod* m, char* out, int room) {
    if (!m || !out || room < 1) return -1;
    const fs::path at = paths::root() / L"data" / (m->loading && valid_id(*m->loading) ? *m->loading : m->id);
    std::error_code ec;
    fs::create_directories(at, ec);
    const auto utf8 = at.u8string();
    if (ec) return -1;
    strncpy_s(out, static_cast<size_t>(room), reinterpret_cast<const char*>(utf8.c_str()), _TRUNCATE);
    return static_cast<int>(utf8.size());
}
MxResult share(MxMod* m, const char* name, const void* thing) {
    if (!m || !name || !*name) return MX_BAD_ARGUMENT;
    const auto i = g_shared.find(name);
    if (i != g_shared.end() && i->second.mod != m) return MX_READ_ONLY; // the first one keeps the name
    if (thing) g_shared[name] = {m, thing};
    else if (i != g_shared.end()) g_shared.erase(i);
    return MX_OK;
}
const void* shared(const char* name) { const auto i = name ? g_shared.find(name) : g_shared.end(); return i != g_shared.end() ? i->second.thing : nullptr; }
MxResult later(MxMod* m, void(MX_CALL* fn)(void*), void* user) {
    if (!m || !fn) return MX_BAD_ARGUMENT;
    const std::lock_guard lock(g_later_mutex);
    g_later.push_back({m, fn, user});
    return MX_OK;
}
int send(MxMod* m, const char* name, void* data, int size) {
    static int deep = 0; // two mods that answer each other for ever
    if (!m || !name || size < 0 || (size && !data) || deep > 8) return 0;
    MxSent s{sizeof s, m->id.c_str(), name, data, size, 0};
    int n = 0;
    ++deep;
    for (size_t i = 0; i < g_mods.size() && !s.handled; ++i) if (MxMod& o = *g_mods[i]; &o != m && !o.handlers[MX_SENT].empty()) { ++n; dispatch(o, MX_SENT, &s, sizeof s); }
    --deep;
    return n;
}
// The whole of the memory can hold what a rider must not know during a race, so it stays shut unless the event is offline.
bool offline() { return session::supported() && session::lock_state() == Lock::offline; }
MxCore make_core(const char* game) {
    MxCore c{sizeof(MxCore), MX_ABI, MXBSDK_VERSION, game};
    c.hook = code::hook;
    c.replace = code::replace;
    c.inside = code::inside;
    c.unhook = code::unhook;
    c.function = code::get;
    c.find = code::find;
    c.base = []() -> uint8_t* { return offline() ? const_cast<uint8_t*>(session::image()) : nullptr; };
    c.patch = writes::write;
    c.unpatch = writes::restore;
    c.engine_call = engine::call;
    c.engine_hook = engine::hook;
    c.engine_unhook = engine::unhook;
    c.file_hook = files::hook;
    c.file_unhook = files::unhook;
    c.on = on;
    c.off = off;
    c.last = last;
    c.offline = [] { return offline() ? 1 : 0; };
    c.log = [](MxMod* m, const char* text) { if (m && text) log::write(0, m->id.c_str(), "%s", text); };
    c.folder = folder;
    c.share = share;
    c.shared = shared;
    c.send = send;
    c.later = later;
    c.imgui = ui::raw;
    c.looks = []() -> uint8_t* { return looks::open() ? const_cast<uint8_t*>(session::image()) : nullptr; };
    c.menu_file = [](MxMod* m, const char* path) { return m ? menus::add(path) : MX_BAD_ARGUMENT; };
    c.menus = []() -> uint8_t* { looks::refresh(); /* a button of a page may just have started something */ return looks::unlocked() || looks::menu() ? const_cast<uint8_t*>(session::image()) : nullptr; };
    return c;
}
}

void init(const char* game_version) {
    std::error_code ec;
    for (const auto& f : fs::directory_iterator(paths::root() / L"cache", ec)) fs::remove(f.path(), ec); // stale copies

    g_core = make_core(game_version);
    tick();
}

void shutdown() {
    for (auto& mod : g_mods) if (mod->dll) unload(*mod, true);
    g_mods.clear();
}

void tick() {
    std::vector<Later> due;
    { const std::lock_guard lock(g_later_mutex); due.swap(g_later); }
    for (const Later& l : due) { // a mod may have been unloaded by the one before
        const auto m = std::find_if(g_mods.begin(), g_mods.end(), [&](const auto& o) { return o.get() == l.mod && o->loaded; });
        DWORD code = 0;
        if (m != g_mods.end() && !call_later(l.fn, l.user, &code)) crashed(**m, "what it left for later", 0, code);
    }
    const ULONGLONG now = GetTickCount64();
    if (now < g_next_scan) return;
    g_next_scan = now + 500;
    // Looking through the folder takes milliseconds, which shows as a stutter: only do it when Windows says it changed.
    static HANDLE watch = FindFirstChangeNotificationW((paths::root() / L"mods").c_str(), FALSE, FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_SIZE | FILE_NOTIFY_CHANGE_LAST_WRITE);
    static bool first = true;
    const bool changed = watch == INVALID_HANDLE_VALUE || WaitForSingleObject(watch, 0) == WAIT_OBJECT_0;
    if (!changed && !first && g_pending.empty()) return;
    first = false;
    if (changed && watch != INVALID_HANDLE_VALUE) FindNextChangeNotification(watch); // before looking, so that nothing is missed

    std::error_code ec;
    std::vector<fs::path> files;
    for (const auto& f : fs::directory_iterator(paths::root() / L"mods", ec))
        if (f.is_regular_file(ec) && _wcsicmp(f.path().extension().c_str(), L".dll") == 0) files.push_back(f.path());
    if (ec) return;
    std::sort(files.begin(), files.end()); // same load order every time

    std::erase_if(g_mods, [&](auto& mod) {
        if (std::find(files.begin(), files.end(), mod->source) != files.end()) return false;
        LOG_INFO("%s was removed", mod->id.c_str());
        if (mod->dll) unload(*mod, true);
        return true;
    });
    for (const auto& file : files) {
        const auto it = std::find_if(g_mods.begin(), g_mods.end(), [&](auto& m) { return m->source == file; });
        if (it == g_mods.end()) {
            g_mods.push_back(std::make_unique<MxMod>());
            g_mods.back()->source = file;
            load(*g_mods.back());
            continue;
        }
        const auto stamp = fs::last_write_time(file, ec);
        if (ec || stamp == (*it)->stamp) { g_pending.erase(file); continue; }
        // Changed: reload once the write time has held still for one scan.
        const auto seen = g_pending.find(file);
        if (seen == g_pending.end() || seen->second != stamp) { g_pending[file] = stamp; continue; }
        g_pending.erase(seen);
        LOG_INFO("reloading %s", (*it)->id.c_str());
        if ((*it)->dll) unload(**it, true);
        load(**it);
    }
}

void emit(MxEvent event, const void* data, int size) {
    remember(event, data, size);
    for (auto& mod : g_mods) if (mod->loaded) dispatch(*mod, event, data, size);
}

bool wants(MxEvent event) {
    return std::any_of(g_mods.begin(), g_mods.end(), [&](const auto& m) { return m->loaded && !m->handlers[event].empty(); });
}

namespace {
template <class T> void guarded(MxMod* mod, void(MX_CALL* fn)(void*, T*), void* user, T* what, const char* place, uint32_t number) {
    const cost::Running running(&mod->cost);
    DWORD code = 0;
    if (!call(fn, user, what, &code)) crashed(*mod, place, number, code);
}
}
void call_message(MxMod* mod, MxMessageFn fn, void* user, MxMessage* m) { guarded(mod, fn, user, m, "engine message %u", static_cast<uint32_t>(m->id)); }
void call_code(MxMod* mod, MxCallFn fn, void* user, MxCall* c) {
    if (!mod) return fn(user, c); // the SDK itself
    guarded(mod, fn, user, c, "its hook of 0x%x", c->address);
}
void call_inside(MxMod* mod, MxInsideFn fn, void* user, MxRegisters* r) { guarded(mod, fn, user, r, "its step into 0x%x", r->address); }
void call_file(MxMod* mod, MxFileFn fn, void* user, MxFileValue* v) { guarded(mod, fn, user, v, "a hook of settings files", 0); }
const char* name(const MxMod* mod) { return mod ? mod->name.c_str() : ""; }

void emit_ui() {
    for (auto& mod : g_mods) {
        if (!mod->loaded || mod->handlers[MX_MENU].empty()) continue;
        if (ui::begin_section(mod->name.c_str(), mod->id.c_str())) dispatch(*mod, MX_MENU, nullptr, 0);
        ui::end_section();
    }
}
void emit_windows() {
    for (auto& mod : g_mods) {
        if (!mod->loaded || mod->handlers[MX_WINDOWS].empty()) continue;
        ui::begin_windows(mod->id.c_str());
        dispatch(*mod, MX_WINDOWS, nullptr, 0);
        ui::end_windows();
    }
}

void frame_over() {
    static ULONGLONG next = 0;
    const ULONGLONG now = GetTickCount64();
    const bool second_over = now >= next;
    if (second_over) next = now + 1000;
    cost::frame_over(cost::sdk(), second_over);
    for (auto& m : g_mods) cost::frame_over(m->cost, second_over);
}

std::vector<Summary> list() {
    std::vector<Summary> out;
    for (auto& m : g_mods) out.push_back({m->id, m->name, m->version, m->author, m->error, m->loaded, m->cost.ms, m->cost.worst});
    return out;
}
}
