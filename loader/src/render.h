#pragma once
#include "mxb/mxb.h"

// The two moments around the drawing of a frame that mods can take part in, and the camera of the main 3D view as OpenGL matrices.
namespace mxb::render {
bool wanted();  // is anybody listening?
void before();  // MX_BEFORE_RENDER
void after();   // MX_RENDER, with plain OpenGL ready for use
bool camera(MxRender& out); // matches the game's depth buffer
void set_window(float width, float height); // for a picture that does not tell its own size yet
}
