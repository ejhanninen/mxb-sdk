#include "code.h"
#include "log.h"
#include "looks.h"
#include "memory.h"
#include "mods.h"
#include "session.h"
#include <MinHook.h>
#include <hde/hde64.h>
#include <windows.h>
#include <algorithm>
#include <array>
#include <cstring>
#include <iterator>
#include <memory>
#include <unordered_map>
#include <vector>

namespace mxb::code {
namespace {
constexpr uint32_t g_known[] = { // in order
#define KNOWN(address, name, what) address,
#define CLOSED(address, end)
#define CALL_ONLY(address)
#include "functions.inc"
#undef KNOWN
#undef CLOSED
};
struct Range { uint32_t from, to; };
constexpr Range g_closed[] = { // in order
#define KNOWN(address, name, what)
#define CLOSED(address, end) {address, end},
#include "functions.inc"
#undef CLOSED
#undef CALL_ONLY
};
constexpr uint32_t g_call_only[] = {
#define CLOSED(address, end)
#define CALL_ONLY(address) address,
#include "functions.inc"
#undef KNOWN
#undef CLOSED
#undef CALL_ONLY
};

struct Frame { // code_entry.asm knows this layout
    float xmm[6][4];
    uint64_t ints[4], rax;
    uint64_t* stack; // the caller's: where to go back to, then the arguments
    uint64_t number, result;
    float result_xmm[4];
    uint64_t args[MX_SLOTS];
    uint64_t watched, target, r10, r11;
    float keep[6][4];
};
static_assert(sizeof(Frame) == 560 && offsetof(Frame, args) == 176 && offsetof(Frame, watched) == 432 && MX_SLOTS == 32);

struct Watcher { MxMod* mod; MxCallFn before, after; void* user; const MxFilter* only; bool operator==(const Watcher&) const = default; };
struct Halfway { MxMod* mod; MxInsideFn fn; void* user; bool operator==(const Halfway&) const = default; };
struct Link { MxMod* mod; void* function; void** previous; };
constexpr int JUMP = 5; // bytes
struct Hook { // kept until the program ends: the way back may still go through it
    uint32_t address;
    uint32_t function;        // where the function begins: the same, unless it is a step into the middle of it
    uint32_t taken = 16;      // bytes that belong to the jump and what it pushed away
    uint8_t stock[JUMP]{};    // what is there without the jump
    void* original = nullptr; // MinHook's copy of the beginning, which jumps on into the rest
    bool on = false, busy = false;
    bool anywhere = false; // the SDK itself needs it, also online
    uint32_t turn = 1; // goes up when the row of watchers changes
    std::vector<Watcher> watchers;
    std::vector<Halfway> halfway;
    std::vector<Link> links; // each calls the one before it through its own `previous`
    bool wanted() const { return !watchers.empty() || !links.empty() || !halfway.empty(); }
    bool middle() const { return function != address; }
};
constexpr int DOORS = 4096; // of each kind, as in code_entry.asm
std::vector<std::unique_ptr<Hook>> g_hooks; // by the number of its door
std::unordered_map<uint32_t, Hook*> g_by_address;
DWORD g_thread = 0; // the game's main one: mods are only ever called there
bool g_ready = false;

uint8_t* image() { return const_cast<uint8_t*>(session::image()); }
// The filter belongs to the mod and the argument to the game: neither has to be a good address.
bool passes(const MxFilter* only, const uint64_t* first_four, const uint64_t* rest) {
    if (!only) return true;
    __try {
        const int n = only->count, slot = only->slot;
        if (n <= 0 || slot < 0 || slot >= MX_SLOTS) return n < 0;
        uint64_t v = slot < 4 ? first_four[slot] : rest[slot - 4];
        if (only->behind >= 0) v = *reinterpret_cast<const uint64_t*>(v + only->behind);
        const uint64_t* all = only->values;
        if (n <= MX_ANY_ORDER) { for (int i = 0; i < n; ++i) if (all[i] == v) return true; return false; }
        int low = 0, high = n; // in ascending order: half of them at a time
        while (low < high) { const int middle = (low + high) / 2; if (all[middle] < v) low = middle + 1; else high = middle; }
        return low < n && all[low] == v;
    } __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) { return false; }
}
// Who is told, as bits. Whoever saw the call begin also sees it end, so this is remembered; the last bit stands for all further on.
constexpr size_t LAST = 31;
uint32_t who(const Hook& h, const uint64_t* first_four, const uint64_t* rest) {
    uint32_t bits = 0;
    if (!looks::code(h.function)) {
        if (h.anywhere) for (size_t i = 0; i < h.watchers.size(); ++i) if (!h.watchers[i].mod) bits |= 1u << (std::min)(i, LAST);
        return bits;
    }
    for (size_t i = 0; i < h.watchers.size(); ++i) if (passes(h.watchers[i].only, first_four, rest)) bits |= 1u << (std::min)(i, LAST);
    return bits;
}
// Every watcher gets its turn, unless an earlier one took it away. Afterwards the last one comes first, so that each puts back what it found. A mod may add or remove some, and one that crashes is unloaded.
void tell(Hook& h, MxCall& c, uint32_t bits) {
    std::array<Watcher, 8> few;
    std::vector<Watcher> many;
    const size_t n = h.watchers.size();
    if (n > few.size()) many = h.watchers; else std::copy(h.watchers.begin(), h.watchers.end(), few.begin());
    const Watcher* all = n > few.size() ? many.data() : few.data();
    h.busy = true;
    for (size_t k = 0; k < n; ++k) {
        const size_t i = c.after ? n - 1 - k : k;
        const Watcher w = all[i];
        const MxCallFn fn = c.after ? w.after : w.before;
        if (!fn || !(bits >> (std::min)(i, LAST) & 1) || (i >= LAST && !passes(w.only, c.args, c.args + 4))) continue;
        if (!k || std::find(h.watchers.begin(), h.watchers.end(), w) != h.watchers.end()) mods::call_code(w.mod, fn, w.user, &c);
    }
    h.busy = false;
}
Hook* find(uint32_t address) {
    const auto i = g_by_address.find(address);
    return i == g_by_address.end() ? nullptr : i->second;
}
}
}

