/* mxb.h - the whole SDK on one page. Where things are in the game: game.h. How to go about it: docs/guide.md, and examples/ to start from.
 *
 * It gives you the game and gets out of the way: hooks, calls, direct pointers, and the moments to run in. What you make of it is your mod's own.
 *
 *   #include <mxb/game.h>
 *   MX_MOD("no-fall", "No Fall", "1.0", "you") {
 *       mx::hook(fn::rider_fall, [](MxCall& c) { c.handled = 1; });   // the game never gets to do it
 *       return true;
 *   }
 *
 * Everything runs on the game's main thread; from a thread of your own only later() may be called.
 * Online everything that changes how a bike rides, or what the server is told, is closed: base() is NULL and hooks in there are asleep. The rest,
 * what you only see and hear, works in every session and in replays: see looks() below.
 * Gone by itself when your mod is unloaded or crashes: hooks, patches, things from share(). Not what you wrote through a pointer: use patch() for
 * whatever has to come back. */
#pragma once
#include <stddef.h>
#include <stdint.h>

#define MX_ABI 3
#define MX_CALL __cdecl
#define MX_SLOTS 32

typedef struct MxMod MxMod; /* you */
typedef enum MxResult { MX_OK = 0, MX_LOCKED = -1, MX_NOT_READY = -2, MX_UNSUPPORTED = -3, MX_BAD_ARGUMENT = -4, MX_READ_ONLY = -5, MX_NOT_FOUND = -6, MX_CRASHED = -7 } MxResult;

/* --- Code ------------------------------------------------------------------------------------------------ */
typedef struct MxCall { /* one call of a function you hooked */
    uint32_t size;
    int after;            /* 0 before the function, 1 after it */
    uint32_t address;
    const void *caller;   /* where it goes back to */
    uint64_t *args;       /* MX_SLOTS of them: whole numbers and pointers, and decimals from the fifth on. Change them before */
    float (*decimals)[4]; /* the first four when they are decimals: decimals[1][0] is the second argument */
    uint64_t result;      /* after: yours to change. Before: the answer, if you set handled */
    float decimal[4];     /* the same for a function that gives a decimal */
    int handled;          /* set to 1 before: the game's function is not called */
} MxCall;
typedef void(MX_CALL *MxCallFn)(void *user, MxCall *call);

/* Which calls you want. All others go straight on to the game and cost next to nothing, which matters for functions that run thousands of times a
 * frame. It stays yours: keep it as long as the hook, and change it whenever you like, it is read at every call.
 * {2, 0, 0, objects}: the first argument points to something that begins with one of these two. More than MX_ANY_ORDER of them have to be in
 * ascending order, so that they can be looked up and not gone through. */
#define MX_ANY_ORDER 64
typedef struct MxFilter {
    int count;              /* how many values. 0: no call at all, -1: every call */
    int slot;               /* the argument to look at, from 0 */
    int behind;             /* -1: the argument itself. Else it is an address, and the 8 bytes this far behind it */
    const uint64_t *values;
} MxFilter;

/* The processor halfway through a function: every register as the game has it at that instruction. Change what you like, the game goes on with it.
 * The first four arguments are no longer where they came in; look at the code around your address to see what is where. */
typedef struct MxRegisters {
    uint64_t rax, rcx, rdx, rbx, rsp /* only to look: what is on the stack */, rbp, rsi, rdi, r8, r9, r10, r11, r12, r13, r14, r15;
    uint64_t flags;       /* bit 0 carry, 6 zero, 7 sign, 11 overflow: what the next conditional jump goes by */
    uint32_t address;     /* where you stepped in */
    uint32_t reserved;
    float xmm[16][4];     /* a decimal number is in [0]; a double takes [0] and [1] */
} MxRegisters;
typedef void(MX_CALL *MxInsideFn)(void *user, MxRegisters *registers);

typedef struct MxMessage { /* everything the game draws, loads and plays goes to its engine as a message */
    int id;
    int after;
    uint64_t *args; /* decimals as double */
    uint64_t result;
    int handled;
} MxMessage;
typedef void(MX_CALL *MxMessageFn)(void *user, MxMessage *message);

typedef struct MxFileValue { /* one value on its way from a settings file to the game */
    uint32_t size;
    const char *file, *name; /* "bikes/x/gfx.cfg", "Chassis/Mass" */
    int found;               /* 0: the file does not have it */
    int packed;              /* 1: the file is in an archive: text is empty, set and factor work */
    int room;                /* the most letters you may give */
    int set;                 /* 1: the game gets text instead */
    double factor;           /* numbers times this */
    char text[256];
} MxFileValue;
typedef void(MX_CALL *MxFileFn)(void *user, MxFileValue *value);

