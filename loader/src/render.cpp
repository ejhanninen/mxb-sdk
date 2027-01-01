#include "render.h"
#include "game.h"
#include "gl.h"
#include "memory.h"
#include "mods.h"
#include "session.h"
#include <algorithm>
#include <cmath>

namespace mxb::render {
namespace {
namespace V = game::view;
struct Main { const uint8_t* view; float area[4], matrix[16], fov; }; // area: left, bottom, width, height
float g_width = 0, g_height = 0;

// The view that fills the screen: the first ordinary one in use.
bool main_view(Main& out) {
    const auto* b = session::build();
    if (!b) return false;
    for (uint32_t i = 0; i < V::count; ++i) {
        const uint8_t *v = session::image() + b->views + i * V::stride, *camera = nullptr;
        int used, special;
        if (!mem::read(v + V::used, used) || !used || !mem::read(v + V::special, special) || special) continue;
        out.view = v;
        if (!mem::read(v + V::camera, camera) || !camera || !mem::read(v + V::left, out.area[0]) || !mem::read(v + V::bottom, out.area[1]) || !mem::read(v + V::width, out.area[2]) || !mem::read(v + V::height, out.area[3])) continue;
        if (!mem::read(camera + V::camera_matrix, out.matrix) || !mem::read(camera + V::camera_fov, out.fov)) continue;
        const bool sane = std::all_of(std::begin(out.matrix), std::end(out.matrix), [](float f) { return std::fabs(f) < 1e6f; }); // false for NaN
        if (sane && out.fov > 0.5f && out.fov < 179 && out.area[2] > 0 && out.area[3] > 0) return true;
    }
    return false;
}
const uint8_t* screen() {
    const uint8_t *step = nullptr, *out = nullptr;
    return mem::read(session::image() + session::build()->screen, step) && mem::read(step, out) ? out : nullptr;
}
}

void set_window(float w, float h) { g_width = w; g_height = h; }

bool camera(MxRender& out) {
    Main m;
    if (g_width <= 0 || g_height <= 0 || !main_view(m)) return false;
    // The game's own rule: the angle is for a 4:3 screen, and wider screens show more at the sides. Half the width and height one metre away.
    float aspect = 0;
    if (!mem::read(screen() + V::screen_aspect, aspect) || !(aspect > 0.1f && aspect < 20)) aspect = g_width / g_height;
    aspect *= m.area[2] / m.area[3];
    float side = std::tan(m.fov * 0.5f * 3.14159265f / 180);
    if (aspect > 1.3333f) side *= aspect / 1.3333f;
    const float height = side / aspect;
    float near_z = 0, far_z = 0;
    if (!mem::read(m.view + V::near_z, near_z) || !mem::read(m.view + V::far_z, far_z) || !(near_z > 0) || !(far_z > near_z)) return false;
    near_z *= std::tan(3.14159265f / 18) / side; // the game brings this closer for wide angles
    out = {};
    mem::read(m.view + 4, out.view_id);
    out.near_z = near_z;
    out.far_z = far_z;
    float* p = out.projection; // glFrustum, column by column
    p[0] = 1 / side; p[5] = 1 / height;
    p[10] = -(far_z + near_z) / (far_z - near_z); p[11] = -1;
    p[14] = -2 * far_z * near_z / (far_z - near_z);
    const float* c = m.matrix; // the game looks along +z, OpenGL along -z
    for (int axis = 0; axis < 3; ++axis) {
        const float flip = axis == 2 ? -1.0f : 1.0f;
        for (int k = 0; k < 3; ++k) out.view[k * 4 + axis] = flip * c[k * 4 + axis];
        out.view[12 + axis] = -flip * (c[axis] * c[3] + c[4 + axis] * c[7] + c[8 + axis] * c[11]);
    }
    out.view[15] = 1;
    int width = 0, tall = 0;
    if (!mem::read(screen() + V::screen_width, width) || !mem::read(screen() + V::screen_height, tall) || width < 1 || tall < 1) { width = static_cast<int>(g_width); tall = static_cast<int>(g_height); }
    const float area[4] = {m.area[0] * width, m.area[1] * tall, m.area[2] * width, m.area[3] * tall};
    for (int i = 0; i < 4; ++i) out.viewport[i] = static_cast<int>(area[i]);
    return true;
}

bool wanted() { return mods::wants(MX_BEFORE_RENDER) || mods::wants(MX_RENDER); }
void before() { if (mods::wants(MX_BEFORE_RENDER)) mods::emit(MX_BEFORE_RENDER); }
void after() {
    MxRender info;
    if (!mods::wants(MX_RENDER) || !gl::ready() || !camera(info)) return;
    const gl::Guard guard(false); // the depth of the scene is on the surface the game was drawing on
    glViewport(info.viewport[0], info.viewport[1], info.viewport[2], info.viewport[3]);
    glMatrixMode(GL_PROJECTION); glLoadMatrixf(info.projection);
    glMatrixMode(GL_MODELVIEW); glLoadMatrixf(info.view);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_TRUE);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glColor4f(1, 1, 1, 1);
    mods::emit(MX_RENDER, &info, sizeof info);
}
}
