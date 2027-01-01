#include "session.h"
#include "game.h"
#include "log.h"
#include "memory.h"
#include <set>

namespace mxb::session {
namespace {
mem::Image g_image;
const game::Build* g_build = nullptr;
lock::Signals g_signals;
bool g_race = false; // between RaceEvent and RaceDeinit: there is also one while only watching, and for a replay from the menu
std::set<int> g_entries;
}

void init() {
    g_image = mem::main_image();
    g_build = game::detect(g_image.timestamp, g_image.size);
    if (g_build) LOG_INFO("MX Bikes %s", g_build->version);
    else LOG_WARN("unknown game build (timestamp %u, size 0x%x): everything that touches the game is off", g_image.timestamp, g_image.size);
}

const char* game_version() { return g_build ? g_build->version : "unknown"; }
bool supported() { return g_build != nullptr; }
const uint8_t* image() { return g_image.base; }
const game::Build* build() { return g_build; }

static lock::Signals current() {
    lock::Signals s = g_signals;
    s.other_riders = g_entries.empty() ? 0 : static_cast<int>(g_entries.size()) - 1; // one entry is the player
    if (g_build) {
        const auto online = game::online_state(g_image.base, *g_build);
        s.game_online = online == game::Online::no ? 0 : online == game::Online::yes ? 1 : -1;
    }
    return s;
}
Lock lock_state() { return lock::decide(current()); }
bool on() { return g_race || (g_signals.in_event && g_signals.event_data_ok); }
// The game opens a second group of pages when it connects, its own host included, and closes it when it leaves (0xec7a0, 0xec560).
bool menu() {
    int groups = 0, first = 0;
    return g_build && !on() && !g_signals.in_event && mem::read(g_image.base + g_build->page_groups, groups) && mem::read(g_image.base + g_build->page_group, first) && groups == 1 && first == 1;
}
void race(bool is_on) { g_race = is_on; }

void log_signals() {
    const auto s = current();
    LOG_INFO("lock: %s [event %d, data %d, server name %d, other riders %d, game online %d]", lock::describe(lock::decide(s)),
             s.in_event, s.event_data_ok, s.server_name, s.other_riders, s.game_online);
}

void event_init(const void* data, int size) {
    g_signals = {};
    g_signals.in_event = true;
    if (!data || size != static_cast<int>(sizeof(SPluginsBikeEvent_t))) {
        LOG_WARN("event data is %d bytes, expected %zu: gameplay changes stay locked", size, sizeof(SPluginsBikeEvent_t));
        return;
    }
    g_signals.event_data_ok = true;
    const auto* event = static_cast<const SPluginsBikeEvent_t*>(data);
    g_signals.server_name = event->m_szServerName[0] != 0 || event->m_iServerType != 0;
}

void event_deinit() {
    g_signals = {};
    g_entries.clear();
}

void add_entry(const void* data, int size) {
    if (!data || size < static_cast<int>(sizeof(SPluginsRaceAddEntry_t))) return;
    const auto* e = static_cast<const SPluginsRaceAddEntry_t*>(data);
    if (e->m_iUnactive) g_entries.erase(e->m_iRaceNum); else g_entries.insert(e->m_iRaceNum);
}
void remove_entry(const void* data, int size) {
    if (data && size >= static_cast<int>(sizeof(SPluginsRaceRemoveEntry_t)))
        g_entries.erase(static_cast<const SPluginsRaceRemoveEntry_t*>(data)->m_iRaceNum);
}
void clear_entries() { g_entries.clear(); }
}