extern "C" {
extern const uint8_t mxb_code_doors[], mxb_inside_doors[];
void mxb_code_call(void* function, mxb::code::Frame*);

void* mxb_code_before(mxb::code::Frame* f) {
    using namespace mxb::code;
    Hook& h = *g_hooks[f->number];
    const uint64_t* const from = f->stack + 5; // behind the way back and the room for the first four
    const auto next = [&] { return h.links.empty() ? h.original : h.links.back().function; };
    const uint32_t bits = !h.watchers.empty() && !h.busy && GetCurrentThreadId() == g_thread ? who(h, f->ints, from) : 0;
    f->watched = 0;
    if (!bits && h.links.empty()) return h.original; // code_entry.asm goes straight on into the game's own function, as if nobody had looked
    memcpy(f->args, f->ints, sizeof f->ints);
    const auto* const top = static_cast<const uint64_t*>(reinterpret_cast<const NT_TIB*>(NtCurrentTeb())->StackBase);
    memcpy(f->args + 4, from, std::clamp<ptrdiff_t>(top - from, 0, MX_SLOTS - 4) * 8); // the first function of a thread has less above it
    f->watched = static_cast<uint64_t>(h.turn) << 32 | bits; // never 0: a replacement does not leave the registers as the game's callers expect
    if (!bits) return next();
    MxCall c{sizeof(MxCall), 0, h.address, reinterpret_cast<const void*>(f->stack[0]), f->args, f->xmm};
    tell(h, c, bits);
    if (!c.handled) return next(); // asked only now: a mod that crashed is gone, and its replacement with it
    f->result = c.result;
    memcpy(f->result_xmm, c.decimal, sizeof c.decimal);
    return nullptr;
}
void mxb_code_after(mxb::code::Frame* f) {
    using namespace mxb::code;
    Hook& h = *g_hooks[f->number];
    if (!static_cast<uint32_t>(f->watched) || h.watchers.empty() || h.busy) return;
    MxCall c{sizeof(MxCall), 1, h.address, reinterpret_cast<const void*>(f->stack[0]), f->args, f->xmm, f->result};
    memcpy(c.decimal, f->result_xmm, sizeof c.decimal);
    tell(h, c, f->watched >> 32 == h.turn ? static_cast<uint32_t>(f->watched) : who(h, f->args, f->args + 4));
    f->result = c.result;
    memcpy(f->result_xmm, c.decimal, sizeof c.decimal);
}
// Halfway through a function. `way` is where code_entry.asm goes on afterwards; meanwhile the place in the game, so that whoever looks at the stack finds his way.
void mxb_code_inside(MxRegisters* r, uint64_t number, uint64_t* way) {
    using namespace mxb::code;
    Hook& h = *g_hooks[number];
    *way = reinterpret_cast<uint64_t>(image() + h.address);
    if (!h.halfway.empty() && !h.busy && GetCurrentThreadId() == g_thread && mxb::looks::code(h.function)) {
        r->address = h.address;
        const auto all = h.halfway; // one may go while they run
        h.busy = true;
        for (const Halfway& w : all) if (std::find(h.halfway.begin(), h.halfway.end(), w) != h.halfway.end()) mxb::mods::call_inside(w.mod, w.fn, w.user, r);
        h.busy = false;
    }
    *way = reinterpret_cast<uint64_t>(h.original);
}
}