/* --- Moments ----------------------------------------------------------------------------------------------- */
typedef enum MxEvent {
    MX_FRAME = 0,
    MX_MENU,          /* your section of the SDK's menu (Ctrl+F8), with imgui() */
    MX_LOCK,          /* offline() may have changed */
    /* The game's own plugin interface, online too. Data: the struct of that name in piboso.h, or the one named here */
    MX_EVENT_INIT, MX_EVENT_DEINIT, MX_RUN_INIT, MX_RUN_DEINIT, MX_RUN_START, MX_RUN_STOP, MX_LAP, MX_SPLIT,
    MX_TELEMETRY,     /* MxTelemetry, a hundred times a second */
    MX_DRAW,          /* MxDraw. Over the finished picture, with imgui() */
    MX_TRACK,         /* MxTrack */
    MX_RACE_EVENT, MX_RACE_DEINIT, MX_RACE_ADD_ENTRY, MX_RACE_REMOVE_ENTRY, MX_RACE_SESSION, MX_RACE_SESSION_STATE, MX_RACE_LAP, MX_RACE_SPLIT,
    MX_RACE_HOLESHOT, MX_RACE_COMMUNICATION,
    MX_RACE_CLASSIFICATION, /* MxClassification */
    MX_RACE_POSITIONS, /* MxPositions */
    MX_RACE_VEHICLE,
    MX_SPECTATE_VEHICLES, MX_SPECTATE_CAMERAS, /* MxSpectate */
    /* Inside the game */
    MX_WINDOWS,       /* windows of your own while the SDK's menu is open, with imgui() */
    MX_BEFORE_RENDER, /* Everything has moved for this frame, nothing is drawn yet */
    MX_RENDER,        /* MxRender: the scene is drawn. Your own OpenGL goes here */
    MX_INPUT,         /* MxInput: a key, a letter or the mouse */
    MX_SENT,          /* MxSent: another mod called send() */
    MX_EVENT_COUNT
} MxEvent;
typedef void(MX_CALL *MxEventFn)(void *user, const void *data, int size);

typedef struct MxTelemetry { const void *bike; /* SPluginsBikeData_t */ int bike_size; float time /* s on track */, track_pos; /* 0 to 1 */ } MxTelemetry;
typedef struct MxTrack { int count; const void *segments; /* SPluginsTrackSegment_t[count] */ const float *race_data; /* where along the track the finish line, the splits and the holeshot are */ } MxTrack;
typedef struct MxClassification { const void *info; /* SPluginsRaceClassification_t */ const void *entries; /* SPluginsRaceClassificationEntry_t[count], best first */ int count, entry_size; } MxClassification;
typedef struct MxPositions { int count, entry_size; const void *entries; /* SPluginsRaceTrackPosition_t[count] */ } MxPositions;
typedef struct MxSpectate { int count; const void *names; /* SPluginsSpectateVehicle_t[count], or texts one behind the other */ int current; int *select; /* write 0 to count - 1 to switch */ } MxSpectate;
typedef struct MxDraw { int state; /* 0 riding, 1 watching, 2 replay, -1 elsewhere */ float width, height; } MxDraw;
typedef struct MxRender { float projection[16], view[16]; /* for glLoadMatrixf */ int viewport[4]; float near_z, far_z; int view_id; /* objects can be for one view only */ } MxRender;
enum { MX_KEY_DOWN, MX_KEY_UP, MX_LETTER, MX_MOUSE_MOVE, MX_MOUSE_DOWN, MX_MOUSE_UP, MX_MOUSE_WHEEL };
typedef struct MxInput { int kind, key /* Windows' number of it */, again; float x, y, wheel; int *swallow; /* set to 1: the game does not get it */ } MxInput;
typedef struct MxSent { uint32_t size; const char *from, *name; void *data; int length, handled; } MxSent;
typedef struct MxImgui { uint32_t size; const char *version; void *context, *user; void *(*allocate)(size_t, void *); void (*release)(void *, void *); } MxImgui;

