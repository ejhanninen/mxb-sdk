#pragma once
#include "game.h"
#include "lock.h"
#include "mxb/piboso.h"

// Tracks the current event and answers "may gameplay be changed right now?".
namespace mxb::session {
void init();
const char* game_version(); // "unknown" if this build is not in the database
bool supported();
const uint8_t* image();        // start of the game in memory
const game::Build* build();    // what we know about it, or nullptr
Lock lock_state();       // evaluated fresh on every call, never cached
bool on();                  // is there a session or a replay at all, online or not?
bool menu();                // in the main menu: no event, no replay, and no connection to anything
void race(bool on);                 // RaceEvent, RaceDeinit
void log_signals();         // why the lock is open or closed, for bug reports
void event_init(const void* data, int size);
void event_deinit();
void add_entry(const void* data, int size);
void remove_entry(const void* data, int size);
void clear_entries();
}