namespace mxb::code {
namespace {
bool ready() {
    if (g_ready) return true;
    // The way back of a call can still lead through this file when the game unloads its plugins: stay until it exits.
    HMODULE self;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, reinterpret_cast<LPCWSTR>(&ready), &self);
    const auto r = MH_Initialize();
    g_thread = GetCurrentThreadId();
    return g_ready = r == MH_OK || r == MH_ERROR_ALREADY_INITIALIZED;
}
// Joins the row of replacements together again.
void connect(Hook& h) {
    void* before = h.original;
    for (auto& l : h.links) { mem::write(l.previous, &before, sizeof before); before = l.function; }
}
// Puts the jump in where somebody needs it, and the game's own bytes back everywhere else. All at once: it stops the other threads for a moment.
bool apply() {
    bool any = false, ok = true;
    looks::refresh();
    for (auto& h : g_hooks) {
        const bool on = h->wanted() && (h->anywhere || looks::code(h->function));
        if (on == h->on || !h->original) continue;
        void* target = image() + h->address;
        if ((on ? MH_QueueEnableHook(target) : MH_QueueDisableHook(target)) == MH_OK) { h->on = on; any = true; }
        else ok = false;
    }
    if (any && MH_ApplyQueued() != MH_OK) { LOG_ERROR("could not change the game's code"); ok = false; }
    return ok;
}
// One jump must not lie on another one that is in use.
bool free_for(uint32_t from, uint32_t size) {
    const auto other = std::find_if(g_hooks.begin(), g_hooks.end(), [&](const auto& h) { return h->address != from && h->original && h->wanted() && from < h->address + h->taken && from + size > h->address; });
    if (other != g_hooks.end()) LOG_ERROR("0x%x is too close to 0x%x, which is hooked already", from, (*other)->address);
    return other == g_hooks.end();
}
Hook* prepare(uint32_t address, MxResult& why, uint32_t function = 0, uint32_t taken = 16) {
    why = MX_UNSUPPORTED;
    if (Hook* h = find(address)) return h->original && free_for(address, h->taken) ? h : nullptr;
    if (!ready() || g_hooks.size() >= DOORS || !free_for(address, taken)) return nullptr;
    auto h = std::make_unique<Hook>();
    h->address = address;
    h->function = function ? function : address;
    h->taken = taken;
    memcpy(h->stock, image() + address, sizeof h->stock);
    void* const door = const_cast<uint8_t*>(h->middle() ? mxb_inside_doors : mxb_code_doors) + g_hooks.size() * 16;
    if (const auto r = MH_CreateHook(image() + address, door, &h->original); r != MH_OK) {
        LOG_ERROR("%s 0x%x cannot be hooked: %s", function ? "place" : "function", address, MH_StatusToString(r));
        h->original = nullptr;
    }
    g_by_address[address] = h.get();
    g_hooks.push_back(std::move(h)); // also one that failed: no need to try again
    return g_hooks.back()->original ? g_hooks.back().get() : nullptr;
}
MxResult check(const MxMod* mod, uint32_t address, bool to_hook) {
    if (!mod) return MX_BAD_ARGUMENT;
    if (!session::supported()) return MX_UNSUPPORTED;
    const State s = state(address);
    if (s == State::none) return MX_NOT_FOUND;
    if (s == State::closed || (to_hook && s == State::call_only)) return MX_UNSUPPORTED;
    looks::refresh();
    return looks::code(address) ? MX_OK : MX_LOCKED;
}
// Says why in the log: a mod may not have asked.
MxResult refuse(const MxMod* mod, uint32_t address, MxResult r, const char* why = nullptr) {
    if (!why && r != MX_LOCKED) why = r == MX_NOT_FOUND ? "no function begins there" : r == MX_UNSUPPORTED ? "that function is closed" : "something is missing";
    if (why) LOG_ERROR("%s: 0x%x: %s", mod ? mods::name(mod) : "?", address, why);
    return r;
}
bool guarded(void* function, Frame* f, DWORD* why) {
    __try { mxb_code_call(function, f); return true; }
    __except (*why = GetExceptionCode(), EXCEPTION_EXECUTE_HANDLER) { return false; }
}
}

