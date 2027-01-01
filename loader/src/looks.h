#pragma once
#include <cstddef>
#include <cstdint>
#include <string_view>

// What stays closed online: everything that changes how a bike rides or what the server is told. That is the bike, the physics, the ground,
// the controls, the clock, the race and the files it is all read from. The rest is open in every session and in replays: it only changes what
// you see and hear. Offline (lock.h) everything is open.
//
// The game still removes players for some things that are only looks: view settings, the visor's effects and tearoffs. They are open, and a mod
// that offers them should say so (docs/game-internals.md, "What the game checks"). Its checks themselves are neither touched nor answered here.
//
// In the main menu there is no bike and no server: its pages are open there, and nothing else.
namespace mxb::looks {
void refresh();   // is it offline, is there a session? Every frame, on every plugin callback and after every network message
bool unlocked();  // offline for sure: everything is open
bool open();      // in a session or a replay: what is not closed below is open
bool menu();      // in the main menu

bool module(std::string_view name);     // of the game, as in messages.inc
bool function(uint32_t address);        // in the parts of the program that draw, sound, show menus and play replays?
bool field(const uint8_t* at, size_t size); // memory that only those use

bool page(uint32_t address);            // of the main menu: going from page to page, and the one for riding alone

inline bool may(bool harmless) { return unlocked() || (open() && harmless); }
inline bool code(uint32_t address) { return may(function(address)) || (menu() && page(address)); }
}