/* --- The functions ------------------------------------------------------------------------------------------- */
typedef struct MxCore {
    uint32_t size, abi;
    const char *sdk, *game; /* "1.0.0", "beta21g" */

    /* Code. Addresses count from the beginning of the program, as in game.h. Closed: cheat checks, network, accounts, copy protection */
    MxResult(MX_CALL *hook)(MxMod *, uint32_t address, MxCallFn before, MxCallFn after, void *user, const MxFilter *); /* any but the address may be NULL */
    MxResult(MX_CALL *replace)(MxMod *, uint32_t address, void *yours, void **original); /* original: what to call for the game's own */
    MxResult(MX_CALL *inside)(MxMod *, uint32_t address, MxInsideFn, void *user); /* at any instruction of a function but its first ones. MX_BAD_ARGUMENT: no instruction
                                                             begins there; MX_UNSUPPORTED: the function jumps into the next few bytes, take the one before or after */
    MxResult(MX_CALL *unhook)(MxMod *, uint32_t address);  /* of hook and inside. 0: all of yours */
    void *(MX_CALL *function)(MxMod *, uint32_t address);  /* to call it yourself */
    int(MX_CALL *find)(const char *bytes, uint32_t *out, int room); /* "48 8B 05 ?? ?? ?? ?? 85 C0": where that is in the program's code. Gives back how often, out gets the
                                                             first ones. The way to find your place again after an update of the game */

    /* Memory */
    uint8_t *(MX_CALL *base)(void);                        /* where the program begins; NULL unless offline. Ask each time, keep nothing across frames */
    MxResult(MX_CALL *patch)(MxMod *, void *address, const void *bytes, int size); /* code too */
    MxResult(MX_CALL *unpatch)(MxMod *, void *address, int size);                  /* NULL: all of yours */

    /* Engine */
    MxResult(MX_CALL *engine_call)(MxMod *, int message, const uint64_t *args, int count, uint64_t *result);
    MxResult(MX_CALL *engine_hook)(MxMod *, int message, MxMessageFn, void *user);
    MxResult(MX_CALL *engine_unhook)(MxMod *, int message);
    MxResult(MX_CALL *file_hook)(MxMod *, MxFileFn, void *user);
    MxResult(MX_CALL *file_unhook)(MxMod *, MxFileFn, void *user);

    /* Moments */
    MxResult(MX_CALL *on)(MxMod *, MxEvent, MxEventFn, void *user);
    MxResult(MX_CALL *off)(MxMod *, MxEvent, MxEventFn, void *user);
    MxResult(MX_CALL *last)(MxEvent, const void **data, int *size); /* what it brought last: event, run, track, race */

    /* Living together */
    int(MX_CALL *offline)(void);
    void(MX_CALL *log)(MxMod *, const char *text);
    int(MX_CALL *folder)(MxMod *, char *out, int room);    /* for your files */
    MxResult(MX_CALL *share)(MxMod *, const char *name, const void *thing); /* NULL: no longer */
    const void *(MX_CALL *shared)(const char *name);       /* ask each time: its mod may be gone */
    int(MX_CALL *send)(MxMod *, const char *name, void *data, int size);    /* to all others; how many listened */
    MxResult(MX_CALL *later)(MxMod *, void(MX_CALL *fn)(void *user), void *user); /* on the game's thread, at the next frame */
    MxResult(MX_CALL *imgui)(MxImgui *out);                /* inside MX_MENU, MX_WINDOWS and MX_DRAW: for ImGui::SetCurrentContext */

    /* Looks: hooks, calls, patches and engine messages also work online in the parts of the game that draw, sound, show menus and play replays.
     * The bike, physics, ground, controls, clock, race and files answer MX_LOCKED or NULL there. The game can still remove a player for view settings,
     * visor effects and tearoffs: a mod that comes near those should say so (docs/game-internals.md, "What the game checks"). */
    uint8_t *(MX_CALL *looks)(void);                       /* like base, for what can be seen; NULL without a session or replay. game.h asks by itself */
    MxResult(MX_CALL *menu_file)(MxMod *, const char *path); /* adds a layout file (.mnu) of yours to the game's. It keeps it until it ends */
    /* The main menu. No session is on there: its pages (menu_go, page_testsetup_...), the messages about menus and what is installed are open, nothing else. */
    uint8_t *(MX_CALL *menus)(void);                       /* like base, offline and in the main menu. NULL online. game.h asks by itself */
} MxCore;

typedef struct MxInfo { uint32_t abi; const char *id, *name, *version, *author; } MxInfo;
/* What a mod exports: int mx_start(const MxCore*, MxMod* self, MxInfo* out), 0 = no thanks; and, if it likes, void mx_stop(void). */