bool closed(uint32_t address, uint32_t size) {
    const auto r = std::upper_bound(std::begin(g_closed), std::end(g_closed), address, [](uint32_t a, const Range& x) { return a < x.to; });
    return r != std::end(g_closed) && r->from < address + size;
}
bool hooked(uint32_t address, uint32_t size) {
    return std::any_of(g_hooks.begin(), g_hooks.end(), [&](const auto& h) { return h->on && address < h->address + h->taken && address + size > h->address - 5; }); // the jump of a very short one starts in the gap above it
}
// Windows has a list of all functions that use the stack, in order. Big ones are in there in several parts: the later ones point back to the first.
const RUNTIME_FUNCTION* part_with(uint32_t address, uint32_t& begin) {
    DWORD64 base;
    const auto* f = RtlLookupFunctionEntry(reinterpret_cast<DWORD64>(image() + address), &base, nullptr);
    if (!f || base != reinterpret_cast<DWORD64>(image())) return nullptr;
    const auto* first = f;
    for (int i = 0; i < 16; ++i) {
        const uint8_t* unwind = image() + first->UnwindData;
        if (!(*unwind >> 3 & UNW_FLAG_CHAININFO)) break;
        first = reinterpret_cast<const RUNTIME_FUNCTION*>(unwind + 4 + ((unwind[2] + 1) & ~1) * 2);
    }
    begin = first->BeginAddress;
    return f;
}
State state(uint32_t address) {
    if (!session::supported()) return State::none;
    if (closed(address)) return State::closed;
    if (std::find(std::begin(g_call_only), std::end(g_call_only), address) != std::end(g_call_only)) return State::call_only;
    if (const Hook* h = find(address)) return h->middle() ? State::none : h->original ? State::open : State::call_only; // what is around it may look different now
    static const mem::Image game = mem::main_image();
    const uint8_t* p = image() + address;
    if (p < game.text.data() || p >= game.text.data() + game.text.size()) return State::none;
    if (std::binary_search(std::begin(g_known), std::end(g_known), address)) return State::open;
    // The functions that are not in Windows' list are at least 16 bytes apart.
    uint32_t begin = 0;
    if (part_with(address, begin)) return begin == address ? State::open : State::none; // else the middle of one
    uint8_t before;
    return !(address & 15) && mem::read(p - 1, before) && (before == 0xcc || before == 0xc3 || before == 0x90) ? State::open : State::none;
}

int find(const char* bytes, uint32_t* out, int room) {
    static const mem::Image game = mem::main_image();
    if (!bytes || room < 0 || (room && !out)) return 0;
    int n = 0;
    std::vector<uint8_t> text(game.text.begin(), game.text.end());
    const auto start = static_cast<uint32_t>(game.text.data() - game.base);
    for (const auto& h : g_hooks) if (h->on && h->address >= start && h->address - start + JUMP <= text.size()) memcpy(text.data() + (h->address - start), h->stock, JUMP); // as if nobody had hooked anything
    for (const size_t at : mem::find(text, bytes)) { if (n < room) out[n] = start + static_cast<uint32_t>(at); ++n; }
    return n;
}

