#pragma once

// The offline lock. Everything that could change how a bike rides asks this first.
//
// MX Bikes servers check bike physics, setup, helpers and more, and can ban for it. The SDK never touches those checks; it makes sure there is
// nothing for them to find. The rule is "locked unless proven offline": all signals must agree, and any doubt means locked.
namespace mxb {
enum class Lock { offline, online, unknown, no_session };
}
namespace mxb::lock {
struct Signals {
    bool in_event = false;      // between EventInit and EventDeinit
    bool event_data_ok = false; // EventInit gave us a struct we fully understand
    bool server_name = false;   // EventInit named a server
    int other_riders = 0;       // entries that are not us
    int game_online = -1;       // the game's own network state: 0 offline, 1 online, -1 not readable
};

constexpr Lock decide(const Signals& s) {
    if (s.server_name || s.game_online == 1) return Lock::online; // checked first: online wins over everything
    if (!s.in_event) return Lock::no_session;
    if (!s.event_data_ok || s.game_online != 0) return Lock::unknown;
    if (s.other_riders > 0) return Lock::unknown;
    return Lock::offline;
}

constexpr const char* describe(Lock l) {
    switch (l) {
    case Lock::offline: return "Offline: gameplay mods allowed";
    case Lock::online: return "ONLINE: gameplay mods locked";
    case Lock::unknown: return "Locked: could not confirm this session is offline";
    default: return "Locked: no session";
    }
}
}
