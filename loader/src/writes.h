#pragma once
#include "mxb/mxb.h"
#include <cstddef>

// Writing anywhere in the game's memory, its code included, with a way back. Online only what looks.h calls a field.
namespace mxb::writes {
MxResult write(MxMod*, void* address, const void* data, int size);
MxResult restore(MxMod*, void* address, int size); // nullptr: everything this mod wrote
size_t count(); // stretches of memory that are not as the game had them
size_t matter(); // ... of those, how many are more than looks
void sync();
void release(MxMod*);
void clear(); // the session is over: all of it goes back
}
