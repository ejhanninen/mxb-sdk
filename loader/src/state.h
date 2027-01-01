#pragma once
#include "mxb/mxb.h"

// One place for what every part that changes the game must do.
namespace mxb::state {
void init();
void sync();            // every frame and every callback: take back what is not allowed any more
void detach();          // the event is ending or starting: back to stock, forget everything
void release(MxMod*);   // this mod is going away
}
