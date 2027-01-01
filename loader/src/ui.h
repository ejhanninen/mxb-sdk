#pragma once
#include "mxb/mxb.h"

// The hook on the end of every frame, the SDK's own small window (Ctrl+F8), keys and the mouse.
namespace mxb::ui {
bool install(); // hooks the game's frame swap
void uninstall();
void on_screen(int state); // what the game says it is showing, just before each frame ends
bool begin_section(const char* title, const char* id); // around what a mod draws: whatever it leaves open is closed after its turn
void end_section();
void begin_windows(const char* id);
void end_windows();
MxResult raw(MxImgui* out); // the library itself, for mods
}