bool run(uint32_t address, const uint64_t* args, int n, uint64_t* result) {
    Frame f{};
    std::copy_n(args, n, f.args);
    DWORD why = 0;
    if (!guarded(image() + address, &f, &why)) { LOG_ERROR("the game's function 0x%x crashed (0x%08lX)", address, why); return false; }
    if (result) *result = f.result;
    return true;
}
void* get(MxMod* mod, uint32_t address) { return check(mod, address, false) == MX_OK ? image() + address : nullptr; }
MxResult hook(MxMod* mod, uint32_t address, MxCallFn before, MxCallFn after, void* user, const MxFilter* only) {
    if (!before && !after) return MX_BAD_ARGUMENT;
    MxResult r = check(mod, address, true);
    if (r != MX_OK && r != MX_LOCKED) return refuse(mod, address, r); // may be set up early; runs only while unlocked
    Hook* h = prepare(address, r);
    if (!h) return r;
    h->watchers.push_back({mod, before, after, user, only});
    ++h->turn;
    return apply() ? MX_OK : MX_UNSUPPORTED;
}
namespace {
// Goes through the function from its beginning, one instruction after the other: does one begin at the address, how many bytes does the jump need there, and
// does the function jump into those by itself? What was hooked before is read as the game has it.
MxResult look_inside(uint32_t address, uint32_t& function, uint32_t& taken, const char*& why) {
    const auto* part = part_with(address, function);
    if (!part) return why = "there is no function", MX_NOT_FOUND;
    if (address == function) return why = "the function begins there, use hook", MX_BAD_ARGUMENT;
    if (closed(function)) return why = "that function is closed", MX_UNSUPPORTED;
    const auto length = [](uint32_t at, hde64s& s) {
        uint8_t code[16];
        memcpy(code, image() + at, sizeof code);
        for (const auto& h : g_hooks) if (h->on) for (uint32_t i = 0; i < JUMP; ++i) if (const uint32_t to = h->address + i - at; to < sizeof code) code[to] = h->stock[i];
        hde64_disasm(code, &s);
        return s.flags & F_ERROR ? 0u : static_cast<uint32_t>(s.len);
    };
    hde64s s;
    uint32_t at = part->BeginAddress;
    why = "the code there cannot be read";
    while (at < address) { const uint32_t n = length(at, s); if (!n) return MX_UNSUPPORTED; at += n; }
    if (at != address) return why = "no instruction begins there", MX_BAD_ARGUMENT;
    for (taken = 0; taken < JUMP;) {
        const uint32_t n = length(at, s);
        if (!n || at + n > part->EndAddress) return why = "too close to the end of the function, take an instruction before it", MX_UNSUPPORTED;
        at += n; taken += n;
    }
    uint32_t begin = 0;
    const auto same = [&](uint32_t a) { const auto* p = part_with(a, begin); return p && begin == function ? p : nullptr; };
    const auto* from = part; const auto* to = part; // all parts of this function: they lie next to each other
    while (const auto* p = same(from->BeginAddress - 1)) from = p;
    while (const auto* p = same(to->EndAddress)) to = p;
    why = "the function jumps into the next few bytes, take the instruction before or after";
    for (const auto* p = from;; p = same(p->EndAddress)) {
        for (uint32_t a = (p->BeginAddress + 3) & ~3u, goal; a + 4 <= p->EndAddress; a += 4) { // the compiler keeps the ways through a switch behind the code, as addresses
            memcpy(&goal, image() + a, sizeof goal);
            if (goal > address && goal < address + taken) return MX_UNSUPPORTED;
        }
        for (uint32_t a = p->BeginAddress; a < p->EndAddress;) {
            const uint32_t n = length(a, s);
            if (!n) break; // a table between the code
            const bool jump = (s.flags & F_RELATIVE) && s.opcode != 0xe8;
            const uint32_t goal = a + n + (s.flags & F_IMM8 ? static_cast<int8_t>(s.imm.imm8) : static_cast<int32_t>(s.imm.imm32));
            if (jump && goal > address && goal < address + taken) return MX_UNSUPPORTED;
            a += n;
        }
        if (p == to) return MX_OK;
    }
}
}
MxResult inside(MxMod* mod, uint32_t address, MxInsideFn fn, void* user) {
    if (!mod || !fn) return MX_BAD_ARGUMENT;
    if (!session::supported()) return MX_UNSUPPORTED;
    if (closed(address)) return refuse(mod, address, MX_UNSUPPORTED);
    uint32_t function = 0, taken = 0;
    if (const Hook* h = find(address)) {
        if (!h->middle()) return refuse(mod, address, MX_BAD_ARGUMENT, "the function begins there, use hook");
    } else {
        const char* why = nullptr;
        if (const auto r = look_inside(address, function, taken, why); r != MX_OK) return refuse(mod, address, r, why);
        if (std::find(std::begin(g_call_only), std::end(g_call_only), function) != std::end(g_call_only)) return refuse(mod, address, MX_UNSUPPORTED);
    }
    MxResult r;
    Hook* h = prepare(address, r, function, taken);
    if (!h) return r;
    h->halfway.push_back({mod, fn, user}); // may be set up early; runs only while unlocked
    return apply() ? MX_OK : MX_UNSUPPORTED;
}
MxResult unhook(MxMod* mod, uint32_t address) {
    if (!mod) return MX_BAD_ARGUMENT;
    size_t gone = 0;
    for (auto& h : g_hooks) if (!address || h->address == address) {
        gone += std::erase_if(h->watchers, [&](const Watcher& w) { return w.mod == mod; }) + std::erase_if(h->halfway, [&](const Halfway& w) { return w.mod == mod; });
        ++h->turn;
    }
    apply();
    return gone ? MX_OK : MX_NOT_FOUND;
}
MxResult replace(MxMod* mod, uint32_t address, void* function, void** previous) {
    const auto mine = [&](const Link& l) { return l.mod == mod; };
    if (!function) { // back to normal
        Hook* h = find(address);
        if (!mod) return MX_BAD_ARGUMENT;
        if (!h || !std::erase_if(h->links, mine)) return MX_NOT_FOUND;
        connect(*h);
        apply();
        return MX_OK;
    }
    if (!previous) return MX_BAD_ARGUMENT; // without it the game's own function could not be reached any more
    MxResult r = check(mod, address, true);
    if (r != MX_OK) return refuse(mod, address, r);
    if (!looks::unlocked()) return MX_LOCKED;
    Hook* h = prepare(address, r);
    if (!h) return r;
    std::erase_if(h->links, mine);
    h->links.push_back({mod, function, previous});
    connect(*h);
    return apply() ? MX_OK : MX_UNSUPPORTED;
}

