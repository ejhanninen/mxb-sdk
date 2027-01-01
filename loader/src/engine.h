#pragma once
#include "mxb/mxb.h"

// The game's own engine. Everything it draws, loads and plays goes through one function that takes a message number and arguments. This calls it,
// and can stand in front of it. Nothing stands in front of it unless a mod needs that.
namespace mxb::engine {
MxResult call(MxMod*, int message, const uint64_t* args, int count, uint64_t* result);
MxResult hook(MxMod*, int message, MxMessageFn, void* user);
MxResult unhook(MxMod*, int message);
extern void (*closed)(); // called when a network message has just closed the physics, before anything else happens
void sync(); // step in front of the engine, or out of the way
void release(MxMod*);
}
