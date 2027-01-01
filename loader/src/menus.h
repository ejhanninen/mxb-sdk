#pragma once
#include "mxb/mxb.h"

// Adds a layout file (.mnu) of a mod's own to the game's menus. Also online: it is only something to look at and click.
namespace mxb::menus {
MxResult add(const char* path);
}