#ifdef __cplusplus
#include <bit>
#include <cstdarg>
#include <cstdio>
#include <type_traits>
/* The same for C++: functions without captures can be written in place. Nothing here does more than the table above. */
#pragma warning(push)
#pragma warning(disable : 4459) // your own names may be the same as those in here
namespace mx {
inline const MxCore* core = nullptr;
inline MxMod* self = nullptr;

namespace detail {
template <class A, class C> A argument(void (C::*)(A) const);
template <class F> MxCallFn call(F) {
    if constexpr (std::is_null_pointer_v<F>) return nullptr;
    else { static_assert(std::is_empty_v<F>, "no captures: use static variables"); return [](void*, MxCall* c) { if constexpr (std::is_invocable_v<F, MxCall&>) F{}(*c); else { (void)c; F{}(); } }; }
}
template <class T> uint64_t slot(T v) {
    if constexpr (std::is_floating_point_v<T>) return std::bit_cast<uint64_t>(static_cast<double>(v));
    else if constexpr (std::is_null_pointer_v<T>) return 0;
    else if constexpr (std::is_pointer_v<T>) return reinterpret_cast<uint64_t>(v);
    else return static_cast<uint64_t>(v);
}
}
// before and after: [](MxCall& c) {...} or [] {...}; nullptr for none
template <class B, class A = std::nullptr_t> MxResult hook(uint32_t address, B before, A after = nullptr, const MxFilter* only = nullptr) {
    return core->hook(self, address, detail::call(before), detail::call(after), nullptr, only);
}
template <class F> MxResult replace(uint32_t address, F* yours, F** original) { return core->replace(self, address, reinterpret_cast<void*>(yours), reinterpret_cast<void**>(original)); }
template <class F> MxResult inside(uint32_t address, F) { static_assert(std::is_empty_v<F>, "no captures: use static variables"); return core->inside(self, address, [](void*, MxRegisters* r) { F{}(*r); }, nullptr); }
inline uint32_t find(const char* bytes) { uint32_t at = 0; return core->find(bytes, &at, 1) == 1 ? at : 0; } // 0 unless there is exactly one
inline MxResult unhook(uint32_t address = 0) { return core->unhook(self, address); }
template <class F> F* function(uint32_t address) { return reinterpret_cast<F*>(core->function(self, address)); } // function<void(int)>(fn::x)(5)
template <class T> T arg(const MxCall& c, int i) { return *reinterpret_cast<const T*>(std::is_floating_point_v<T> && i < 4 ? static_cast<const void*>(c.decimals[i]) : c.args + i); }

inline uint8_t* base() { return core->base(); }
inline uint8_t* looks() { return core->looks(); }
inline uint8_t* menus() { return core->menus(); }
template <class T> MxResult patch(T* at, const T& v) { return core->patch(self, at, &v, sizeof v); }
inline MxResult patch(void* at, const void* bytes, int size) { return core->patch(self, at, bytes, size); }
inline MxResult unpatch(void* at = nullptr, int size = 0) { return core->unpatch(self, at, size); }

template <class... A> uint64_t engine(int message, A... args) { const uint64_t s[sizeof...(A) + 1] = {detail::slot(args)...}; uint64_t r = 0; core->engine_call(self, message, s, sizeof...(A), &r); return r; }
template <class F> MxResult engine_hook(int message, F) { static_assert(std::is_empty_v<F>); return core->engine_hook(self, message, [](void*, MxMessage* m) { F{}(*m); }, nullptr); }
template <class F> MxResult file_hook(F) { static_assert(std::is_empty_v<F>); return core->file_hook(self, [](void*, MxFileValue* v) { F{}(*v); }, nullptr); }

// [] {...}, or with what the event brings: [](const MxInput& i) {...}
template <class F> MxResult on(MxEvent event, F) {
    static_assert(std::is_empty_v<F>, "no captures: use static variables");
    return core->on(self, event, [](void*, const void* data, int size) {
        if constexpr (std::is_invocable_v<F>) F{}(); else { using T = std::remove_reference_t<decltype(detail::argument(&F::operator()))>; if (data && size >= static_cast<int>(sizeof(T))) F{}(*static_cast<T*>(data)); }
        (void)data; (void)size;
    }, nullptr);
}
template <class T> const T* last(MxEvent event) { const void* p = nullptr; int size = 0; return core->last(event, &p, &size) == MX_OK && size >= static_cast<int>(sizeof(T)) ? static_cast<const T*>(p) : nullptr; }
inline bool offline() { return core->offline() != 0; }
inline void log(const char* format, ...) { char s[1024]; va_list v; va_start(v, format); vsnprintf(s, sizeof s, format, v); va_end(v); core->log(self, s); }
}
#pragma warning(pop)
#define MX_MOD(ID, NAME, VERSION, AUTHOR)                                                                                          \
    static bool mx_main();                                                                                                         \
    extern "C" __declspec(dllexport) int MX_CALL mx_start(const MxCore* core, MxMod* self, MxInfo* out) {                          \
        if (core->abi != MX_ABI || core->size < sizeof(MxCore)) return 0;                                                          \
        mx::core = core; mx::self = self;                                                                                          \
        *out = {MX_ABI, ID, NAME, VERSION, AUTHOR};                                                                                \
        return mx_main();                                                                                                          \
    }                                                                                                                              \
    static bool mx_main()
#endif
