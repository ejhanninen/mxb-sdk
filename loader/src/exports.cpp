// The functions MX Bikes calls. Names and signatures are PiBoSo's plugin interface 9.
#include "cost.h"
#include "log.h"
#include "mods.h"
#include "paths.h"
#include "session.h"
#include "state.h"
#include "ui.h"
#include <windows.h>

using namespace mxb;
#define GAME_EXPORT extern "C" __declspec(dllexport)

static HMODULE g_self;
BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) { g_self = self; DisableThreadLibraryCalls(self); }
    return TRUE;
}

// The lock can change on any of these callbacks; tell mods once when it does.
static void check_lock() {
    const cost::Running running(&cost::sdk());
    static Lock last = Lock::no_session;
    state::sync();
    const Lock now = session::lock_state();
    if (now == last) return;
    last = now;
    session::log_signals();
    mods::emit(MX_LOCK);
}

GAME_EXPORT const char* GetModID() { return "mxbikes"; }
GAME_EXPORT int GetModDataVersion() { return 8; }
GAME_EXPORT int GetInterfaceVersion() { return 9; }

GAME_EXPORT int Startup(char*) {
    paths::init(g_self);
    log::open((paths::root() / L"mxbsdk.log").wstring());
    LOG_INFO("MXB SDK " MXBSDK_VERSION);
    session::init();
    state::init();
    ui::install();
    mods::init(session::game_version());
    return 0; // telemetry at 100 Hz
}
GAME_EXPORT void Shutdown() {
    state::detach();
    mods::shutdown();
    ui::uninstall();
    LOG_INFO("bye");
    log::close();
}

GAME_EXPORT void EventInit(void* data, int size) {
    state::detach();
    session::event_init(data, size);
    check_lock();
    mods::emit(MX_EVENT_INIT, data, size);
}
GAME_EXPORT void EventDeinit() {
    mods::emit(MX_EVENT_DEINIT);
    state::detach(); // the game frees the bike and the scene right after this call
    session::event_deinit();
    check_lock();
}
GAME_EXPORT void RunInit(void* data, int size) { check_lock(); mods::emit(MX_RUN_INIT, data, size); }
GAME_EXPORT void RunDeinit() { mods::emit(MX_RUN_DEINIT); }
GAME_EXPORT void RunStart() { check_lock(); mods::emit(MX_RUN_START); }
GAME_EXPORT void RunStop() { mods::emit(MX_RUN_STOP); }
GAME_EXPORT void RunLap(void* data, int size) { mods::emit(MX_LAP, data, size); }
GAME_EXPORT void RunSplit(void* data, int size) { mods::emit(MX_SPLIT, data, size); }
GAME_EXPORT void RunTelemetry(void* data, int size, float time, float pos) {
    check_lock();
    const MxTelemetry t{data, size, time, pos};
    mods::emit(MX_TELEMETRY, &t, sizeof t);
}

// The whole session: riding, watching or replay, online or not.
GAME_EXPORT void RaceEvent(void* data, int size) { session::race(true); check_lock(); mods::emit(MX_RACE_EVENT, data, size); }
GAME_EXPORT void RaceDeinit() {
    mods::emit(MX_RACE_DEINIT);
    state::detach(); // the game frees the riders right after this call
    session::race(false);
    session::clear_entries();
    check_lock();
}
GAME_EXPORT void RaceAddEntry(void* data, int size) { session::add_entry(data, size); check_lock(); mods::emit(MX_RACE_ADD_ENTRY, data, size); }
GAME_EXPORT void RaceRemoveEntry(void* data, int size) { session::remove_entry(data, size); check_lock(); mods::emit(MX_RACE_REMOVE_ENTRY, data, size); }
GAME_EXPORT void RaceSession(void* data, int size) { mods::emit(MX_RACE_SESSION, data, size); }
GAME_EXPORT void RaceSessionState(void* data, int size) { mods::emit(MX_RACE_SESSION_STATE, data, size); }
GAME_EXPORT void RaceLap(void* data, int size) { mods::emit(MX_RACE_LAP, data, size); }
GAME_EXPORT void RaceSplit(void* data, int size) { mods::emit(MX_RACE_SPLIT, data, size); }
GAME_EXPORT void RaceHoleshot(void* data, int size) { mods::emit(MX_RACE_HOLESHOT, data, size); }
GAME_EXPORT void RaceCommunication(void* data, int size) { mods::emit(MX_RACE_COMMUNICATION, data, size); }
GAME_EXPORT void RaceClassification(void* data, int size, void* entries, int entry_size) {
    if (!data || size < static_cast<int>(sizeof(SPluginsRaceClassification_t))) return;
    const MxClassification c{data, entries, static_cast<const SPluginsRaceClassification_t*>(data)->m_iNumEntries, entry_size};
    mods::emit(MX_RACE_CLASSIFICATION, &c, sizeof c);
}
GAME_EXPORT void RaceTrackPosition(int count, void* entries, int entry_size) {
    const MxPositions p{count, entry_size, entries};
    mods::emit(MX_RACE_POSITIONS, &p, sizeof p);
}
GAME_EXPORT void RaceVehicleData(void* data, int size) { mods::emit(MX_RACE_VEHICLE, data, size); }
GAME_EXPORT void TrackCenterline(int count, SPluginsTrackSegment_t* segments, void* race_data) {
    const MxTrack t{count, segments, static_cast<const float*>(race_data)};
    mods::emit(MX_TRACK, &t, sizeof t);
}

// Mods draw through the SDK, so nothing is handed to the game here. This tells what is on screen.
GAME_EXPORT int DrawInit(int* sprites, char** sprite_names, int* fonts, char** font_names) {
    *sprites = *fonts = 0;
    *sprite_names = *font_names = nullptr;
    return 0;
}
GAME_EXPORT void Draw(int state, int* quads, void** quad_list, int* strings, void** string_list) {
    *quads = *strings = 0;
    *quad_list = *string_list = nullptr;
    ui::on_screen(state);
}

static int spectate(MxEvent event, int count, void* names, int current, int* select) {
    int choice = -1;
    const MxSpectate s{count, names, current, &choice};
    mods::emit(event, &s, sizeof s);
    if (!select || choice < 0 || choice >= count || choice == current) return 0;
    *select = choice;
    return 1;
}
GAME_EXPORT int SpectateVehicles(int count, void* vehicles, int current, int* select) { return spectate(MX_SPECTATE_VEHICLES, count, vehicles, current, select); }
GAME_EXPORT int SpectateCameras(int count, void* cameras, int current, int* select) { return spectate(MX_SPECTATE_CAMERAS, count, cameras, current, select); }
