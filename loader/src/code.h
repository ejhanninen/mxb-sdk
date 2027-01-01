#pragma once
#include "mxb/mxb.h"
#include <vector>

// The game's own functions: call them, step in before, after or halfway, or take their place. Online only those that draw, sound and show menus (looks.h).
// While nobody hooks anything the game's code is what it was, byte for byte.
namespace mxb::code {
void* get(MxMod*, uint32_t address);
MxResult hook(MxMod*, uint32_t address, MxCallFn before, MxCallFn after, void* user, const MxFilter*); // of the calls
MxResult inside(MxMod*, uint32_t address, MxInsideFn, void* user); // at one instruction
MxResult unhook(MxMod*, uint32_t address);                         // address 0: everywhere
MxResult replace(MxMod*, uint32_t address, void* function, void** previous);
int find(const char* bytes, uint32_t* out, int room);              // where these are in the program's code

enum class State { none, open, closed, call_only }; // none: no function begins there
State state(uint32_t address);
bool closed(uint32_t address, uint32_t size = 1);   // does this touch code that stays shut?
bool hooked(uint32_t address, uint32_t size);       // ... or the beginning of a function that is hooked now?
bool running(const void* from, const void* to);     // is a function from this stretch of memory being called right now?
void watch(uint32_t address, MxCallFn, bool on, bool anywhere = false); // for the SDK itself. anywhere: also online
bool run(uint32_t address, const uint64_t* args, int n, uint64_t* result); // the same: calls it, whatever the lock says
bool active();                                      // does anybody hook anything that matters for how you ride?
void sync();
void release(MxMod*);
void clear();
}
