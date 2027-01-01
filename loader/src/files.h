#pragma once
#include "mxb/mxb.h"

// Every value the game takes out of a settings file, on its way to the game. Offline only.
namespace mxb::files {
MxResult hook(MxMod*, MxFileFn, void* user);
MxResult unhook(MxMod*, MxFileFn, void* user);
void release(MxMod*);
bool physics_changed();   // did a mod change a number in this session?
void clear();             // the session is over: the game has let go of all it loaded
}
