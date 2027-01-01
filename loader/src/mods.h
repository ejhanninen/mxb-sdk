#pragma once
#include "mxb/mxb.h"
#include <string>
#include <vector>

namespace mxb::mods {
struct Summary {
    std::string id, name, version, author, error;
    bool loaded;
    float ms, worst; // per frame, and the most in the last second
};
void init(const char* game_version);
void shutdown();
void frame_over(); // the costs of this frame are complete
void tick(); // hot reload; call once per frame, never from inside a mod callback
void emit(MxEvent event, const void* data = nullptr, int size = 0);
void emit_ui(); // each mod's menu section
void emit_windows(); // each mod's own windows
bool wants(MxEvent event); // is anybody listening?
void call_message(MxMod*, MxMessageFn, void* user, MxMessage*); // with the same crash protection as events
void call_code(MxMod*, MxCallFn, void* user, MxCall*);
void call_inside(MxMod*, MxInsideFn, void* user, MxRegisters*);
void call_file(MxMod*, MxFileFn, void* user, MxFileValue*);
const char* name(const MxMod*);
std::vector<Summary> list();
}
