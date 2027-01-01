#include "state.h"
#include "code.h"
#include "engine.h"
#include "files.h"
#include "looks.h"
#include "writes.h"

namespace mxb::state {
void init() { engine::closed = &sync; }
void sync() {
    looks::refresh();
    writes::sync();
    code::sync();
    engine::sync();
}
void detach() {
    code::clear(); // first: from here on the game runs its own code
    files::clear();
    writes::clear();
    engine::sync();
}
void release(MxMod* mod) {
    files::release(mod);
    code::release(mod);
    writes::release(mod);
    engine::release(mod);
}
}