void watch(uint32_t address, MxCallFn fn, bool on, bool anywhere) {
    MxResult why;
    Hook* h = on ? prepare(address, why) : find(address);
    if (!h) return;
    std::erase_if(h->watchers, [&](const Watcher& w) { return !w.mod && w.before == fn; });
    if (on) h->watchers.push_back({nullptr, fn, fn, nullptr, nullptr});
    h->anywhere = on && anywhere;
    ++h->turn;
    apply();
}
bool active() { // of mods, where it can matter for how you ride: not in the functions that only draw
    return std::any_of(g_hooks.begin(), g_hooks.end(), [](const auto& h) { return h->on && !looks::function(h->function) && !looks::page(h->function) && (!h->links.empty() || !h->halfway.empty() || std::any_of(h->watchers.begin(), h->watchers.end(), [](const Watcher& w) { return w.mod; })); });
}
bool running(const void* from, const void* to) {
    void* way[256];
    const int n = RtlCaptureStackBackTrace(0, 256, way, nullptr);
    return std::any_of(way, way + n, [&](const void* p) { return p >= from && p < to; });
}
void sync() {
    looks::refresh();
    for (auto& h : g_hooks) if (!h->links.empty() && !looks::code(h->function)) h->links.clear(); // they hold pointers into this session. Watchers wait for the next
    apply();
}
void release(MxMod* mod) {
    for (auto& h : g_hooks) {
        std::erase_if(h->watchers, [&](const Watcher& w) { return w.mod == mod; });
        std::erase_if(h->halfway, [&](const Halfway& w) { return w.mod == mod; });
        ++h->turn;
        if (std::erase_if(h->links, [&](const Link& l) { return l.mod == mod; })) connect(*h);
    }
    apply();
}
void clear() {
    for (auto& h : g_hooks) h->links.clear();
    bool any = false;
    for (auto& h : g_hooks) if (h->on && MH_QueueDisableHook(image() + h->address) == MH_OK) { h->on = false; any = true; }
    if (any && MH_ApplyQueued() != MH_OK) LOG_ERROR("could not put the game's code back");
}
}
