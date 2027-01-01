// game.h - the map of the game: where everything is in MX Bikes beta21g. Written by tools/make_map.py, do not edit.
//
//   if (auto* p = game::rider_pose()) if (p->fallen) ...          // your own rider. Every pointer is NULL while there is nothing. Online there is
//                                                                 // no bike, physics, track, controls, race and options; the rest is there
//   if (auto* c = game::camera()) c->mode = 1;                    // straight into the game's memory
//   for (int i = 0; auto* e = game::queue(i); ++i) ...            // lists end with NULL. Where an id is asked for, xyz_id(i) lists them
//   mx::hook(fn::piece_draw, ...);  mx::engine(msg::object_load, ...);
//
// Ask again every frame: the game frees things. What you write stays: put it back yourself, or use mx::patch().
// fn: functions by name. msg: docs/messages.md tells what they want. driver, windows, shaders: what the game calls in OpenGL, the sound library and
// Windows, and its shader programs.
#pragma once
#include "mxb.h"
#include <cstring>
#pragma warning(push)
#pragma warning(disable : 4201) // structs without a name
#pragma pack(push, 1)
#define MX_JOIN2(a, b) a##b
#define MX_JOIN(a, b) MX_JOIN2(a, b)
#define MX_AT(offset, field) struct { char MX_JOIN(before_, __LINE__)[offset]; field; }

namespace game {
// How the game keeps things: one step each, and NULL goes through all of them.
namespace walk {
using P = uint8_t*;
template <class T> T get(P p, ptrdiff_t at) { T v; memcpy(&v, p + at, sizeof v); return v; }
inline P add(P p, ptrdiff_t at) { return p ? p + at : nullptr; }
inline P ptr(P p, ptrdiff_t at) { return p ? get<P>(p, at) : nullptr; }
inline P each(P p, int i, int n, ptrdiff_t at, ptrdiff_t size) { return p && i >= 0 && i < n ? p + at + i * size : nullptr; }
inline P list(P p, int i, ptrdiff_t count, int most, ptrdiff_t at, ptrdiff_t size) { return p && i < most && i < get<int>(p, count) ? each(p, i, most, at, size) : nullptr; }
inline P plist(P p, int i, ptrdiff_t count, int most, ptrdiff_t at, ptrdiff_t size) { return p && i < most && i < get<int>(p, count) ? each(ptr(p, at), i, most, 0, size) : nullptr; }
inline P ptrs(P p, int i, int n, ptrdiff_t at) { return ptr(each(p, i, n, at, 8), 0); }
inline P cptrs(P p, int i, ptrdiff_t count, int most, ptrdiff_t at) { return ptr(list(p, i, count, most, at, 8), 0); }
inline P pptrs(P p, int i, ptrdiff_t count, int most, ptrdiff_t at) { return ptr(plist(p, i, count, most, at, 8), 0); }
inline P in_table(P t, int id) { // {count; {id; -; thing}...}, in order
    int low = 0, high = t && id ? get<int>(t, 0) : 0;
    while (low < high) {
        const int middle = (low + high) / 2, here = get<int>(t, 4 + middle * 16);
        if (here == id) return get<P>(t, 12 + middle * 16);
        if (here < id) low = middle + 1; else high = middle;
    }
    return nullptr;
}
inline P ids(P p, int id, ptrdiff_t at) { return in_table(ptr(p, at), id); }
inline P idof(P p, int i, ptrdiff_t at) { P t = ptr(p, at); return t ? each(t, i, get<int>(t, 0), 4, 16) : nullptr; }
inline P find(P p, ptrdiff_t table, ptrdiff_t id) { return p ? in_table(ptr(mx::looks(), table), get<int>(p, id)) : nullptr; }
template <size_t N> P parts(P p, int i, const uint32_t (&at)[N]) { return p && i >= 0 && i < static_cast<int>(N) ? p + at[i] : nullptr; }
inline P chain(P p, int i, ptrdiff_t first, ptrdiff_t next) { for (p = ptr(p, first); p && i > 0; --i) p = ptr(p, next); return i < 0 ? nullptr : p; }
inline P shapes(P p, int i) { return p && get<int>(p, 8) >= 10 && get<int>(p, 8) <= 13 ? chain(p, i, 0x88, 0x38) : nullptr; } // what is in a group of the physics
constexpr uint32_t effects[] = {0xed50e0, 0xedddc0, 0xe976c0, 0xea0394, 0xea9080, 0xeb1d54, 0xe62960, 0xe6b634, 0xec3720, 0xecc3f4, 0xee6aa0, 0xeef774, 0xebaa40, 0xe7d000, 0xe74320, 0xe85ce0, 0xe8e9e0};
constexpr uint32_t engine_sounds[] = {0x7c4, 0x1510, 0x225c};
constexpr uint32_t hud_labels[] = {0x78, 0xc4, 0xf4, 0x10c, 0x124, 0x13c, 0x154, 0x16c, 0x184};
constexpr uint32_t ghosts[] = {0xf3e518, 0x109e378, 0x106be18, 0x1070e6c, 0x1075ec0, 0x107af14, 0x107ff68, 0x1084fbc, 0x108a010, 0x108f064, 0x10940b8, 0x109910c};
constexpr uint32_t bodies[] = {0x440, 0x3798, 0x5368, 0x68d8, 0x14be8, 0x22ef8, 0x23fb8};
}
inline int me() { auto* b = mx::looks(); return b ? walk::get<int>(b, 0xe62710) - 1 : -1; } // your own rider, from 0
namespace walk {
inline P pages() { P p = mx::looks(); return p ? p : mx::menus(); } // the main menu has no session
inline P looks_of(int rider) { return rider == me() ? mx::looks() : mx::base(); }
inline P bike() { // yours, in the physics
    P b = mx::base(), rider = each(b, me(), 50, 0xf4ee20, 0x5b24);
    if (!rider || !get<int>(rider, 0)) return nullptr;
    P link = in_table(ptr(b, 0x567770), get<int>(rider, 0x4));
    P found = link ? in_table(ptr(ptr(link, 8), 0x28), get<int>(link, 0)) : nullptr;
    return found && get<int>(found, 0x38) ? found : nullptr;
}
}

union Game {
    MX_AT(0x8ee698, int clock); // ms, the game's own clock
    MX_AT(0x8ee69c, int frame_time); // ms, length of the last frame
    MX_AT(0xa8c, int frame_limit); // ms, shortest frame. core.ini [framerate] cap
    MX_AT(0x10, int frame_limit_on);
    MX_AT(0x8fcc5c, int event_kind); // 0 on this PC, 2 online race, 3 online testing
    MX_AT(0x8fca24, int own_rider); // the player's place in the list of riders, from 1
    MX_AT(0x144, int headset); // 0 none, 1 Oculus, 2 OpenVR
    MX_AT(0x1e7d8, int stereo);
    MX_AT(0x8e5558, int focus); // its window is the one in use
    MX_AT(0xe84, char title[64]); // of the window; message 5
    MX_AT(0x150, int fps_shown); // frames per second in a corner; message 20
    MX_AT(0x14c, int fps_corner); // 1 right, 2 bottom, 3 both
    int version_shown; // message 21
    MX_AT(0x698, int version_corner);
};
inline Game* game() { return reinterpret_cast<Game*>(walk::add(mx::base(), 0x565cec)); }

union Picture {
    MX_AT(0x18, int width); // pixels, of what the game draws
    MX_AT(0x1c, int height); // pixels
    MX_AT(0x20, float aspect);
};
inline Picture* picture() { return reinterpret_cast<Picture*>(walk::ptr(walk::ptr(mx::looks(), 0x584540), 0x0)); }

union Screenshot {
    MX_AT(0x2dc, int size); // pixels, width of the big one, message 30
    MX_AT(0x558, int height); // pixels
    int samples;
    MX_AT(0x2e0, int format); // 0 TGA, 1 JPG
};
inline Screenshot* screenshot() { return reinterpret_cast<Screenshot*>(walk::add(mx::looks(), 0x565d1c)); }

union Debug {
    MX_AT(0x468, int physics); // draws the shapes the physics uses; a key of the game goes through its pages
    MX_AT(0x460, int physics_page);
    int links; // draws the solver of arms and legs
    MX_AT(0x1d80, int draw_statistics); // lets Ctrl+R show them
};
inline Debug* debug() { return reinterpret_cast<Debug*>(walk::add(mx::base(), 0xe53f04)); }

union Music {
    MX_AT(0xeef50, int current); // number of the song
    MX_AT(0x10, int playing);
    int id; // id, for messages 695 to 703
    MX_AT(0x191c, int pause); // ms, until the next one
};
inline Music* music() { return reinterpret_cast<Music*>(walk::add(mx::looks(), 0xe54360)); }

union MusicSong {
    MX_AT(0x4, char name[256]);
};
inline MusicSong* music_song(int song) { return reinterpret_cast<MusicSong*>(walk::list(mx::looks(), song, 0xf3dc84, 0x64, 0xf48680, 0x108)); }

union GameRandomSeed {
    int value; // next = (seed * 0x41c64e6d + 0x3039) % 0x7fffffff
};
inline GameRandomSeed* game_random_seed() { return reinterpret_cast<GameRandomSeed*>(walk::add(mx::base(), 0x39268c)); }

union Window {
    MX_AT(0x1ebc84, int width); // pixels
    MX_AT(0x1ebc88, int height); // pixels
    MX_AT(0x1ebc64, int samples); // multisampling
    int mode;
    MX_AT(0x1e4470, int shape); // picture shape chosen; message 62 sets it
    MX_AT(0x1e4474, float aspect); // width / height of the picture
};
inline Window* window() { return reinterpret_cast<Window*>(walk::add(mx::looks(), 0x39875c)); }

union Graphics {
    int texture_compression; // 4 S3TC, 3 the driver's, 2 16 bit, 1 none, 0 the driver's choice
    MX_AT(0x4, int texture_size); // counts for textures loaded later
    MX_AT(0x8, int texture_filter);
    MX_AT(0xc, float anisotropic);
    MX_AT(0x10, float detail_bias); // how soon simpler models are used
    MX_AT(0x14, float terrain_detail_bias);
    MX_AT(0x18, int mirrors_off);
    MX_AT(0x1c, int screens_off); // pictures inside the scene, such as big screens
    MX_AT(0x20, int reflections_off);
    MX_AT(0x24, int shaders_off);
    MX_AT(0x28, int shadows_off); // all of them
    MX_AT(0x2c, int moving_shadows_off);
    MX_AT(0x30, int wet_mirror_off);
    MX_AT(0x34, int grass_off);
    MX_AT(0x38, int loose_dirt_off);
    MX_AT(0x3c, int hdr); // needs new pictures: message 67
    MX_AT(0x40, int mirror_wet_mirror_off); // inside mirrors
    MX_AT(0x44, int mirror_grass_off);
    MX_AT(0x48, int mirror_loose_dirt_off);
};
inline Graphics* graphics() { return reinterpret_cast<Graphics*>(walk::add(mx::looks(), 0x57cb80)); }

union Gpu {
    int texture_size; // pixels, biggest
    MX_AT(0x8, int texture_units);
    MX_AT(0x18, int s3tc);
    MX_AT(0x20, float anisotropic); // highest
    MX_AT(0x2c, int float_target);
    MX_AT(0x30, int float_texture);
    MX_AT(0x3c, int framebuffers);
    MX_AT(0x44, int samples); // most
    MX_AT(0x54, int cube_size); // pixels
    MX_AT(0x6c, int vertex_buffers);
    MX_AT(0x70, int shaders);
    MX_AT(0x74, int image_units);
};
inline Gpu* gpu() { return reinterpret_cast<Gpu*>(walk::add(mx::looks(), 0x5847c0)); }

union Light {
    int used; // messages 182 and 183 make and delete one; their id is this number
    MX_AT(0x4, int type); // 0 sun, 1 point, 2 spot
    MX_AT(0x8, float position[3]); // m
    MX_AT(0x14, float fade); // 1/m, full strength up to 1 / fade metres
    MX_AT(0x18, float direction[3]); // length 1
    MX_AT(0x24, float colour[3]); // 0 to 1, and above
    MX_AT(0x30, float cos_inner); // spot: cosine of half the bright angle
    MX_AT(0x34, float cos_outer);
    MX_AT(0x38, float falloff);
};
inline Light* light(int light) { return reinterpret_cast<Light*>(walk::each(mx::looks(), light, 0x64, 0x581700, 0x3c)); }

union Sky {
    MX_AT(0xb0, int on);
    MX_AT(0xb4, int object); // id, message 69 loads another one
    MX_AT(0xb8, int background); // id, far hills
    MX_AT(0xbc, float colour[3]);
    MX_AT(0xd0, float shade[3]); // light where the sun does not reach
    MX_AT(0xe0, float clear_colour[3]);
    MX_AT(0x4, int fog); // on
    float fog_density; // 1/m, what is left at a distance: exp(-density * distance)
    MX_AT(0xa0, float fog_colour[4]);
};
inline Sky* sky() { return reinterpret_cast<Sky*>(walk::add(mx::looks(), 0x57cb70)); }

union View {
    int used;
    MX_AT(0x4, int id);
    MX_AT(0x8, int skipped);
    MX_AT(0x14, float area[5]); // width, height, left, right, bottom; parts of the window, bottom from its lower edge
    MX_AT(0x30, void* camera); // 0xe4 bytes: +4 field of view, +0x60 matrix
    MX_AT(0x68, float near_); // m
    MX_AT(0x70, float far_); // m
    MX_AT(0x74, float to_screen[16]); // world to screen
    MX_AT(0x190, int no_wet_mirror);
    MX_AT(0x194, int no_grass);
    MX_AT(0x198, int no_loose_dirt);
};
inline View* view(int view) { return reinterpret_cast<View*>(walk::each(mx::looks(), view, 0xa, 0x57cc60, 0x750)); }

union Queue {
    void* object;
    MX_AT(0x8, int flags); // 1 gets shadows, 2 in the wet mirror
    MX_AT(0x10, void* surface);
    MX_AT(0x18, void* node);
    MX_AT(0x30, int texture); // OpenGL name
    MX_AT(0x34, int class_); // 0 solid, 1 holes, 2 see-through
    MX_AT(0x50, float distance); // m
    MX_AT(0x6c, int first_index);
    MX_AT(0x70, int triangle_count);
    MX_AT(0x78, int first_vertex);
    MX_AT(0x7c, int vertex_count);
};
inline Queue* queue(int piece) { return reinterpret_cast<Queue*>(walk::pptrs(mx::looks(), piece, 0x57cb50, 0x10000, 0x57cb58)); }

union GlState {
    float clear_colour[4];
    MX_AT(0x10, int light);
    MX_AT(0x24, int depth_test_off);
    MX_AT(0x28, int depth_write_off);
    MX_AT(0x2c, int blend);
    MX_AT(0x30, int alpha_test);
    MX_AT(0x34, int both_sides);
    MX_AT(0x138, int program); // shader in use
};
inline GlState* gl_state() { return reinterpret_cast<GlState*>(walk::ptr(mx::looks(), 0x5843b0)); }

union ObjectId {
    int value; // id
};
inline ObjectId* object_id(int object) { return reinterpret_cast<ObjectId*>(walk::idof(mx::looks(), object, 0x584870)); }

union Object {
    char file[100];
    MX_AT(0x10c, int kind); // 0 thing, 1 track
    MX_AT(0x110, int flags); // 0x20 sky, 0x40 far hills, 0x80 opacity, 0x100 hidden, 0x200 skin, 0x400 gets shadows, 0x800 and 0x1000 pieces moved, 0x2000 shape changes
    MX_AT(0x114, int parent); // id
    MX_AT(0x118, int parent_node); // from 1
    MX_AT(0x11c, float matrix[16]);
    MX_AT(0x15c, float box[6]); // m, in its own axes: low corner, high corner. Without end for some that move
    MX_AT(0x1e8, int detail); // detail level in use
    MX_AT(0x1ec, int detail_count);
    MX_AT(0x270, float light_direction[3]); // all lights together, worked out for the middle of the object
    MX_AT(0x27c, float light_colour[3]);
    MX_AT(0x2d0, int reflection); // id, live surroundings; messages 210 to 213
    MX_AT(0x1900, int hide_in_view); // id, a view that does not show it, or 0
    MX_AT(0x1904, int only_in_view); // id, the only view that shows it, or 0
};
inline Object* object(int object) { return reinterpret_cast<Object*>(walk::ids(mx::looks(), object, 0x584870)); } // object: its id

union ObjectDetail {
    float switch_; // used once the object looks smaller than this
    MX_AT(0x10, int node_count);
};
inline ObjectDetail* object_detail(int object, int detail) { return reinterpret_cast<ObjectDetail*>(walk::cptrs(walk::ids(mx::looks(), object, 0x584870), detail, 0x1ec, 8, 0x1f0)); } // object: its id

union ObjectNode {
    char name[100];
    MX_AT(0x64, int flags);
    MX_AT(0x3b8, int shape); // shape change in use
};
inline ObjectNode* object_node(int object, int detail, int node) { return reinterpret_cast<ObjectNode*>(walk::plist(walk::cptrs(walk::ids(mx::looks(), object, 0x584870), detail, 0x1ec, 8, 0x1f0), node, 0x10, 0x1000, 0x18, 0x3f8)); } // object: its id

union ObjectBone {
    char name[100]; // the same things as object.node, with where they are; right in detail 0
    MX_AT(0x64, int flags); // 0x400 hidden, 0x800 bends the skin, 0x2000 has a skin, 0x4000 placed by hand
    MX_AT(0x68, float local[16]); // place seen from its parent, in rows; animations write it
    MX_AT(0xc0, float work[16]); // the same with the turns of the game added
    MX_AT(0x100, float world[16]); // place in the world
    MX_AT(0x140, float in_view[16]); // place seen from the camera, for the view drawn last
    MX_AT(0x180, float bind[16]); // from the resting model to the bone
    MX_AT(0x1c0, float skin[16]); // world * bind: from the resting model to the world
    MX_AT(0x200, int parent); // from 1; 0 none
};
inline ObjectBone* object_bone(int object, int detail, int bone) { return reinterpret_cast<ObjectBone*>(walk::plist(walk::cptrs(walk::ids(mx::looks(), object, 0x584870), detail, 0x1ec, 8, 0x1f0), bone, 0x10, 0x1000, 0x18, 0x3f8)); } // object: its id

union ObjectBonePiece {
    MX_AT(0xc, int surface);
    MX_AT(0x68, int first_triangle);
    MX_AT(0x70, int triangle_count);
    MX_AT(0x74, int first_vertex); // in object.mesh, in the axes of this bone
    MX_AT(0x7c, int vertex_count);
};
inline ObjectBonePiece* object_bone_piece(int object, int detail, int bone, int piece) { return reinterpret_cast<ObjectBonePiece*>(walk::plist(walk::plist(walk::cptrs(walk::ids(mx::looks(), object, 0x584870), detail, 0x1ec, 8, 0x1f0), bone, 0x10, 0x1000, 0x18, 0x3f8), piece, 0x2a0, 0x10000, 0x2a8, 0x80)); } // object: its id

union ObjectBoneCorner {
    float position[3]; // m, of a skin that bends, in the resting model
    MX_AT(0xc, float normal[3]);
    MX_AT(0x18, float tangent[4]);
    MX_AT(0x28, int bones); // how many pull at it
    MX_AT(0x2c, int bone[10]); // which ones, from 0
    MX_AT(0x54, float weight[10]);
};
inline ObjectBoneCorner* object_bone_corner(int object, int detail, int bone, int corner) { return reinterpret_cast<ObjectBoneCorner*>(walk::plist(walk::plist(walk::cptrs(walk::ids(mx::looks(), object, 0x584870), detail, 0x1ec, 8, 0x1f0), bone, 0x10, 0x1000, 0x18, 0x3f8), corner, 0x2b0, 0x100000, 0x2b8, 0x7c)); } // object: its id

union ObjectMesh {
    MX_AT(0x16c, int format);
    MX_AT(0x170, int vertex_count);
    MX_AT(0x178, void* positions); // 3 decimals each
    MX_AT(0x188, void* colours); // 4 bytes each
    MX_AT(0x190, void* uv); // 2 decimals each
    MX_AT(0x198, void* uv2);
    MX_AT(0x1b0, void* normals); // 3 decimals each
    MX_AT(0x1b8, void* tangents); // 4 decimals each
    MX_AT(0x210, int triangle_count);
    MX_AT(0x218, void* indices); // 3 numbers each
};
inline ObjectMesh* object_mesh(int object, int detail) { return reinterpret_cast<ObjectMesh*>(walk::ptr(walk::cptrs(walk::ids(mx::looks(), object, 0x584870), detail, 0x1ec, 8, 0x1f0), 0x30)); } // object: its id

union ObjectNodeShape {
    int keys;
    MX_AT(0x28, float value); // 0 to 1; messages 119 and 128 set it
};
inline ObjectNodeShape* object_node_shape(int object, int detail, int node, int shape) { return reinterpret_cast<ObjectNodeShape*>(walk::list(walk::plist(walk::cptrs(walk::ids(mx::looks(), object, 0x584870), detail, 0x1ec, 8, 0x1f0), node, 0x10, 0x1000, 0x18, 0x3f8), shape, 0x2c0, 5, 0x2c8, 0x30)); } // object: its id

union ShadowId {
    int value; // id
};
inline ShadowId* shadow_id(int shadow) { return reinterpret_cast<ShadowId*>(walk::idof(mx::looks(), shadow, 0x57cb68)); }

union Shadow {
    MX_AT(0x4, int quality); // by distance: 0 and 1 drawn, 2 not
    MX_AT(0x10, int size); // pixels
    MX_AT(0x330, float box[24]); // m, 8 corners in the world
};
inline Shadow* shadow(int shadow) { return reinterpret_cast<Shadow*>(walk::ids(mx::looks(), shadow, 0x57cb68)); } // shadow: its id

union ShadowCaster {
    MX_AT(0x8, int object); // id
    MX_AT(0x1c, int off); // message 221
};
inline ShadowCaster* shadow_caster(int shadow, int caster) { return reinterpret_cast<ShadowCaster*>(walk::list(walk::ids(mx::looks(), shadow, 0x57cb68), caster, 0x14, 0x14, 0x18, 0x20)); } // shadow: its id

union SoftShadowId {
    int value; // id
};
inline SoftShadowId* soft_shadow_id(int shadow) { return reinterpret_cast<SoftShadowId*>(walk::idof(mx::looks(), shadow, 0x57cb60)); }

union SoftShadow {
    MX_AT(0x10, int size); // pixels
};
inline SoftShadow* soft_shadow(int shadow) { return reinterpret_cast<SoftShadow*>(walk::ids(mx::looks(), shadow, 0x57cb60)); } // shadow: its id

union SoftShadowCaster {
    MX_AT(0x8, int object); // id
    MX_AT(0x1c, int off);
};
inline SoftShadowCaster* soft_shadow_caster(int shadow, int caster) { return reinterpret_cast<SoftShadowCaster*>(walk::list(walk::ids(mx::looks(), shadow, 0x57cb60), caster, 0x14, 0x14, 0x18, 0x20)); } // shadow: its id

union ReflectionId {
    int value; // id
};
inline ReflectionId* reflection_id(int reflection) { return reinterpret_cast<ReflectionId*>(walk::idof(mx::looks(), reflection, 0x581580)); }

union Reflection {
    int size; // pixels
    MX_AT(0x4, int object); // id, the one it is made around; message 211
    MX_AT(0x10, int needed); // this frame
    MX_AT(0x14, float position[3]); // m
};
inline Reflection* reflection(int reflection) { return reinterpret_cast<Reflection*>(walk::ids(mx::looks(), reflection, 0x581580)); } // reflection: its id

union CloudId {
    int value; // id
};
inline CloudId* cloud_id(int cloud) { return reinterpret_cast<CloudId*>(walk::idof(mx::looks(), cloud, 0x399070)); }

union Cloud {
    int flags; // 1 picture, 4 stretched, 8 flat, 0x10 unlit
    MX_AT(0x4, int max_);
    MX_AT(0x8, int count);
    MX_AT(0x10, void* points); // 0x24 bytes each, as cloud.point
    MX_AT(0xd8, int texture); // OpenGL name
};
inline Cloud* cloud(int cloud) { return reinterpret_cast<Cloud*>(walk::ids(mx::looks(), cloud, 0x399070)); } // cloud: its id

union CloudPoint {
    float position[3]; // m
    MX_AT(0xc, uint8_t colour[4]); // red, green, blue, opacity
    MX_AT(0x10, float velocity[3]); // m/s
    MX_AT(0x1c, float size); // m
    MX_AT(0x20, uint8_t picture);
};
inline CloudPoint* cloud_point(int cloud, int point) { return reinterpret_cast<CloudPoint*>(walk::plist(walk::ids(mx::looks(), cloud, 0x399070), point, 8, 0x10000, 0x10, 0x24)); } // cloud: its id

union SimulationId {
    int value; // id
};
inline SimulationId* simulation_id(int simulation) { return reinterpret_cast<SimulationId*>(walk::idof(mx::looks(), simulation, 0x565cb0)); }

union Simulation {
    int max_;
    MX_AT(0x10, float gravity); // m/s2
    MX_AT(0x14, float drag);
    MX_AT(0x18, float life); // s
    MX_AT(0x1c, float start_size); // m
    MX_AT(0x20, float end_size); // m
    MX_AT(0xcc, float colour_factor[3]);
};
inline Simulation* simulation(int simulation) { return reinterpret_cast<Simulation*>(walk::ids(mx::looks(), simulation, 0x565cb0)); } // simulation: its id

union SimulationEmitterId {
    int value; // id
};
inline SimulationEmitterId* simulation_emitter_id(int simulation, int emitter) { return reinterpret_cast<SimulationEmitterId*>(walk::idof(walk::ids(mx::looks(), simulation, 0x565cb0), emitter, 0xd8)); } // simulation: its id

union SimulationEmitter {
    MX_AT(0xc, float radius); // m
    MX_AT(0x10, float side_axes[6]); // two of them: the circle it comes from
    MX_AT(0x28, int off);
    MX_AT(0x2c, float position[3]); // m, messages 381 to 383 move it
    MX_AT(0x38, float rate); // 1/s
    MX_AT(0x3c, float time_left); // s, gathered for the next one
    MX_AT(0x40, float strength);
    MX_AT(0x44, float velocity[3]); // m/s
    MX_AT(0x50, float angle); // how far they fly apart
};
inline SimulationEmitter* simulation_emitter(int simulation, int emitter) { return reinterpret_cast<SimulationEmitter*>(walk::ids(walk::ids(mx::looks(), simulation, 0x565cb0), emitter, 0xd8)); } // simulation: its id, emitter: its id

union SimulationPoint {
    MX_AT(0x38, int used);
    MX_AT(0x3c, float age); // s
    float strength;
    MX_AT(0x4, float start[3]); // m
    MX_AT(0x10, float start_velocity[3]); // m/s
    MX_AT(0x20, float position[3]); // m
    MX_AT(0x2c, float velocity[3]); // m/s
    MX_AT(0x40, float size); // m
    MX_AT(0x44, uint8_t colour[4]);
    MX_AT(0x48, uint8_t picture);
};
inline SimulationPoint* simulation_point(int simulation, int point) { return reinterpret_cast<SimulationPoint*>(walk::plist(walk::ids(mx::looks(), simulation, 0x565cb0), point, 0, 0x10000, 8, 0x4c)); } // simulation: its id

union Effect {
    int simulation; // id
    MX_AT(0x4, int cloud); // id
    MX_AT(0x8, int count); // points shown now
    MX_AT(0x8cac, int kind); // 0 wheel, 1 slip smoke, 2 crash, 3 exhaust
    MX_AT(0x8cb0, float min_speed); // m/s
    MX_AT(0x8cb4, float min_slip);
    MX_AT(0x8cb8, float exit_speed_scale);
    MX_AT(0x8cbc, float exit_angle); // degrees
    MX_AT(0x8cc0, float exit_variance);
    MX_AT(0x8cc4, float frequency);
    MX_AT(0x8cc8, float size_speed_scale);
    MX_AT(0x8ccc, float size_slip_scale);
    MX_AT(0x8cd0, float momentum_scale);
};
inline Effect* effect(int effect) { return reinterpret_cast<Effect*>(walk::parts(mx::looks(), effect, walk::effects)); }

union EffectRules {
    MX_AT(0x10, float gravity); // m/s2
    MX_AT(0x14, float drag);
    MX_AT(0x18, float life); // s
    MX_AT(0x1c, float start_size); // m
    MX_AT(0x20, float end_size); // m
    MX_AT(0x24, int colour_keys); // how many of the 5 are used
    MX_AT(0x28, float red[10]); // 5 pairs: moment 0 to 1, value
    MX_AT(0x50, float green[10]);
    MX_AT(0x78, float blue[10]);
    MX_AT(0xa0, int opacity_keys);
    MX_AT(0xa4, float opacity[10]);
    MX_AT(0xcc, float colour_factor[3]);
};
inline EffectRules* effect_rules(int effect) { return reinterpret_cast<EffectRules*>(walk::find(walk::parts(mx::looks(), effect, walk::effects), 0x565cb0, 0x0)); }

union Marks {
    int max_; // message 198 makes a set, 200 and 201 add to it
    MX_AT(0x2c, float repeat); // m, length of one picture
    MX_AT(0x30, int hidden);
};
inline Marks* marks(int set) { return reinterpret_cast<Marks*>(walk::ptrs(mx::looks(), set, 0xa, 0x5815a0)); }

union TyreMarks {
    MX_AT(0x1ac24, int next); // where the next one goes
    int count; // at most 4000
};
inline TyreMarks* tyre_marks() { return reinterpret_cast<TyreMarks*>(walk::add(mx::looks(), 0xedddb4)); }

union TyreMark {
    int continues; // the one before it
    MX_AT(0x10, float width[2]); // m, at both ends
    MX_AT(0x18, float from[3]); // m
    MX_AT(0x24, float to[3]); // m
    MX_AT(0x30, float normal[6]); // of the ground, at both ends
    MX_AT(0x48, uint8_t colour[8]); // red, green, blue, opacity at both ends
    MX_AT(0x54, float length); // m
};
inline TyreMark* tyre_mark(int mark) { return reinterpret_cast<TyreMark*>(walk::plist(mx::looks(), mark, 0xedddb4, 0xfa0, 0xef89d0, 0x58)); }

union Visor {
    int clean; // write 1
    MX_AT(0x14, int dirt_count); // 0 to 50
    MX_AT(0xcbe170, int tear_offs); // left; 21 at the start
    MX_AT(0xb5de54, int tear_off); // write 1 to pull one
    MX_AT(0x7398, float mud_colour[3]); // on bikes and riders
};
inline Visor* visor() { return reinterpret_cast<Visor*>(walk::add(mx::base(), 0x3dfd50)); }

union VisorDirt {
    float place[2]; // x, y
    MX_AT(0x8, float angle);
    MX_AT(0xc, float size);
    MX_AT(0x10, float picture); // 0 to 1: which of the pictures
    MX_AT(0x14, float moment); // 0 to 1: how late it appears within its step of the ride
};
inline VisorDirt* visor_dirt(int spot) { return reinterpret_cast<VisorDirt*>(walk::list(mx::base(), spot, 0x3dfd64, 0x32, 0x3dfd68, 0x18)); }

union VisorRain {
    float size_min;
    MX_AT(0x4, float size_more); // up to this much bigger
    MX_AT(0xc, float rate); // 1/s, new drops standing still
    MX_AT(0x10, float rate_speed); // more by speed
    MX_AT(0x1c, float speed_factor);
    MX_AT(0x20, float gravity_factor);
    MX_AT(0x24, float static_friction);
    MX_AT(0x28, float dynamic_friction);
};
inline VisorRain* visor_rain() { return reinterpret_cast<VisorRain*>(walk::add(mx::base(), 0x3e0224)); }

union VisorRainDrop {
    int used;
    MX_AT(0x4, int state); // 0 on the visor
    MX_AT(0x8, float place[2]); // x, y
    MX_AT(0x24, float size);
};
inline VisorRainDrop* visor_rain_drop(int drop) { return reinterpret_cast<VisorRainDrop*>(walk::each(mx::base(), drop, 0x32, 0x3e0258, 0x1e8)); }

union Text3dId {
    int value; // id
};
inline Text3dId* text3d_id(int set) { return reinterpret_cast<Text3dId*>(walk::idof(mx::looks(), set, 0x398478)); }

union Text3d {
    int font; // id
    MX_AT(0x4, int hidden);
    MX_AT(0x8, float near_); // m
    MX_AT(0xc, float near_fade); // m
    MX_AT(0x10, float far_); // m, gone from here
    MX_AT(0x14, float far_fade); // m
};
inline Text3d* text3d(int set) { return reinterpret_cast<Text3d*>(walk::ids(mx::looks(), set, 0x398478)); } // set: its id

union Text3dItemId {
    int value; // id
};
inline Text3dItemId* text3d_item_id(int set, int item) { return reinterpret_cast<Text3dItemId*>(walk::idof(walk::ids(mx::looks(), set, 0x398478), item, 0x18)); } // set: its id

union Text3dItem {
    char text[100]; // message 206 sets everything
    MX_AT(0x64, uint8_t colour[4]);
    MX_AT(0x68, uint8_t back[4]);
    MX_AT(0x6c, float position[3]); // m
    MX_AT(0x78, float height); // m
};
inline Text3dItem* text3d_item(int set, int item) { return reinterpret_cast<Text3dItem*>(walk::ids(walk::ids(mx::looks(), set, 0x398478), item, 0x18)); } // set: its id, item: its id

union NameTags {
    int set; // id, the text3d set of the names above riders
};
inline NameTags* name_tags() { return reinterpret_cast<NameTags*>(walk::add(mx::looks(), 0x109de94)); }

union FontId {
    int value; // id
};
inline FontId* font_id(int font) { return reinterpret_cast<FontId*>(walk::idof(mx::looks(), font, 0x584890)); }

union Font {
    char file[100];
    MX_AT(0x104, int uses);
    MX_AT(0x108, char name[100]);
    MX_AT(0x20c, int height); // pixels
    MX_AT(0x4a10, int texture); // OpenGL name
};
inline Font* font(int font) { return reinterpret_cast<Font*>(walk::ids(mx::looks(), font, 0x584890)); } // font: its id

union FontLetter {
    int used;
    MX_AT(0x4, int before); // pixels
    MX_AT(0x8, int width); // pixels
    MX_AT(0xc, int after); // pixels
    MX_AT(0x20, float corners[8]); // in the picture
};
inline FontLetter* font_letter(int font, int letter) { return reinterpret_cast<FontLetter*>(walk::each(walk::ids(mx::looks(), font, 0x584890), letter, 0x100, 0x210, 0x48)); } // font: its id

union SpriteId {
    int value; // id
};
inline SpriteId* sprite_id(int sprite) { return reinterpret_cast<SpriteId*>(walk::idof(mx::looks(), sprite, 0x399060)); }

union Sprite {
    char file[100];
    MX_AT(0x108, int frames);
    MX_AT(0x154, int uses);
};
inline Sprite* sprite(int sprite) { return reinterpret_cast<Sprite*>(walk::ids(mx::looks(), sprite, 0x399060)); } // sprite: its id

union Hud {
    int picture; // id
    MX_AT(0x4, float area[4]); // left, top, width, height
    MX_AT(0x14, float revs_centre[2]);
    MX_AT(0x1c, float revs_first_angle); // degrees
    MX_AT(0x20, float revs_last_angle); // degrees
    MX_AT(0xb0, float needle_width);
    MX_AT(0xb4, float needle_height);
    MX_AT(0xb8, float needle_radius);
    MX_AT(0xec, float shift_light_revs);
};
inline Hud* hud() { return reinterpret_cast<Hud*>(walk::add(walk::add(mx::looks(), 0x109dee0), 0x4)); }

union HudTick {
    int picture; // id
    MX_AT(0x4, uint8_t colour[4]);
    MX_AT(0x8, float radius);
    MX_AT(0xc, float width);
    MX_AT(0x10, float height);
};
inline HudTick* hud_tick(int tick) { return reinterpret_cast<HudTick*>(walk::each(walk::add(mx::looks(), 0x109dee0), tick, 3, 0x28, 0x14)); }

union HudLabel {
    int font; // id, labels: 0 numbers of the rev counter, 1 gear, 2 speed, 3 its unit, 4 lap, 5 last lap, 6 best lap, 7 water, 8 its unit
    MX_AT(0x4, float size);
    MX_AT(0x8, uint8_t colour[4]); // red, green, blue, opacity
    MX_AT(0xc, float place[2]); // not for label 0
    MX_AT(0x14, int align); // 0 left, 1 centre, 2 right. Not for label 0
};
inline HudLabel* hud_label(int label) { return reinterpret_cast<HudLabel*>(walk::parts(walk::add(mx::looks(), 0x109dee0), label, walk::hud_labels)); }

union Camera {
    int mode; // 0 fixed to the bike, 1 to the head, 2 outside
    MX_AT(0x4, int two_modes); // 1: only the first two can be chosen
    MX_AT(0xa74c00, float matrix[16]); // of the picture on screen
    MX_AT(0xa74c40, float velocity[3]); // m/s
    MX_AT(0xa74bfc, int rider); // who is watched
    MX_AT(0xa74c4c, float heading); // degrees
};
inline Camera* camera() { return reinterpret_cast<Camera*>(walk::add(mx::looks(), 0x3df798)); }

union CameraWatch {
    MX_AT(0x1118, int rider); // -1 none; see replay.rider
    MX_AT(0x1110, int camera);
    MX_AT(0x44, int fixed_cameras); // how many come before orbit
    int view; // number of its view
    MX_AT(0x48, float orbit_angles[3]); // degrees, around, up (5 to 40), tilt
    MX_AT(0x2c, float orbit_distance); // m, 1.5 to 5.5
    MX_AT(0x64, float orbit_fov); // degrees, 40 to 80
    MX_AT(0x10fc, int orbit_pace); // 1 to 6
    MX_AT(0x10d8, float on_bike_place[3]); // m
    MX_AT(0x58, float on_bike_angles[3]); // degrees, around, up, tilt
    MX_AT(0x1108, float on_bike_fov); // degrees
    MX_AT(0x54, int on_bike_pace);
    MX_AT(0x1238, float free_place[3]); // m
    MX_AT(0x10, float free_angles[3]); // degrees, around, up, tilt
    MX_AT(0x6c, float free_fov); // degrees, 1.5 to 90
    MX_AT(0x1260, int free_pace); // 1 to 6
    MX_AT(0x68, int free_look); // 0 keys, 1 mouse, 2 at the rider
};
inline CameraWatch* camera_watch() { return reinterpret_cast<CameraWatch*>(walk::add(mx::looks(), 0x4c9190)); }

union CameraSet {
    MX_AT(0x4, char name[32]);
    MX_AT(0x28, int cameras);
    MX_AT(0x38, int used); // now
};
inline CameraSet* camera_set(int set) { return reinterpret_cast<CameraSet*>(walk::plist(mx::looks(), set, 0x55024c, 0x40, 0x550250, 0x40)); }

union CameraTrack {
    int type; // 0 turns to the rider, 1 fixed, 2 slides between two points, 3 on an arc
    MX_AT(0x24, float position[3]); // m
    MX_AT(0x30, float angles[2]); // degrees, up, around
    MX_AT(0x3c, float fov); // degrees
    MX_AT(0x40, float position2[3]); // m
    MX_AT(0x4c, float centre[3]); // m, of the arc
    MX_AT(0x58, int limited); // used only between these places
    MX_AT(0x5c, float range[2]); // m, along the track
    MX_AT(0x64, float zoom[4]); // own zoom on (a whole number), reference, least, most
};
inline CameraTrack* camera_track(int set, int camera) { return reinterpret_cast<CameraTrack*>(walk::plist(walk::plist(mx::looks(), set, 0x55024c, 0x40, 0x550250, 0x40), camera, 0x28, 0x400, 0x30, 0x74)); }

union CameraLook {
    MX_AT(0xb5df5c, float change); // controls: another view, back, sideways
    MX_AT(0xb5df60, float back);
    MX_AT(0xb5df64, float side); // -1 to 1
    float dead_zone;
    MX_AT(0x4, float curve);
    MX_AT(0x8, float heading); // degrees, smoothed, at most 60
    MX_AT(0xb5e048, float seat[4]); // m, to the side and up, first in the view that keeps still, then in the one that moves
    MX_AT(0xb5e058, float seat_limit[2]); // m
};
inline CameraLook* camera_look() { return reinterpret_cast<CameraLook*>(walk::add(mx::looks(), 0x3dfb38)); }

union Photo {
    MX_AT(0x28, float angles[2]); // degrees, around, up
    MX_AT(0x30, float place[3]); // m
    float bike[3]; // where the bike stands
    MX_AT(0xc, float steer);
};
inline Photo* photo() { return reinterpret_cast<Photo*>(walk::add(mx::looks(), 0x4c2ea0)); }

union CameraTarget {
    int used;
    MX_AT(0x8, float position[3]); // m
    MX_AT(0x24, float chassis[16]);
    MX_AT(0x64, float steering[16]);
    MX_AT(0xa4, float helmet[16]);
    MX_AT(0xe4, float velocity[3]); // m/s
};
inline CameraTarget* camera_target(int rider) { return reinterpret_cast<CameraTarget*>(walk::each(mx::base(), rider, 0x32, 0x550260, 0x574)); }

union CameraOnboard {
    char name[24];
    MX_AT(0x18, int part); // 0 chassis, 1 steering
    MX_AT(0x1c, float position[3]); // m
    MX_AT(0x28, float angles[2]); // degrees
    MX_AT(0x34, float fov); // degrees
    MX_AT(0x38, int gyro);
};
inline CameraOnboard* camera_onboard(int rider, int camera) { return reinterpret_cast<CameraOnboard*>(walk::list(walk::each(mx::base(), rider, 0x32, 0x550260, 0x574), camera, 0xf0, 0xa, 0xf4, 0x3c)); }

union CameraHelmet {
    char name[24];
    MX_AT(0x18, float position[3]); // m
    MX_AT(0x24, float angles[2]); // degrees
    MX_AT(0x30, float fov); // degrees
};
inline CameraHelmet* camera_helmet(int rider, int camera) { return reinterpret_cast<CameraHelmet*>(walk::list(walk::each(mx::base(), rider, 0x32, 0x550260, 0x574), camera, 0x358, 0xa, 0x35c, 0x34)); }

union Track {
    int object; // id
    MX_AT(0x4, int sun); // number of its light, for messages 180 and 181
    MX_AT(0x8, int light_set); // id
    MX_AT(0xc, float sky_choice); // 0 to 1: which of the skies for this weather
    MX_AT(0x10, int weather_shown); // 0 clear, 1 cloudy, 2 rain
    MX_AT(0xe0, int board); // id, 30 seconds board
    MX_AT(0x104, int start_light[5]); // id
    MX_AT(0x118, int pit_light[2]); // id
    MX_AT(0x120, int clock); // id
    MX_AT(0x15c, int results); // id
    MX_AT(0xe8, int best_line); // id, a line: see line.
    MX_AT(0xec, int pit_lane); // id
    MX_AT(0xf0, int limit_a); // id, minrace.tl
    MX_AT(0xf4, int limit_b); // id, maxrace.tl
    MX_AT(0xf8, int check_left); // id
    MX_AT(0xfc, int check_right); // id
};
inline Track* track() { return reinterpret_cast<Track*>(walk::add(mx::base(), 0xf432e4)); }

union TrackGate {
    int object; // id
};
inline TrackGate* track_gate(int gate) { return reinterpret_cast<TrackGate*>(walk::list(mx::base(), gate, 0xf432f8, 0x32, 0xf432fc, 4)); }

union TrackExtra {
    int object; // id
};
inline TrackExtra* track_extra(int object) { return reinterpret_cast<TrackExtra*>(walk::list(mx::base(), object, 0xf44684, 0x40, 0xf44690, 4)); }

union TrackRoof {
    MX_AT(0x18, float matrix[16]); // no rain under it
};
inline TrackRoof* track_roof(int roof) { return reinterpret_cast<TrackRoof*>(walk::list(mx::looks(), roof, 0xf44698, 0x64, 0xf4469c, 0x98)); }

union TrackMovingPicture {
    int material;
    MX_AT(0x4, int time); // ms, for one round
};
inline TrackMovingPicture* track_moving_picture(int picture) { return reinterpret_cast<TrackMovingPicture*>(walk::list(walk::ptr(walk::find(mx::looks(), 0x584870, 0xf432e4), 0x1e0), picture, 0x2504, 0xa, 0x2508, 8)); }

union TrackMarshal {
    float place[3]; // m
    MX_AT(0xc, float along[2]); // m, along the track, to the side
    MX_AT(0x14, float direction[3]);
    MX_AT(0x20, int flag);
    MX_AT(0x28, float distance); // m, to the rider
};
inline TrackMarshal* track_marshal(int marshal) { return reinterpret_cast<TrackMarshal*>(walk::list(mx::looks(), marshal, 0xf43474, 0x64, 0xf43478, 0x2c)); }

union TrackFlagman {
    MX_AT(0x2c, int object); // id, at the finish
    MX_AT(0x20, int state); // 0 to 4
    float place[3]; // m
    MX_AT(0x30, int animation[2]); // id, waving, waving at the finish
};
inline TrackFlagman* track_flagman() { return reinterpret_cast<TrackFlagman*>(walk::add(mx::looks(), 0xf44648)); }

union TrackWetMirror {
    MX_AT(0x1538, int possible);
    MX_AT(0x153c, int on); // message 217
    MX_AT(0x1540, float numbers[3]);
};
inline TrackWetMirror* track_wet_mirror() { return reinterpret_cast<TrackWetMirror*>(walk::ptr(walk::find(mx::looks(), 0x584870, 0xf432e4), 0x1e0)); }

union Line {
    int count;
    MX_AT(0x8, void* points); // two floats each: metres along the track, metres to the side
    MX_AT(0x10, float track_length); // m
    MX_AT(0x14, float length); // m
};
inline Line* line(int line) { return reinterpret_cast<Line*>(walk::ptrs(mx::looks(), line, 0x64, 0x579c00)); }

union LinePoint {
    float place[2]; // m, along the track, to the side
};
inline LinePoint* line_point(int line, int point) { return reinterpret_cast<LinePoint*>(walk::plist(walk::ptrs(mx::looks(), line, 0x64, 0x579c00), point, 0, 0x10000, 8, 8)); }

union Ground {
    MX_AT(0x740, int columns);
    MX_AT(0x744, int rows);
    MX_AT(0x748, void* heights_loaded); // columns * rows shorts
    MX_AT(0x750, void* heights);
    MX_AT(0x758, float size[2]); // m
    MX_AT(0x760, float height_range); // m
    MX_AT(0x764, float origin[3]); // m
    MX_AT(0x7a8, void* ruts); // columns * rows ints, 16.16
    MX_AT(0x7b0, void* ruts_changed); // one byte for each block
    MX_AT(0x790, int block[5]); // block width, height, blocks across, down, in all
    MX_AT(0x128, int wetness); // 0x7fffffff is 1; messages 341 to 343
    MX_AT(0x5d8, float groove_scale);
    MX_AT(0x5dc, float water_scale);
    MX_AT(0x7f8, float rut_scale); // how fast ruts get deeper
};
inline Ground* ground(int world) { return reinterpret_cast<Ground*>(walk::each(mx::base(), world, 3, 0x568488, 0x6160)); }

union GroundLayer {
    int surface; // 0-2 asphalt, 3 concrete, 4 grass, 5 sand, 6 kerb, 7 soil, 8 paint, 9 turf, 10 soft soil, 11 compact soil, 12 gravel, 13 rock
    MX_AT(0x4, int size[2]); // of the mask
    MX_AT(0x10, void* mask); // one byte for each point
    MX_AT(0x18, float depth); // m
};
inline GroundLayer* ground_layer(int world, int layer) { return reinterpret_cast<GroundLayer*>(walk::plist(walk::each(mx::base(), world, 3, 0x568488, 0x6160), layer, 0x770, 0x40, 0x778, 0x20)); }

union GroundSurface {
    char name[16];
    MX_AT(0x10, float bump_height[4]); // m
    MX_AT(0x20, float bump_length[4]); // m
    MX_AT(0x30, float height); // m
};
inline GroundSurface* ground_surface(int world, int surface) { return reinterpret_cast<GroundSurface*>(walk::plist(walk::each(mx::base(), world, 3, 0x568488, 0x6160), surface, 4, 0x40, 8, 0x3c)); }

union GroundRoof {
    float place[3]; // m, the ground stays dry there
    MX_AT(0xc, float angle); // degrees
    MX_AT(0x10, float size[2]); // m
};
inline GroundRoof* ground_roof(int world, int roof) { return reinterpret_cast<GroundRoof*>(walk::list(walk::each(mx::base(), world, 3, 0x5677a0, 0x6160), roof, 0x33b4, 0x32, 0x33b8, 0x98)); }

union DrawnGround {
    int columns;
    MX_AT(0x4, int rows);
    MX_AT(0x8, void* heights_loaded); // unsigned shorts: the physics' height + 32768
    MX_AT(0x10, void* heights);
    MX_AT(0x20, float height_range); // m
};
inline DrawnGround* drawn_ground() { return reinterpret_cast<DrawnGround*>(walk::ptr(walk::find(mx::looks(), 0x584870, 0xf432e4), 0x18f8)); }

union DrawnGroundLayer {
    MX_AT(0x30, int size[2]); // of the mask
    MX_AT(0x38, void* mask);
    MX_AT(0x44, float depth); // m
};
inline DrawnGroundLayer* drawn_ground_layer(int layer) { return reinterpret_cast<DrawnGroundLayer*>(walk::plist(walk::ptr(walk::find(mx::looks(), 0x584870, 0xf432e4), 0x18f8), layer, 0x30, 0x10, 0x38, 0xa0)); }

union Contact {
    float friction;
    MX_AT(0x4, float bounce);
    MX_AT(0x8, float stiffness);
};
inline Contact* contact(int material) { return reinterpret_cast<Contact*>(walk::each(mx::base(), material, 0xc, 0x396b50, 0xc)); }

union Weather {
    int conditions; // 0 clear, 1 cloudy, 2 rain. sessions: 0 practice, 1 the ones before the race, 2, 3 races
    MX_AT(0x4, float air_temperature); // C
    MX_AT(0x8, float track_temperature); // C
    MX_AT(0xc, float air_density); // kg/m3
    MX_AT(0x10, float wind_speed); // m/s
    MX_AT(0x14, float wind_direction); // degrees
};
inline Weather* weather(int session) { return reinterpret_cast<Weather*>(walk::each(mx::base(), session, 4, 0x3e7100, 0x18)); }

union Physics {
    int step; // ms, 2. Bikes are made for that length
};
inline Physics* physics() { return reinterpret_cast<Physics*>(walk::add(mx::base(), 0x396b48)); }

union World {
    MX_AT(0x40, void* handle); // dWorldID, for the functions of the physics library
    MX_AT(0x48, void* shapes_handle); // dSpaceID: the group everything solid stands in
    MX_AT(0x3398, int conditions); // 0 clear, 1 cloudy, 2 rain
    MX_AT(0x339c, float air_temperature); // C
    MX_AT(0x33a0, float track_temperature); // C
    MX_AT(0x33a4, float air_density); // kg/m3
    MX_AT(0x33a8, float wind[3]); // m/s
    MX_AT(0x6128, int flat_ground); // 1: a plane instead of the track. Message 310
    MX_AT(0x613c, int no_landing_crash); // 1: hard landings do not throw the rider off
    MX_AT(0x6140, int bikes_pass_through); // 1: bikes do not hit each other
    MX_AT(0x6144, int contact_log); // messages 420 to 423
    MX_AT(0x6148, int clock); // ms
};
inline World* world(int world) { return reinterpret_cast<World*>(walk::each(mx::base(), world, 3, 0x5677a0, 0x6160)); }

union WorldSolver {
    MX_AT(0x30, int body_count);
    MX_AT(0x34, int joint_count);
    MX_AT(0x38, float gravity[3]); // m/s2
    MX_AT(0x48, float erp); // how much of an error in the joints is taken back each step
    MX_AT(0x4c, float cfm); // softness
    MX_AT(0x78, int iterations);
    MX_AT(0x7c, float over_relaxation);
    MX_AT(0x80, float contact_speed); // m/s, fastest way out of a contact
    MX_AT(0x88, float damping[4]); // speed, spin, and the limits above which they count
    MX_AT(0x98, float max_spin); // rad/s
};
inline WorldSolver* world_solver(int world) { return reinterpret_cast<WorldSolver*>(walk::ptr(walk::each(mx::base(), world, 3, 0x5677a0, 0x6160), 0x40)); }

union WorldBody {
    MX_AT(0x38, int flags); // 4 off, 8 no gravity, 0x10 falls asleep, 0x20 and 0x40 damping, 0x80 spin limit, 0x100 gyroscopic
    MX_AT(0x48, float mass); // kg
    MX_AT(0xc0, float position[3]); // m
    MX_AT(0xd0, float rotation[12]); // 3 rows of 4
    MX_AT(0x110, float velocity[3]); // m/s
    MX_AT(0x120, float spin[3]); // rad/s
};
inline WorldBody* world_body(int world, int body) { return reinterpret_cast<WorldBody*>(walk::chain(walk::ptr(walk::each(mx::base(), world, 3, 0x5677a0, 0x6160), 0x40), body, 0x20, 0x10)); }

union WorldShape {
    MX_AT(0x18, void* body); // dBodyID it hangs on; 0: it does not move
    MX_AT(0x8, int class_); // 0 ball, 1 box, 3 cylinder, 8 mesh, 9 height field, 10 a group of shapes
    MX_AT(0xc, int flags); // 0x10 on
    MX_AT(0x78, int category); // two shapes are tested when one's category is in the other's collides
    MX_AT(0x7c, int collides); // 1 ground, 2 objects, 0x100 bike, 0x200 its wheels, 0x400 and 0x800 other bikes, 0x1000 the rider
    MX_AT(0x60, float box[6]); // m, min and max of x, y, z
};
inline WorldShape* world_shape(int world, int shape) { return reinterpret_cast<WorldShape*>(walk::shapes(walk::ptr(walk::each(mx::base(), world, 3, 0x5677a0, 0x6160), 0x48), shape)); }

union WorldShapeTag {
    int kind; // 1 bike, 2 its wheel, 8 and 0x10 another bike's, 0x20 ground, 0x40 solid objects, 0x80 placed object, 0x10000 the rider, 0x20000 terrain
};
inline WorldShapeTag* world_shape_tag(int world, int shape) { return reinterpret_cast<WorldShapeTag*>(walk::ptr(walk::shapes(walk::ptr(walk::each(mx::base(), world, 3, 0x5677a0, 0x6160), 0x48), shape), 0x10)); }

union WorldShapePart {
    MX_AT(0x18, void* body); // as above
    MX_AT(0x8, int class_);
    MX_AT(0x78, int category);
    MX_AT(0x7c, int collides);
    MX_AT(0x60, float box[6]); // m
    MX_AT(0x80, float size[3]); // m, box: three sides; ball: radius; cylinder: radius, length. The rest means nothing
};
inline WorldShapePart* world_shape_part(int world, int shape, int part) { return reinterpret_cast<WorldShapePart*>(walk::shapes(walk::shapes(walk::ptr(walk::each(mx::base(), world, 3, 0x5677a0, 0x6160), 0x48), shape), part)); }

union WorldShapePartTag {
    int kind; // as above
    MX_AT(0x10, int index); // which wheel, object...
};
inline WorldShapePartTag* world_shape_part_tag(int world, int shape, int part) { return reinterpret_cast<WorldShapePartTag*>(walk::ptr(walk::shapes(walk::shapes(walk::ptr(walk::each(mx::base(), world, 3, 0x5677a0, 0x6160), 0x48), shape), part), 0x10)); }

union WorldShapePartPiece {
    MX_AT(0x18, void* body); // as above
    MX_AT(0x8, int class_);
    MX_AT(0x78, int category);
    MX_AT(0x7c, int collides);
    MX_AT(0x60, float box[6]); // m
    MX_AT(0x80, float size[3]); // m, as above
};
inline WorldShapePartPiece* world_shape_part_piece(int world, int shape, int part, int piece) { return reinterpret_cast<WorldShapePartPiece*>(walk::shapes(walk::shapes(walk::shapes(walk::ptr(walk::each(mx::base(), world, 3, 0x5677a0, 0x6160), 0x48), shape), part), piece)); }

union WorldShapePartPieceTag {
    int kind; // as above
    MX_AT(0x10, int index);
};
inline WorldShapePartPieceTag* world_shape_part_piece_tag(int world, int shape, int part, int piece) { return reinterpret_cast<WorldShapePartPieceTag*>(walk::ptr(walk::shapes(walk::shapes(walk::shapes(walk::ptr(walk::each(mx::base(), world, 3, 0x5677a0, 0x6160), 0x48), shape), part), piece), 0x10)); }

union WorldObjectKind {
    char name[100];
    MX_AT(0x64, int boxes); // 0 to 2
    MX_AT(0x68, float box[6]); // m, sides of the first and second
    MX_AT(0x80, int material); // 0 concrete, 2 tyre, 4 hay bale, 5 plastic
    MX_AT(0x84, int soft); // 0 to 3
};
inline WorldObjectKind* world_object_kind(int world, int kind) { return reinterpret_cast<WorldObjectKind*>(walk::list(walk::each(mx::base(), world, 3, 0x5677a0, 0x6160), kind, 0x1830, 0x32, 0x1834, 0x88)); }

union WorldObject {
    int kind;
    MX_AT(0x4, float position[3]); // m
    MX_AT(0x10, float rotation[3]); // degrees
    MX_AT(0x20, void* shape);
};
inline WorldObject* world_object(int world, int object) { return reinterpret_cast<WorldObject*>(walk::plist(walk::each(mx::base(), world, 3, 0x5677a0, 0x6160), object, 0x32c4, 0x10000, 0x32d0, 0x40)); }

union WorldGateBox {
    float position[3]; // m, messages 371 and 372
    MX_AT(0xc, float heading); // degrees
    MX_AT(0x10, float size[3]); // m
};
inline WorldGateBox* world_gate_box(int world, int box) { return reinterpret_cast<WorldGateBox*>(walk::list(walk::each(mx::base(), world, 3, 0x5677a0, 0x6160), box, 0x516c, 0x32, 0x5170, 0x28)); }

union WorldStallBox {
    float position[3]; // m, messages 373 and 374
    MX_AT(0xc, float heading); // degrees
    MX_AT(0x10, float size[3]); // m
};
inline WorldStallBox* world_stall_box(int world, int box) { return reinterpret_cast<WorldStallBox*>(walk::list(walk::each(mx::base(), world, 3, 0x5677a0, 0x6160), box, 0x5948, 0x32, 0x5950, 0x28)); }

union Bike {
    MX_AT(0x14, char name[36]);
    MX_AT(0x40, float time); // s, since the bike was placed
    MX_AT(0x264, float speed); // m/s
    MX_AT(0x3b0, float chassis_matrix[16]);
    MX_AT(0x3f0, float spin[3]); // rad/s, world axes
    MX_AT(0x3fc, float spin_own[3]); // rad/s, the bike's axes
    MX_AT(0x408, float velocity[3]); // m/s
    MX_AT(0x24554, float mass_centre[3]); // m, centre of mass of the bike with its rider, in the world
    MX_AT(0x42c, float mass_velocity[3]); // m/s, of the centre of mass
    MX_AT(0x24550, float mass); // kg, without the rider
    MX_AT(0x24a60, float g_force[3]); // g
    MX_AT(0x24a0c, float wheelbase); // m, now
    MX_AT(0x24a1c, float head_angle); // degrees
    MX_AT(0x24a20, float trail); // m
    MX_AT(0x24a28, double mud); // 0 to 1. Message 581 cleans the bike
    MX_AT(0x245c0, double joint_error); // worst since the bike was placed
    MX_AT(0x24b60, int held); // 0 rides, 1 held up with the rider, 2 without
    MX_AT(0x270, double input_lean);
    MX_AT(0x278, double input_throttle);
    MX_AT(0x280, double input_front_brake);
    MX_AT(0x288, double input_rear_brake);
    MX_AT(0x290, double input_clutch);
    MX_AT(0x2a8, double input_side);
    MX_AT(0x2b0, double input_fore_aft);
    MX_AT(0x2b8, int input_foot);
    MX_AT(0x2bc, int input_stand);
    MX_AT(0x2c0, int input_starter);
    MX_AT(0x2d8, double used_steer);
    MX_AT(0x2e0, double used_throttle);
    MX_AT(0x2e8, double used_front_brake);
    MX_AT(0x2f0, double used_rear_brake);
    MX_AT(0x2f8, double used_clutch);
    MX_AT(0x300, double used_side);
    MX_AT(0x308, double used_fore_aft);
    MX_AT(0x310, int used_foot);
    MX_AT(0x320, int used_stand);
    MX_AT(0x790, double engine_speed); // turns/s
    MX_AT(0x748, double engine_inertia); // kg m2
    MX_AT(0xd30, double engine_torque); // N m
    MX_AT(0xd40, double engine_throttle);
    MX_AT(0xd28, int engine_map); // in use, from 0
    MX_AT(0x710, double engine_fuel); // litres
    MX_AT(0x7ec, float engine_limiter); // how much it cuts
    MX_AT(0xd60, double engine_temperature); // C
    MX_AT(0xd80, double engine_water_temperature); // C
    MX_AT(0xda0, float engine_thermostat); // 0 to 1
    MX_AT(0xda8, int engine_stalled); // 1 stalls it; message 601 starts it
    MX_AT(0xe4c, int engine_starter); // the starter runs
    MX_AT(0x798, int engine_electric); // engine.fuel is then the charge
    MX_AT(0x70c, float engine_battery); // how much charge fits in; electric only
    MX_AT(0xdac, int engine_broken);
    MX_AT(0xdb0, double engine_damage); // %
    MX_AT(0x788, double engine_primary_ratio); // in use
    MX_AT(0xdd8, double clutch_torque); // N m
    MX_AT(0xde0, double clutch_closed); // 0 to 1
    MX_AT(0xde8, double clutch_speed); // turns/s, behind it
    MX_AT(0xe18, double clutch_plate_pressure); // in use
    MX_AT(0xe38, double clutch_ramp_angle); // in use
    MX_AT(0x3220, int gearbox_gear); // 0 neutral
    MX_AT(0x30f0, int gearbox_gears);
    MX_AT(0x3250, int gearbox_shifting); // part of a gear change
    MX_AT(0x34e0, int sprocket_front); // number in bike.sprocket_front_choice
    MX_AT(0x3688, int sprocket_rear);
    MX_AT(0x36d0, double gearbox_final_ratio); // in use: teeth front / teeth rear
    MX_AT(0x34e8, double gearbox_front_radius); // m, of the sprocket
    MX_AT(0x3690, double gearbox_rear_radius); // m
    MX_AT(0x230d8, float gearbox_wheel_torque); // N m, at the rear wheel
    MX_AT(0x3698, double gearbox_shaft_speed); // rad/s, of the output shaft
    MX_AT(0x36a8, double gearbox_shaft_angle); // rad, grows all the time
    MX_AT(0x36c0, double gearbox_output_torque); // N m
    MX_AT(0x36e0, float chain_front_point[3]); // m, where the chain leaves the sprocket
    MX_AT(0x36ec, float chain_rear_point[3]); // m
    MX_AT(0x23900, int ecu_acting); // 1 traction control, 2 engine brake, 4 anti wheelie, added up
    MX_AT(0x238a4, float ecu_wheelie_throttle); // what anti wheelie leaves of the throttle
    MX_AT(0x24bf0, float air_drag); // N
    MX_AT(0x24bf4, float air_lift); // N
    MX_AT(0x243d8, float air_density); // kg/m3, behind another bike it is less
    MX_AT(0x52c8, double fork_travel); // m
    MX_AT(0x52d0, double fork_speed); // m/s
    MX_AT(0x52d8, double fork_spring_force); // N
    MX_AT(0x52e0, double fork_air_force); // N
    MX_AT(0x52e8, double fork_damper_force); // N
    MX_AT(0x52f0, double fork_force); // N
    MX_AT(0x52f8, double fork_squeeze); // m
    MX_AT(0x47c0, float fork_spring); // N/m, in use
    MX_AT(0x4e38, double fork_bump[3]); // N s/m, in use
    MX_AT(0x4e28, double fork_bump_speeds[2]); // m/s
    MX_AT(0x5230, double fork_rebound[3]); // N s/m, in use
    MX_AT(0x5220, double fork_rebound_speeds[2]); // m/s
    MX_AT(0x52b8, double fork_preload); // m, in use
    MX_AT(0x52c0, double fork_ride_height); // m, in use
    MX_AT(0x5278, double fork_air_volume); // m3, in use, from the oil
    MX_AT(0x67f8, double shock_travel); // m
    MX_AT(0x6800, double shock_speed); // m/s
    MX_AT(0x6808, double shock_force); // N
    MX_AT(0x6810, double shock_torque); // N m, at the swingarm
    MX_AT(0x5cc0, double shock_wheel_travel); // m
    MX_AT(0x5cec, float shock_spring); // N/m, in use
    MX_AT(0x6360, double shock_bump[3]); // N s/m, in use
    MX_AT(0x6350, double shock_bump_speeds[2]); // m/s
    MX_AT(0x6758, double shock_rebound[3]); // N s/m, in use
    MX_AT(0x6748, double shock_rebound_speeds[2]); // m/s
    MX_AT(0x67e0, double shock_preload); // m, in use
    MX_AT(0x67e8, double shock_ride_height); // m, in use
    MX_AT(0x67f0, double shock_rod_length); // m, in use
    MX_AT(0x6784, float shock_stop_length); // m, of the bump stop, in use
    MX_AT(0x6788, float shock_stop_spring); // N/m
    MX_AT(0x678c, float shock_stop_factor);
    MX_AT(0x6790, float shock_stop_damping); // N s/m
    MX_AT(0x6798, float shock_stop_squeeze); // m, now
    MX_AT(0xbc, int fork_kind); // 0 telescopic, 1 push arm, 3 none
    MX_AT(0xf8, int shock_kind); // 0 straight, 1 to 4 with a linkage, 5 neither shock nor swingarm
    MX_AT(0xb0, float swingarm_pivot[3]); // m, where it hangs on the frame
    MX_AT(0x158, float swingarm_axle[3]); // m, the rear axle at the shortest setting
    MX_AT(0x164, float swingarm_axle_longest[3]); // m, and at the longest
    MX_AT(0x5658, float swingarm_setting); // between the two, 0 to 1
    MX_AT(0x198, float swingarm_middle[3]); // m, where its body has its centre of mass
    MX_AT(0x565c, float swingarm_length); // m, pivot to axle, worked out when the bike is placed
    MX_AT(0x5cac, float swingarm_angle); // degrees, 0 as drawn, more when the wheel hangs down
    MX_AT(0x37a0, void* joint_steering); // ball
    MX_AT(0x37a8, void* joint_steering_turn); // angular motor
    MX_AT(0x5620, void* joint_fork); // slider
    MX_AT(0x14ca0, void* joint_front_axle); // hinge
    MX_AT(0x6b90, void* joint_swingarm); // ball
    MX_AT(0x6b98, void* joint_swingarm_turn); // angular motor
    MX_AT(0x22fb0, void* joint_rear_axle); // hinge
    MX_AT(0x3dc8, double steer_angle); // of the bar
    MX_AT(0x3dd0, double steer_speed);
    MX_AT(0x4130, double steer_torque); // N m
    MX_AT(0x4110, double steer_rider_torque); // N m
    MX_AT(0x4128, double steer_damper_torque); // N m
    MX_AT(0x3db0, double steer_damper[2]); // factor and exponent, in use
    MX_AT(0x3710, double steer_lock); // degrees, as far as the bar turns
    MX_AT(0x3718, double steer_rake); // degrees
    MX_AT(0x3860, double steer_lean); // degrees, of bike and rider together
    MX_AT(0x3888, double steer_lean_ground); // degrees, of the bike, to the ground
    MX_AT(0x3890, double steer_lean_horizon); // degrees
    MX_AT(0x3898, double steer_lean_limit); // degrees, highest the grip allows
    MX_AT(0x40c8, double steer_lean_wanted); // degrees
    MX_AT(0x3818, double steer_balance[6]); // spring, damper and sum of the balance control, each a base and a part by speed
    MX_AT(0x3b00, double steer_direct[3]); // direct steering: least speed, P, D
    MX_AT(0x3848, float steer_air_stiffness); // in use
    MX_AT(0x384c, float steer_air_damping); // in use
    MX_AT(0x23908, double rider_mass); // kg, for the forces; the body keeps its own
    MX_AT(0x23a0c, float rider_position[3]); // m, on the bike
    MX_AT(0x23a24, float rider_velocity[3]); // m/s
    MX_AT(0x23fc8, float rider_force[3]); // N, between rider and bike
    MX_AT(0x23948, double rider_standing); // 0 to 1
    MX_AT(0x23950, double rider_lifted); // off the seat
    MX_AT(0x23968, double rider_lean[5]); // fore-aft and sideways: wanted, now, measured
    MX_AT(0x239cc, float rider_matrix[16]);
    MX_AT(0x23f3c, float rider_feet_stopping[2]); // -1 stopping to 1 starting; -1 left to 1 right
    MX_AT(0x23f18, int rider_foot_out[2]); // 0 no, 1 out, 2 going out, 3 coming back; side
    MX_AT(0x23f24, int rider_in_air);
    MX_AT(0x23f44, int rider_gesture);
    MX_AT(0x23924, int rider_fallen);
    MX_AT(0x23944, float rider_fallen_time); // s
    MX_AT(0x241d8, int rider_scuffed);
    MX_AT(0x241e0, double rider_mud);
    MX_AT(0x2435c, float rider_head[4]); // m, x, y, z, radius: the ball that makes a crash
    MX_AT(0x23928, float rider_fall_reference[3]); // m, of the rider model
    MX_AT(0x23934, float rider_detach_blend);
    MX_AT(0x23f68, int rider_clutch_fingers); // on; the lever is past 10 percent. Then how far they are, 0 to 1
    MX_AT(0x23f74, float rider_clutch_fingers_blend);
    MX_AT(0x23f78, int rider_brake_fingers);
    MX_AT(0x23f84, float rider_brake_fingers_blend);
    MX_AT(0x23f88, int rider_shift_foot); // 1 up, 2 down
    MX_AT(0x23f94, float rider_shift_foot_blend);
    MX_AT(0x23f98, int rider_brake_foot);
    MX_AT(0x23fa4, float rider_brake_foot_blend);
    MX_AT(0x241c8, int rider_load_step); // the newest of bike.rider_load, once divided by 25
    MX_AT(0x24490, int aid_lean_help);
    MX_AT(0x24494, float aid_lean_help_scale);
    MX_AT(0x24498, int aid_brake_help);
    MX_AT(0x244a0, double aid_brake_help_speed); // m/s
    MX_AT(0x244b8, double aid_brake_help_rate);
    MX_AT(0x244c0, int aid_traction_help);
    MX_AT(0x244c4, int aid_auto_shift);
    MX_AT(0x244cc, int aid_auto_lean);
    MX_AT(0x244d0, int aid_auto_foot);
    MX_AT(0x244d4, int aid_auto_sit);
    MX_AT(0x244d8, int aid_stability);
    MX_AT(0x244e0, float aid_stability_scale);
    MX_AT(0x24510, int aid_auto_clutch);
    MX_AT(0x24514, float aid_auto_clutch_revs[2]); // from where to where it closes
    MX_AT(0x2451c, int aid_shift_help);
    MX_AT(0x24520, float aid_shift_times[4]); // s, clutch open, clutch closed, throttle lift (then its amount, 0 to 1)
    MX_AT(0x24530, float aid_blip[2]); // seconds, throttle
    MX_AT(0x24548, int aid_fresh_tyres);
    MX_AT(0x2454c, int aid_direct_steer);
};
inline Bike* bike() { return reinterpret_cast<Bike*>(walk::bike()); }

union BikeRiderLoad {
    float value[3]; // N, between rider and bike, the last 25 steps. The game throws the rider off by these
};
inline BikeRiderLoad* bike_rider_load(int step) { return reinterpret_cast<BikeRiderLoad*>(walk::each(walk::bike(), step, 0x19, 0x23fd4, 0xc)); }

union BikeRiderLegs {
    float value; // N, on the legs
};
inline BikeRiderLegs* bike_rider_legs(int step) { return reinterpret_cast<BikeRiderLegs*>(walk::each(walk::bike(), step, 0x19, 0x24100, 4)); }

union BikeRiderBottoming {
    float value;
};
inline BikeRiderBottoming* bike_rider_bottoming(int step) { return reinterpret_cast<BikeRiderBottoming*>(walk::each(walk::bike(), step, 0x19, 0x24164, 4)); }

union BikeAverage {
    int used;
    MX_AT(0x4, int kind); // 0 direction, 2 speed, 3 acceleration
    MX_AT(0x8, int steps);
    MX_AT(0xc, int every); // takes one of so many steps
    MX_AT(0x20, float value[3]);
};
inline BikeAverage* bike_average(int place) { return reinterpret_cast<BikeAverage*>(walk::each(walk::bike(), place, 5, 0x24a70, 0x30)); }

union BikeGearDamage {
    double value; // 1 breaks it. The first is first gear
};
inline BikeGearDamage* bike_gear_damage(int gear) { return reinterpret_cast<BikeGearDamage*>(walk::list(walk::bike(), gear, 0x30f0, 8, 0x31a8, 8)); }

union BikeGearBroken {
    int value;
};
inline BikeGearBroken* bike_gear_broken(int gear) { return reinterpret_cast<BikeGearBroken*>(walk::list(walk::bike(), gear, 0x30f0, 8, 0x31f8, 4)); }

union BikeThrottleMap {
    char name[100]; // empty: there is none
    MX_AT(0x64, int engine_map);
};
inline BikeThrottleMap* bike_throttle_map(int map) { return reinterpret_cast<BikeThrottleMap*>(walk::each(walk::bike(), map, 5, 0x23258, 0x130)); }

union BikeThrottleMapGear {
    float throttle;
    MX_AT(0x4, float speeds[4]); // turns/s
};
inline BikeThrottleMapGear* bike_throttle_map_gear(int map, int gear) { return reinterpret_cast<BikeThrottleMapGear*>(walk::each(walk::each(walk::bike(), map, 5, 0x23258, 0x130), gear, 0xa, 0x68, 0x14)); }

union BikeMap {
    char name[100];
    MX_AT(0x64, char short_name[3]);
};
inline BikeMap* bike_map(int map) { return reinterpret_cast<BikeMap*>(walk::list(walk::bike(), map, 0x7f4, 5, 0x7f8, 0x108)); }

union BikeMapTorque {
    float speed; // turns/s
    MX_AT(0x4, float torque); // N m
};
inline BikeMapTorque* bike_map_torque(int map, int point) { return reinterpret_cast<BikeMapTorque*>(walk::plist(walk::list(walk::bike(), map, 0x7f4, 5, 0x7f8, 0x108), point, 0xd8, 0x100, 0xe0, 8)); }

union BikeMapBraking {
    float speed; // turns/s
    MX_AT(0x4, float torque); // N m
};
inline BikeMapBraking* bike_map_braking(int map, int point) { return reinterpret_cast<BikeMapBraking*>(walk::plist(walk::list(walk::bike(), map, 0x7f4, 5, 0x7f8, 0x108), point, 0xf0, 0x100, 0xf8, 8)); }

union BikeSprocketFrontChoice {
    int teeth;
};
inline BikeSprocketFrontChoice* bike_sprocket_front_choice(int sprocket) { return reinterpret_cast<BikeSprocketFrontChoice*>(walk::list(walk::bike(), sprocket, 0x3348, 0x64, 0x334c, 4)); }

union BikeSprocketRearChoice {
    int teeth;
};
inline BikeSprocketRearChoice* bike_sprocket_rear_choice(int sprocket) { return reinterpret_cast<BikeSprocketRearChoice*>(walk::list(walk::bike(), sprocket, 0x34f0, 0x64, 0x34f4, 4)); }

union BikeGear {
    float ratio; // in use. Number 0 is first gear
};
inline BikeGear* bike_gear(int gear) { return reinterpret_cast<BikeGear*>(walk::list(walk::bike(), gear, 0x30f0, 8, 0x316c, 4)); }

union BikeShiftPoint {
    float down; // turns/s, of the automatic gearbox. Number 0 is first gear
    MX_AT(0x4, float up); // turns/s
};
inline BikeShiftPoint* bike_shift_point(int gear) { return reinterpret_cast<BikeShiftPoint*>(walk::list(walk::bike(), gear, 0x30f0, 8, 0x32c4, 8)); }

union BikeClickForkBump {
    double damping[3]; // N s/m, slow, fast, faster
};
inline BikeClickForkBump* bike_click_fork_bump(int click) { return reinterpret_cast<BikeClickForkBump*>(walk::list(walk::bike(), click, 0x47cc, 0x40, 0x47d0, 0x18)); }

union BikeClickForkRebound {
    double damping[3]; // N s/m
};
inline BikeClickForkRebound* bike_click_fork_rebound(int click) { return reinterpret_cast<BikeClickForkRebound*>(walk::list(walk::bike(), click, 0x4e50, 0x40, 0x4e58, 0x18)); }

union BikeClickShockBump {
    double damping[3]; // N s/m
};
inline BikeClickShockBump* bike_click_shock_bump(int click) { return reinterpret_cast<BikeClickShockBump*>(walk::list(walk::bike(), click, 0x5cf4, 0x40, 0x5cf8, 0x18)); }

union BikeClickShockFastBump {
    double damping[2]; // N s/m
};
inline BikeClickShockFastBump* bike_click_shock_fast_bump(int click) { return reinterpret_cast<BikeClickShockFastBump*>(walk::list(walk::bike(), click, 0x60b8, 0x40, 0x60c0, 0x10)); }

union BikeClickShockRebound {
    double damping[3]; // N s/m
};
inline BikeClickShockRebound* bike_click_shock_rebound(int click) { return reinterpret_cast<BikeClickShockRebound*>(walk::list(walk::bike(), click, 0x6378, 0x40, 0x6380, 0x18)); }

union BikeClickSteerDamper {
    double damping[2];
};
inline BikeClickSteerDamper* bike_click_steer_damper(int click) { return reinterpret_cast<BikeClickSteerDamper*>(walk::list(walk::bike(), click, 0x3b24, 0x40, 0x3b28, 0x10)); }

union BikeBody {
    MX_AT(0x38, int flags); // 4 off, 8 no gravity, 0x10 falls asleep, 0x20 and 0x40 damping, 0x80 spin limit, 0x100 gyroscopic
    MX_AT(0x48, float mass); // kg
    MX_AT(0x100, float quaternion[4]); // w, x, y, z
    MX_AT(0x130, float force[3]); // N, gathered for this step; 0 between steps
    MX_AT(0x140, float torque[3]); // N m
};
inline BikeBody* bike_body(int part) { return reinterpret_cast<BikeBody*>(walk::ptr(walk::parts(walk::bike(), part, walk::bodies), 0x0)); }

union BikeWheel {
    MX_AT(0x12d40, double spin); // rad/s
    MX_AT(0x12d38, float torque); // N m
    MX_AT(0x12d10, double radius); // m
    MX_AT(0x12d28, double camber); // degrees
    MX_AT(0x12c90, float hub_matrix[16]);
    MX_AT(0x133f0, double load); // N
    MX_AT(0x12c80, double grip_along);
    MX_AT(0x12c88, double grip_across);
    MX_AT(0x12c68, double best_slip_ratio);
    MX_AT(0x12c70, double best_slip_angle);
    MX_AT(0x12c78, double slip); // of both together; 1 is the limit
    MX_AT(0x13410, double slip_ratio);
    MX_AT(0x13418, double slip_angle);
    MX_AT(0x133f8, float slip_speed[3]); // m/s
    MX_AT(0x13430, double force_along); // N
    MX_AT(0x13438, double force_across); // N
    MX_AT(0x13440, double torque_tipping); // N m
    MX_AT(0x13448, double torque_rolling); // N m
    MX_AT(0x13450, double torque_aligning); // N m
    MX_AT(0x1335c, int on_ground);
    MX_AT(0x13300, float ground_point[3]); // m
    MX_AT(0x1330c, int surface); // numbers as in ground.layer.surface
    MX_AT(0x13310, float wetness);
    MX_AT(0x13340, float contact_point[3]); // m
    MX_AT(0x1334c, float contact_normal[3]);
    MX_AT(0x133a4, int soft_ground);
    MX_AT(0x133a8, double soil_stiffness); // N/m, of the ground under it
    MX_AT(0x133b0, double sink[2]); // m, below 0: how deep it is in the soil
    MX_AT(0x14dd8, float soil_shape[21]); // m, under the wheel
    MX_AT(0x14bd8, double height); // m, above the ground
    MX_AT(0x14be0, double height_speed); // m/s
    MX_AT(0x12c50, double pressure); // in the tyre, warm
    MX_AT(0x12c48, double pressure_cold);
    MX_AT(0x14540, double tyre_temperature); // C, inside
    MX_AT(0x14510, int tyre_set); // in use
    MX_AT(0x14bb8, double brake_max_pressure); // in use: from lever, hand force and cylinder
    MX_AT(0x14570, double brake_dead_zone); // of the lever
    MX_AT(0x14bc0, double brake_pressure);
    MX_AT(0x14bc8, double brake_torque); // N m
    MX_AT(0x14bd0, double brake_disc_temperature); // C
    MX_AT(0x146d4, int brake_lever); // in use, of bike.wheel.lever
    MX_AT(0x14834, int brake_cylinder); // in use
    MX_AT(0x14bb4, int brake_disc); // in use
};
inline BikeWheel* bike_wheel(int wheel) { return reinterpret_cast<BikeWheel*>(walk::each(walk::bike(), wheel, 2, 0, 0xe310)); }

union BikeWheelRay {
    MX_AT(0x10, float point[3]); // m, where it meets the ground
    MX_AT(0x58, int hit);
    MX_AT(0x5c, float weight); // its part in the contact
};
inline BikeWheelRay* bike_wheel_ray(int wheel, int ray) { return reinterpret_cast<BikeWheelRay*>(walk::each(walk::each(walk::bike(), wheel, 2, 0, 0xe310), ray, 0xf, 0x12d48, 0x60)); }

union BikeWheelLever {
    char name[100];
    MX_AT(0x68, double ratio);
};
inline BikeWheelLever* bike_wheel_lever(int wheel, int lever) { return reinterpret_cast<BikeWheelLever*>(walk::each(walk::each(walk::bike(), wheel, 2, 0, 0xe310), lever, 3, 0x14580, 0x70)); }

union BikeWheelCylinder {
    char name[100];
    MX_AT(0x68, double diameter);
};
inline BikeWheelCylinder* bike_wheel_cylinder(int wheel, int cylinder) { return reinterpret_cast<BikeWheelCylinder*>(walk::each(walk::each(walk::bike(), wheel, 2, 0, 0xe310), cylinder, 3, 0x146e0, 0x70)); }

union BikeWheelTyreSet {
    char name[100];
    MX_AT(0x68, double temperature[3]); // C, left, middle, right of the tread
    MX_AT(0x80, double wear[3]);
    MX_AT(0x98, float dirt[4]); // wet, grass, sand, mud
};
inline BikeWheelTyreSet* bike_wheel_tyre_set(int wheel, int set) { return reinterpret_cast<BikeWheelTyreSet*>(walk::each(walk::each(walk::bike(), wheel, 2, 0, 0xe310), set, 6, 0x134a8, 0xa8)); }

union BikeTyre {
    MX_AT(0x88, double mass); // kg
    MX_AT(0xa0, double radius); // m
    MX_AT(0xa8, double tread_radius); // m, of the round part
    MX_AT(0xb0, double width); // as in the tyre's file
    MX_AT(0xb8, double radius_speed); // RadiusRPS: how much it grows with speed
    MX_AT(0xc0, float load_reference); // N, Fz0
    MX_AT(0xc4, float radius_reference); // m, R0
    MX_AT(0xcc, float p_Cx1);
    MX_AT(0xd0, float p_Dx[2]); // 1 and on
    MX_AT(0xd8, float p_Ex[4]);
    MX_AT(0xe8, float p_Kx[3]);
    MX_AT(0xf4, float p_Hx[2]);
    MX_AT(0xfc, float p_Vx[2]);
    MX_AT(0x104, float scale_along[2]); // the game writes these while riding: grip, stiffness
    MX_AT(0x10c, float p_Cy[2]);
    MX_AT(0x114, float p_Dy[3]);
    MX_AT(0x120, float p_Ey[5]);
    MX_AT(0x134, float p_Ky[7]);
    MX_AT(0x150, float p_Hy[3]);
    MX_AT(0x15c, float p_Vy[4]);
    MX_AT(0x16c, float scale_across[2]);
    MX_AT(0x174, float q_Bz[6]);
    MX_AT(0x18c, float q_Bz9);
    MX_AT(0x190, float q_Bz10);
    MX_AT(0x194, float q_Cz1);
    MX_AT(0x198, float q_Dz[4]); // 1 to 4
    MX_AT(0x1a8, float q_Dz6[6]); // 6 to 11
    MX_AT(0x1c0, float q_Ez[5]);
    MX_AT(0x1d4, float q_Hz[4]);
    MX_AT(0x1e4, float r_Bx[3]);
    MX_AT(0x1f0, float r_Cx1);
    MX_AT(0x1f4, float r_Hx1);
    MX_AT(0x1f8, float r_By[4]);
    MX_AT(0x208, float r_Cy1);
    MX_AT(0x20c, float r_Ey[2]);
    MX_AT(0x214, float r_Hy[2]);
    MX_AT(0x21c, float r_Vy[6]);
    MX_AT(0x234, float s_Sz[4]);
    MX_AT(0x244, float q_sy[2]);
    MX_AT(0x12d4, float best_pressure);
    MX_AT(0x12c8, int zone_compound[3]); // of the left, middle and right of the tread
    MX_AT(0x12e8, double spring); // N/m, without air
    MX_AT(0x12f0, double spring_pressure); // more for each unit of pressure
    MX_AT(0x12f8, double damper); // N s/m
};
inline BikeTyre* bike_tyre(int wheel) { return reinterpret_cast<BikeTyre*>(walk::ptr(walk::each(walk::bike(), wheel, 2, 0, 0xe310), 0x12c20)); }

union BikeTyreCompound {
    char name[100];
    MX_AT(0x248, double best_temperature); // C
    MX_AT(0x250, double width_below); // C, how far below that it still grips
    MX_AT(0x258, double width_above); // C
    MX_AT(0x260, double heating[3]); // sliding along, across, rolling
    MX_AT(0x278, double wear_rate);
};
inline BikeTyreCompound* bike_tyre_compound(int wheel, int compound) { return reinterpret_cast<BikeTyreCompound*>(walk::list(walk::ptr(walk::each(walk::bike(), wheel, 2, 0, 0xe310), 0x12c20), compound, 0x2a4, 6, 0x2a8, 0x2b0)); }

union BikeTyreSurface {
    float grip[2]; // dry, wet
    MX_AT(0x8, float stiffness[2]); // along, across
    MX_AT(0x10, float resistance[2]); // dry, wet
    MX_AT(0x18, float compacting);
    MX_AT(0x1c, float bulldozing);
};
inline BikeTyreSurface* bike_tyre_surface(int wheel, int compound, int surface) { return reinterpret_cast<BikeTyreSurface*>(walk::each(walk::list(walk::ptr(walk::each(walk::bike(), wheel, 2, 0, 0xe310), 0x12c20), compound, 0x2a4, 6, 0x2a8, 0x2b0), surface, 0xe, 0x64, 0x20)); }

union Rider {
    int used;
    MX_AT(0xc, int number); // race number
    MX_AT(0x30, char bike[32]);
    MX_AT(0x70, char tyres[32]);
    MX_AT(0x90, char paint[32]);
    MX_AT(0x50ac, int someone_else); // 0 the player
    MX_AT(0x50b0, int on_track);
    MX_AT(0x50bc, int name_tag); // its item in the text3d set
    MX_AT(0x50b4, int shown_bike); // a handle, for messages 643 to 650
    MX_AT(0x582c, float track_place); // m, along the track
    MX_AT(0x5834, float track_side); // m, to the side of its middle
    MX_AT(0x5b0c, int stand); // id, rider stand
};
inline Rider* rider(int rider = me()) { return reinterpret_cast<Rider*>(walk::each(mx::looks(), rider, 0x32, 0xf4ee20, 0x5b24)); }

union RiderPose {
    int valid;
    MX_AT(0x4, float chassis[16]); // matrix
    MX_AT(0x44, float velocity[3]); // m/s
    MX_AT(0x50, float speed); // m/s
    MX_AT(0x54, float spin[3]); // rad/s
    MX_AT(0x60, float acceleration[3]); // g
    MX_AT(0x6c, float steering[16]); // matrix
    MX_AT(0xac, float steer); // -1 to 1
    MX_AT(0xb0, float steer_angle); // degrees
    MX_AT(0xb4, float steer_torque); // N m, what force feedback gets
    MX_AT(0xbc, float fork_top[16]); // matrix
    MX_AT(0x28c, float fork[16]); // matrix of the lower part
    MX_AT(0x2cc, float fork_travel[3]); // metres, m/s, part of the travel
    MX_AT(0x2dc, float swingarm[16]); // matrix
    MX_AT(0x31c, float shock_travel[3]); // metres, m/s, part of the travel
    MX_AT(0x3b0, float engine_load);
    MX_AT(0x3b4, float engine_speed); // turns/s
    MX_AT(0x3b8, int engine_off);
    MX_AT(0x3bc, float limiter); // 0 to 1
    MX_AT(0x3c0, float fuel); // litres
    MX_AT(0x3c4, float engine_temperature); // C
    MX_AT(0x3cc, float water_temperature); // C
    MX_AT(0x3dc, float shaft_speed); // turns/s
    MX_AT(0x3e0, float shaft_torque); // N m
    MX_AT(0x40c, float lean); // degrees
    MX_AT(0x410, float throttle);
    MX_AT(0x414, float front_brake);
    MX_AT(0x418, float rear_brake);
    MX_AT(0x41c, float clutch);
    MX_AT(0x424, int gear);
    MX_AT(0x42c, float mud);
    MX_AT(0x430, int fallen);
    MX_AT(0x434, int fallen_time); // ms
    MX_AT(0x438, float body[16]); // matrix of the rider
    MX_AT(0x478, float standing);
    MX_AT(0x47c, float body_lean[2]); // forward/back, sideways
    MX_AT(0x488, float look_down); // degrees
    MX_AT(0x48c, float look_side); // degrees
    MX_AT(0x494, float feet_stopping[2]); // position, side
    MX_AT(0x49c, int gesture); // list in docs/layouts/looks.md
    MX_AT(0x4a0, float gesture_time); // position in it
    MX_AT(0x4a4, int gesture_phase);
    MX_AT(0x4a8, float gesture_weight);
    MX_AT(0x50c, float distance); // m, ridden
    MX_AT(0x514, float rider_mud);
    MX_AT(0x51c, int in_air);
    MX_AT(0x534, int dab); // -1 left, 1 right
    MX_AT(0x608, int state); // 2 no rider
    MX_AT(0x68c, float wheelbase); // m
    MX_AT(0x690, float head_angle); // degrees
    MX_AT(0x694, float trail); // m
    MX_AT(0x69c, float clearance); // m
    MX_AT(0x6a0, float seat_height); // m
    MX_AT(0x6a4, float front_weight); // %
    MX_AT(0x6a8, float mass_height); // m, of the centre of mass
    MX_AT(0x6e8, float suspension[10]); // Hz front, rear; damping ratio front then rear: bump, fast bump, rebound, fast rebound
    MX_AT(0x584, float still_matrix[16]); // for the first person view that keeps still
    MX_AT(0x544, float moving_matrix[16]); // for the one that moves
    MX_AT(0x5cc, float shake[15]); // five directions, from bike.average
};
inline RiderPose* rider_pose(int rider = me()) { return reinterpret_cast<RiderPose*>(walk::each(walk::looks_of(rider), rider, 0x32, 0xf53ee4, 0x5b24)); }

union RiderPoseWheel {
    float matrix[16];
    MX_AT(0x40, float spin); // rad/s
    MX_AT(0x44, float radius); // m
    MX_AT(0x4c, int on_ground);
    MX_AT(0x50, float contact[3]); // m
    MX_AT(0x5c, float contact_speed[3]); // m/s
    MX_AT(0x74, int surface);
    MX_AT(0x78, float wetness);
    MX_AT(0x7c, float slip_along);
    MX_AT(0x80, float slip_across);
    MX_AT(0x84, float load); // 1 is a quarter of the weight of bike and rider
};
inline RiderPoseWheel* rider_pose_wheel(int rider, int wheel) { return reinterpret_cast<RiderPoseWheel*>(walk::each(walk::each(walk::looks_of(rider), rider, 0x32, 0xf53ee4, 0x5b24), wheel, 2, 0xfc, 0xc8)); }

union RiderLooks {
    int chassis; // id
    MX_AT(0x4, float chassis_offset[3]); // m
    MX_AT(0x10, int wheel[2]); // id
    MX_AT(0x38, float front_wheel_offset[3]); // m
    MX_AT(0x44, float rear_wheel_offset[3]); // m
    MX_AT(0x50, int steering); // id
    MX_AT(0x54, float steering_offset[3]); // m
    MX_AT(0x60, int fork); // id
    MX_AT(0x64, float fork_offset[3]); // m
    MX_AT(0x70, int swingarm); // id
    MX_AT(0x74, float swingarm_offset[3]); // m
    MX_AT(0x18, int ground_shadow[4]); // id, under the wheels
    MX_AT(0x88, float throttle_turn); // degrees, at full throttle
    MX_AT(0x94, float front_brake_turn); // degrees
    MX_AT(0xa0, float rear_brake_turn); // degrees
    MX_AT(0xa4, int pedal_ik);
    MX_AT(0xa8, int pedal_rod_part);
    MX_AT(0xac, float pedal_rod_place[3]); // m
    MX_AT(0xc0, float clutch_turn); // degrees
    MX_AT(0xcc, float shifter_turn); // degrees
    MX_AT(0xd8, int shock_part);
    MX_AT(0xd0, int clutch_basket_part);
    MX_AT(0xd4, int clutch_basket_axis);
    MX_AT(0xdc, float shock_place[3]); // m
    MX_AT(0xe8, int shock_ik);
    MX_AT(0xf4, float shock_slide_length); // m
    MX_AT(0xf8, float shock_slide_scale);
    MX_AT(0xfc, int chain_ik);
    MX_AT(0x100, int chain_simple);
    MX_AT(0x104, int chain_part); // on the engine
    MX_AT(0x108, float chain_place[3]); // m
    MX_AT(0x124, int tyre_side_picture[20]); // by compound: ten for the front wheel, ten for the rear
    MX_AT(0x174, int tyre_tread_picture[20]);
    MX_AT(0x1cc, float chain_ratio); // how fast its picture runs
    MX_AT(0x1d4, int rider); // id
    MX_AT(0x1d8, int boots[2]); // id
    MX_AT(0x1e0, int helmet); // id
    MX_AT(0x1f4, int neck_brace); // id
    MX_AT(0x1f8, int protection); // id
    MX_AT(0x1e8, float rider_offset[3]); // m
    MX_AT(0x364, float full_lean); // degrees, where the leaning animations end
    MX_AT(0x368, float full_look[3]); // degrees, to the side, up, down
    MX_AT(0x374, int hand_ik[2]); // left, right
    MX_AT(0x37c, int left_grip_mode);
    MX_AT(0x380, int left_grip_part);
    MX_AT(0x384, float left_grip[6]); // m, place, direction
    MX_AT(0x39c, int right_grip_mode);
    MX_AT(0x3a0, int right_grip_part);
    MX_AT(0x3a4, float right_grip[6]); // m
    MX_AT(0x3bc, int exists); // first person only, in set 0
    MX_AT(0x3c0, int shown);
};
inline RiderLooks* rider_looks(int rider, int set) { return reinterpret_cast<RiderLooks*>(walk::each(walk::each(mx::looks(), rider, 0x32, 0xf4f094, 0x5b24), set, 2, 0, 0x3c4)); }

union RiderLooksAnimation {
    int number; // from 1; 0: this riding style has none
};
inline RiderLooksAnimation* rider_looks_animation(int rider, int set, int use) { return reinterpret_cast<RiderLooksAnimation*>(walk::each(walk::each(walk::each(mx::looks(), rider, 0x32, 0xf4f094, 0x5b24), set, 2, 0, 0x3c4), use, 0x5a, 0x1fc, 4)); }

union RiderShadow {
    MX_AT(0x780, int bike); // id
    MX_AT(0x784, int soft); // id
    MX_AT(0x788, int rider); // id
    MX_AT(0x78c, int reflection); // id
};
inline RiderShadow* rider_shadow(int rider = me()) { return reinterpret_cast<RiderShadow*>(walk::each(mx::looks(), rider, 0x32, 0xf4f094, 0x5b24)); }

union Chosen {
    MX_AT(0x270, char bike[32]);
    MX_AT(0x2f0, char bike_font[32]);
    MX_AT(0x310, char rider[32]);
    MX_AT(0x330, char helmet[32]);
    MX_AT(0x350, char helmet_paint[32]);
    MX_AT(0x370, char goggles[32]);
    MX_AT(0x390, char helmet_camera[32]);
    MX_AT(0x3b0, char suit[32]);
    MX_AT(0x3d0, char suit_font[32]);
    MX_AT(0x3f0, char boots[32]);
    MX_AT(0x410, char boots_paint[32]);
    MX_AT(0x430, char gloves[32]);
    MX_AT(0x450, char protection[32]);
    MX_AT(0x470, char protection_paint[32]);
    int number; // race number
};
inline Chosen* chosen() { return reinterpret_cast<Chosen*>(walk::add(mx::base(), 0xe552b0)); }

union RiderExhaust {
    MX_AT(0x198, int emitter); // id
    MX_AT(0x19c, float place[3]); // m, on the bike
    MX_AT(0x1a8, float direction[3]);
    MX_AT(0x1b4, float revs[2]); // turns/s, smoke from, most at
};
inline RiderExhaust* rider_exhaust(int rider = me()) { return reinterpret_cast<RiderExhaust*>(walk::each(mx::looks(), rider, 0x32, 0xf53d0c, 0x5b24)); }

union Sound {
    float volume; // of everything
    MX_AT(0x4, float ear[3]); // m, messages 690 to 692, every frame
    MX_AT(0x10, float ear_velocity[3]); // m/s
    MX_AT(0x1c, float ear_forward[3]);
    MX_AT(0x28, float ear_up[3]);
    MX_AT(0x1ec334, int effects); // reverb possible
    MX_AT(0x38, int channels); // made; mxbikes.ini [sound] max_sounds
    MX_AT(0x4dae0, int horn_buffer); // id
    MX_AT(0x4db6c, int horn_source); // id
};
inline Sound* sound() { return reinterpret_cast<Sound*>(walk::add(mx::looks(), 0x399604)); }

union SoundDevice {
    char name[64];
    MX_AT(0x40, int default_);
};
inline SoundDevice* sound_device(int device) { return reinterpret_cast<SoundDevice*>(walk::list(mx::looks(), device, 0x585aa8, 0xa, 0x585ae0, 0x44)); }

union SoundRoom {
    char name[32]; // how echoes sound there
    MX_AT(0x24, float numbers[12]); // OpenAL's: density, diffusion, gain, high gain, decay time, high decay, reflections, their delay, late reverb, its delay, air, rolloff
};
inline SoundRoom* sound_room(int room) { return reinterpret_cast<SoundRoom*>(walk::plist(mx::looks(), room, 0x585aac, 0x100, 0x585aa0, 0x58)); }

union SoundRoomBox {
    int room;
    MX_AT(0x4, float centre[3]); // m
    MX_AT(0x10, float axes[9]); // m, three half axes
};
inline SoundRoomBox* sound_room_box(int box) { return reinterpret_cast<SoundRoomBox*>(walk::plist(mx::looks(), box, 0x585ab8, 0x400, 0x585ab0, 0x34)); }

union SoundSourceId {
    int value; // id
};
inline SoundSourceId* sound_source_id(int source) { return reinterpret_cast<SoundSourceId*>(walk::idof(mx::looks(), source, 0x399598)); }

union SoundSource {
    MX_AT(0x20, float position[3]); // m, messages 677 and on
    MX_AT(0x2c, float velocity[3]); // m/s
    MX_AT(0x38, float volume);
    MX_AT(0x3c, float pitch);
    MX_AT(0x40, int playing);
    MX_AT(0x44, int loop);
    MX_AT(0x48, float min_distance); // m
    MX_AT(0x4c, float rolloff);
    MX_AT(0x50, int buffer); // id
    MX_AT(0x58, void* channel); // null when it is not heard; points at a sound.channel
};
inline SoundSource* sound_source(int source) { return reinterpret_cast<SoundSource*>(walk::ids(mx::looks(), source, 0x399598)); } // source: its id

union SoundChannel {
    int al_source; // OpenAL name
    MX_AT(0x4, int stream); // 1: kept for the one stream
    MX_AT(0x8, void* source); // the sound.source it plays, or null
};
inline SoundChannel* sound_channel(int channel) { return reinterpret_cast<SoundChannel*>(walk::plist(mx::looks(), channel, 0x39963c, 0x100, 0x3995a0, 0x10)); }

union SoundBufferId {
    int value; // id
};
inline SoundBufferId* sound_buffer_id(int buffer) { return reinterpret_cast<SoundBufferId*>(walk::idof(mx::looks(), buffer, 0x399588)); }

union SoundBuffer {
    int flags; // 1 has no place, 2 plays at once without reverb
    MX_AT(0x4, int data); // id
};
inline SoundBuffer* sound_buffer(int buffer) { return reinterpret_cast<SoundBuffer*>(walk::ids(mx::looks(), buffer, 0x399588)); } // buffer: its id

union SoundData {
    int channels;
    MX_AT(0x4, int bits);
    MX_AT(0x8, int rate); // Hz
    MX_AT(0xc, int bytes);
    MX_AT(0x18, void* samples); // the sound itself
    MX_AT(0x20, int al_buffer); // OpenAL name
};
inline SoundData* sound_data(int buffer) { return reinterpret_cast<SoundData*>(walk::find(walk::ids(mx::looks(), buffer, 0x399588), 0x399578, 0x4)); } // buffer: its id

union SoundWind {
    int count;
    MX_AT(0xf4, int source[3]); // id
};
inline SoundWind* sound_wind(int layer) { return reinterpret_cast<SoundWind*>(walk::each(mx::looks(), layer, 2, 0x3dfb50, 0x100)); }

union SoundWindSample {
    int buffer; // id
    MX_AT(0x4, int points); // how many of the 8 are used
    MX_AT(0x8, float at[8]); // speed / 32
    MX_AT(0x28, float volume[8]); // at each of them
    MX_AT(0x48, float pitch[2]); // from, to
};
inline SoundWindSample* sound_wind_sample(int layer, int sample) { return reinterpret_cast<SoundWindSample*>(walk::list(walk::each(mx::looks(), layer, 2, 0x3dfb50, 0x100), sample, 0, 3, 4, 0x50)); }

union SoundImpact {
    int count; // materials: concrete, grass, sand, rail, tyre wall, fence, bike
    MX_AT(0x4, int buffer[4]); // id
    MX_AT(0x14, float min_distance); // m
    MX_AT(0x18, float volume_factor);
    MX_AT(0x1c, float volume_max);
    MX_AT(0x20, int scrape_buffer); // id
    MX_AT(0x24, float scrape_min_distance); // m
    MX_AT(0x28, float scrape_volume_factor);
    MX_AT(0x2c, float scrape_pitch_speed); // m/s
    MX_AT(0x30, float scrape_pitch_factor);
};
inline SoundImpact* sound_impact(int material) { return reinterpret_cast<SoundImpact*>(walk::each(mx::looks(), material, 7, 0xef8494, 0x34)); }

union RiderSound {
    MX_AT(0x7b4, int loaded);
    MX_AT(0x7b8, int on);
    MX_AT(0x7bc, float volume);
    MX_AT(0x7c0, float brake_volume);
    MX_AT(0x2258, float idle_throttle);
    MX_AT(0x2fac, int shift[2]); // id, sound of a gear change: source, buffer
    MX_AT(0x2fb4, int out_of_gear[2]); // id
    MX_AT(0x2fbc, float gearbox_place[3]); // m, on the bike
    MX_AT(0x2fc8, int starter[2]); // id
    MX_AT(0x2fd0, float starter_place[3]); // m
    MX_AT(0x2fa4, float whine_torque[2]); // N m, of the gears: from, to. The sound itself is number 2 of rider.engine_sound
    MX_AT(0x3080, int brake_sources[4]); // id
    MX_AT(0x3090, float brake_max_spin); // turns/s
    MX_AT(0x5278, int gear_event); // 1 and 2 a gear change, 3 out of gear
};
inline RiderSound* rider_sound(int rider = me()) { return reinterpret_cast<RiderSound*>(walk::each(mx::looks(), rider, 0x32, 0xf4f094, 0x5b24)); }

union RiderTyreSound {
    MX_AT(0x4, int samples);
    MX_AT(0x110, float speed_factor);
    MX_AT(0x114, float speed_reference); // m/s
    MX_AT(0x118, float pitch_factor);
    MX_AT(0x11c, float slip_factors[2]); // along, across
};
inline RiderTyreSound* rider_tyre_sound(int rider, int ground, int part) { return reinterpret_cast<RiderTyreSound*>(walk::each(walk::each(walk::each(mx::looks(), rider, 0x32, 0xf4f094, 0x5b24), ground, 0xc, 0x3094, 0x250), part, 2, 8, 0x124)); }

union RiderEngineSound {
    float place[3]; // m, on the bike
    MX_AT(0xc, float max_speed); // rpm
    MX_AT(0xd38, float blend); // volume of the throttle layer = throttle to this power
    MX_AT(0xd3c, float limiter_volume);
    MX_AT(0xd40, int limiter_source); // id
    MX_AT(0xd44, int limiter_buffer); // id
};
inline RiderEngineSound* rider_engine_sound(int rider, int sound) { return reinterpret_cast<RiderEngineSound*>(walk::parts(walk::each(mx::looks(), rider, 0x32, 0xf4f094, 0x5b24), sound, walk::engine_sounds)); }

union RiderEngineSoundThrottle {
    int buffer; // id
    MX_AT(0x4, int points);
    MX_AT(0x8, float at[8]); // engine speed / max_speed
    MX_AT(0x28, float volume[8]);
    MX_AT(0x48, float pitch[2]); // from, to
};
inline RiderEngineSoundThrottle* rider_engine_sound_throttle(int rider, int sound, int sample) { return reinterpret_cast<RiderEngineSoundThrottle*>(walk::list(walk::parts(walk::each(mx::looks(), rider, 0x32, 0xf4f094, 0x5b24), sound, walk::engine_sounds), sample, 0x10, 0x14, 0x14, 0x50)); }

union RiderEngineSoundThrottleSource {
    int value; // id, its sound.source, with volume and pitch as they are now
};
inline RiderEngineSoundThrottleSource* rider_engine_sound_throttle_source(int rider, int sound, int sample) { return reinterpret_cast<RiderEngineSoundThrottleSource*>(walk::list(walk::parts(walk::each(mx::looks(), rider, 0x32, 0xf4f094, 0x5b24), sound, walk::engine_sounds), sample, 0x10, 0x14, 0x654, 4)); }

union RiderEngineSoundClosed {
    int buffer; // id
    MX_AT(0x4, int points);
    MX_AT(0x8, float at[8]);
    MX_AT(0x28, float volume[8]);
    MX_AT(0x48, float pitch[2]);
};
inline RiderEngineSoundClosed* rider_engine_sound_closed(int rider, int sound, int sample) { return reinterpret_cast<RiderEngineSoundClosed*>(walk::list(walk::parts(walk::each(mx::looks(), rider, 0x32, 0xf4f094, 0x5b24), sound, walk::engine_sounds), sample, 0x6a4, 0x14, 0x6a8, 0x50)); }

union RiderEngineSoundClosedSource {
    int value; // id
};
inline RiderEngineSoundClosedSource* rider_engine_sound_closed_source(int rider, int sound, int sample) { return reinterpret_cast<RiderEngineSoundClosedSource*>(walk::list(walk::parts(walk::each(mx::looks(), rider, 0x32, 0xf4f094, 0x5b24), sound, walk::engine_sounds), sample, 0x6a4, 0x14, 0xce8, 4)); }

union Input {
    int idle; // ms, since anything was pressed
    MX_AT(0x4, int frozen); // the game ignores the controls; message 706
    MX_AT(0x8, uint8_t keys[256]); // held, by scan code
    MX_AT(0x208, uint8_t keys_pressed[256]); // this frame
    MX_AT(0x308, uint8_t keys_released[256]);
    MX_AT(0x1ed828, float mouse[2]); // 0 to 1, from the top left
    MX_AT(0x1ed834, int mouse_wheel); // this frame
    MX_AT(0x1ed838, uint8_t mouse_buttons[3]); // held
    MX_AT(0x1ed83e, uint8_t mouse_clicked[3]); // this frame
    MX_AT(0x1ed818, float mouse_area[4]); // left, top, right, bottom
    MX_AT(0xabbdf4, int riding_controls[28]); // id, in the list of controls, from 1
    MX_AT(0xabbe64, int replay_controls[15]); // id
    MX_AT(0xabbea0, int system_controls[5]); // id
};
inline Input* input() { return reinterpret_cast<Input*>(walk::add(mx::base(), 0x399668)); }

union Controller {
    MX_AT(0x8, uint8_t guid[16]);
    MX_AT(0x5c, char name[64]);
    MX_AT(0x9c, char unique_name[64]);
    MX_AT(0x3d8, int axes[8]); // x, y, z, turns of x, y, z, two sliders
    MX_AT(0x3f8, int hats[4]); // degrees/100, -1 in the middle
    MX_AT(0x408, uint8_t buttons[32]); // 0x80 held
};
inline Controller* controller(int controller) { return reinterpret_cast<Controller*>(walk::list(mx::base(), controller, 0x39a640, 0x10, 0x39a650, 0x780)); }

union PluginController {
    int connected;
    MX_AT(0x8, char name[100]);
    MX_AT(0xd8, short axes[6]);
    MX_AT(0xe4, short sliders[6]);
    MX_AT(0xf0, uint8_t buttons[32]);
    MX_AT(0x110, short hats[2]); // 0 in the middle, else degrees * 100 + 1
    MX_AT(0x114, uint8_t dials[8]);
};
inline PluginController* plugin_controller(int controller) { return reinterpret_cast<PluginController*>(walk::list(mx::base(), controller, 0x39a638, 0x10, 0x3a1fc0, 0x638)); }

union Control {
    int used;
    MX_AT(0xc, char name[32]);
    MX_AT(0x2c, int kind); // 1 zero to one, 2 minus one to one, 3 pressed, 4 held
    MX_AT(0x30, int inputs); // 0, 1 or 2
    MX_AT(0x34, int device); // 1 keyboard, 2 controller, 3 plugin controller
    MX_AT(0x38, char device_name[40]);
    MX_AT(0x60, int device_index);
    MX_AT(0x64, int device_part); // controller: 0 axis, 1 button, 2 hat. plugin: 0 axis, 1 slider, 2 button, 3 hat, 4 dial
    MX_AT(0x6c, int input[2]); // number of the axis, button or key. A hat: number * 4 + direction
    MX_AT(0x78, int smoothing);
    MX_AT(0x7c, float smoothing_press);
    MX_AT(0x80, float smoothing_release);
    MX_AT(0x88, float linearity); // value to the power 1 + this
    MX_AT(0x8c, float dead_zone);
    MX_AT(0x90, float gain); // times 2 to this power
    MX_AT(0x94, int force); // force feedback on
    MX_AT(0x9c, float force_max);
    MX_AT(0xa0, float force_dead_zone);
    MX_AT(0xa4, float force_linearity);
    MX_AT(0xb0, float force_now[2]); // what the game sends
    MX_AT(0x148, float raw); // before smoothing and curve
    MX_AT(0x14c, float value);
};
inline Control* control(int control) { return reinterpret_cast<Control*>(walk::each(mx::base(), control, 0xc8, 0x586ec0, 0x150)); }

union Menu {
    int shape[2]; // width : height; message 250
    MX_AT(0x133c, int units[2]); // size of the picture in menu units
    MX_AT(0x8fc, int pointer_hidden); // message 251
    MX_AT(0x1138, float pointer[2]); // 0 to 1, from the top left; -1 when hidden
    MX_AT(0x1140, int pointer_buttons[4]);
    MX_AT(0x8f8, int pointer_picture);
    MX_AT(0x1158, void* tooltip); // the element it is for
    MX_AT(0xf64, float volume); // message 252
    MX_AT(0xf60, float volume_scale);
    MX_AT(0x8e4, int language); // messages 253 to 255
};
inline Menu* menu() { return reinterpret_cast<Menu*>(walk::add(mx::looks(), 0x579f20)); }

union MenuShown {
    int id; // file << 20 | menu << 12 | element, each from 1
    MX_AT(0x4, int visible);
    MX_AT(0x8, int modal); // nothing below it can be used
    MX_AT(0xc, int covers); // nothing below it is drawn
    MX_AT(0x10, int layer);
};
inline MenuShown* menu_shown(int menu) { return reinterpret_cast<MenuShown*>(walk::list(mx::looks(), menu, 0x57ae88, 0x14, 0x57ae8c, 0x14)); }

union MenuFile {
    char name[100];
};
inline MenuFile* menu_file(int file) { return reinterpret_cast<MenuFile*>(walk::ptrs(mx::looks(), file, 0x32, 0x57acf0)); }

union MenuDialog {
    MX_AT(0x8, char name[56]);
    MX_AT(0x3c4, int open);
};
inline MenuDialog* menu_dialog(int file, int dialog) { return reinterpret_cast<MenuDialog*>(walk::ptrs(walk::ptrs(mx::looks(), file, 0x32, 0x57acf0), dialog, 0x32, 0x108)); }

union MenuElement {
    int menu; // the number of the menu it is in, as menu_find wants it
    MX_AT(0x4, char name[52]);
    MX_AT(0x38, int type); // 1 button, 2 tab, 3 spin, 4 slider, 5 checkbox, 6 radio, 7 edit box, 8 list, 9 pull-down, 10 text, 11 picture, 12 dark box
    MX_AT(0x3c, int hidden);
    MX_AT(0x40, int disabled);
    MX_AT(0x44, int held);
    MX_AT(0x48, char tooltip[32]); // key of its text
    MX_AT(0x88, void* data); // by type: docs/layouts/menus-files.md
};
inline MenuElement* menu_element(int file, int dialog, int element) { return reinterpret_cast<MenuElement*>(walk::ptrs(walk::ptrs(walk::ptrs(mx::looks(), file, 0x32, 0x57acf0), dialog, 0x32, 0x108), element, 0x64, 0x40)); }

union MenuSound {
    char name[64];
    MX_AT(0x40, int buffer); // id
    MX_AT(0x44, int source); // id
};
inline MenuSound* menu_sound(int sound) { return reinterpret_cast<MenuSound*>(walk::ptrs(mx::looks(), sound, 0x64, 0x57a9d0)); }

union MenuText {
    int used;
    MX_AT(0x4, char key[50]);
    MX_AT(0x36, char text[2050]); // in the language chosen
};
inline MenuText* menu_text(int text) { return reinterpret_cast<MenuText*>(walk::plist(mx::looks(), text, 0x57a808, 0x1000, 0x57a810, 0x838)); }

union MenuLanguages {
    char name[100];
};
inline MenuLanguages* menu_languages(int language) { return reinterpret_cast<MenuLanguages*>(walk::list(mx::looks(), language, 0x57a030, 0x14, 0x57a034, 0x64)); }

union Page {
    char name[40];
};
inline Page* page(int page) { return reinterpret_cast<Page*>(walk::ptr(walk::each(walk::pages(), page, 0x22, 0x3954f0, 0x28), 0x0)); }

union PageInfo {
    MX_AT(0x20, int rank); // for going back
    MX_AT(0x24, int music); // 1 on, 0 as it was, -1 off
};
inline PageInfo* page_info(int page) { return reinterpret_cast<PageInfo*>(walk::each(walk::pages(), page, 0x22, 0x3954f0, 0x28)); }

union PagePath {
    int root; // 1 menus, 2 race, 3 watching
    MX_AT(0x4, int count); // pages on top of each other
    MX_AT(0x8, int pages[4]); // ids
    MX_AT(0x1c, int argument);
};
inline PagePath* page_path(int place) { return reinterpret_cast<PagePath*>(walk::list(walk::pages(), place, 0x4cf9a8, 8, 0xe55ca0, 0x254)); }

union InstalledTrack {
    char id[32];
    MX_AT(0x20, char name[64]);
    MX_AT(0x60, char short_name[64]);
    MX_AT(0xa4, float length); // m
    MX_AT(0x2b8, char author[64]);
    MX_AT(0x33c, char layout[32]);
    MX_AT(0x35c, char category[32]);
};
inline InstalledTrack* installed_track(int track) { return reinterpret_cast<InstalledTrack*>(walk::plist(mx::menus(), track, 0xf43298, 0x10000, 0x109de98, 0x4c4)); }

union InstalledBike {
    char id[36];
    MX_AT(0x24, char category[32]); // the first of its categories
    MX_AT(0xe8, char name[64]);
    MX_AT(0x128, char short_name[64]);
};
inline InstalledBike* installed_bike(int bike) { return reinterpret_cast<InstalledBike*>(walk::plist(mx::menus(), bike, 0xf48218, 0x10000, 0xf4ede8, 0x4334)); }

union InstalledBikeCategoryList {
    char value[32];
};
inline InstalledBikeCategoryList* installed_bike_category_list(int bike, int category) { return reinterpret_cast<InstalledBikeCategoryList*>(walk::list(walk::plist(mx::menus(), bike, 0xf48218, 0x10000, 0xf4ede8, 0x4334), category, 0x20, 6, 0x24, 0x20)); }

union InstalledClass {
    char id[32];
    MX_AT(0x20, char name[64]);
};
inline InstalledClass* installed_class(int class_) { return reinterpret_cast<InstalledClass*>(walk::plist(mx::menus(), class_, 0xf3dc98, 0x10000, 0xf3db38, 0x234)); }

union InstalledClassCategory {
    char value[32]; // bikes of this category may start
};
inline InstalledClassCategory* installed_class_category(int class_, int category) { return reinterpret_cast<InstalledClassCategory*>(walk::list(walk::plist(mx::menus(), class_, 0xf3dc98, 0x10000, 0xf3db38, 0x234), category, 0xa4, 0xc, 0xa8, 0x20)); }

union InstalledRider {
    char id[64];
    MX_AT(0x84, char name[64]);
};
inline InstalledRider* installed_rider(int rider) { return reinterpret_cast<InstalledRider*>(walk::plist(mx::menus(), rider, 0xf3dc60, 0x10000, 0xf3dc68, 0x1224)); }

union InstalledHelmet {
    char id[64];
    MX_AT(0x84, char name[64]);
};
inline InstalledHelmet* installed_helmet(int helmet) { return reinterpret_cast<InstalledHelmet*>(walk::plist(mx::menus(), helmet, 0xf3dc64, 0x10000, 0xf3dc70, 0x268)); }

union InstalledBoots {
    char id[64];
    MX_AT(0x84, char name[64]);
};
inline InstalledBoots* installed_boots(int boots) { return reinterpret_cast<InstalledBoots*>(walk::plist(mx::menus(), boots, 0xf3db58, 0x10000, 0xf4edb0, 0x208)); }

union InstalledProtection {
    char id[64];
    MX_AT(0x84, char name[64]);
};
inline InstalledProtection* installed_protection(int protection) { return reinterpret_cast<InstalledProtection*>(walk::plist(mx::menus(), protection, 0x106bb28, 0x10000, 0xf432a8, 0x1ec)); }

union InstalledRidingStyle {
    MX_AT(0x40, char name[64]);
};
inline InstalledRidingStyle* installed_riding_style(int style) { return reinterpret_cast<InstalledRidingStyle*>(walk::plist(mx::menus(), style, 0x109de8c, 0x10000, 0xf3e220, 0x354)); }

union InstalledTyres {
    char id[64];
    MX_AT(0x84, char name[64]);
};
inline InstalledTyres* installed_tyres(int tyres) { return reinterpret_cast<InstalledTyres*>(walk::plist(mx::menus(), tyres, 0x109decc, 0x10000, 0xf48618, 0x608)); }

union InstalledPlugin {
    void* module; // HMODULE
    MX_AT(0x20, void* callbacks[27]); // EventInit, EventDeinit, RunInit, RunDeinit, RunStart, RunStop, RunLap, RunSplit, RunTelemetry, RaceEvent, RaceDeinit, RaceAddEntry, RaceRemoveEntry, RaceSession, RaceSessionState, RaceLap, RaceSplit, RaceSpeed, RaceHoleshot, RaceCommunication, RaceClassification, RaceTrackPosition, RaceVehicleData, Draw, TrackCenterline, SpectateVehicles, SpectateCameras
};
inline InstalledPlugin* installed_plugin(int plugin) { return reinterpret_cast<InstalledPlugin*>(walk::plist(mx::menus(), plugin, 0x565cb8, 0x40, 0x565cc0, 0x118)); }

union MemoryFile {
    int used;
    MX_AT(0x4, char name[256]);
    MX_AT(0x118, int size); // bytes
    MX_AT(0x120, void* data);
};
inline MemoryFile* memory_file(int file) { return reinterpret_cast<MemoryFile*>(walk::plist(mx::base(), file, 0x396750, 0x100, 0x396748, 0x130)); }

union Event {
    char track[32];
    MX_AT(0x20, char layout[32]);
    MX_AT(0x128, int damage);
    MX_AT(0x12c, int crash_mode); // 1: hard landings do not throw the rider off
    MX_AT(0x138, float deformation); // of the ground
    MX_AT(0x148, int no_aids);
    MX_AT(0x160, int reset_type); // 0 to 3
    MX_AT(0x164, int reset_delay);
};
inline Event* event() { return reinterpret_cast<Event*>(walk::add(mx::base(), 0xe627e0)); }

union TestPage {
    MX_AT(0x88, int track); // number in installed.track
    MX_AT(0x8c, char category[32]);
    MX_AT(0x84, int damage);
    MX_AT(0x74, int crash_mode);
    MX_AT(0x8, float deformation);
    MX_AT(0xf0, int realistic_weather);
    MX_AT(0x7c, int conditions);
    int temperature; // C
};
inline TestPage* test_page() { return reinterpret_cast<TestPage*>(walk::add(walk::pages(), 0x550154)); }

union InstalledTrackCategory {
    char name[100];
};
inline InstalledTrackCategory* installed_track_category(int category) { return reinterpret_cast<InstalledTrackCategory*>(walk::plist(mx::menus(), category, 0xf4ee08, 0x100, 0xf4edb8, 0x68)); }

union NextEvent {
    char track[32];
    MX_AT(0x20, char layout[32]);
    MX_AT(0x128, int damage);
    MX_AT(0x12c, int crash_mode);
    MX_AT(0x138, float deformation);
    MX_AT(0x148, int realistic_weather);
    MX_AT(0x14c, int conditions); // 0 clear, 1 cloudy, 2 rain
    MX_AT(0x150, float wetness);
    MX_AT(0x154, int temperature); // C
    MX_AT(0x158, int wind_direction); // times 45 degrees
    MX_AT(0x15c, int wind_speed); // m/s
    MX_AT(0x17c, int reset_type);
    MX_AT(0x180, int reset_time);
};
inline NextEvent* next_event() { return reinterpret_cast<NextEvent*>(walk::add(walk::add(mx::base(), 0xe55a60), 0x64)); }

union Race {
    int kind; // 0 none, 1 testing, 2 race, 4 straight rhythm
    MX_AT(0x4, char name[100]);
    MX_AT(0x6c, int minutes[3]); // min, practice, pre-qualify, qualify practice
    MX_AT(0x78, int qualify[2]); // minutes, laps
    MX_AT(0x80, int warm_up); // min
    MX_AT(0x84, int race1[2]); // minutes, laps
    MX_AT(0x8c, int race2[2]);
    MX_AT(0x9c, int start_kind); // 0 gate, 1 lights
    MX_AT(0x3e8, char track_name[32]);
    MX_AT(0x408, char layout[32]);
    MX_AT(0x44c, float track_length); // m
    MX_AT(0x454, float finish[3]); // m, along the track, left end, right end
    MX_AT(0x47c, float split1[3]); // m
    MX_AT(0x4a4, float split2[3]); // m
    MX_AT(0x4cc, float holeshot[3]); // m
    MX_AT(0x2300, float board[3]); // 30 seconds board: metres along, to the side, degrees
    MX_AT(0xcde0, int session[2]); // now, next
};
inline Race* race(int copy) { return reinterpret_cast<Race*>(walk::each(mx::base(), copy, 2, 0x50fec0, -0x40070)); }

union RaceLineEnds {
    MX_AT(0x10, float value[6]); // m, both ends in the world. Lines: finish, split 1, split 2, holeshot. Only the finish line is filled in copy 0
};
inline RaceLineEnds* race_line_ends(int copy, int line) { return reinterpret_cast<RaceLineEnds*>(walk::each(walk::each(mx::base(), copy, 2, 0x50fec0, -0x40070), line, 4, 0x454, 0x28)); }

union RaceGate {
    float place[3]; // metres along the track, to the side, degrees
};
inline RaceGate* race_gate(int copy, int gate) { return reinterpret_cast<RaceGate*>(walk::list(walk::each(mx::base(), copy, 2, 0x50fec0, -0x40070), gate, 0x14ec, 0x32, 0x14f0, 0x48)); }

union RaceStall {
    float place[3];
};
inline RaceStall* race_stall(int copy, int stall) { return reinterpret_cast<RaceStall*>(walk::list(walk::each(mx::base(), copy, 2, 0x50fec0, -0x40070), stall, 0x544, 0x32, 0x548, 0x48)); }

union RaceCheckpoint {
    float line[3]; // m, missing one is cutting
    MX_AT(0x28, float penalty); // s
};
inline RaceCheckpoint* race_checkpoint(int copy, int checkpoint) { return reinterpret_cast<RaceCheckpoint*>(walk::plist(walk::each(mx::base(), copy, 2, 0x50fec0, -0x40070), checkpoint, 0x230c, 0x1000, 0x2310, 0x30)); }

union RaceEntry {
    char rider[40];
    MX_AT(0x28, char bike[64]);
    MX_AT(0x68, char short_bike[32]);
    MX_AT(0x88, char category[60]);
    MX_AT(0xc4, int number);
    MX_AT(0xe4, float position[3]); // m
    MX_AT(0xf0, float position_before[3]); // m, a step earlier
    MX_AT(0x108, float track_place_before[2]); // m, along the track, to the side
    MX_AT(0x110, float track_place[2]); // m
    MX_AT(0x118, float speed); // m/s
    MX_AT(0xd8, int off_track);
};
inline RaceEntry* race_entry(int copy, int entry) { return reinterpret_cast<RaceEntry*>(walk::list(walk::each(mx::base(), copy, 2, 0x50fec0, -0x40070), entry, 0x2318, 0x32, 0x2320, 0x178)); }

union RaceSession {
    int exists; // 0 waiting, 1 practice or testing, 2 pre-qualify, 3 qualify practice, 4 qualify, 5 warm-up, 6 race 1, 7 race 2
    MX_AT(0x4, int state); // 0x10 running, 0x20 starting, 0x40 sighting lap, 0x100 before the start, 0x200 race over, 0x400 complete, 0x800 cancelled
    MX_AT(0x5c40, int length); // ms
    MX_AT(0x5c4c, int laps);
    MX_AT(0x5c44, int extra_laps);
    MX_AT(0x5e04, int ideal_order[50]); // race numbers, by the best parts of their laps put together
    MX_AT(0x5ecc, int ideal_parts[150]); // race numbers by their best time in one third of the lap: 50 for the first, 50 for the second, 50 for the last
    MX_AT(0x5c70, int elapsed); // ms
    MX_AT(0x5c74, int order[50]); // race numbers, best first
    MX_AT(0x6128, int conditions); // 0 clear, 1 cloudy, 2 rain
    MX_AT(0x612c, float air_temperature); // C
};
inline RaceSession* race_session(int copy, int session) { return reinterpret_cast<RaceSession*>(walk::each(walk::each(mx::base(), copy, 2, 0x50fec0, -0x40070), session, 8, 0xcde8, 0x6148)); }

union RaceResult {
    int status; // 0 fine, 1 did not start, 3 retired, 4 disqualified
    MX_AT(0x8, int laps);
    MX_AT(0x14, int finished);
    MX_AT(0x18, int best_lap); // its number
    MX_AT(0x1cc, float holeshot); // s
    MX_AT(0x38, int penalties);
};
inline RaceResult* race_result(int copy, int session, int entry) { return reinterpret_cast<RaceResult*>(walk::each(walk::each(walk::each(mx::base(), copy, 2, 0x50fec0, -0x40070), session, 8, 0xcde8, 0x6148), entry, 0x32, 8, 0x1d0)); }

union RacePenalty {
    int offence; // 1 jump start, 2 cutting
    MX_AT(0x4, int lap);
    MX_AT(0x10, int seconds); // s
};
inline RacePenalty* race_penalty(int copy, int session, int entry, int penalty) { return reinterpret_cast<RacePenalty*>(walk::list(walk::each(walk::each(walk::each(mx::base(), copy, 2, 0x50fec0, -0x40070), session, 8, 0xcde8, 0x6148), entry, 0x32, 8, 0x1d0), penalty, 0x38, 0x14, 0x3c, 0x14)); }

union RaceClock {
    MX_AT(0x5c68, int start); // ms
    MX_AT(0x5c6c, int target); // ms, when the gate drops
};
inline RaceClock* race_clock(int copy, int session) { return reinterpret_cast<RaceClock*>(walk::each(walk::each(mx::base(), copy, 2, 0x50fec0, -0x40070), session, 8, 0xcde8, 0x6148)); }

union PitBoard {
    int object; // id
    MX_AT(0xec, int shown);
    MX_AT(0xf0, int shown_on_screen);
    MX_AT(0xf4, float place); // m, along the track
};
inline PitBoard* pit_board() { return reinterpret_cast<PitBoard*>(walk::add(mx::looks(), 0x3e61d0)); }

union PitBoardLine {
    char text[10];
};
inline PitBoardLine* pit_board_line(int line) { return reinterpret_cast<PitBoardLine*>(walk::each(mx::looks(), line, 3, 0x3e62d0, 0xa)); }

union Replay {
    MX_AT(0x98ac30, int own); // id, the recording being made; id = number + 1
    MX_AT(0x98b7fc, int room); // MB, memory for the recording of the next event, at most 512. The game takes it from global.ini: replay under [core]
    MX_AT(0x98d4d4, int time); // ms, while a replay is watched
    MX_AT(0x98d4dc, int speed); // -16 to 16, 0 stopped
    MX_AT(0x98d4c8, int slow); // speed counts as 1 / this
    MX_AT(0x98d4e0, int oldest); // ms
    MX_AT(0x98d4c0, int newest); // ms
    MX_AT(0x98d4d0, int live);
    MX_AT(0x98d4cc, int clip); // ms, its start; -1 none
    MX_AT(0x98d4c4, int clip_end); // ms
    int panel_hidden;
    MX_AT(0x1110, int rider); // watched; -1 none
    MX_AT(0x1108, int camera);
};
inline Replay* replay() { return reinterpret_cast<Replay*>(walk::add(mx::looks(), 0x4c9198)); }

union ReplayRecord {
    char name[10];
    MX_AT(0xc, int version);
    MX_AT(0x14, int size); // bytes, room for steps; message 919 makes one of another size
    MX_AT(0x1b77bc, int end); // ms
};
inline ReplayRecord* replay_record(int replay) { return reinterpret_cast<ReplayRecord*>(walk::ptrs(mx::looks(), replay, 0xa, 0xe4b2e0)); }

union ReplayMarker {
    int id;
    MX_AT(0x4, int kind); // 1 session, 2 lap, 3 heat, 4 contact
    MX_AT(0x8, int time); // ms
    MX_AT(0xc, int numbers[3]);
    MX_AT(0x18, int closed);
    MX_AT(0x1c, int values[4]); // a lap: its time and splits
};
inline ReplayMarker* replay_marker(int replay, int marker) { return reinterpret_cast<ReplayMarker*>(walk::plist(walk::ptrs(mx::looks(), replay, 0xa, 0xe4b2e0), marker, 0x1b7768, 0x10000, 0x1b7770, 0x2c)); }

union Trainer {
    int used;
    MX_AT(0x4, int handle); // id
    MX_AT(0x4f4c, float lap_time); // s
};
inline Trainer* trainer(int trainer) { return reinterpret_cast<Trainer*>(walk::each(mx::looks(), trainer, 0xa, 0x106bb40, 0x5054)); }

union Ghost {
    int chassis; // id
    MX_AT(0x10, int wheel[2]); // id
    MX_AT(0x50, int steering); // id
    MX_AT(0x60, int fork); // id
    MX_AT(0x70, int swingarm); // id
    MX_AT(0x1d4, int rider); // id
    MX_AT(0x1d8, int boots[2]); // id
    MX_AT(0x1e0, int helmet); // id
    MX_AT(0x1f4, int neck_brace); // id
    MX_AT(0x1f8, int protection); // id
    MX_AT(0x3c0, int shown);
};
inline Ghost* ghost(int ghost) { return reinterpret_cast<Ghost*>(walk::parts(mx::looks(), ghost, walk::ghosts)); }

union Option {
    int gfx_width; // pixels, what the player chose; the window itself is made by a closed message
    MX_AT(0x4, int gfx_height); // pixels
    MX_AT(0x8, int gfx_bpp);
    MX_AT(0xc, int gfx_fullscreen);
    MX_AT(0x10, int gfx_refresh); // Hz
    MX_AT(0x14, int gfx_multisample);
    MX_AT(0x18, int gfx_vsync);
    MX_AT(0x1c, int gfx_display_ratio); // message 62
    MX_AT(0x20, int gfx_texture_size); // message 67
    MX_AT(0x24, int gfx_texture_filter); // message 67
    MX_AT(0x28, int gfx_anisotropic); // message 67; 2 to this power
    MX_AT(0x2c, float gfx_draw_distance);
    MX_AT(0x30, float gfx_detail_bias); // message 67
    MX_AT(0x34, float gfx_terrain_detail_bias); // message 67
    MX_AT(0x38, int gfx_grass); // message 67
    MX_AT(0x3c, int gfx_loose_dirt_off); // message 67
    MX_AT(0x40, int gfx_shaders_off); // message 67
    MX_AT(0x44, int gfx_reflections_off); // message 67
    MX_AT(0x48, int gfx_shadows_off); // message 67
    MX_AT(0x4c, int gfx_moving_shadows_off); // message 67
    MX_AT(0x50, int gfx_screens_off); // message 67
    MX_AT(0x54, int gfx_hdr); // message 67
    MX_AT(0x58, float sound_master); // message 669
    MX_AT(0x5c, float sound_menu); // message 252
    MX_AT(0x60, float sound_music); // message 702
    MX_AT(0x64, float sound_brakes);
    MX_AT(0x68, float sound_wind);
    MX_AT(0x6c, float sound_others); // other bikes
    MX_AT(0x70, int sound_pits);
    MX_AT(0x74, int misc_units);
    MX_AT(0x78, int misc_date);
    MX_AT(0x7c, int misc_skip_intro);
    MX_AT(0x80, int misc_track_help);
    MX_AT(0x84, int misc_no_chat_riding);
    MX_AT(0x88, int misc_flags);
    MX_AT(0x8c, int misc_hide_names);
    MX_AT(0x274, int misc_show_fps);
    MX_AT(0x90, int sim_air_auto_lean);
    MX_AT(0x94, int sim_air_steer_reverse);
    MX_AT(0x98, int aid_auto_shift);
    MX_AT(0x9c, int aid_brake_help);
    MX_AT(0xa0, int aid_traction_help);
    MX_AT(0xa4, int aid_auto_fore_aft);
    MX_AT(0xa8, int aid_auto_side);
    MX_AT(0xac, int aid_auto_foot);
    MX_AT(0xb0, int aid_auto_sit);
    MX_AT(0xb4, int aid_lean_help);
    MX_AT(0xb8, float aid_lean_help_scale);
    MX_AT(0xbc, int aid_shift_help);
    MX_AT(0xc0, int aid_auto_clutch);
    MX_AT(0xc4, int aid_fresh_tyres);
    MX_AT(0xc8, int aid_stability);
    MX_AT(0xcc, float aid_stability_scale);
    MX_AT(0xd0, int direct_steer_on);
    MX_AT(0xd4, float direct_steer_max_torque[2]);
    MX_AT(0xdc, float direct_steer_max_angle);
    MX_AT(0x27c, float view_fov); // degrees
    MX_AT(0x280, float view_tilt);
    MX_AT(0x284, float view_pitch);
    MX_AT(0x288, float view_shift[3]); // sideways, up, along
    MX_AT(0x294, int view_dynamic_shift);
    MX_AT(0x298, int view_corner); // looks into corners: 0 off, 1 along the track, 2 by lean
    MX_AT(0x29c, float view_corner_scale);
    MX_AT(0x2a0, float view_lean_heading_scale);
    MX_AT(0x2a4, int view_free_look);
    MX_AT(0x2a8, int view_free_look_input); // 0 mouse, 1 Freetrack, 2 Kinect, 3 stick, 4 TrackIR
    MX_AT(0x2ac, int view_mode);
    MX_AT(0x2b0, int view_hud);
    MX_AT(0x2b4, int view_rider_stand);
    MX_AT(0x2b8, int outside_mode);
    MX_AT(0x2bc, int outside_dynamic);
    MX_AT(0x2c0, int outside_corner);
    MX_AT(0x2c4, int outside_free_look);
    MX_AT(0x2c8, int outside_follow_bike);
    MX_AT(0x2cc, float outside_distance);
    MX_AT(0x2d0, float outside_height);
    MX_AT(0x2d4, float outside_side);
    MX_AT(0x2d8, int test_trainer);
    MX_AT(0x2dc, float test_trainer_lead); // s
    MX_AT(0x2e0, float test_groove);
    MX_AT(0x2e4, float test_wetness);
    MX_AT(0x2e8, float test_deformation);
    MX_AT(0x2ec, int test_reset_type);
    MX_AT(0x2f0, int test_reset_time);
};
inline Option* option() { return reinterpret_cast<Option*>(walk::add(mx::base(), 0xe55760)); }

union BikeSettings { // the settings of your bike under their names in its .cfg, as the physics uses them now
    MX_AT(0x350, double Chassis_Mass); // above 0
    MX_AT(0x364, float Chassis_Inertia_0); // above 0
    MX_AT(0x368, float Chassis_Inertia_1); // above 0
    MX_AT(0x36c, float Chassis_Inertia_2); // above 0
    MX_AT(0x370, double Chassis_FrontLatStiffness);
    MX_AT(0x378, double Chassis_FrontLatDamping);
    MX_AT(0x380, double Chassis_FrontLongStiffness);
    MX_AT(0x388, double Chassis_FrontLongDamping);
    MX_AT(0x390, double Chassis_RearLatStiffness);
    MX_AT(0x398, double Chassis_RearLatDamping);
    MX_AT(0x3a0, double Chassis_RearTorsionalStiffness);
    MX_AT(0x3a8, double Chassis_RearTorsionalDamping);
    MX_AT(0x718, double FuelTank_Width); // above 0
    MX_AT(0x720, double FuelTank_Length); // above 0
    MX_AT(0x748, double Engine_inertia); // above 0
    MX_AT(0x798, int Engine_electric); // do not change
    MX_AT(0x7a8, float Engine_Stall_RPM); // 60 of the file's units
    MX_AT(0x7ac, float Engine_Stall_Torque);
    MX_AT(0x7b0, float Engine_BreakingRPM); // 60 of the file's units, above 0
    MX_AT(0x7b4, float Engine_BrokenTorque);
    MX_AT(0x7b8, int Engine_IdleElectronic);
    MX_AT(0x7c0, double Engine_IdleMinRPM); // 60 of the file's units
    MX_AT(0x7c8, double Engine_IdleMaxRPM); // 60 of the file's units
    MX_AT(0xd38, double Engine_IdleThrottle);
    MX_AT(0xd48, double Engine_FuelRatio); // above 0
    MX_AT(0xd54, float Engine_ReactionTorqueScale);
    MX_AT(0xd58, int Engine_SwingarmMounted); // do not change
    MX_AT(0xd5c, float Engine_OptTemperature);
    MX_AT(0xd78, double Engine_HeatingFactor);
    MX_AT(0xd88, double Engine_WaterCoolingFactor);
    MX_AT(0xd90, double Engine_HeatTransferFactor);
    MX_AT(0xd98, float Engine_ThermostatMin); // above 0
    MX_AT(0xd9c, float Engine_ThermostatMax); // above 0
    MX_AT(0xdc0, double Engine_Clutch_MaxTorque);
    MX_AT(0xdc8, double Engine_Clutch_Mapping);
    MX_AT(0xdd0, double Engine_Clutch_DeadZone);
    MX_AT(0xdf0, int Engine_Clutch_Slipper);
    MX_AT(0xe40, int Engine_Starter_type); // do not change
    MX_AT(0xe44, float Engine_Starter_maxRPM); // 60 of the file's units
    MX_AT(0xe48, float Engine_Starter_torque);
    MX_AT(0x3194, int Gearbox_Standard); // do not change
    MX_AT(0x3198, int Gearbox_BottomNeutral); // do not change
    MX_AT(0x319c, int Gearbox_NeutralLockType); // do not change
    MX_AT(0x31a0, double Gearbox_SynchroDamageFactor);
    MX_AT(0x3258, float Gearbox_UpShiftTime);
    MX_AT(0x325c, float Gearbox_DownShiftTime);
    MX_AT(0x3260, float Gearbox_DisengageTime);
    MX_AT(0x3270, float Gearbox_EngageTime);
    MX_AT(0x3274, float Gearbox_EngageMaxSpeedDiff);
    MX_AT(0x3280, int Gearbox_SemiAutomatic);
    MX_AT(0x3288, int Gearbox_CutOff);
    MX_AT(0x328c, float Gearbox_LiftThrottle);
    MX_AT(0x3290, float Gearbox_LiftTime);
    MX_AT(0x3294, float Gearbox_BlipThrottle);
    MX_AT(0x3298, float Gearbox_BlipTime);
    MX_AT(0x329c, float Gearbox_DeClutchTime);
    MX_AT(0x32a0, float Gearbox_ReClutchTime);
    MX_AT(0x36a0, double Driveline_FirstAxisInertia); // above 0
    MX_AT(0x36b8, double Driveline_SecondAxisInertia); // above 0
    MX_AT(0x36d0, double Driveline_FinalDrive); // above 0
    MX_AT(0x36d8, double Driveline_Efficiency); // above 0
    MX_AT(0x36f8, double Steer_Mass); // above 0
    MX_AT(0x3710, double Steer_Lock); // above 0
    MX_AT(0x3818, double Steer_spg0);
    MX_AT(0x3820, double Steer_spg1);
    MX_AT(0x3828, double Steer_sdg0);
    MX_AT(0x3830, double Steer_sdg1);
    MX_AT(0x3838, double Steer_sig0);
    MX_AT(0x3840, double Steer_sig1);
    MX_AT(0x3ae0, double Steer_KYaw);
    MX_AT(0x3af0, double Steer_KDamping0);
    MX_AT(0x3af8, double Steer_KDamping1);
    MX_AT(0x3db0, double Steer_Damper);
    MX_AT(0x3db8, double Steer_DamperPower);
    MX_AT(0x4138, double Front_Suspension_Mass); // above 0
    MX_AT(0x4164, int Front_Suspension_MonoShock); // do not change
    MX_AT(0x47c0, float Front_Suspension_Spring);
    MX_AT(0x47c8, int Front_Suspension_Damper_ThreeStage); // do not change
    MX_AT(0x4e28, double Front_Suspension_Damper_BumpThreshold);
    MX_AT(0x4e30, double Front_Suspension_Damper_BumpThreshold1);
    MX_AT(0x4e38, double Front_Suspension_Damper_Bump_0);
    MX_AT(0x4e40, double Front_Suspension_Damper_Bump_1);
    MX_AT(0x4e48, double Front_Suspension_Damper_Bump_2);
    MX_AT(0x5220, double Front_Suspension_Damper_ReboundThreshold);
    MX_AT(0x5228, double Front_Suspension_Damper_ReboundThreshold1);
    MX_AT(0x5230, double Front_Suspension_Damper_Rebound_0);
    MX_AT(0x5238, double Front_Suspension_Damper_Rebound_1);
    MX_AT(0x5240, double Front_Suspension_Damper_Rebound_2);
    MX_AT(0x5248, double Front_Suspension_Area); // above 0
    MX_AT(0x5250, double Front_Suspension_AirPressure);
    MX_AT(0x52ac, float Front_Suspension_TopOutSpring_Length); // above 0
    MX_AT(0x52b0, float Front_Suspension_TopOutSpring_K);
    MX_AT(0x52b8, double Front_Suspension_Preload);
    MX_AT(0x5630, double Rear_Suspension_Mass); // above 0
    MX_AT(0x5cec, float Rear_Suspension_Spring);
    MX_AT(0x5cf0, int Rear_Suspension_Damper_ThreeStage); // do not change
    MX_AT(0x6350, double Rear_Suspension_Damper_BumpThreshold);
    MX_AT(0x6358, double Rear_Suspension_Damper_BumpThreshold1);
    MX_AT(0x6360, double Rear_Suspension_Damper_Bump_0);
    MX_AT(0x6368, double Rear_Suspension_Damper_Bump_1);
    MX_AT(0x6370, double Rear_Suspension_Damper_Bump_2);
    MX_AT(0x6748, double Rear_Suspension_Damper_ReboundThreshold);
    MX_AT(0x6750, double Rear_Suspension_Damper_ReboundThreshold1);
    MX_AT(0x6758, double Rear_Suspension_Damper_Rebound_0);
    MX_AT(0x6760, double Rear_Suspension_Damper_Rebound_1);
    MX_AT(0x6768, double Rear_Suspension_Damper_Rebound_2);
    MX_AT(0x6784, float Rear_Suspension_BumpStop_Length); // above 0
    MX_AT(0x6788, float Rear_Suspension_BumpStop_SpringBase);
    MX_AT(0x678c, float Rear_Suspension_BumpStop_SpringRisingRate);
    MX_AT(0x6790, float Rear_Suspension_BumpStop_DampingBase);
    MX_AT(0x6794, float Rear_Suspension_BumpStop_DampingRisingRate);
    MX_AT(0x67d8, float Rear_Suspension_TopOutSpring_Length); // above 0
    MX_AT(0x67dc, float Rear_Suspension_TopOutSpring_K);
    MX_AT(0x67e0, double Rear_Suspension_Preload);
    MX_AT(0x23254, int ECU_Valid); // do not change
    MX_AT(0x23848, int ECU_TCS_NumSettings); // do not change
    MX_AT(0x2384c, float ECU_TCS_MinSlip);
    MX_AT(0x23850, float ECU_TCS_MaxSlip);
    MX_AT(0x23854, float ECU_TCS_ThrottleSmooth);
    MX_AT(0x23864, int ECU_EngineBraking_NumSettings); // do not change
    MX_AT(0x23868, float ECU_EngineBraking_MinSlip);
    MX_AT(0x2386c, float ECU_EngineBraking_MaxSlip);
    MX_AT(0x23870, float ECU_EngineBraking_Throttle);
    MX_AT(0x23874, float ECU_EngineBraking_ThrottleSmooth);
    MX_AT(0x23884, int ECU_AntiWheeling_NumSettings); // do not change
    MX_AT(0x2388c, float ECU_AntiWheeling_MinWRatio); // above 0
    MX_AT(0x23890, float ECU_AntiWheeling_MaxWRatio); // above 0
    MX_AT(0x23894, float ECU_AntiWheeling_ThrottleSmooth);
    MX_AT(0x2391c, int Rider_Type); // do not change
    MX_AT(0x242b8, float Rider_LeanSpeed);
    MX_AT(0x242bc, float Rider_PitchSpeed);
    MX_AT(0x242c0, float Rider_PitchSpring_SeatForward);
    MX_AT(0x242c4, float Rider_PitchSpring_SeatBackward);
    MX_AT(0x242c8, float Rider_PitchSpring_StandingForward);
    MX_AT(0x242cc, float Rider_PitchSpring_StandingBackward);
    MX_AT(0x242d0, float Rider_PitchSpring_Damping);
    MX_AT(0x242d4, float Rider_RotationSpring);
    MX_AT(0x242d8, float Rider_LongSpring);
    MX_AT(0x242dc, float Rider_SpringsFactor); // above 0
    MX_AT(0x242e0, float Rider_LongDamping);
    MX_AT(0x242e4, float Rider_Legs_SeatSpring);
    MX_AT(0x242e8, float Rider_Legs_StandSpring);
    MX_AT(0x242ec, float Rider_Legs_CompDamping);
    MX_AT(0x242f0, float Rider_Legs_ExtDamping);
    MX_AT(0x242f4, float Rider_Lean);
    MX_AT(0x242f8, float Rider_Sitting_Lean);
    MX_AT(0x24300, float Rider_Sitting_Pitch_Forward);
    MX_AT(0x24304, float Rider_Sitting_Pitch_Backward);
    MX_AT(0x24308, float Rider_Standing_Pitch_Forward);
    MX_AT(0x2430c, float Rider_Standing_Pitch_Backward);
    MX_AT(0x24310, float Rider_sitting_pitch_MaxAngleForward);
    MX_AT(0x24314, float Rider_sitting_pitch_MaxAngleBackward);
    MX_AT(0x24318, float Rider_sitting_pitch_Rate);
    MX_AT(0x2431c, float Rider_standing_pitch_MaxAngleForward);
    MX_AT(0x24320, float Rider_standing_pitch_MaxAngleBackward);
    MX_AT(0x24324, float Rider_standing_pitch_Rate);
    MX_AT(0x24328, float Rider_wheelie_pitch_MaxAngle);
    MX_AT(0x2432c, float Rider_wheelie_pitch_Rate);
    MX_AT(0x24330, float Rider_stoppie_pitch_MaxAngle);
    MX_AT(0x24334, float Rider_stoppie_pitch_Rate);
    MX_AT(0x24338, float Rider_jump_pitch_MaxAngle);
    MX_AT(0x2433c, float Rider_jump_pitch_Rate);
    MX_AT(0x24340, float Rider_stability_pitch_factor);
    MX_AT(0x24344, float Rider_stability_pitch_rate);
    MX_AT(0x24348, float Rider_stability_yaw_factor);
    MX_AT(0x2434c, float Rider_stability_yaw_rate);
    MX_AT(0x24350, float Rider_stability_roll_factor);
    MX_AT(0x24354, float Rider_stability_roll_rate);
    MX_AT(0x24358, int Rider_steer_rot); // do not change
    MX_AT(0x24370, double Aero_AreaX); // above 0
    MX_AT(0x24378, double Aero_AreaY); // above 0
    MX_AT(0x24380, double Aero_AreaZ); // above 0
    MX_AT(0x24388, double Aero_DragRight);
    MX_AT(0x24390, double Aero_DragLeft);
    MX_AT(0x24398, double Aero_DragUp);
    MX_AT(0x243a0, double Aero_DragDown);
    MX_AT(0x243a8, double Aero_DragAft);
    MX_AT(0x243b0, double Aero_RotX);
    MX_AT(0x243b8, double Aero_RotY);
    MX_AT(0x243c0, double Aero_RotZ);
    MX_AT(0x243c8, double Aero_Cx);
    MX_AT(0x243d0, double Aero_Cl);
    MX_AT(0x243e0, double Aero_MinCdA);
    MX_AT(0x243e8, double Aero_MaxCdA);
    MX_AT(0x243f0, int Wings_Valid); // do not change
    MX_AT(0x243fc, float Wings_AoA_Base);
    MX_AT(0x24400, float Wings_AoA_Cd);
    MX_AT(0x24404, float Wings_AoA_Cl);
    MX_AT(0x24408, float Wings_AoA_Critical);
    MX_AT(0x24500, float WheelingHelp_MinRatio); // above 0
    MX_AT(0x24504, float WheelingHelp_MaxRatio); // above 0
    MX_AT(0x24508, float WheelingHelp_Throttle);
    MX_AT(0x24514, float AutoClutch_MinRPM); // 60 of the file's units
    MX_AT(0x24518, float AutoClutch_MaxRPM); // 60 of the file's units
};
inline BikeSettings* bike_settings() { return reinterpret_cast<BikeSettings*>(walk::bike()); }
}
#undef MX_AT
#pragma pack(pop)
#pragma warning(pop)


// Single places: a number, a text or a list each. `if (int* n = globals::menu_depth()) ...`. The offline ones are NULL online.
namespace globals {
template <class T, bool SEEN> struct Place { uint32_t at; T* operator()() const { return reinterpret_cast<T*>(game::walk::add(SEEN ? mx::looks() : mx::base(), at)); } };
template <class T> using Seen = Place<T, true>;
template <class T> using Offline = Place<T, false>;
constexpr Offline<void*> file_table{0x396758}; // table of all open files, for table_find
constexpr Offline<char> path_folder_text{0x3968a0}; // [260] what path_folder gave last
constexpr Offline<char> path_name_text{0x3969b0}; // [260] what path_name gave last
constexpr Offline<void*> bikecfg_table{0x396ad8}; // loaded bike files, for table_find
constexpr Offline<void*> ridercfg_table{0x396ae0}; // loaded rider files, for table_find
constexpr Offline<void*> tyrelist_table{0x396ae8}; // loaded lists of tyres, for table_find
constexpr Offline<void*> tyredata_table{0x396af0}; // loaded tyre files, for table_find
constexpr Offline<void*> kart_bumper_table{0x396af8}; // loaded bumpers of karts, for table_find
constexpr Offline<void*> kart_bodywork_table{0x396b00}; // loaded bodywork of karts, for table_find
constexpr Offline<void*> kart_driver_table{0x396b08}; // loaded kart drivers, for table_find
constexpr Offline<void*> kart_engine_table{0x396b10}; // loaded kart engines, for table_find
constexpr Offline<void*> kart_rules_table{0x396b18}; // loaded kart rules, for table_find
constexpr Offline<void*> kart_part_table{0x396b20}; // loaded kart files, for table_find
constexpr Offline<void*> kart_tyres_table{0x396b28}; // loaded kart tyres, for table_find
constexpr Offline<void*> kart_chassis_table{0x396b30}; // loaded kart chassis, for table_find
constexpr Offline<void*> physics_callback{0x396b40}; // function physics_run calls for each vehicle at a fixed pace; feeds the plugins
constexpr Seen<void*> template_table{0x398470}; // model templates
constexpr Seen<void*> screen_modes{0x398638}; // screen modes, 5 ints each, sorted by the first four (width, height, bits, refresh)
constexpr Seen<int> target_depth{0x398654}; // how many pictures deep drawing is, at most 10
constexpr Seen<int> screen_modes_count{0x3986cc}; // number of screen modes
constexpr Seen<int> draw_stats_texture_changes{0x3990a0}; // texture changes, while counting is on
constexpr Seen<int> draw_stats_on{0x3990ac}; // 1 = counts what is drawn, for draw_stats_get; nothing in the game sets it
constexpr Seen<int> draw_stats_triangles{0x3990b0}; // triangles drawn, while counting is on
constexpr Seen<int> texture_cache_on{0x3990c0}; // 1 = textures of models are kept in the cache folder
constexpr Seen<char> texture_cache_folder{0x3990c4}; // [260] folder of the texture cache
constexpr Seen<int> monitor_count{0x399220}; // monitors found at the start
constexpr Seen<void*> window_dc{0x399228}; // HDC of the game window
constexpr Seen<void*> gl_context{0x399230}; // the OpenGL context (HGLRC)
constexpr Seen<int> stream_is_open{0x399570}; // 1 while the one stream of sound is taken
constexpr Seen<void*> sllog_file{0x399580}; // FILE* of sllog.txt, 0 if not open
constexpr Seen<int> sound_source_count{0x3995a8}; // sound sources that exist now
constexpr Seen<int> stream_wants_play{0x3995b0}; // 1 when the stream is to play, 0 when halted
constexpr Seen<int> stream_ended{0x3995b4}; // 1 when the stream has reached its end
constexpr Seen<float> stream_volume_now{0x3995d0}; // volume of the stream, 0..1
constexpr Seen<int> typing_mode{0x399660}; // 1 while keys are typed text and not controls
constexpr Offline<int> dli_controller_count{0x39a638}; // controllers of .dli plugins, 16 at most
constexpr Offline<int> device_count_now{0x39a640}; // DirectInput devices found, 16 at most
constexpr Offline<int> dli_plugin_count{0x39a644}; // loaded input plugins (.dli)
constexpr Offline<int> controller_profile_count{0x3a90e4}; // controller layouts in use, 10 at most
constexpr Offline<int> reset_refused{0x3df790}; // why a reset is refused: 0 it is not, 1 not stopped, 2 track not clear, -1 upright and engine on
constexpr Offline<int> seat_adjust{0x3df794}; // seat offset the arrow keys change: 0 none, 1 sideways, 2 up
constexpr Offline<float> marker_x{0x3dfad8}; // own reset place, x
constexpr Offline<float> marker_y{0x3dfadc}; // own reset place, y (height)
constexpr Offline<float> marker_z{0x3dfae0}; // own reset place, z
constexpr Offline<float> marker_heading{0x3dfae4}; // own reset place, heading in degrees
constexpr Offline<int> reset_delay_left{0x3dfaec}; // ms until the bike is put back on the track, 0 no reset is running
constexpr Offline<int> view_name_left{0x3dfaf0}; // ms the name of the view is still shown
constexpr Offline<int> reset_held{0x3dfaf4}; // how long the reset key is held, in ms; 3000 = back to the start line
constexpr Offline<int> marker_set{0x3e634c}; // 1 if there is an own reset place on this track
constexpr Offline<int> pit_photo{0x4c2e94}; // 1 = the photo page is open, 0 = normal pit camera
constexpr Offline<char> bikechoose_class{0x4c2ef8}; // [64] name of the class shown on the bike page
constexpr Offline<int> bikechoose_bike_count{0x4c2f18}; // bikes in the list of the bike page
constexpr Offline<char> garage_setup_saved{0x4c2f40}; // [716] the same setup as it was saved last, for undo
constexpr Offline<int> garage_test_mode{0x4c320c}; // test stand: 0 rider sag, 1 static sag
constexpr Offline<int> garage_tab{0x4c37bc}; // tab of the garage: 0 general, 1 suspensions, 2 drivetrain, 3 others
constexpr Offline<int> garage_comparing{0x4c37c4}; // 1 = another setup is shown beside this one
constexpr Offline<int> garage_changed{0x4c37cc}; // 1 = the setup in the garage has changes that are not saved
constexpr Offline<char> garage_compare_name{0x4c38e0}; // [100] name of the setup shown beside it
constexpr Offline<char> garage_setup{0x4c87e0}; // [1424] the setup being changed in the garage; call garage_fill after a change
constexpr Offline<char> garage_setup_name{0x4c8aac}; // [100] name of the setup in the garage, written like setup_now_name
constexpr Seen<int> replay_open_reason{0x4c9194}; // why the replay view was opened: 3 from a running session, 4 intro
constexpr Seen<int> replay_view_error{0x4ca3bc}; // 0 fine, 1 track differs, 2 bike missing
constexpr Seen<int> replay_track_index{0x4ca3d4}; // index of the replay's track in the track list
constexpr Seen<int> home_bike{0x4cabe4}; // handle of the bike description in the main menu's scene
constexpr Seen<int> home_camera{0x4cabe8}; // camera of the main menu's scene
constexpr Seen<int> home_on_track{0x4cac5c}; // 1 = the scene was opened in the pits, on the track
constexpr Seen<float> home_camera_distance{0x4cac64}; // the main menu's camera, distance from the bike in m (2.75 at first)
constexpr Seen<float> home_camera_angle_x{0x4cac68}; // the main menu's camera, turned round the bike, in degrees (-30 at first)
constexpr Seen<float> home_camera_angle_y{0x4cac6c}; // the main menu's camera, looking down, in degrees (10 at first)
constexpr Seen<int> home_rider{0x4cacbc}; // object of the rider standing in the main menu's scene
constexpr Offline<int> menu_depth{0x4cf9a8}; // number of page roots open
constexpr Offline<int> game_quit{0x4cf9ac}; // 1 = the game ends
constexpr Offline<void*> host_event_callback{0x4cfe48}; // called with (kind, data) for every event of the race
constexpr Offline<int> host_after_winner_s{0x4cfee4}; // seconds a race goes on after the winner has finished, host copy
constexpr Offline<int> host_session_last{0x4d0230}; // the last session of the event, host copy
constexpr Offline<int> host_lap_limit{0x4d02a0}; // longest time a lap may take, in ms: track length x 55 + 30000
constexpr Offline<int> host_entries{0x4d2168}; // how many entries the event has, host copy
constexpr Offline<int> host_session_following{0x4dcc34}; // the session that follows, host copy
constexpr Offline<int> race_stalls{0x510404}; // how many pit stalls, shown copy
constexpr Offline<int> race_gates{0x5113ac}; // how many start gates, shown copy
constexpr Offline<int> race_entries{0x5121d8}; // how many entries the event has, shown copy
constexpr Offline<int> race_rhythm_session{0x54d7b8}; // session of a straight rhythm event, shown copy
constexpr Offline<int> race_page_no_collisions{0x54ff28}; // race set-up page: collisions between riders off
constexpr Offline<float> race_page_track_conditions{0x54ff2c}; // race set-up page: how wet the track is
constexpr Offline<int> race_page_temperature{0x54ff4c}; // race set-up page: air temperature, degrees C
constexpr Offline<int> race_page_wind_direction{0x54ff5c}; // race set-up page: wind direction
constexpr Offline<float> race_page_deformation{0x54ff60}; // race set-up page: scale of the terrain deformation
constexpr Offline<int> race_page_crash_mode{0x54ffdc}; // race set-up page: rider crash mode
constexpr Offline<int> race_page_conditions{0x54ffe4}; // race set-up page: sky, used without realistic weather
constexpr Offline<int> race_page_wind_speed{0x54ffec}; // race set-up page: wind speed
constexpr Offline<int> race_page_damage{0x54fff0}; // race set-up page: damage
constexpr Offline<int> race_page_track{0x54fffc}; // race set-up page: index in the track list
constexpr Offline<char> race_page_category{0x550000}; // [100] race set-up page: chosen track category, empty = all
constexpr Offline<int> race_page_reset_type{0x550064}; // race set-up page: how a bike is reset
constexpr Offline<int> race_page_realistic{0x550068}; // race set-up page: realistic weather
constexpr Offline<int> test_page_wind_direction{0x550158}; // testing page: wind direction, 0 = north
constexpr Offline<int> option_set_count{0x565cd4}; // pairs given with -set, at most 5
constexpr Offline<int> headset_wish{0x565cf4}; // from the command line: 1 -vr any headset, 2 -vro, 3 -vrs
constexpr Seen<char> screenshot_folder{0x565d20}; // [260] folder screenshots go to
constexpr Seen<int> screenshot_wanted{0x565e28}; // 1 = save a screenshot after this frame
constexpr Seen<int> quit_wanted{0x565e40}; // not 0 ends the main loop; 2 = the window's close button
constexpr Seen<int> overlay_font{0x565e48}; // font of the built-in overlays
constexpr Offline<int> option_count{0x565e54}; // options on the command line
constexpr Offline<int> dedicated_server{0x565e64}; // 1 when the program runs as dedicated server
constexpr Offline<char> documents_folder{0x565ee0}; // [260] the game's folder in Documents, empty without core.ini compatibility
constexpr Offline<char> option_mod_name{0x566280}; // [260] text after -mod on the command line; the game itself never reads it
constexpr Offline<void*> remote_cars_table{0x567758}; // table of the cars of other players, by id
constexpr Offline<void*> ghosts_table{0x567760}; // table of the bikes of other players, by id
constexpr Offline<void*> cars_table{0x567768}; // table of all cars, by id
constexpr Offline<void*> bikes_table{0x567770}; // table of all bikes, by id
constexpr Offline<void*> karts_table{0x567778}; // table of all karts, by id
constexpr Offline<void*> remote_karts_table{0x567780}; // table of the karts of other players, by id
constexpr Offline<int> track_water_changes{0x568480}; // first world: 1 if rain and drying change the water on the track
constexpr Seen<float> menu_ratio{0x579f28}; // shape of the menu picture, width / height
constexpr Seen<char> menu_folder{0x579f2c}; // [260] folder of the menu file, with \ at the end
constexpr Seen<int> languages_count{0x57a030}; // number of languages (.str files) found
constexpr Seen<int> text_table_size{0x57a808}; // places in the text table
constexpr Seen<void*> text_table{0x57a810}; // texts of the language, 0x838 bytes each: used +0, key +4, text +0x36
constexpr Seen<void*> menu_files{0x57acf0}; // first of 50 pointers to the layout files
constexpr Seen<int> menus_shown{0x57ae88}; // number of menus on screen, at most 20
constexpr Seen<void*> element_under_pointer{0x57b020}; // element under the mouse, 0 = none
constexpr Seen<void*> menu_held{0x57b028}; // the button, slider or list the mouse holds down now
constexpr Seen<void*> element_active{0x57b030}; // element that has the input now: open pull-down or edit box, 0 = none
constexpr Seen<int> menu_clock{0x57b038}; // clock of the menus, in ms
constexpr Seen<int> menu_key_back{0x57b03c}; // 1 in the frame the back key is pressed
constexpr Seen<int> menu_key_previous{0x57b044}; // previous key pressed this frame
constexpr Seen<float> menu_pointer_y{0x57b05c}; // height of the mouse in the menus, 0 to 1; -1 when hidden
constexpr Seen<int> menu_clicked_second{0x57b064}; // 1 in the frame the second mouse button is pressed
constexpr Seen<int> menu_mouse_held{0x57b068}; // 1 while the first mouse button is held
constexpr Seen<int> menu_second_held{0x57b06c}; // 1 while the second mouse button is held
constexpr Seen<int> menu_wheel{0x57b070}; // steps of the mouse wheel in this frame, up is more than 0
constexpr Seen<int> tooltip_shown{0x57b088}; // 1 while the tooltip is drawn
constexpr Seen<int> tooltip_font{0x57b0dc}; // font of the tooltip
constexpr Seen<float> tooltip_font_size{0x57b0e0}; // text size of the tooltip
constexpr Seen<int> tooltip_text_colour{0x57b0e4}; // 0xAABBGGRR
constexpr Seen<int> tooltip_back_colour{0x57b0e8}; // 0xAABBGGRR
constexpr Seen<int> tooltip_border_colour{0x57b0ec}; // 0xAABBGGRR
constexpr Seen<void*> menu_guide_element{0x57b0f0}; // element the help balloon points at, 0 for none
constexpr Seen<int> guide_font{0x57b138}; // font of the help balloon
constexpr Seen<float> guide_font_size{0x57b13c}; // text size of the help balloon
constexpr Seen<int> guide_text_colour{0x57b140}; // 0xAABBGGRR
constexpr Seen<int> guide_back_colour{0x57b144}; // 0xAABBGGRR
constexpr Seen<int> guide_border_colour{0x57b148}; // 0xAABBGGRR
constexpr Seen<int> menu_units_height{0x57b260}; // height of the screen in menu units (900)
constexpr Seen<int> menu_show_frames{0x57b264}; // not 0 = a frame is drawn round every menu element
constexpr Seen<void*> e3dlog_file{0x57b280}; // FILE* of e3dlog.txt, 0 if not open
constexpr Seen<void*> openvr_module{0x57b2b0}; // OpenVR.dll, 0 if not loaded
constexpr Seen<int> extra_window_count{0x57bd50}; // windows opened for extra monitors
constexpr Offline<void*> oculus_module{0x57c068}; // Oculus.dll, 0 if not loaded
constexpr Seen<int> pieces_count{0x57cb50}; // pieces in the drawing list now
constexpr Seen<void*> pieces_list{0x57cb58}; // list of pointers to these pieces
constexpr Seen<int> mipmap_colours{0x57cbe0}; // core.ini colormipmaps: not 0 = smaller texture levels get plain colours, to see them; before loading
constexpr Seen<int> mirror_size_shift{0x57cc0c}; // size of mirror pictures: 0 as the texture, 1 double, -1 half
constexpr Seen<int> vr_headset{0x58362c}; // headset of this frame: 0 none, 1 Oculus, 2 OpenVR
constexpr Seen<int> monitors_count{0x5836dc}; // extra monitors of the multi-monitor file, at most 10
constexpr Seen<float> window_shape{0x5843e8}; // width / height of the window; in full screen that of the chosen screen shape
constexpr Seen<void*> framebuffer_table{0x5847a0}; // framebuffers
constexpr Seen<void*> texture_list{0x584878}; // first model texture, next one at +0xe8
constexpr Seen<void*> vertices_list{0x584888}; // first set of model corners, next one at +0x2b8
constexpr Seen<int> sound_device_count{0x585aa8}; // sound devices found
constexpr Seen<int> reverb_count{0x585aac}; // reverb environments loaded
constexpr Seen<int> reverb_box_count{0x585ab8}; // boxes that choose a reverb
constexpr Offline<void*> trackir_module{0x585da8}; // NPClient64.dll, 0 if not loaded
constexpr Offline<void*> kinect_module{0x586ae8}; // kinect.dll, 0 if not loaded
constexpr Offline<void*> freetrack_module{0x586b88}; // FreeTrackClient64.dll, 0 if not loaded
constexpr Offline<int> typed_count{0x586c70}; // letters typed in this frame
constexpr Seen<int> window_width{0xe4add4}; // width of the picture in the window
constexpr Seen<int> window_mode{0xe4b220}; // 0 in a window, 1 and 2 full screen
constexpr Seen<void*> program_instance{0xe4b228}; // instance handle of the program
constexpr Seen<void*> window_handle{0xe4b238}; // the game's window
constexpr Seen<int> window_height{0xe4b248}; // height of the picture in the window
constexpr Seen<int> camera_path_count{0xe4b4e0}; // points of the camera path (record at 0xe4b3e0)
constexpr Seen<void*> camera_path_points{0xe4b4e8}; // points of the camera path, 0x28 bytes each
constexpr Seen<int> camera_path_closed{0xe4b4f0}; // 1 = the camera path is a closed loop
constexpr Seen<float> camera_path_length{0xe4b4f4}; // length of a closed camera path
constexpr Seen<char> replay_track{0xe4b540}; // [32] track of the own or loaded replay
constexpr Offline<char> replay_layout{0xe4b560}; // [32] layout of the own or loaded replay
constexpr Offline<int> render_stats_shown{0xe54034}; // 1 = render statistics on the screen (Ctrl+R)
constexpr Offline<int> menus_open{0xe54040}; // first of 50 open menus, 0x10 bytes each: number +0 (0 = free), function that gets its events +8
constexpr Offline<char> setup_now{0xe54400}; // [1424] the setup on the own bike (numbers, no text; the first 0x2cc bytes are the setup file's)
constexpr Offline<char> setup_now_name{0xe546cc}; // [100] its name: empty = default, \ stock, : common, * temporary before it
constexpr Offline<char> setup_name_testing{0xe54730}; // [100] name of the setup taken for testing in the dry
constexpr Offline<char> setup_name_testing_wet{0xe54794}; // [100] the same in the wet
constexpr Offline<char> setup_name_qualify{0xe547f8}; // [100] name of the setup taken for qualify in the dry
constexpr Offline<char> setup_name_race{0xe5485c}; // [100] name of the setup taken for races in the dry
constexpr Offline<char> setup_name_qualify_wet{0xe548c0}; // [100] name of the setup taken for qualify in the wet
constexpr Offline<char> setup_name_race_wet{0xe54924}; // [100] name of the setup taken for races in the wet
constexpr Offline<int> game_own_bike{0xe54988}; // handle of the own bike in the simulation, for engine messages about bikes
constexpr Offline<int> setup_pick_pending{0xe5498c}; // 1 = the setup for this session is still to be put on
constexpr Offline<char> user_folder{0xe54a40}; // [260] the player's folder with \ at the end: profiles, replays, exports
constexpr Offline<char> mods_folder{0xe54b44}; // [260] the folder of the mods with / or \ at the end, empty if there is none
constexpr Offline<char> cache_folder{0xe54c48}; // [260] the folder for the cache with / or \ at the end
constexpr Offline<char> profile_rider_name{0xe55290}; // [32] the player's name in this profile
constexpr Offline<char> profile_suit_name{0xe552b4}; // [32] the name on the suit
constexpr Offline<char> profile_name{0xe552d4}; // [32] name of the profile in use, also its folder under profiles
constexpr Offline<char> chosen_class{0xe55540}; // [32] id of the class chosen with the bike, may be empty
constexpr Offline<char> chosen_tyres{0xe55560}; // [32] id of the chosen tyres
constexpr Offline<char> chosen_paint{0xe55580}; // [32] name of the chosen bike paint, empty = stock
constexpr Offline<char> chosen_riding_style{0xe55740}; // [32] id of the chosen riding style
constexpr Offline<int> version_shown{0xe559d8}; // 1 = version on the screen (Ctrl+V)
constexpr Offline<int> control_rebinding{0xe56288}; // a control waits for a new input: 0 none, 1 riding, 2 replay, 3 system
constexpr Offline<int> control_rebinding_number{0xe5651c}; // number of the control that waits for a new input
constexpr Offline<char> error_text{0xe58380}; // [100] text shown by the error page
constexpr Offline<int> gate_chosen{0xe5a688}; // gate the player chose, from 1; 0 = none yet
constexpr Offline<char> chat_line_name{0xe5bfa0}; // [100] name of the first of 100 chat lines, 0x108 bytes each: text +0x64, colour +0xfc, time ms +0x100, number +0x104
constexpr Offline<int> trick_waiting{0xe626c0}; // number of the trick chosen for the next jump, 0 = none
constexpr Offline<int> chat_count{0xe626d4}; // lines in the own chat list, 100 at most
constexpr Offline<int> game_spectating{0xe6270c}; // 1 = only watching the event, 0 = riding with an own bike
constexpr Offline<int> trick_time_left{0xe62720}; // ms until a chosen trick is forgotten, 2000 at the choice
constexpr Offline<int> chat_first{0xe627d8}; // place of the oldest chat line in the ring of 100
constexpr Offline<int> chat_last_number{0xe627dc}; // running number of the newest chat line; changes when a line comes
constexpr Offline<int> event_limited_tyres{0xe6292c}; // 1 = the event limits tyre sets; no new tyres in the garage
constexpr Offline<int> event_lean_help_forced{0xe6293c}; // 1 = the event switches the lean help on for everybody
constexpr Offline<float> controls_now{0xf3da60}; // first of 28 values read this frame: steer, throttle, front brake, rear brake, clutch, 
constexpr Offline<void*> class_list{0xf3db38}; // list of classes, 0x234 bytes each (id +0)
constexpr Offline<int> bad_paints_count{0xf3db48}; // damaged paint files found at the start
constexpr Offline<int> suit_count{0xf3db50}; // how many suit paints are in the list
constexpr Offline<int> trainer_ready{0xf3db54}; // 1 while the trainer records and can be used
constexpr Offline<int> boots_count{0xf3db58}; // how many boots are in the list
constexpr Offline<int> reset_place_count{0xf3dbc0}; // how many places for a reset the track has
constexpr Offline<void*> reset_place_list{0xf3dbc8}; // places for a reset, 0x28 bytes each: not usable +0, metres along +4, left edge +8, right edge +0xc
constexpr Offline<void*> goggles_list{0xf3dc28}; // list of goggles paints, 0x18c bytes each (owner index +0, file +4, name +0x24)
constexpr Offline<int> gloves_count{0xf3dc58}; // how many glove paints are in the list
constexpr Offline<int> riders_count{0xf3dc60}; // how many rider models are in the list
constexpr Offline<int> helmets_count{0xf3dc64}; // how many helmets are in the list
constexpr Offline<void*> riders_list{0xf3dc68}; // the rider models, 0x1224 bytes each
constexpr Offline<void*> helmets_list{0xf3dc70}; // the helmets, 0x268 bytes each
constexpr Offline<int> music_count{0xf3dc84}; // how many pieces of music there are
constexpr Offline<void*> suit_list{0xf3dc90}; // list of suit paints, 0x18c bytes each (owner index +0, file +4, name +0x24)
constexpr Offline<int> class_count{0xf3dc98}; // how many classes are in the list
constexpr Offline<void*> rider_animations_list{0xf3e220}; // the riding styles, 0x354 bytes each
constexpr Offline<float> best_lap_time{0xf43294}; // the own best lap offline, in s
constexpr Offline<int> tracks_count{0xf43298}; // how many tracks are in the list
constexpr Offline<float> last_lap_time{0xf4329c}; // the own last lap offline, in s
constexpr Offline<void*> boot_paint_list{0xf432a0}; // list of boot paints, 0x18c bytes each (owner index +0, file +4, name +0x24)
constexpr Offline<void*> protection_list{0xf432a8}; // list of protections, 0x1ec bytes each (id +0)
constexpr Offline<int> gate_count{0xf432f8}; // how many start gates or stalls are loaded
constexpr Offline<int> marshal_count{0xf43474}; // how many marshal places the track has
constexpr Offline<void*> gloves_list{0xf48208}; // list of glove paints, 0x18c bytes each (owner index +0, file +4, name +0x24)
constexpr Offline<int> bikes_count{0xf48218}; // how many bikes are in the list
constexpr Offline<void*> tyres_list{0xf48618}; // the tyres, 0x608 bytes each
constexpr Offline<int> helmet_paint_count{0xf48620}; // how many helmet paints are in the list
constexpr Offline<int> trainer_best_from_file{0xf48624}; // 1 = the best lap shown as trainer was loaded from a file
constexpr Offline<void*> rider_fonts_list{0xf48658}; // the suit fonts, 0x188 bytes each
constexpr Offline<int> boot_paint_count{0xf48660}; // how many boot paints are in the list
constexpr Offline<void*> boots_list{0xf4edb0}; // list of boots, 0x208 bytes each (id +0)
constexpr Offline<int> tear_off_clock{0xf4edc0}; // ms since the tear-off was started
constexpr Offline<void*> bikes_list{0xf4ede8}; // the bikes, 0x4334 bytes each, starting with the id
constexpr Offline<void*> bike_paints_list{0xf4edf8}; // the bike paints, 0x18c bytes each: int bike, then the id at +4
constexpr Offline<int> protection_count{0x106bb28}; // how many protections are in the list
constexpr Offline<int> bike_paints_count{0x109de88}; // how many bike paints are in the list
constexpr Offline<int> rider_animations_count{0x109de8c}; // how many riding styles are in the list
constexpr Offline<void*> tracks_list{0x109de98}; // the tracks, 0x4c4 bytes each, starting with the id; layout at +0x33c
constexpr Offline<int> rider_fonts_count{0x109dea4}; // how many suit fonts are in the list
constexpr Offline<int> tyres_count{0x109decc}; // how many tyres are in the list
constexpr Offline<void*> helmet_paint_list{0x109e090}; // list of helmet paints, 0x18c bytes each (owner index +0, file +4, name +0x24)
constexpr Offline<int> goggles_count{0x10a30f4}; // how many goggles paints are in the list
}

namespace fn { // for hook, replace and function. A + in front: online too
constexpr uint32_t text_clock = 0x1000; // (out, ms) writes h:mm:ss
constexpr uint32_t text_time = 0x1090; // (out, float seconds) writes a lap time: 1'23.456, or 23.456 under a minute
constexpr uint32_t text_time_positive = 0x1140; // (out, float seconds) as text_time, but a negative time is written as 0
constexpr uint32_t text_gap = 0x1200; // (out, float seconds) writes a difference with its sign: +1'02.345 or -0.120
constexpr uint32_t text_board_time = 0x1300; // (out, float seconds) pit board time m:ss.t; -:--.- when 0 or less, empty from 10 minutes
constexpr uint32_t text_board_gap = 0x13f0; // (out, float seconds) pit board gap: > or < and seconds, tenths under 10 s; empty from a minute
constexpr uint32_t track_category_add = 0x14d0; // (name) adds a track category to the list if it is not in it yet
constexpr uint32_t track_add = 0x15b0; // (root folder, category, folder) reads a track's ini and layouts into the list; not 0: no track
constexpr uint32_t tracks_scan = 0x2330; // (root folder, category) reads all tracks of a folder and of its category folders
constexpr uint32_t tracks_look = 0x2460; // looks for tracks again
constexpr uint32_t bike_category_add = 0x2740; // (name) adds a bike category to the list if it is not in it yet
constexpr uint32_t bikes_scan = 0x2810; // (root folder) reads every bikes\<id>\<id>.ini into the list of bikes
constexpr uint32_t bikes_look = 0x3100; // () builds the list of bikes anew from the game's and the mods folder, with use counts
constexpr uint32_t bikes_free = 0x34b0; // () writes the use counts to usage.ini and frees the list of bikes
constexpr uint32_t bike_find = 0x35b0; // (int *index, id) finds a bike in the list; 0 found, 1 not
constexpr uint32_t bike_categories_text = 0x3620; // (bike index) its categories as text a/b/c, in one shared buffer
constexpr uint32_t list_text_has = 0x36d0; // (text a/b/c, name) 0 if the name is one of the parts, 1 if not
constexpr uint32_t list_text_commas = 0x37b0; // (text a/b/c, out) adds the parts to out as a, b, c; out must hold a text already
constexpr uint32_t classes_scan_series = 0x38b0; // (root folder, series) reads the classes of one series folder into the list
constexpr uint32_t classes_scan = 0x3eb0; // (root folder) reads the classes of all series folders
constexpr uint32_t classes_look = 0x3fa0; // () builds the sorted list of classes anew; a bike category without a class gets its own
constexpr uint32_t class_find = 0x4350; // (int *index, id) finds a class in the list; 0 found, 1 not
constexpr uint32_t class_allowed = 0x43e0; // (class index, allowed classes a/b, allowed bikes class:bike/...) 0 if an event allows the class
constexpr uint32_t bike_in_class = 0x4580; // (bike index, int *class index) 0 if the bike belongs to the class, 1 if not
constexpr uint32_t bike_in_class_number = 0x4660; // (bike index, class index) as bike_in_class, with the number itself
constexpr uint32_t bike_allowed = 0x4730; // (bike index, allowed classes a/b, allowed bikes class:bike/...) 0 if an event allows the bike
constexpr uint32_t bike_class_pick = 0x49d0; // (bike index, wanted class name, out id) that class if the bike fits, else the first that fits
constexpr uint32_t track_objects_load = 0x4b20; // (track index) loads and places the objects of the track's .lyt file
constexpr uint32_t track_gates_load = 0x5180; // (track index, count, places, board place, kind) loads gates (kind 0, with 30 s board) or stalls
constexpr uint32_t track_sounds_load = 0x5840; // (track index) loads the sound set of the track's .ssc file
constexpr uint32_t track_look_load = 0x58f0; // (track index, ...) loads all that is seen of a track: light, sky, model, lines, gates, marshals
constexpr uint32_t track_look_free = 0x7d90; // () removes all that track_look_load loaded
constexpr uint32_t track_wetness_set = 0x7f70; // (float wetness, grid, grid size) wet look and shine of the track
constexpr uint32_t start_lights_set = 0x8060; // (n) start lights: 0 all off, 1 to 4 that many lamps lit, 5 only the last lamp
constexpr uint32_t gates_draw = 0x8310; // (float up) turns the bar of every gate: 1 up, 0 down
constexpr uint32_t pit_lights_set = 0x83f0; // (n) pit lights: 0 both off, 1 the first lit, 2 the second lit
constexpr uint32_t track_wind_set = 0x8640; // (float, float) passes the wind on to the track model
constexpr uint32_t texture_text_draw = 0x8680; // (way, object, material, ..., format, ...) prints a text with stencil letters into a texture
constexpr uint32_t clock_board_draw = 0x88a0; // (kind, value) trackside clock: 0 empty, 1 a time in ms, 2 laps
constexpr uint32_t standings_board_draw = 0x8aa0; // (int *numbers) race numbers on the trackside standings board; below 1 = empty row
constexpr uint32_t live_rider_pick = 0x8c50; // (session) index of the best placed rider who is on the track
constexpr uint32_t live_screens_draw = 0x8d50; // (rider index) shows this rider on the screens beside the track
constexpr uint32_t trackside_update = 0x9050; // () each frame: pit and start lights, gates, boards and live screens as the race stands
constexpr uint32_t weather_look = 0x9a50; // the look of the weather
constexpr uint32_t marshals_update = 0xa650; // (place, flag, flagman's flag, time) moves the ten nearest marshals and the flagman
constexpr uint32_t marshals_hide = 0xae80; // () hides all marshals and the flagman
constexpr uint32_t marshals_update_own = 0xaf00; // () finds the flag for the riders on this computer and moves the marshals
constexpr uint32_t riding_view_open = 0xaff0; // (view, only two views) camera settings, visor, wind sound and saved view for riding (to call, not to hook)
constexpr uint32_t tear_off_step = 0xb560; // (ms) runs a tear-off that was started: visor clean after 650 ms, over after 1100
constexpr uint32_t riding_view_next = 0xb640; // () goes to the next view and shows its name for 3 s
constexpr uint32_t riding_camera = 0xb6b0; // the camera while riding
constexpr uint32_t visor_update = 0xf270; // (weather, pose, seen from inside) dirt and rain drops on the visor, each frame
constexpr uint32_t riding_view_name_draw = 0x104d0; // () draws the name of the view while it is to be shown
constexpr uint32_t riding_view_close = 0x107a0; // () saves the view in profile.ini and frees visor data and wind sound
constexpr uint32_t hud_text_load = 0x10860; // (cfg, out, key) reads place, font, size and colour of one text of the HUD
constexpr uint32_t hud_load = 0x10a80; // () loads the HUD from misc\hud\hud.cfg and the bike's own
constexpr uint32_t hud_revs_scale_draw = 0x11590; // () draws ticks and numbers of the rev counter
constexpr uint32_t hud_needle_draw = 0x11b90; // (float revs) draws the needle of the rev counter
constexpr uint32_t hud_draw = 0x11e70; // (pose) draws the whole HUD: frame, rev counter, gear, speed
constexpr uint32_t hud_free = 0x12330; // () frees pictures and fonts of the HUD
constexpr uint32_t rider_aid_load = 0x12410; // () loads the stand-up icon from misc\helpers\rider.cfg
constexpr uint32_t rider_aid_draw = 0x12570; // (pose) draws the stand-up icon when pose +0x518 is 0.5 or more
constexpr uint32_t reset_ring_draw = 0x125e0; // () ring while the reset key is held, the countdown, or why a reset is refused
constexpr uint32_t pit_board_text_stamp = 0x12c20; // (object, material, x, ..., step, letters, room, format, ...) writes a text on the pit board
constexpr uint32_t pit_board_start = 0x12db0; // () works out where on the lap the pit board is held out, and hides it
constexpr uint32_t pit_board_load = 0x12ef0; // (bike index, paint) loads the pit board, in the bike's paint if it has no own
constexpr uint32_t pit_board_update = 0x13510; // () each frame: shows the pit board at its place and writes position, laps, gaps
constexpr uint32_t pit_board_draw = 0x13ef0; // (...) draws the pit board as a picture on the screen
constexpr uint32_t seat_offsets_load = 0x140c0; // () loads the own seat offsets of this bike (profile, cockpit\<bike>.ini)
constexpr uint32_t seat_offsets_keys = 0x14300; // (view, 0 none) shift + C picks sideways or up, arrow keys move the seat
constexpr uint32_t seat_offsets_draw = 0x145f0; // () shows which seat offset is being changed
constexpr uint32_t seat_offsets_save = 0x14810; // () saves the seat offsets of this bike
constexpr uint32_t rider_poses_fill = 0x15f10; // (int) fills the pose of all 50 riders each frame; change poses after it
constexpr uint32_t rider_pose_place = 0x160f0; // (rider index, float place[2], ..., out pose, out matrix, ...) pose of a rider standing on the track
constexpr uint32_t rider_fade_near = 0x16af0; // (pose, float *out) how solid another bike is drawn beside the own one: 0 gone to 1
constexpr uint32_t music_look = 0x16cc0; // () lists the .ogg files of the music folder in a random order
constexpr uint32_t paints_cache_open = 0x170a0; // () before the paint scans; an old cache is ignored and all paints are read
constexpr uint32_t paints_cache_close = 0x17160; // () writes the version of the paint cache
constexpr uint32_t bike_paints_scan = 0x171f0; // (root folder) reads the paints of all bikes into the list
constexpr uint32_t bike_fonts_scan = 0x17820; // (root folder) reads misc\fonts into the list of number fonts
constexpr uint32_t helmets_scan = 0x17aa0; // (root folder) reads rider\helmets into the list
constexpr uint32_t helmets_look = 0x17e50; // () builds the list of helmets anew, with use counts
constexpr uint32_t helmets_free = 0x17f90; // () writes the use counts of helmets and frees the list
constexpr uint32_t helmet_find = 0x18080; // (int *index, id) finds a helmet in the list; 0 found, 1 not
constexpr uint32_t helmet_pick = 0x180f0; // (wanted id, out id, int *rider model) 0 the wanted one, 1 another that fits, 2 none
constexpr uint32_t helmet_paints_scan = 0x18230; // (root folder) reads the paints of all helmets
constexpr uint32_t goggles_scan = 0x18890; // (root folder) reads the goggles paints of all helmets
constexpr uint32_t helmet_cams_scan = 0x18f30; // (root folder) reads rider\helmetcams into the list
constexpr uint32_t suits_scan = 0x19200; // (root folder) reads the suit paints of all rider models
constexpr uint32_t boots_scan = 0x198a0; // (root folder) reads rider\boots into the list
constexpr uint32_t boots_look = 0x19c70; // () builds the list of boots anew, with use counts
constexpr uint32_t boots_free = 0x19db0; // () writes the use counts of boots and frees the list
constexpr uint32_t boots_pick = 0x19ea0; // (wanted id, out id, int *rider model) 0 the wanted ones, 1 others that fit, 2 none
constexpr uint32_t boot_paints_scan = 0x19fe0; // (root folder) reads the paints of all boots
constexpr uint32_t gloves_scan = 0x1a640; // (root folder) reads the glove paints of all rider models
constexpr uint32_t rider_fonts_scan = 0x1ace0; // (root folder) reads rider\fonts into the list of suit fonts
constexpr uint32_t animations_scan = 0x1afb0; // (root folder) reads rider\animations (riding styles) into the list
constexpr uint32_t animations_look = 0x1b2f0; // () builds the list of riding styles anew, with use counts
constexpr uint32_t animations_free = 0x1b430; // () writes the use counts of riding styles and frees the list
constexpr uint32_t animation_pick = 0x1b520; // (wanted id, out id, int *rider model) 0 the wanted style, 1 another that fits, 2 none
constexpr uint32_t rider_cfgs_scan = 0x1b660; // (root folder) lists the .cfg files of the rider folder
constexpr uint32_t rider_models_scan = 0x1b830; // (root folder) reads rider\riders into the list
constexpr uint32_t rider_models_look = 0x1bca0; // () builds the list of rider models anew, with use counts
constexpr uint32_t rider_models_free = 0x1bde0; // () writes the use counts of rider models and frees the list
constexpr uint32_t rider_model_pick = 0x1bed0; // (bike index, wanted id, out id) 0 the wanted one, 1 another that fits the bike, 2 none
constexpr uint32_t protections_scan = 0x1c010; // (root folder) reads rider\protections into the list
constexpr uint32_t protection_paints_scan = 0x1c320; // (root folder) reads the paints of all protections
constexpr uint32_t tyres_scan = 0x1c980; // (root folder) reads the tyres folder into the list
constexpr uint32_t tyres_look = 0x1ccd0; // () builds the list of tyres anew, with use counts
constexpr uint32_t tyres_free = 0x1ce10; // () writes the use counts of tyres and frees the list
constexpr uint32_t tyre_find = 0x1cf00; // (int *index, id) finds a tyre in the list; 0 found, 1 not
constexpr uint32_t tyre_pick = 0x1cf70; // (bike index, class id, wanted id, out id) the wanted tyre if class and bike allow it, else the first
constexpr uint32_t content_unload = 0x1d100; // (mode, classes, bikes) frees loaded models and sounds; 1 not if kept, 2 not the allowed bikes
constexpr uint32_t menu_camera_control = 0x1dc80; // (camera state, menu) mouse and keys turn, zoom, move or fly the garage camera (C switches)
constexpr uint32_t menu_camera_matrix = 0x1e5e0; // (camera state, pose, kind, base matrix, out matrix) where the garage camera is
constexpr uint32_t trainer_format = 0x1e820; // (out count, out kinds, out limits, min, max) the fields of a packed trainer sample
constexpr uint32_t trainer_sample_pack = 0x1f100; // (pose, out bytes) packs a pose for the trainer file
constexpr uint32_t trainer_sample_unpack = 0x1f5e0; // (bytes, bike description, setup, out pose) a trainer sample back into a pose
constexpr uint32_t trainer_open = 0x1fb10; // () starts recording and loads the trainer for this track and bike (to call, not to hook)
constexpr uint32_t trainer_record = 0x20b20; // () records one sample per frame and keeps the best lap
constexpr uint32_t trainer_lap_save = 0x20ea0; // () saves a new best lap as .trn file (to call, not to hook)
constexpr uint32_t trainer_free = 0x213f0; // () frees all trainers and their bikes
constexpr uint32_t reset_places_build = 0x21510; // () makes the list of places for a reset, one every 10 m
constexpr uint32_t reset_place_next = 0x21870; // (index) the next usable reset place after it, round the lap
constexpr uint32_t reset_place_track = 0x218a0; // (pos, along, side, on the bike, speed) remembers the last reset place a rider passed
constexpr uint32_t reset_update = 0x21d20; // (rider index, int *out) reset key, delay and rules; out is 1 or 2 when the bike was put back
constexpr uint32_t marker_load = 0x22750; // () loads the own reset place of this track from marker.ini
constexpr uint32_t marker_key_held = 0x228e0; // (matrix, offset) call each frame while the key is held; after 1 s the own reset place is stored
constexpr uint32_t marker_save = 0x22a20; // () saves the own reset place of this track to marker.ini
constexpr uint32_t controls_new = 0x22bc0; // (riding ids, replay ids, system ids, file) makes all controls and loads their bindings
constexpr uint32_t game_event = 0x27490; // (a, b, code) everything the game's own half is told: 1 a frame, 0x18 inputs, 0x19 driving,
constexpr uint32_t report_records_write = 0x27800; // (file) html page with the best laps of the profile
constexpr uint32_t report_entries_write = 0x280a0; // (file, units) html page with the entry list; units 1 = miles
constexpr uint32_t report_fastest_write = 0x285e0; // (session, file, units) html page: classification by best lap
constexpr uint32_t report_analysis_write = 0x29a60; // (session, test session, file, units) html page with all laps in order
constexpr uint32_t report_ideal_write = 0x2a8c0; // (session, file, units) html page with ideal lap times
constexpr uint32_t report_race_write = 0x2b8b0; // (session, file, units) html page: classification of a race
constexpr uint32_t report_penalties_write = 0x2cb40; // (session, file, units) html page with the penalties
constexpr uint32_t report_export = 0x2d470; // (kind 0-7, session, name, units) writes one result page to exports\<name>.html
constexpr uint32_t page_export_overwrite_message = 0x2d5f0; // (menu, event, element, id) page idd_export_overwrite of export.mnu
constexpr uint32_t page_export_save_message = 0x2d6c0; // (menu, event, element, id) page idd_export_save of export.mnu
constexpr uint32_t csv_weather_write = 0x2dbd0; // (FILE, session) weather lines of the csv results
constexpr uint32_t csv_contacts_write = 0x2dd30; // (FILE, session) contacts between riders in the csv results
constexpr uint32_t csv_practice_write = 0x2df30; // (FILE, session, title, ...) a session by best lap in the csv results
constexpr uint32_t csv_race_write = 0x2e560; // (FILE, session, title, ...) a race or qualifying race in the csv results
constexpr uint32_t csv_results_write = 0x2f3c0; // (int, FILE) the whole csv results of an event, host's copy
constexpr uint32_t host_report_entries = 0x30300; // (file, units) as report_entries_write, from the host's copy of the race
constexpr uint32_t host_report_fastest = 0x30850; // (session, file, units) as report_fastest_write, from the host's copy
constexpr uint32_t host_report_analysis = 0x31bc0; // (session, file, units) as report_analysis_write, from the host's copy
constexpr uint32_t host_report_ideal = 0x32a00; // (session, file, units) as report_ideal_write, from the host's copy
constexpr uint32_t host_report_race = 0x33a10; // (session, file, units) as report_race_write, from the host's copy
constexpr uint32_t host_report_penalties = 0x34c90; // (session, file, units) as report_penalties_write, from the host's copy
constexpr uint32_t xml_weather_write = 0x355d0; // (session) weather element of the xml results
constexpr uint32_t xml_contacts_write = 0x35730; // (session) contacts element of the xml results
constexpr uint32_t xml_practice_write = 0x35940; // (session, ...) a session by best lap in the xml results
constexpr uint32_t xml_race_write = 0x36080; // (session, ...) a race or qualifying race in the xml results
constexpr uint32_t xml_results_write = 0x370c0; // (file) the whole xml results of an event, host's copy
constexpr uint32_t ik_debug_add = 0x378d0; // (object, ik, node name, offset, second offset) test marks for a limb target (debug.links)
constexpr uint32_t ik_debug_remove = 0x37b50; // (object, ik) removes the test marks of a limb target
constexpr uint32_t ik_debug_set = 0x37c40; // (object, ik, target, second target) moves the test marks of a limb target
constexpr uint32_t ik_debug_show = 0x37eb0; // (object, ik) shows the test marks of a limb target
constexpr uint32_t ik_debug_hide = 0x37f60; // (object, ik) hides the test marks of a limb target
constexpr uint32_t sound_layer_load = 0x38020; // (scl file, layer, int *count, out samples, wav folder, flag) loads one layer of samples
constexpr uint32_t sound_layer_cache = 0x38330; // (scl file, layer, int *count, out samples, wav folder) as sound_layer_load, only wavs in memory
constexpr uint32_t sound_layer_from_cache = 0x38600; // (count, cached samples, flag, int *count, out samples) sound buffers from cached wavs
constexpr uint32_t sound_layer_sources_new = 0x386f0; // (count, samples, out sources, min distance, rolloff, flag) a looping source per sample
constexpr uint32_t sound_layer_mix = 0x38800; // (count, samples, sources, value, position, velocity, volume, pitch) mixes a layer by value
constexpr uint32_t wind_sound_load = 0x38af0; // (cfg, out sound) loads the wind sound, key aerodynamic of view.cfg
constexpr uint32_t wind_sound_free = 0x38ce0; // (sound) frees the wind sound
constexpr uint32_t wind_sound_update = 0x38de0; // (sound, pose, volume) wind sound by speed (pose +0x50), full at 32 m/s
constexpr uint32_t wind_sound_stop = 0x38f10; // (sound) stops the wind sound
constexpr uint32_t engine_sound_load = 0x38fa0; // (cfg, out sound, key, folder, with limiter) loads engine or transmission sound
constexpr uint32_t engine_sound_free = 0x39400; // (sound) frees an engine sound
constexpr uint32_t engine_sound_mix = 0x39530; // (sound, pose, revs, throttle, limiter, volume) mixes an engine sound for this frame
constexpr uint32_t engine_sound_play = 0x397e0; // (sound) starts all sources of an engine sound
constexpr uint32_t engine_sound_stop = 0x39870; // (sound) stops all sources of an engine sound
constexpr uint32_t engine_sound_cache = 0x39910; // (cfg, out, key, folder, with limiter) reads an engine sound into the cache
constexpr uint32_t engine_sound_from_cache = 0x39bf0; // (cached, out sound, with limiter) makes an engine sound from the cache
constexpr uint32_t tyre_sound_load = 0x39e00; // (cfg, out sound, key, 1 roll or 0 slide) loads a tyre sound for both wheels
constexpr uint32_t tyre_sound_free = 0x3a120; // (sound) frees a tyre sound
constexpr uint32_t tyre_sound_stop = 0x3a1f0; // (sound) stops a tyre sound on both wheels
constexpr uint32_t tyre_sound_update = 0x3a280; // (sound, pose, int on[2]) tyre sound of both wheels for this frame
constexpr uint32_t tyre_sound_cache = 0x3a5a0; // (cfg, out, key, 1 roll or 0 slide) reads a tyre sound into the cache
constexpr uint32_t tyre_sound_from_cache = 0x3a7b0; // (cached, out sound, 1 roll or 0 slide) makes a tyre sound from the cache
constexpr uint32_t tyre_marks_new = 0x3a950; // (min, max) makes the empty list of 4000 tyre marks and its picture
constexpr uint32_t tyre_mark_add = 0x3aa10; // (int *number, from, to, side, side, colour, colour, width) first piece of a tyre mark
constexpr uint32_t tyre_mark_continue = 0x3ab90; // (int *number, previous number, to, side, colour) next piece of a tyre mark
constexpr uint32_t tyre_marks_update = 0x3ad50; // (state, pose) tyre marks of both wheels of one bike
constexpr uint32_t wakes_new = 0x3b0b0; // (min, max) makes the empty list of 400 wakes in water and their picture
constexpr uint32_t wake_add = 0x3b190; // (state, from, to, side, side, ...) first piece of a wake; 1 if the list is full
constexpr uint32_t wake_continue = 0x3b340; // (state, to, side, age) next piece of a wake; 1 if the list is full
constexpr uint32_t wakes_update = 0x3b500; // (state, pose, seconds) wakes behind both wheels in water
constexpr uint32_t wakes_draw = 0x3b7d0; // (seconds) ages all wakes and hands them to the picture
constexpr uint32_t tyre_sounds_cache = 0x3ba60; // (cfg, out, key) reads the roll and slide sound of one ground into the cache
constexpr uint32_t impact_sound_load = 0x3bb00; // (out, cfg, name) loads impact and scrape sounds of one material
constexpr uint32_t crash_effects_new = 0x3bd90; // () loads the crash sounds (impacts.cfg) and makes their sources and emitters
constexpr uint32_t crash_particle_slot = 0x3c050; // (contact id) its particle slot, a new one if needed (10 in all); 0 if none is free
constexpr uint32_t crash_particles_update = 0x3c0e0; // (count, contacts) sparks and dust where bikes scrape; contacts 0x3c bytes each
constexpr uint32_t crash_sound_slot = 0x3ca50; // (contact id, kind 0 hit or 1 scrape) its sound slot (20 in all); 0 if none
constexpr uint32_t crash_sounds_stop = 0x3cb20; // () stops all crash sounds
constexpr uint32_t crash_sounds_update = 0x3cb80; // (count, contacts) plays hits and scrapes; contacts 0x3c bytes each
constexpr uint32_t crash_effects_free = 0x3d0c0; // () frees crash sounds and emitters
constexpr uint32_t bike_sounds_load = 0x3d210; // (model, folder, flags) loads all sounds of a bike from its sfx.cfg
constexpr uint32_t bike_number_paint = 0x3de40; // (parts, font, number, chassis material, steering material) race number on the bike
constexpr uint32_t helmet_cam_attach = 0x3e350; // (model, parts, key, helmet camera, ..., flags) loads a helmet camera onto the helmet
constexpr uint32_t protection_attach = 0x3e5d0; // (model, parts, key, protection, paint, ...) loads neck brace and armour onto the rider
constexpr uint32_t suit_text_paint = 0x3ea40; // (parts, on armour, font, number, name, material, material) number and name on the back
constexpr uint32_t model_rider_load = 0x3ef60; // (model, parts, ...) loads rider, helmet, boots and riding style from files
constexpr uint32_t model_bike_load = 0x418b0; // (model, parts, cfg, key, ...) loads the parts of bike and wheels from files
constexpr uint32_t model_delete = 0x44840; // (parts) deletes all objects of a bike with its rider
constexpr uint32_t model_show = 0x44990; // (parts) shows all objects of a bike with its rider
constexpr uint32_t model_hide = 0x44b00; // (parts) hides all objects of a bike with its rider
constexpr uint32_t model_hide_in_view = 0x44c80; // (parts, view) hides a bike with its rider in one view only
constexpr uint32_t model_show_only_in_view = 0x44db0; // (parts, view) shows a bike with its rider in one view only
constexpr uint32_t stand_hide = 0x44ee0; // (stand) hides the bike stand
constexpr uint32_t rider_model_load = 0x44f10; // (model, bike index, tyre index, paint, ..., flags) loads bike and rider from files
constexpr uint32_t stand_load = 0x454b0; // (model, bike index, paint, out stand) loads the bike stand in the bike's paint
constexpr uint32_t bike_preload_models = 0x45730; // (bike index, cfg, folder, stand-in) model parts of a bike into memory; a stand-in after ten
constexpr uint32_t bike_preload_sounds = 0x47a10; // (bike index, folder) sounds of a bike into memory; 1 if ten bikes are loaded already
constexpr uint32_t bike_preload = 0x48060; // (bike index, stand-in) models and sounds of a bike into memory
constexpr uint32_t tyre_preload = 0x48190; // (tyre index) wheel models of a tyre into memory; a stand-in after two
constexpr uint32_t stand_preload = 0x48bc0; // () models of the bike stand into memory
constexpr uint32_t rider_model_preload = 0x48d30; // (index) a rider model into memory; 1 if two are loaded already
constexpr uint32_t boots_preload = 0x49640; // (index) boots into memory; 1 if five are loaded already
constexpr uint32_t helmet_preload = 0x499a0; // (index) a helmet into memory; 1 if five are loaded already
constexpr uint32_t animation_preload = 0x49bb0; // (index) a riding style into memory; 1 if two are loaded already
constexpr uint32_t bike_sounds_from_cache = 0x49e70; // (model, bike index) makes the sounds of a bike from the cache
constexpr uint32_t model_from_cache = 0x4a5f0; // (model, parts, bike, key, wheels, ...) objects, limb targets and animations from memory
constexpr uint32_t rider_model_from_cache = 0x4c910; // (model, bike index, tyre index, ..., flags) bike and rider from memory; 1 if not there
constexpr uint32_t stand_from_cache = 0x4cc50; // (model, out stand) the bike stand from memory; 1 if it is not there
constexpr uint32_t model_repaint = 0x4ccf0; // (model, parts, bike index, paint file, ...) new paints, number and gear on one set of parts
constexpr uint32_t rider_repaint = 0x4d7b0; // (model, bike index, paint, font, ...) new paints, number and gear on bike and rider
constexpr uint32_t stand_repaint = 0x4db40; // (bike index, paint, int *object) gives one object, the stand, a paint of the bike
constexpr uint32_t rider_hide = 0x4dc70; // (model) hides a bike with its rider and its shadows and cockpit
constexpr uint32_t model_opacity = 0x4dd70; // (parts, float) how solid a set of parts is drawn: 0 to 1
constexpr uint32_t rider_opacity = 0x4df80; // (model, float) how solid a bike with its rider is drawn: 0 to 1
constexpr uint32_t rider_free = 0x4dfc0; // (model) frees objects, sounds and shadows of a bike with its rider
constexpr uint32_t particle_file_read = 0x4e340; // (system, file, out settings, with picture, ...) reads an effect file; 0 if it worked
constexpr uint32_t particle_load = 0x4e930; // (system, file, kind, red, green, blue) makes a particle system from an effect file
constexpr uint32_t effects_load = 0x4eab0; // (track index, min, max, no drawing) all dust, marks and crash effects in the track's colours
constexpr uint32_t particle_memory = 0x4f350; // (file, 0, int *bytes) how much memory an effect file needs (to call, not to hook)
constexpr uint32_t rider_sounds_start = 0x4f480; // (rider, float a, float b) lets a rider's sounds run, volume 1 + a, brakes also times 1 + b; 1 if it has none
constexpr uint32_t rider_sounds_stop = 0x4f4d0; // (rider) stops engine, chain, brake and wheel sounds of a rider until rider_sounds_start
constexpr uint32_t particles_delete_all = 0x4f6d0; // () frees every dust and dirt cloud of the event, the skid lists and what is kept for them
constexpr uint32_t rider_emitters_new = 0x4fa50; // (emitters, bike folder) dust emitters of both wheels and the exhaust smoke, place read from gfx.cfg
constexpr uint32_t rider_emitters_delete = 0x4fd60; // (emitters) removes the dust and smoke emitters of a rider
constexpr uint32_t bike_exhaust_load = 0x4fec0; // (bike number) reads place, direction and smoke revs of the exhaust from gfx.cfg into the bike list
constexpr uint32_t rider_emitters_new_from = 0x50110; // (emitters, bike number) same as rider_emitters_new, with the exhaust already in the bike list
constexpr uint32_t wheel_dust = 0x50370; // (cloud, emitter, rider state, wheel 0/1) how much dirt one wheel throws and which way, from spin and slip
constexpr uint32_t rider_emitters_update = 0x507f0; // (emitters, rider state, float dt) dust of both wheels by ground and wetness, and exhaust smoke
constexpr uint32_t rider_sounds_update = 0x51a80; // (rider, rider state, int first person) engine, shifting, brake and wheel sounds for this frame
constexpr uint32_t rider_picture_update = 0x522d0; // (rider, model, rider state, int first person) puts all parts of bike and rider in place, dirt and needles too
constexpr uint32_t rider_show = 0x591f0; // sounds and picture of one rider
constexpr uint32_t particles_pack = 0x59390; // (int count, from, to) shrinks up to 1000 particles to 0x24 bytes each for the replay
constexpr uint32_t particles_record = 0x595c0; // () writes all particles of this frame into the game's own replay
constexpr uint32_t particles_unpack = 0x59a30; // (int count, from, to) the way back from particles_pack
constexpr uint32_t particles_replay = 0x59c50; // () takes all particles of the shown moment out of the replay and shows them
constexpr uint32_t particles_frame = 0x5a2b0; // () each frame: reads all particles from the simulation, records and shows them
constexpr uint32_t tyre_marks_restore = 0x5a940; // () after a replay: puts the tyre marks of the running event back on the ground
constexpr uint32_t listener_place = 0x5a9a0; // (matrix, float velocity[3]) where the ears are: place, direction and speed for all sounds
constexpr uint32_t weather_current = 0x5aa80; // (int session, below 0 = now) pointer to the weather of a session: conditions, temperature, ..., wind; or 0
constexpr uint32_t text_read_whole = 0x5ab60; // (long* out, text) skips blanks, reads a whole number without sign; the text behind it, or 0 if there is none
constexpr uint32_t chat_line_add = 0x5b6d0; // (name, text, 0xBBGGRR colour) adds a line to the own chat list, empty name = game message; keeps 100
constexpr uint32_t content_usage_add = 0x5c880; // (bike, tyres, helmet, boots, rider, style) counts use of content; the first two numbers, the others ids
constexpr uint32_t event_bike_change = 0x5fe10; // () ends the running event and opens home/bike_choose to pick another bike for it (likely)
constexpr uint32_t setup_use_named = 0x60c30; // (name) loads a setup file and puts it on the own bike; \ stock, : common, * temporary before the name
constexpr uint32_t setup_use_for_session = 0x60f50; // () once per session: puts on the setup chosen for testing, qualify or race, dry or wet
constexpr uint32_t race_session_begun = 0x61270; // (data) shown race goes to a new session: weather, wind, horn, replay marker, plugins told
constexpr uint32_t race_state_changed = 0x615e0; // (data) shown race: the session has a new state or length; plugins told
constexpr uint32_t race_lap_begun_event = 0x616d0; // (data: number, session, ...) shown race: a rider begins a lap; replay marker
constexpr uint32_t race_lap_done = 0x61790; // (data: number, session, flags, clock, time, splits, lap) shown race: a lap is over; plugins told
constexpr uint32_t race_split_passed = 0x61b50; // (data: number, session, lap, split, time) shown race: a split time; plugins told
constexpr uint32_t race_holeshot_done = 0x61c60; // (data: number, session, float time) shown race: somebody took the holeshot
constexpr uint32_t race_rider_judged = 0x61cc0; // (data) shown race: retired, disqualified or time penalty; line in the chat, plugins told
constexpr uint32_t race_entry_removed = 0x621d0; // (int* number) shown race: a rider is out of the entry list; plugins told
constexpr uint32_t race_heat_session = 0x622a0; // (data) straight rhythm: the next session, with its weather
constexpr uint32_t race_heat_begun = 0x62440; // (data) straight rhythm: a heat is added; replay marker when it starts
constexpr uint32_t race_heat_lap = 0x62480; // (data) straight rhythm: a rider finished a run
constexpr uint32_t race_heat_judged = 0x62510; // (data) straight rhythm: retired, disqualified or time penalty; line in the chat
constexpr uint32_t race_stall_changed = 0x629a0; // (int[2]: number, stall or -1) a rider gets another pit stall; written to the replay
constexpr uint32_t tyre_wear_set = 0x62ab0; // (0 front 1 rear, int set, uint8_t[3]) wear of one tyre set of the own bike, 0-255 for three places
constexpr uint32_t loading_list_make = 0x69b90; // () lists what an event has to load: track, bikes that may ride, gear, tyres; most used first
constexpr uint32_t inputs_frame = 0x6d000; // (int ms) reads all controls, gives them, the aids and the trick gestures to the own bike
constexpr uint32_t contact_riders = 0x6e020; // (int[4] contact, int* number 1, int* number 2) race numbers of the two riders that touched, -1 = none
constexpr uint32_t event_end = 0x71d00; // () ends an event: tells plugins, frees riders, sounds, dust, replay, camera and track
constexpr uint32_t clock_text = 0x71fb0; // () the real time as text [hour:minute day/month], for log lines
constexpr uint32_t duration_text = 0x72050; // (int ms) text such as 1:05:00, 5min or 30s; the same buffer every time
constexpr uint32_t weather_pick = 0x72170; // (int track, weather out, float* wetness) weather of the first session, as set or by chance from the track's .ini
constexpr uint32_t weather_pick_similar = 0x725d0; // (int track, weather out, weather before) same sky, temperature and wind changed a little
constexpr uint32_t weather_pick_next = 0x729e0; // (int track, weather out, weather before) new sky, clear or cloudy, never rain; temperature near the one before
constexpr uint32_t host_results_write = 0x73340; // (int kind, session, int with entries, date and time, track) result pages (.html) of a dedicated server
constexpr uint32_t host_weather_of = 0x75490; // (int session) like weather_current, for the copy of the race that decides
constexpr uint32_t host_track_restart = 0x75570; // (int keep) 0: groove, marbles and ruts back to the start, practice wear loaded again; new server replay (to call, not to hook)
constexpr uint32_t host_replay_restart = 0x75c30; // (int keep) only on a dedicated server: a new replay, then host_track_restart
constexpr uint32_t colour_random = 0x785c0; // (float brightness 0-1) a colour by chance with this brightness, 0xffBBGGRR
constexpr uint32_t page_background_open = 0x8ae90; // () empty page the settings and the error page stand on (idd_background)
constexpr uint32_t page_background_close = 0x8af40; // () closes it
constexpr uint32_t page_chat_message = 0x8c920; // (menu, event, value, element) multiclient.mnu idd_chat: shows the lines, takes what is typed
constexpr uint32_t page_chatswitch_message = 0x8cd70; // (menu, event, value, element) multiclient.mnu idd_chatswitch: chat button, lit when something is unread
constexpr uint32_t page_chat_open = 0x8ce80; // () opens the menus of the chat: button, chat, players, setup sharing, poll
constexpr uint32_t page_chat_close = 0x8d0b0; // () closes them
constexpr uint32_t pit_own_rider_show = 0x8d100; // () own rider at its stall or at the photo place, then the camera of the pit and the ears
constexpr uint32_t page_pit_home_message = 0x8d4a0; // (menu, event) main.mnu idd_home: event 5 draws the pit with everybody standing at the stalls
constexpr uint32_t page_pit_open = 0x8d880; // () camera, view and menu of the pit scene behind the pit pages
constexpr uint32_t page_pit_close = 0x8da20; // () closes it, hides all riders and stands
constexpr uint32_t page_photo_message = 0x8dad0; // (menu, event, value, element) test.mnu idd_photo: photo page with its guide
constexpr uint32_t page_photo_dummy_message = 0x8dd20; // (menu, event) replay.mnu idd_dummy: photo view without panel and pointer
constexpr uint32_t page_photo_update = 0x8dda0; // () each frame: left, right and up key turn the handlebar on the photo page
constexpr uint32_t page_photo_open = 0x8dea0; // () photo page: bike place from [photo] of the track's .ini or the stall, camera set back
constexpr uint32_t page_photo_close = 0x8e2e0; // () closes it and keeps the handlebar angle in profile.ini
constexpr uint32_t bestlaps_fill = 0x8e390; // (menu) fills the table of own best laps from records.ini, for the bike or category chosen
constexpr uint32_t page_bestlaps_message = 0x8e9c0; // (menu, event, value, element) profiles.mnu idd_bestlaps
constexpr uint32_t page_bestlaps_open = 0x8eb50; // () opens the page of own best laps and its export menu
constexpr uint32_t page_bestlaps_close = 0x8ecc0; // () closes it
constexpr uint32_t bikechoose_mark = 0x8ecf0; // (categories, bikes) marks the bikes and classes that may be chosen for these texts
constexpr uint32_t bikechoose_bikes_find = 0x8eee0; // () lists the bikes of the chosen class
constexpr uint32_t bikechoose_bikes_fill = 0x8efc0; // (menu, int bike) list of bikes, logo and preview of the chosen paint
constexpr uint32_t bikechoose_bike_restore = 0x8f1e0; // (int* bike) keeps the gear of the old bike in profile.ini, takes the last bike of the class and its gear
constexpr uint32_t bikechoose_paints_fill = 0x8f8e0; // (menu, bike id, paint) list of bike paints; clears the paint if it is not there
constexpr uint32_t bikechoose_tyres_fill = 0x8faf0; // (menu) list of tyres that fit the chosen bike and class
constexpr uint32_t bikechoose_font_select = 0x8fde0; // (menu, font id) shows the number font of the bike; clears it if it is not there
constexpr uint32_t bikechoose_helmetpaints_fill = 0x8fee0; // (menu, helmet id, paint) list of helmet paints; clears the paint if it is not there
constexpr uint32_t bikechoose_goggles_fill = 0x900f0; // (menu, helmet id, paint) list of goggles paints; clears the paint if it is not there
constexpr uint32_t bikechoose_helmets_fill = 0x90300; // (menu, rider id, helmet) list of helmets for this rider; picks the first if the helmet does not fit
constexpr uint32_t bikechoose_suits_fill = 0x904c0; // (menu, rider id, paint) list of suit paints; clears the paint if it is not there
constexpr uint32_t bikechoose_riders_fill = 0x906d0; // (menu, bike id, rider) list of riders for this bike; picks the first if the rider does not fit
constexpr uint32_t bikechoose_suitfont_select = 0x90890; // (menu, font id) shows the font on the suit; clears it if it is not there
constexpr uint32_t bikechoose_boots_fill = 0x90990; // (menu, rider id, boots) list of boots for this rider; picks the first if the boots do not fit
constexpr uint32_t bikechoose_bootpaints_fill = 0x90b50; // (menu, boots id, paint) list of boot paints; clears the paint if it is not there
constexpr uint32_t bikechoose_protections_fill = 0x90d60; // (menu, rider id, protection) list of protections for this rider
constexpr uint32_t bikechoose_protpaints_fill = 0x90f30; // (menu, protection id, paint) list of protection paints; clears the paint if it is not there
constexpr uint32_t bikechoose_gloves_fill = 0x91140; // (menu, rider id, paint) list of glove paints; clears the paint if it is not there
constexpr uint32_t bikechoose_styles_fill = 0x91320; // (menu, rider id, style) list of riding styles for this rider
constexpr uint32_t page_bikechoose_message = 0x91530; // (menu, event, value, element) testsetup.mnu idd_bikechoose and idd_bikechoose2; OK goes on to the event
constexpr uint32_t page_bikechoose_open = 0x944b0; // (int why: 0 test, 1 host, 2 join, 3 change, 4 main menu, 5 pit) opens the page of bike and gear
constexpr uint32_t page_bikechoose_close = 0x946f0; // () closes it and keeps class, bike and gear in profile.ini
constexpr uint32_t page_bikeinfo_message = 0x94a10; // (menu, event, value, element) testsetup.mnu idd_bikeinfo: engine, power, gears, weight
constexpr uint32_t page_bikeinfo_open = 0x94f10; // (int which: 0 chosen bike, 1 bike being ridden) page with the data of a bike
constexpr uint32_t page_bikeinfo_close = 0x94fc0; // () closes it
constexpr uint32_t setup_file_delete = 0x96b20; // (name) deletes a setup of this bike and track, and takes it out of the choices of the garage
constexpr uint32_t setup_file_exists = 0x96d90; // (name) true if there is a setup of this name for this bike and track, or in common with : before it
constexpr uint32_t setup_file_save = 0x96ea0; // (name) saves the garage's setup, makes the folders; : common, * temporary (.stt); 0 = done
constexpr uint32_t garage_copyfrom_fill = 0x97290; // (int track) lists the setups of this bike made on another track
constexpr uint32_t garage_setups_add = 0x97520; // (pull-down, folder, layout, text before) adds the setups of one folder that fit the bike
constexpr uint32_t garage_setups_add_all = 0x978c0; // (pull-down) adds common setups, those of this track and the stock ones of the bike
constexpr uint32_t garage_setup_lists_fill = 0x97b50; // () fills all setup lists of the garage: current, dry and wet, qualify and race, compare
constexpr uint32_t setup_files_delete_temp = 0x980c0; // (int common) deletes the temporary setups (.stt) of this bike, 0 of this track, 1 common
constexpr uint32_t garage_general_fill = 0x98220; // (menu) shows fuel, tyres, pressures and brakes of the garage's setup
constexpr uint32_t garage_general2_fill = 0x98c50; // (menu) the same for electric bikes, without fuel
constexpr uint32_t clicks_text = 0x99560; // (out, int n) n and the word click or clicks in the game's language
constexpr uint32_t turns_text = 0x995f0; // (out, int quarters) quarter turns as text such as 1-1/2 turns, in the game's language
constexpr uint32_t garage_suspensions_fill = 0x99710; // (menu) shows springs, clicks, preload and oil of the garage's setup
constexpr uint32_t garage_suspensions2_fill = 0x9a1b0; // (menu) the same for bikes with slow and fast rear compression
constexpr uint32_t garage_drivetrain_fill = 0x9ad00; // (menu) shows sprockets, every gear and its top speed
constexpr uint32_t garage_drivetrain2_fill = 0x9b270; // (menu) shows sprockets and top speed, for bikes with a fixed gearbox
constexpr uint32_t garage_others_fill = 0x9b530; // (menu) shows offset, ride height, swingarm and rod length
constexpr uint32_t garage_others2_fill = 0x9b960; // (menu) the same with the engine mapping, for bikes that have more than one
constexpr uint32_t garage_fill = 0x9be60; // () shows the garage's setup again on all tabs; call it after changing the setup
constexpr uint32_t garage_setup_load = 0x9bee0; // (menu) loads the setup chosen in the garage's list
constexpr uint32_t garage_leave = 0x9c2f0; // (int then: 0 back, 1 bike info, 2 test stand) puts the setup on the bike, keeps the choices, leaves
constexpr uint32_t turns_text_english = 0x9c690; // (out, int quarters) like turns_text, always English, for the setup sheet
constexpr uint32_t setup_sheet_write = 0x9c780; // (setup, name, file path) writes a setup as a page (.html)
constexpr uint32_t page_garage_message = 0x9e020; // (menu, event, value, element) garage.mnu idd_garage: the frame of the garage with tabs and buttons
constexpr uint32_t garage_go_on = 0xa0300; // () does what waited for the question about saving: leave, load, copy, info or test
constexpr uint32_t page_garage_saveconfirm_message = 0xa03e0; // (menu, event, value, element) garage.mnu idd_setup_saveconfirm: save the changes?
constexpr uint32_t page_garage_savedefault_message = 0xa05f0; // (menu, event, value, element) garage.mnu idd_setup_defaultsaveconfirm: same for the stock setup
constexpr uint32_t garage_save_as = 0xa06e0; // (name) saves the garage's setup, or asks first when the name is taken; 1 = asked
constexpr uint32_t garage_save_fill = 0xa07b0; // () lists the setups on the page to save under a name
constexpr uint32_t page_garage_save_message = 0xa0ab0; // (menu, event, value, element) garage.mnu idd_setup_save: save under a name
constexpr uint32_t page_garage_overwrite_message = 0xa0ee0; // (menu, event, value, element) garage.mnu idd_setup_overwrite
constexpr uint32_t page_garage_delete_message = 0xa1000; // (menu, event, value, element) garage.mnu idd_setup_delete
constexpr uint32_t garage_copyfrom_do = 0xa1150; // (menu) takes the setup chosen on the copy page and saves it for this track; 1 = name was taken
constexpr uint32_t page_garage_copyfrom_message = 0xa13e0; // (menu, event, value, element) garage.mnu idd_setup_copyfrom: setups of other tracks
constexpr uint32_t page_garage_notes_message = 0xa1630; // (menu, event, value, element) garage.mnu idd_setup_notes: 500 letters of notes in a setup
constexpr uint32_t page_export_setupover_message = 0xa1780; // (menu, event, value, element) export.mnu idd_setup_export_overwrite
constexpr uint32_t page_export_setup_message = 0xa18a0; // (menu, event, value, element) export.mnu idd_setup_export: setup sheet into the exports folder
constexpr uint32_t garage_shared_save = 0xa1e00; // (menu) keeps the chosen setup that another player shared; 1 = the name was taken
constexpr uint32_t page_garage_shared_message = 0xa1f90; // (menu, event, value, element) garage.mnu idd_setup_shared: setups given by other players
constexpr uint32_t page_garage_general_message = 0xa2110; // (menu, event, value, element) garage.mnu idd_garage_general: fuel, tyres, brakes
constexpr uint32_t page_garage_general2_message = 0xa2fb0; // (menu, event, value, element) garage.mnu idd_garage_general2: the same without fuel
constexpr uint32_t page_garage_susp_message = 0xa3cf0; // (menu, event, value, element) garage.mnu idd_garage_suspensions
constexpr uint32_t page_garage_susp2_message = 0xa48b0; // (menu, event, value, element) garage.mnu idd_garage_suspensions2
constexpr uint32_t line_draw_screen = 0xa5570; // (float x1, y1, x2, y2, width, colour) a line on the screen counted as 1600 x 900; only while menus draw
constexpr uint32_t garage_gears_draw = 0xa5720; // () draws the picture of revs and speed in each gear
constexpr uint32_t page_garage_drivetrain_message = 0xa5d50; // (menu, event, value, element) garage.mnu idd_garage_drivetrain
constexpr uint32_t page_garage_drive2_message = 0xa6050; // (menu, event, value, element) garage.mnu idd_garage_drivetrain2
constexpr uint32_t page_garage_others_message = 0xa6140; // (menu, event, value, element) garage.mnu idd_garage_others: offset, height, lengths
constexpr uint32_t page_garage_others2_message = 0xa62e0; // (menu, event, value, element) garage.mnu idd_garage_others2: the same with engine mapping
constexpr uint32_t page_garage_open = 0xa6640; // () opens the garage: copies the bike's setup and opens its 14 menus
constexpr uint32_t page_garage_update = 0xa6d70; // () each frame: compares the setup with the saved one and sets garage_changed
constexpr uint32_t page_garage_close = 0xa6db0; // () closes all menus of the garage
constexpr uint32_t garage_test_bike_place = 0xa6e60; // (int mode: 0 with rider, 1 without) puts the bike at its stall, held, to measure how far it sinks (likely)
constexpr uint32_t page_garage_test_message = 0xa7150; // (menu, event, value, element) garage.mnu idd_garage_test: test stand with sag and sizes
constexpr uint32_t page_garage_test_open = 0xa7ae0; // () opens the test stand with its own camera at the stall
constexpr uint32_t page_garage_test_close = 0xa7f50; // () closes it
constexpr uint32_t page_gatechoose_message = 0xa7fa0; // (menu, event, value, element) multiclient.mnu idd_gatechoose: picks the gate, kept in gate.ini
constexpr uint32_t page_gatechoose_open = 0xa8720; // () opens the page to pick the gate, with its own camera
constexpr uint32_t page_gatechoose_close = 0xa88c0; // () closes it
constexpr uint32_t page_main_menu_message = 0xa9650; // (menu, event, value, element) main.mnu main_menu: the buttons of the main menu
constexpr uint32_t page_main_exit_message = 0xa9bd0; // (menu, event, value, element) main.mnu exit_confirm: leave the game?
constexpr uint32_t page_main_badpaints_message = 0xa9c60; // (menu, event, value, element) main.mnu idd_corruptedpaints: list of damaged paint files
constexpr uint32_t page_main_open = 0xa9f30; // () opens the main menu, and the list of damaged paints if there are any
constexpr uint32_t page_main_close = 0xaa0a0; // () closes it
constexpr uint32_t page_error_message = 0xaa0e0; // (menu, event, value, element) main.mnu idd_error: shows error_text
constexpr uint32_t page_error_open = 0xaa150; // () opens the page with an error text
constexpr uint32_t page_error_close = 0xaa200; // () closes it
constexpr uint32_t folder_delete_tree = 0xb2b20; // (path) deletes a folder with everything in it
constexpr uint32_t profiles_list_refresh = 0xb2c70; // fills the profile list and the number and suit name of the chosen one
constexpr uint32_t profile_new_dialog = 0xb2e00; // empties the fields and shows the dialog for a new profile
constexpr uint32_t profile_create = 0xb2e50; // makes the folder and profile.ini of a new profile from the dialog's fields
constexpr uint32_t profile_modify = 0xb30b0; // renames the chosen profile's folder and writes name, number and suit name
constexpr uint32_t page_profiles_profiles_message = 0xb3310; // (menu, event, value, element) the profiles page
constexpr uint32_t page_profiles_modify_message = 0xb3810; // (menu, event, value, element) dialog for a new or changed profile
constexpr uint32_t page_profiles_delete_message = 0xb3bd0; // (menu, event, value, element) asks before a profile is deleted
constexpr uint32_t page_profiles_open = 0xb3d90; // reads all profiles (20 at most) and opens the profiles page
constexpr uint32_t page_profiles_update = 0xb41c0; // each frame on the profiles page: Ctrl+C copies the player's id
constexpr uint32_t page_profiles_close = 0xb4220; // takes over language, nickname and profile: loads its settings, controls and graphics
constexpr uint32_t results_table_show = 0xb4730; // (what, table, session) shows the chosen table of the race results
constexpr uint32_t results_table_hide = 0xb4800; // (what, table, session) hides the chosen table of the race results
constexpr uint32_t results_sessions_fill = 0xb4920; // (menu, session, what, chosen) fills the list of sessions of the results page
constexpr uint32_t results_tables_fill = 0xb4c90; // (menu, what, table, session) fills the list of tables: classification, analysis, 
constexpr uint32_t page_multi_results_message = 0xb4fc0; // (menu, event, value, element) results page of a race event
constexpr uint32_t page_multi_entries_message = 0xb5930; // (menu, event) table of the entries
constexpr uint32_t page_multi_classification_message = 0xb5c90; // (menu, event) classification table of a qualify or race
constexpr uint32_t page_multi_practice_message = 0xb67d0; // (menu, event) table of best laps
constexpr uint32_t page_multi_analysis_message = 0xb7170; // (menu, event, value, element) all laps of one rider
constexpr uint32_t page_multi_ideal_lap_message = 0xb7bf0; // (menu, event) tables of ideal laps and best splits
constexpr uint32_t page_multi_penalties_message = 0xb8450; // (menu, event) table of penalties
constexpr uint32_t page_multi_exit_message = 0xb8950; // (menu, event, value, element) asks before leaving the event
constexpr uint32_t page_multi_info_message = 0xb89e0; // (menu, event, value, element) event info with the admin's session buttons
constexpr uint32_t page_multi_pit_message = 0xb9890; // (menu, event, value, element) the pit page of a race event
constexpr uint32_t page_multi_pit_open = 0xbaef0; // opens the pit page of a race event with all its parts
constexpr uint32_t page_multi_pit_close = 0xbb400; // closes the pit page of a race event
constexpr uint32_t rider_slot_nth = 0xbb490; // (n) slot of the n-th used rider, from 0; the last one if n is too big, -1 if none
constexpr uint32_t rider_slot_by_number = 0xbb4d0; // (race number) slot of that rider, -1 if there is none
constexpr uint32_t replay_view_load = 0xbb510; // loads track, bikes and riders of the open replay; 0 done, 1 track differs, 2 bike missing (to call, not to hook)
constexpr uint32_t replay_view_unload = 0xbcbd0; // frees the riders, the track and the replay after watching
constexpr uint32_t replay_clip_save = 0xbcd10; // (name) saves the marked part of the replay as replays\name.rpy
constexpr uint32_t page_replay_overwrite_message = 0xbcdd0; // (menu, event, value, element) asks before a replay file is overwritten
constexpr uint32_t page_replay_save_message = 0xbce80; // (menu, event, value, element) dialog for saving a replay
constexpr uint32_t replay_ground_update = 0xbd370; // gives the drawn ground, dirt, water and plants the state of the replay's moment
constexpr uint32_t ground_live_refresh = 0xbd4a0; // gives the drawn ground, dirt, water and plants the live state again
constexpr uint32_t replay_live_leave = 0xbd590; // (menu) stops following the running session in the replay view
constexpr uint32_t replay_camera_mouse_look = 0xbd620; // 1 if the replay camera is turned with the mouse, so the pointer is hidden (likely)
constexpr uint32_t page_replay_panel_message = 0xbd690; // (menu, event, value, element) the replay panel with its buttons and slider
constexpr uint32_t page_replay_info_message = 0xbf610; // (menu, event, value, element) lap info of the watched rider, jump to lap
constexpr uint32_t page_replay_holeshot_message = 0xc0000; // (menu, event) shows who took the holeshot
constexpr uint32_t page_replay_classification_message = 0xc0320; // (menu, event, value, element) standings in the replay view; a click picks the rider
constexpr uint32_t page_replay_rhythm_message = 0xc19a0; // (menu, event) straight rhythm info in the replay view
constexpr uint32_t page_replay_telemetry_message = 0xc2400; // (menu, event, value, element) speed, gear, throttle and brakes of the watched rider
constexpr uint32_t page_replay_name_message = 0xc28a0; // (menu, event) name of the watched rider
constexpr uint32_t page_replay_intro_message = 0xc2b20; // (menu, event) the replay used as intro; back goes to the main menu
constexpr uint32_t page_replay_dummy_message = 0xc2b70; // (menu, event) empty menu while the panel is hidden; hides the pointer after 2 s
constexpr uint32_t page_replay_mismatch_message = 0xc2d50; // (menu, event, value, element) lists what is missing to watch the replay
constexpr uint32_t page_replay_open = 0xc30f0; // (reason) opens the replay view; 3 = from a running session
constexpr uint32_t page_replay_update = 0xc3b60; // each frame of the replay view: keys, cameras, riders, picture
constexpr uint32_t page_replay_close = 0xca200; // closes the replay view and puts the live state back
constexpr uint32_t page_options_calibration_message = 0xca520; // (menu, event, value, element) controller calibration
constexpr uint32_t pov_direction_text = 0xcac70; // (out, direction 0-3, arrows) N E S W, or Up Right Down Left
constexpr uint32_t control_part_text = 0xcad40; // (binding, part, text, both) adds the name of one key, axis or button to the text
constexpr uint32_t control_binding_text = 0xcb420; // (out, binding) readable name of what a control is bound to
constexpr uint32_t page_options_wait_message = 0xcb4e0; // (menu, event, value, element) dialog that waits for a new input for a control
constexpr uint32_t control_rebind_riding = 0xcb6b0; // (n) starts waiting for a new input for riding control n, 0-27
constexpr uint32_t control_rebind_replay = 0xcb9b0; // (n) starts waiting for a new input for replay control n, 0-14
constexpr uint32_t control_rebind_system = 0xcbbd0; // (n) starts waiting for a new input for system control n, 0-4
constexpr uint32_t control_duplicates_clear = 0xcbd00; // (n) unbinds other riding controls that use the same input as control n
constexpr uint32_t control_settings_show = 0xcbde0; // (menu) dead zone, linearity, smoothing and gain of the chosen control on the page
constexpr uint32_t control_row_riding = 0xcc440; // (menu, n) writes the binding of riding control n into its row
constexpr uint32_t control_row_replay = 0xcc6f0; // (menu, n) writes the binding of replay control n into its row
constexpr uint32_t control_row_system = 0xcc870; // (menu, n) writes the binding of system control n into its row
constexpr uint32_t control_bar_draw = 0xcc950; // (left, top, right, bottom, colour, value, kind) bar; kind 0 from below, 1 above, 2 middle
constexpr uint32_t control_cross_draw = 0xccb20; // (left, top, right, bottom, colour, size, x, y) box with a point at x, y (-1 to 1)
constexpr uint32_t control_state_draw = 0xcccf0; // (menu, element, group, n) colours the element while the control is pressed
constexpr uint32_t page_options_input_message = 0xcce50; // (menu, event, value, element) first controls page
constexpr uint32_t page_options_input2_message = 0xcff70; // (menu, event, value, element) second controls page
constexpr uint32_t page_options_input3_message = 0xd0a20; // (menu, event, value, element) controls of replay and system
constexpr uint32_t page_options_misc_message = 0xd14e0; // (menu, event, value, element) sound, units and other options
constexpr uint32_t page_options_others_message = 0xd2510; // (menu, event, value, element) view and riding aids
constexpr uint32_t options_fullscreen_fields = 0xd44d0; // (menu, mode) colour depth and frequency can only be chosen in full screen
constexpr uint32_t page_options_graphic_message = 0xd4580; // (menu, event, value, element) graphics options
constexpr uint32_t options_screen_changed = 0xd5e10; // 1 if the screen mode chosen on the page differs from the one in use
constexpr uint32_t options_save = 0xd5fa0; // (kept) takes over everything chosen on the options pages and writes profile.ini
constexpr uint32_t options_graphics_try = 0xd7690; // shows the graphics settings chosen on the page without saving them
constexpr uint32_t options_graphics_apply = 0xd7870; // sends the stored graphics options and the screen mode to the engine
constexpr uint32_t page_options_message = 0xd79d0; // (menu, event, value, element) the options page with its tabs
constexpr uint32_t page_options_switch_message = 0xd7de0; // (menu, event, value, element) keep the new screen mode? goes back after 20 s
constexpr uint32_t page_options_confirm_message = 0xd7f40; // (menu, event, value, element) asks before changes are thrown away
constexpr uint32_t page_options_open = 0xd7ff0; // opens the options page with all its parts
constexpr uint32_t control_defaults_set = 0xd8450; // (n, binding) usual smoothing and dead zone for a newly bound riding control
constexpr uint32_t page_options_update = 0xd8550; // each frame on the options page: waits for new inputs, calibration, controllers
constexpr uint32_t page_options_close = 0xd91b0; // closes the options page
constexpr uint32_t page_splash_message = 0xd9240; // (menu, event) start picture; goes to the main menu after 3 s
constexpr uint32_t page_splash_open = 0xd9310; // opens the start picture
constexpr uint32_t page_splash_close = 0xd93d0; // closes the start picture
constexpr uint32_t page_rhythm_laps_message = 0xd93f0; // (menu, event) own laps in straight rhythm
constexpr uint32_t page_rhythm_test_message = 0xd9c20; // (menu, event, value, element) pit page of a straight rhythm test
constexpr uint32_t page_rhythm_results_message = 0xdaa00; // (menu, event, value, element) results page of straight rhythm
constexpr uint32_t page_rhythm_practice_message = 0xdbdc0; // (menu, event) practice classification of straight rhythm
constexpr uint32_t page_rhythm_runs_message = 0xdc580; // (menu, event) table of the runs with both riders
constexpr uint32_t page_rhythm_info_message = 0xdcc20; // (menu, event, value, element) event info of straight rhythm
constexpr uint32_t page_rhythm_pit_message = 0xdd120; // (menu, event, value, element) pit page of a straight rhythm event
constexpr uint32_t page_rhythm_pit_open = 0xde630; // opens the straight rhythm pit page with all its parts
constexpr uint32_t page_rhythm_pit_close = 0xded60; // closes the straight rhythm pit page
constexpr uint32_t testday_table_show = 0xdee20; // (table) shows the chosen results table of a testing day
constexpr uint32_t testday_table_hide = 0xdee70; // (table) hides the chosen results table of a testing day
constexpr uint32_t page_testday_results_message = 0xdeed0; // (menu, event, value, element) results page of a testing day
constexpr uint32_t page_testday_practice_message = 0xdf200; // (menu, event) table of best laps of a testing day
constexpr uint32_t page_testday_analysis_message = 0xdfcd0; // (menu, event, value, element) all laps of one rider on a testing day
constexpr uint32_t page_testday_ideal_lap_message = 0xe07b0; // (menu, event) ideal laps and best splits of a testing day
constexpr uint32_t page_testday_info_message = 0xe1030; // (menu, event, value, element) event info of a testing day
constexpr uint32_t page_testday_pit_message = 0xe1560; // (menu, event, value, element) pit page of a testing day
constexpr uint32_t page_testday_pit_open = 0xe2260; // opens the pit page of a testing day with all its parts
constexpr uint32_t page_testday_pit_close = 0xe25e0; // closes the pit page of a testing day
constexpr uint32_t page_test_pit_message = 0xe2650; // (menu, event, value, element) pit page of a test ride
constexpr uint32_t page_test_info_message = 0xe2e30; // (menu, event, value, element) event info of a test ride, reset track button
constexpr uint32_t records_save = 0xe2fd0; // writes the own best lap to records.ini if it is better than the one there
constexpr uint32_t page_test_exit_message = 0xe3300; // (menu, event, value, element) asks before leaving the test; yes saves the record
constexpr uint32_t page_test_laps_message = 0xe33a0; // (menu, event, value, element) own laps of a test ride
constexpr uint32_t trainer_best_save = 0xe3c00; // (name) saves the shown best lap as trainers\name.trn (to call, not to hook)
constexpr uint32_t page_trainer_overwrite_message = 0xe4000; // (menu, event, value, element) asks before a trainer file is overwritten
constexpr uint32_t page_trainer_save_message = 0xe40b0; // (menu, event, value, element) dialog for saving the best lap as a trainer
constexpr uint32_t trainer_slot_load = 0xe4560; // (out, name) loads a trainer with its bike and gear into a free slot of ten; 1 = failed (to call, not to hook)
constexpr uint32_t page_trainer_add_message = 0xe5540; // (menu, event, value, element) list of the trainers that fit this track (to call, not to hook)
constexpr uint32_t page_trainer_message = 0xe6470; // (menu, event, value, element) the trainer page: on, lead, add, remove
constexpr uint32_t page_test_pit_open = 0xe6b40; // opens the pit page of a test ride with all its parts
constexpr uint32_t page_test_pit_close = 0xe6f20; // closes the pit page of a test ride
constexpr uint32_t home_scene_load = 0xe6fa0; // camera, view, light and sky of the main menu's scene, places from profile.ini
constexpr uint32_t home_scene_draw = 0xe7bf0; // draws the main menu's scene with bike and rider
constexpr uint32_t home_suit_text_stamp = 0xe8180; // (object, number material, name material) number and name onto the suit
constexpr uint32_t home_models_update = 0xe86b0; // (all) loads the chosen bike, rider and gear again: 0 only what changed, 1 everything
constexpr uint32_t home_scene_unload = 0xea640; // frees the main menu's scene and saves its camera places
constexpr uint32_t page_home_message = 0xeac60; // (menu, event, value, element) picture of bike and rider in the menu
constexpr uint32_t page_home_open = 0xead10; // (from) opens the menu's bike and rider scene; 5 = in the pits, on the track
constexpr uint32_t page_home_close = 0xeadc0; // closes the menu's bike and rider scene
constexpr uint32_t page_viewer_message = 0xeade0; // (menu, event, value, element) the viewer for bike and rider
constexpr uint32_t page_viewer_dummy_message = 0xeb030; // (menu, event) empty menu while the viewer's panel is hidden
constexpr uint32_t page_viewer_update = 0xeb0b0; // each frame in the viewer: key R loads all models and paints again
constexpr uint32_t page_viewer_open = 0xeb0e0; // opens the viewer
constexpr uint32_t page_viewer_close = 0xeb1f0; // closes the viewer
constexpr uint32_t page_replays_delete_message = 0xeb220; // (menu, event, value, element) asks before a replay file is deleted
constexpr uint32_t replays_list_fill = 0xeb370; // fills the list of replay files with track, length and date
constexpr uint32_t page_replays_message = 0xeb790; // (menu, event, value, element) the page with the replay files
constexpr uint32_t page_replays_open = 0xebb10; // opens the page with the replay files
constexpr uint32_t page_replays_update = 0xebc20; // view and delete buttons only work while a replay is chosen
constexpr uint32_t page_replays_close = 0xebd10; // closes the page with the replay files
constexpr uint32_t menu_path_parse = 0xec030; // (out count, out numbers, path) turns home/profiles into page numbers
constexpr uint32_t menu_path_go = 0xec130; // (count, numbers, argument) closes the pages no longer in the path, opens the new ones
constexpr uint32_t menu_go = 0xec250; // (path, argument) goes to a menu page
constexpr uint32_t menu_settings_over = 0xec310; // opens the settings on top of the present page
constexpr uint32_t menu_replace = 0xec430; // (path, argument) replaces the last page
constexpr uint32_t menu_back = 0xec560; // goes back one page; from the very first page the game ends
constexpr uint32_t menu_root_start = 0xec7a0; // (root, path, argument) starts a new root, e.g. race
constexpr uint32_t menu_root_restart = 0xec9e0; // (path, argument) starts the present root again with this page
constexpr uint32_t menu_close_all = 0xecb00; // closes all pages
constexpr uint32_t menu_music_wanted = 0xecb90; // what the open pages want: 1 music on, 0 as it is, -1 off
constexpr uint32_t profile_load = 0xecc20; // reads all settings of the present profile from profile.ini
constexpr uint32_t controller_profile_apply = 0xeea80; // puts the preferred controller's profile onto the riding controls (likely)
constexpr uint32_t profile_first = 0xeeb80; // (out name) folder name of the first profile; 1 if there is none
constexpr uint32_t game_start = 0xef130; // the game's own start: folders, settings, content lists, first page
constexpr uint32_t game_tick = 0xf11f0; // (ms) one step of the game: clock, open page, hot keys, music
constexpr uint32_t game_stop = 0xf16f0; // the game's own end: saves the last profile, closes pages, frees the lists
constexpr uint32_t menu_event_send = 0xf18e0; // (kind) 1 hands the keys to the menus, otherwise passes an event to its page function
constexpr uint32_t menu_window_close = 0xf1a50; // (menu) closes a menu and frees its place in the table; 1 if it is not there
constexpr uint32_t telemetry_send = 0xf1ac0; // fills the official telemetry of the own bike and gives it to the plugins
constexpr uint32_t page_test_pause_message = 0xf1fc0; // (menu, event, value, element) the pause panel of a test ride
constexpr uint32_t trainer_place = 0xf2340; // (trainer, state) puts a trainer's bike there; see-through when near, hidden when very near
constexpr uint32_t damping_graph_draw = 0xf2420; // (bike, rear, top) draws the damping curve of the fork or shock
constexpr uint32_t page_track_hud_message = 0xf31f0; // (menu, event) the ride itself offline: event 5 moves and draws everything
constexpr uint32_t page_track_update = 0xf5fc0; // each frame of a test ride: keys, leaving the track, trainer
constexpr uint32_t page_track_open = 0xf6640; // begins a test ride: camera, view, controls, HUD
constexpr uint32_t page_track_close = 0xf6fc0; // ends a test ride
constexpr uint32_t page_multi_pause_message = 0xf70b0; // (menu, event, value, element) the pause panel in an online event
constexpr uint32_t page_multi_chat_log_message = 0xf7480; // (menu, event) shows the last 20 chat lines
constexpr uint32_t colour_white_to_red = 0xf75e0; // (value) see-through colour from white over yellow to red for 30 to 330
constexpr uint32_t page_multi_hud_message = 0xf7740; // (menu, event, value, element) the ride itself online: event 5 draws everything
constexpr uint32_t page_multi_track_update = 0xfb970; // each frame of an online ride: keys, leaving the track
constexpr uint32_t page_multi_track_open = 0xfbed0; // begins an online ride: camera, view, controls, HUD
constexpr uint32_t page_multi_track_close = 0xfce80; // ends an online ride
constexpr uint32_t host_session_next = 0xfcfc0; // (race, session, out next) next session that has a length; 8 and result 1 = none left
constexpr uint32_t host_checkpoints_clear = 0xfd0d0; // (entry state) forgets which checkpoints were passed this lap
constexpr uint32_t host_gate_order_get = 0xfd120; // (session, out order[50], out count, out gates[50]) order of gate choice, rider at each gate
constexpr uint32_t host_start_lights = 0xfd1f0; // (out) start lights now, 0 to 5, host copy
constexpr uint32_t host_track_access = 0xfd2e0; // (out) whether riders may go out: 0 no, 1, 2 open; host copy (likely)
constexpr uint32_t host_lap_check = 0xfd3f0; // (session, race, entry state, result, ms, 4 outs) finish line and cutting; 1 = lap done
constexpr uint32_t host_lap_add = 0xfd7b0; // (race, number, session, lap time, clock, flags) adds a lap to a rider's results
constexpr uint32_t rider_status = 0xfdb30; // sets the status of a rider
constexpr uint32_t host_rhythm_status_set = 0xfdc10; // (race, number, status, reason) status of a rider in the present run
constexpr uint32_t penalty_add = 0xfdd20; // adds a time penalty
constexpr uint32_t host_penalty_sum = 0xfded0; // (number, session, out seconds) sum of time penalties; 1 if there are none
constexpr uint32_t host_entry_add = 0xfe050; // (out number, names.., wanted number, ..) adds an entry; 1 full, 2 closed, 3 no stall, 4 no number
constexpr uint32_t host_entry_unused = 0xfe420; // (race, index) 1 if the entry has no laps anywhere and may be removed
constexpr uint32_t host_entries_clean = 0xfe5b0; // (race) removes entries that have left and have no laps
constexpr uint32_t host_entry_leave = 0xfe680; // (number) marks an entry as gone, removes it if it has no laps
constexpr uint32_t host_entry_return = 0xfe770; // (number) makes an entry active again with a free pit stall; 3 = none free
constexpr uint32_t host_entry_add_listed = 0xfe820; // (number, names..) adds an entry whose number is on the list given in advance
constexpr uint32_t host_disqualify = 0xfeaa0; // (number) disqualifies a rider
constexpr uint32_t host_testing_begin = 0xfeaf0; // (race, clock) begins the testing session
constexpr uint32_t host_testing_tick = 0xfeb70; // (ms, session) one step of testing: splits, laps, cutting
constexpr uint32_t host_position = 0xff210; // (number, session, out) place in the classification from 0, -1 if none
constexpr uint32_t host_best_lap_position = 0xff290; // (number, session, out) place by fastest lap from 0, in qualify and races (likely)
constexpr uint32_t host_gate_order_given = 0xff320; // (race, session block, count, numbers) order of gate choice from the list given in advance
constexpr uint32_t host_gate_order_make = 0xff470; // (race, session) works out the order of gate choice and first gates
constexpr uint32_t host_race_begin = 0xffc20; // (race, session, minutes, laps, clock) begins a qualify or race
constexpr uint32_t host_practice_begin = 0xffee0; // (race, session, minutes, clock) begins a practice, timed qualify or warm-up
constexpr uint32_t host_sessions_clear = 0x100060; // (race, session) throws away the results of all sessions after this one
constexpr uint32_t host_session_begin = 0x100110; // (session, clock) begins session 1-7; 1 if it has no length
constexpr uint32_t host_race_tick = 0x100330; // (ms, session, clock) one step of a qualify or race, from the start procedure on
constexpr uint32_t host_practice_tick = 0x101560; // (ms, session, clock) one step of a practice, timed qualify or warm-up
constexpr uint32_t host_testing_wait = 0x101c60; // (race, clock) the waiting session before testing
constexpr uint32_t host_testing_setup = 0x101d20; // (name, start kind, clock) sets up a testing event
constexpr uint32_t session_start = 0x101e10; // (n) starts session n: restart or skip
constexpr uint32_t host_race_wait = 0x102140; // (race, ms, clock) the waiting session before a race event
constexpr uint32_t host_race_setup = 0x102210; // (name, qualify kind, lengths.., after winner s, start kind, clock, list) sets up a race event
constexpr uint32_t host_rhythm_wait = 0x1023f0; // (race, 0, clock) the waiting session of straight rhythm
constexpr uint32_t host_rhythm_setup = 0x1024a0; // (name, format, .., clock) sets up a straight rhythm event
constexpr uint32_t host_event_over = 0x102590; // 1 if the last session is complete and no other follows
constexpr uint32_t host_track_load = 0x1026f0; // (.., name, length, file) lines, stalls, gates and checkpoints of the track into the race data
constexpr uint32_t host_rhythm_run_begin = 0x102ff0; // (race, session, 0, run, number 1, number 2, clock) begins a run of two riders
constexpr uint32_t host_rhythm_session_begin = 0x103140; // (race, session, clock) begins a straight rhythm session
constexpr uint32_t host_rhythm_run_tick = 0x103290; // (race, ms, session, clock) one step of the present run
constexpr uint32_t host_rhythm_tick = 0x104460; // (race, ms, session, clock) one step of straight rhythm; picks the next two riders
constexpr uint32_t host_reset_if_empty = 0x104b50; // (race, clock) back to the waiting session when all riders have left
constexpr uint32_t race_tick = 0x104bf0; // (int ms, clock) one tick of the session
constexpr uint32_t host_lap_get = 0x104fa0; // (number, session, lap, out 5 values, out best flags) one lap of a rider
constexpr uint32_t host_session_exists = 0x1050f0; // (session) whether that session was begun
constexpr uint32_t host_last_lap = 0x105140; // (number, session, out 5 values) last lap of a rider
constexpr uint32_t host_best_lap = 0x105210; // (number, session, out 5 values, out lap number) best lap of a rider
constexpr uint32_t host_session_state = 0x105310; // (out {session, state}) session now and its state, race events only
constexpr uint32_t host_session_clock = 0x105390; // (out ms) time left, or time run where there is no end
constexpr uint32_t host_best_gap = 0x105550; // (number, session, .., out seconds) best lap behind the best of the first
constexpr uint32_t host_session_elapsed = 0x105760; // (session, out ms) time a session has run
constexpr uint32_t host_session_length = 0x1058b0; // (session, out minutes, out laps) planned length of a session
constexpr uint32_t host_race_time_at = 0x105970; // (number, session, lap, out seconds) race time at that lap with penalties
constexpr uint32_t host_race_gap = 0x105c00; // (number, session, .., out seconds, out laps) gap to the leader
constexpr uint32_t host_race_time = 0x106870; // (number, session, out seconds, out laps) race time with penalties, laps done
constexpr uint32_t host_finished = 0x106980; // (number, session, out) whether the rider has finished
constexpr uint32_t host_contact_add = 0x106a10; // (session, clock, number 1, number 2, strength) notes a contact between two riders
constexpr uint32_t host_rhythm_lap_get = 0x106b00; // (number, session, run, out 5 values, out best flags) a rider's time in a run
constexpr uint32_t race_stalls_set = 0x106c70; // (count, {long, side, angle} each) pit stalls of the shown race data
constexpr uint32_t race_gate_places_set = 0x106d30; // (count, {long, side, angle} each, board) gate places and 30-second board
constexpr uint32_t race_lines_set = 0x106e80; // (finish, splits, holeshot) timing lines of the shown race data
constexpr uint32_t start_gate = 0x106f50; // () where the gate is: 1 up, 0 down
constexpr uint32_t race_start_board = 0x107070; // (out) 30-second board: 0 none, 1 first, 2 last ten seconds
constexpr uint32_t race_start_lights = 0x107110; // (out) start lights now, 0 to 5
constexpr uint32_t race_track_access = 0x107200; // (out) whether riders may go out: 0 no, 1, 2 open (likely)
constexpr uint32_t race_own_gate = 0x107310; // (number, out float[3]) place of the rider's start gate: along, side, angle; 1 if none
constexpr uint32_t race_entry_add = 0x107410; // (number, name, bike, short bike, category, inactive) adds a rider to the shown race, or sets the flag
constexpr uint32_t race_entry_leave = 0x107550; // (number) marks a rider of the shown race as no longer active and off the track
constexpr uint32_t race_rider_status_set = 0x1075d0; // (number, session, status, reason) status in the shown results; 1 if not found
constexpr uint32_t race_penalty_put = 0x107670; // (number, session, offence, lap, start, type, seconds) into the shown results; room for 20, unchecked
constexpr uint32_t race_penalties_sum = 0x107750; // (number, session, out s) sum of the time penalties, races only; 1 if not found
constexpr uint32_t race_shown_tick = 0x1078d0; // (clock ms) moves the shown race on: clocks, start, order, flags
constexpr uint32_t race_gates_set = 0x107c80; // (session, order[50], count, numbers[50]) order of gate choice and who has which gate
constexpr uint32_t race_session_begin = 0x107d40; // (data) shown race: empties this and later sessions, begins the new one
constexpr uint32_t race_session_state_set = 0x107fe0; // (data) shown race: session now, its state, target and start clock
constexpr uint32_t race_clock = 0x108110; // (out ms) session clock as shown: time left, or time gone once it ran out or a race is over
constexpr uint32_t race_session_exists = 0x1082e0; // (session) 1 if the shown race has this session
constexpr uint32_t race_session_running = 0x108330; // (session) 1 while it is not over yet, so results are provisional
constexpr uint32_t race_lap_last = 0x1083d0; // (number, session, out lap[5]) last lap: flags, split 1, split 2, time, clock at its end
constexpr uint32_t race_lap_best = 0x1084a0; // (number, session, out lap[5], out lap number) best lap, all 0 if there is none
constexpr uint32_t race_total_time = 0x1085a0; // (number, session, out s, out laps) race time at the last lap, penalties included
constexpr uint32_t race_time_at_lap = 0x1086b0; // (number, session, lap, out s) race time at the end of that lap, penalties included
constexpr uint32_t race_gap_best_lap = 0x108930; // (number, session, _, out s) own best lap minus that of the first; 1 for the first
constexpr uint32_t race_gap = 0x108b60; // (number, session, who, out s, out laps) gap to the first (who 0) or who places away (-1 = ahead)
constexpr uint32_t race_lap_begun = 0x1097c0; // (number, session, kind, clock, value) shown race: a rider crossed the line and begins a lap (likely)
constexpr uint32_t race_lap_add = 0x1098d0; // (number, session, time s, clock s, splits[2], flags) adds a lap to the shown race, finds bests, sorts
constexpr uint32_t race_holeshot_set = 0x109cb0; // (number, session, time s) holeshot time of a rider in the shown race
constexpr uint32_t race_own_stall = 0x109d60; // (number, out float[3]) place of the rider's pit stall: along, side, angle; 1 if none
constexpr uint32_t race_session_elapsed = 0x109de0; // (session, out ms) time a session has run
constexpr uint32_t race_laps_done = 0x109f30; // (number, session, out laps) laps a rider has done; 1 if not found
constexpr uint32_t race_session_length = 0x109fc0; // (session, out minutes, out laps) planned length; laps only for qualify and races; 1 if none
constexpr uint32_t race_lap_get = 0x10a080; // (number, session, lap from 0, out lap[5], out best[4]) any lap, and what of it is the rider's best
constexpr uint32_t race_position = 0x10a1d0; // (number, session, out place) place in the classification from 0; 1 and -1 if not found
constexpr uint32_t race_holeshot_get = 0x10a250; // (session, out number, out ms as float) who took the holeshot, and its time
constexpr uint32_t race_weather_set = 0x10a310; // (session, conditions, air temperature, two wind values) weather of a session of the shown race
constexpr uint32_t race_in_gate = 0x10a380; // (number) does this rider stand right in the gate now, shown race; 0 = yes (likely)
constexpr uint32_t race_rider_finished = 0x10a410; // (number, session, out finished) finished is 1 if the rider is home; returns 1 if not found
constexpr uint32_t rhythm_session_set = 0x10a4a0; // (data) straight rhythm: begins a session: state, clocks, order
constexpr uint32_t rhythm_heat_set = 0x10a500; // (data) straight rhythm: puts a heat of two riders in the list and makes it the one now
constexpr uint32_t rhythm_lap_add = 0x10a660; // (number, session, heat, time s, clock, splits[2], flags) straight rhythm: a run; bests, order
constexpr uint32_t rhythm_split_set = 0x10a990; // (number, session, heat, split, value) straight rhythm: a split time of a rider in a heat
constexpr uint32_t rhythm_heat_now = 0x10aa40; // (out int[9]) session, _, heat, number 1, number 2, state, target, _, start; 1 if none
constexpr uint32_t rhythm_clock = 0x10aad0; // (out ms) straight rhythm clock as shown; 1 if there is none
constexpr uint32_t rhythm_heat_start = 0x10ab90; // (out s) clock when the running heat began, 0 before it runs; 1 if none
constexpr uint32_t rhythm_lap_get = 0x10ac20; // (number, session, heat, out lap[5], out best[4]) run of a rider in a heat, and what is a best
constexpr uint32_t rhythm_lap_ideal = 0x10ad90; // (number, _, out lap[5]) straight rhythm session 1: a run made of the rider's best parts
constexpr uint32_t rhythm_gap_best_lap = 0x10af00; // (session, number, _, out s) own best run minus that of the first; 1 for the first
constexpr uint32_t rhythm_rider_status_set = 0x10b190; // (number, session, heat, status, reason) status of a rider in a heat
constexpr uint32_t rhythm_weather_set = 0x10b210; // (session, conditions, air temperature, two wind values) weather of a straight rhythm session
constexpr uint32_t line_point_distance = 0x10b260; // (point, line start, line end, out m) distance with sign of a point from a line, seen from above
constexpr uint32_t area_contains_point = 0x10b300; // (4, corners xyz[4], point) 1 if the point is inside the four corners, seen from above
constexpr uint32_t centreline_gap = 0x10b380; // (track, out m, a, b) a minus b along the centreline, the shorter way round
constexpr uint32_t timing_line_place = 0x10b420; // (race, line) works out the left and right end point of a line from long, left and right
constexpr uint32_t racedb_session = 0x10b530; // (race, session) pointer to that session's block, 0 if none; race 0x50fec0 shown, 0x4cfe50 host
constexpr uint32_t race_flags_update = 0x10b570; // (race) works out the yellow and blue flag bits of every entry
constexpr uint32_t race_flags_get = 0x10b8d0; // (race, number, out flag, out line) flag 4 blue, 2 trouble ahead, 1 just passed; line 0x10 0x20 0x40
constexpr uint32_t race_lap_ideal = 0x10bdc0; // (race, number, session, out lap[5]) lap made of the rider's best parts, 0 if one is missing
constexpr uint32_t race_sort_best_lap = 0x10bf10; // (out numbers[50], race, session block) race numbers in order of the best lap
constexpr uint32_t race_split_best = 0x10c0c0; // (race, number, session, part 0-2, out s) best time of one part of the lap
constexpr uint32_t race_sort_ideal = 0x10c1d0; // (out numbers[50], out numbers[3][50], race, session) order by ideal lap, and by the best of each part
constexpr uint32_t track_box_place = 0x10c490; // (race, place) works out the corners and direction of a stall or gate from along, side, angle
constexpr uint32_t timing_line_crossed = 0x10c6e0; // (rider, line, out way, out fraction) 1 if a line was crossed in this step, which way and when
constexpr uint32_t rider_in_box = 0x10c910; // (rider, place, strict) 0 = in the gate or stall; strict 1 also within 10 degrees, 2 also standing
constexpr uint32_t race_rider_in_gate = 0x10c9f0; // (race, number, strict) 0 = the rider is right in the own gate
constexpr uint32_t racedb_session_free = 0x10caf0; // (race, session block) frees the lap lists and empties the session
constexpr uint32_t race_split_put = 0x10cb70; // (race, number, session, split, time s) writes a split into the lap being ridden
constexpr uint32_t race_sort_timed = 0x10ccb0; // (race, session) order of a timed session: by best lap, and by ideal lap
constexpr uint32_t race_laps_at_clock = 0x10cd40; // (race, block, index, session, number, out s) laps done by now with penalties counted, and the time (likely)
constexpr uint32_t race_split_time = 0x10d180; // (race, block, session, number, index, lap, _, split, out s) race time at a split; 1 if not there (likely)
constexpr uint32_t race_splits_at_clock = 0x10d6c0; // (race, block, session, number, index, lap, _, out s) splits of a lap passed by now, and the time (likely)
constexpr uint32_t race_first_crossing_time = 0x10dbd0; // (race, block, session, number, index) race time at the first crossing of the line, with penalties (likely)
constexpr uint32_t race_order_by_gate = 0x10dde0; // (race, block, place 1, place 2, index 1, index 2) swaps two places if the gate order says so
constexpr uint32_t race_sort_race = 0x10ded0; // (race, session) works out the classification of a race
constexpr uint32_t race_holeshot_find = 0x10e7e0; // (race, session) finds who has the shortest holeshot time
constexpr uint32_t racedb_result_remove = 0x10e900; // (race, index, session) takes one rider out of the results of a session
constexpr uint32_t racedb_entry_remove = 0x10e9e0; // (race, index) takes an entry and all its results out, sorts again
constexpr uint32_t racedb_free = 0x10ec00; // (race) frees all lists and empties the whole race database
constexpr uint32_t rhythm_sort = 0x10eda0; // (out numbers[50], race, rhythm session) race numbers in order of the best run
constexpr uint32_t page_host_racesetup_enable = 0x10f030; // (menu) switches the session fields on and off by the chosen race format
constexpr uint32_t page_hostsetup_host_racesetup_message = 0x10f220; // (menu, event, value, element) hostsetup.mnu idd_host_racesetup
constexpr uint32_t page_hostsetup_race_setup_message = 0x1112c0; // (menu, event, value, element) hostsetup.mnu idd_race_setup: track, category, bike
constexpr uint32_t page_multi_racesetup_open = 0x112640; // (kind) opens the race set-up page, choices from profile.ini
constexpr uint32_t page_multi_racesetup_close = 0x1133f0; // () writes the choices of the race set-up page to profile.ini
constexpr uint32_t replay_skids_show_all = 0x1139d0; // () puts all 4000 skid marks of the replay on the track
constexpr uint32_t replay_skids_show_changed = 0x113c20; // () puts the skid marks on the track that changed in this step of the replay
constexpr uint32_t replay_skid_write = 0x113eb0; // (index, mark) records one skid mark in the own replay
constexpr uint32_t replay_skid_list_write = 0x114010; // () records the short list of marks still being made (chunk 19)
constexpr uint32_t replay_skid_list_show = 0x114150; // () shows the short list of marks of the replay (chunk 19)
constexpr uint32_t replay_step_commit = 0x1142c0; // () ends one step of the own recording and notes who came and who left
constexpr uint32_t replay_rider_read = 0x114350; // (index, out state 0x760, ...) full state of a rider at the play position
constexpr uint32_t replay_rider_write = 0x114b00; // (index, state) records the state of bike and rider in the own replay
constexpr uint32_t replay_rider_add = 0x115290; // (out index, name, bike, 17 paint and gear names, number, ...) new rider in the replay; 1 if full (50)
constexpr uint32_t replay_holeshot_write = 0x1155a0; // (number, time) records who took the holeshot
constexpr uint32_t replay_start = 0x1155e0; // (size, box min, box max, track, layout, ...) begins the own recording with all its chunks
constexpr uint32_t replay_load_chosen = 0x117150; // () loads the replay whose name is at 0xe53e00, header to 0xe4b540; 1 if it fails
constexpr uint32_t replay_header_read = 0x1176d0; // (file, out header 0x8888) only the header of a replay file, old format too; 1 if it fails
constexpr uint32_t replay_rider_names = 0x117ce0; // (index 0-49, out names) number, name, bike and gear of a rider in the replay; 1 if none
constexpr uint32_t replay_mark_session = 0x1180f0; // (session) marker in the own replay: a session begins
constexpr uint32_t replay_mark_lap = 0x118160; // (out marker, session, rider) marker in the own replay: a lap begins
constexpr uint32_t replay_mark_heat = 0x1181a0; // (session, heat, numbers[2]) marker in the own replay: a straight rhythm heat
constexpr uint32_t send_fog_set = 0x118220; // (4 floats) sends the engine message fog_set
constexpr uint32_t send_view_set_area = 0x118280; // (view, 6 floats) sends the engine message view_set_area
constexpr uint32_t send_sprite_draw = 0x118330; // (sprite, 4 floats) sends the engine message sprite_draw
constexpr uint32_t send_rect_draw = 0x1183a0; // (left, top, right, bottom, colour) sends the engine message rect_draw
constexpr uint32_t name_tags_new = 0x118410; // (_, _, 4 floats) makes the set of name tags above the riders, font misc/helpers/name3d.fnt
constexpr uint32_t send_forcefeedback_settings_set = 0x1184a0; // (2 ints, 3 floats) sends the engine message forcefeedback_settings_set
constexpr uint32_t send_rumble_play = 0x118500; // (device, 4 floats) sends the engine message rumble_play
constexpr uint32_t send_control_smoothing_set = 0x118570; // (2 ints, 2 floats) sends the engine message control_smoothing_set
constexpr uint32_t send_sound_position = 0x1185b0; // (source, x, y, z) sends the engine message sound_position
constexpr uint32_t send_sound_velocity = 0x118600; // (source, x, y, z) sends the engine message sound_velocity
constexpr uint32_t send_listener_orientation = 0x118650; // (6 floats) sends the engine message listener_orientation
constexpr uint32_t send_centreline_locate = 0x1186f0; // (track, 3 floats, 2 outs) sends the engine message centreline_locate
constexpr uint32_t send_bike_place = 0x118760; // (bike, 4 floats) sends the engine message bike_place: puts a bike back on the track
constexpr uint32_t send_bike_spawn = 0x1187d0; // (bike, 4 floats) sends the engine message bike_spawn: puts a bike at its start place
constexpr uint32_t page_testsetup_track_info_message = 0x118840; // (menu, event, value, element) testsetup.mnu idd_track_info
constexpr uint32_t page_track_info_fill = 0x1188c0; // (menu, track, layout) writes author, place, length, height, pits and map of a track into a page
constexpr uint32_t page_track_picture_show = 0x118cc0; // (menu, index in the track list) shows the picture of a track
constexpr uint32_t page_testsetup_track_image_message = 0x118dc0; // (menu, event, value, element) testsetup.mnu idd_track_image
constexpr uint32_t page_temperature_show = 0x118f00; // (menu, degrees C) writes the temperature, in F for US units
constexpr uint32_t page_wind_speed_show = 0x118fb0; // (menu, m/s) writes the wind speed in km/h or mph
constexpr uint32_t page_weather_enable = 0x119060; // (menu, realistic) weather fields can be changed only without realistic weather
constexpr uint32_t page_testsetup_testing_set_message = 0x119160; // (menu, event, value, element) testsetup.mnu idd_testing_set
constexpr uint32_t page_testsetup_testing_setup_message = 0x1198f0; // (menu, event, value, element) testsetup.mnu idd_testing_setup
constexpr uint32_t page_testing_setup_open = 0x11a500; // () opens the testing page, choices from profile.ini
constexpr uint32_t page_testing_setup_close = 0x11aa10; // () writes the choices of the testing page to profile.ini
constexpr uint32_t camera_target_new = 0x11acc0; // makes something cameras can follow, with on-board and helmet cameras from files. Message 395
constexpr uint32_t camera_target_update = 0x11b060; // moves a camera target: place, chassis, steering, helmet, speed, track distance. Message 399
constexpr uint32_t camera_line_build = 0x11b130; // (line, count, points, closed) smooth line through the points of the track, for the track cameras
constexpr uint32_t camera_track_load = 0x11b3a0; // loads the track side cameras. Message 393
constexpr uint32_t camera_track_unload = 0x11b830; // removes the track side cameras. Message 400
constexpr uint32_t camera_track_aim = 0x11b8c0; // (out distance squared, out matrix, position, set, camera) a track camera turned to a position
constexpr uint32_t camera_track_fixed = 0x11bf10; // (out camera, track camera) a track camera at its own place with its own angles
constexpr uint32_t camera_compute = 0x11bfe0; // computes matrix, field of view and speed of one camera for one target; 0 = automatic track side camera. Message 394
constexpr uint32_t camera_onboard_load = 0x11d010; // loads a file of on-board cameras as template. Message 401
constexpr uint32_t camera_helmet_load = 0x11d1e0; // loads a file of helmet cameras as template. Message 402
constexpr uint32_t camera_target_new_from = 0x11d350; // makes a camera target from templates. Message 403
constexpr uint32_t report_item_add = 0x11df00; // (report) pointer to a new empty item (0x74 bytes) at the end of a report
constexpr uint32_t report_text = 0x11df80; // (report, size, align, format, ...) Adds a line of text, printf style. Message 50
constexpr uint32_t report_break = 0x11e010; // (report) Adds a line break. Message 51
constexpr uint32_t report_table = 0x11e060; // (out, report, columns, widths, aligns, a, b, c) Adds a table. Message 52
constexpr uint32_t report_cell = 0x11e290; // (report, table, row, column, style, text) Fills one cell. Message 53
constexpr uint32_t report_new = 0x11e560; // (out, file, title) Begins a report page (10 slots); 55 writes it as an HTML file. Message 49
constexpr uint32_t report_write = 0x11e660; // (report) Writes the page to its HTML file and frees it. Message 55
constexpr uint32_t video_sound_read = 0x11ed50; // (out samples, bytes, video) next sound of a film, 16 bit; bytes given, -1 if no such film
constexpr uint32_t video_file_start = 0x11f090; // (video) reads the headers of a film and starts its decoders
constexpr uint32_t video_file_end = 0x11fbb0; // (video) frees the decoders of a film
constexpr uint32_t video_open = 0x11fd10; // Opens an Ogg file with Theora picture and/or Vorbis sound. Message 699
constexpr uint32_t video_play = 0x11fe30; // Plays it. Message 700
constexpr uint32_t video_pause = 0x11fe70; // Pauses it. Not used by the game. Message 701
constexpr uint32_t video_volume = 0x11feb0; // Volume of its sound. Message 702
constexpr uint32_t video_is_playing = 0x11ff10; // Tells whether it still plays. Message 703
constexpr uint32_t video_close = 0x11ff60; // Closes it. Message 704
constexpr uint32_t videos_update = 0x11ffc0; // (ms) moves all films on: next picture, start again when looping
constexpr uint32_t video_colour_tables = 0x1202d0; // () makes the tables that turn film colours into RGB
constexpr uint32_t window_event_to_game = 0x120450; // (menu, event, value, text) keeps a menu event for message 246 and tells the game
constexpr uint32_t menu_keys_ask = 0x1204a0; // (out 4 ints) asks the game for the menu keys, answered with message 247 (likely)
constexpr uint32_t physics_sample_to_game = 0x120510; // (4 values) called every 10 ms of a bike's time, passes its data to the game
constexpr uint32_t particle_system_new = 0x128f80; // + makes a particle system from a definition (max number, life, size, colour and transparency keys). Message 377
constexpr uint32_t particle_system_delete = 0x1290e0; // + removes a particle system. Message 378
constexpr uint32_t particle_emitter_new = 0x129130; // + adds an emitter to a particle system. Message 379
constexpr uint32_t particle_emitter_delete = 0x129190; // + removes an emitter. Message 380
constexpr uint32_t particle_emitter_place = 0x1291d0; // + places an emitter and points it; no position = stop. Message 381
constexpr uint32_t particle_emitter_strength = 0x129300; // + sets two numbers of an emitter, the second limited to 1 (probably rate and strength). Message 382
constexpr uint32_t particle_emitter_velocity = 0x129380; // + gives the emitter a speed that new particles inherit. Message 383
constexpr uint32_t particle_read = 0x129480; // + lists the living particles of a system: position, size, colour, frame. Message 384
constexpr uint32_t particle_add = 0x1298a0; // (system, position, velocity, strength) new particle, takes the oldest place if all are used
constexpr uint32_t particle_system_update = 0x1299c0; // (system, s) emits, moves and fades the particles of one system
constexpr uint32_t particles_update = 0x12a180; // (ms) moves all particle systems on
constexpr uint32_t plugin_pictures_free = 0x12a3c0; // (plugin) frees the sprites and fonts of one plugin
constexpr uint32_t plugins_unload = 0x12b4b0; // () ends every plugin, frees what it had and its DLL
constexpr uint32_t plugin_text_draw = 0x12b570; // (font, x, y, size, colour, text, align) align 0 left, 1 middle, 2 right
constexpr uint32_t replay_step_find = 0x12c100; // + (replay, ms) place in the ring buffer of the step at that time, -1 if none
constexpr uint32_t replay_step_apply = 0x12c1a0; // + (replay, back, skip, _) unpacks the step at the play position into the state; skip only moves on
constexpr uint32_t replay_seek = 0x12c8f0; // + (replay, ms, out rest ms) brings the play position to a time, forwards or back, in steps of 30 ms
constexpr uint32_t screen_rain_plane = 0x130ba0; // (rain) works out the plane of the glass the drops run on, and its inverse
constexpr uint32_t screen_rain_load = 0x130e00; // + loads a glass surface (WSS file) with wipers for rain drops; never used by the game. Message 387
constexpr uint32_t screen_rain_update = 0x131470; // + moves the rain glass: matrix, speed and air values. Message 388
constexpr uint32_t screen_rain_draw = 0x131510; // + places the living drops in the world for drawing. Message 390
constexpr uint32_t screen_rain_hide = 0x131690; // + draws no drops. Message 391
constexpr uint32_t screen_rain_clear = 0x1316d0; // + removes all drops. Message 389
constexpr uint32_t screen_rain_drop_free = 0x131730; // + (rain) index of a free drop, or of the oldest of the 2000
constexpr uint32_t screen_rain_step = 0x131780; // + (rain, s) new drops, ageing, wiping
constexpr uint32_t screen_rain_delete = 0x1320f0; // + removes the rain glass. Message 392
constexpr uint32_t window_proc = 0x132190; // + (window, message, wparam, lparam) the window procedure of the game
constexpr uint32_t window_close = 0x1322e0; // + () destroys the game's window
constexpr uint32_t window_open = 0x132320; // + (width, height, mode, out width, out height, monitor box) makes the game's window; mode 0 = in a window
constexpr uint32_t screenshot_save = 0x132750; // () writes the picture as the next free screenNNN.tga or .jpg
constexpr uint32_t server_window_proc = 0x132e90; // (window, message, wparam, lparam) window procedure of the dedicated server
constexpr uint32_t server_window_open = 0x133090; // () makes the window of the dedicated server
constexpr uint32_t documents_folder_make = 0x1333b0; // (name) the game's folder in Documents, path at 0x565ee0; only with core.ini compatibility
constexpr uint32_t console_open = 0x133490; // () opens a console window for printed text
constexpr uint32_t options_read = 0x133610; // () reads the options of the command line: -vr, -set, -mod, -log and others
constexpr uint32_t engine_start = 0x133e50; // () reads core.ini and starts all parts of the engine; 1 if it fails
constexpr uint32_t sound_open = 0x134620; // Opens the sound device. Message 670
constexpr uint32_t corner_text_draw = 0x134680; // (text, widest text or 0, corner) text on a box; corner bit 0 right, bit 1 bottom
constexpr uint32_t overlays_draw = 0x134780; // (ms) frames per second, version and draw statistics
constexpr uint32_t game_frame = 0x135ca0; // (float dt) one turn of the main loop
constexpr uint32_t engine_stop = 0x135e20; // () ends the game: plugins, sound, input, window, files
constexpr uint32_t vr_head_pose = 0x136000; // Head pose from the VR headset; returns 1 without one. Message 736
constexpr uint32_t date_parts = 0x136040; // (time, year, month, day) splits a time into day, month and year. Message 33
constexpr uint32_t time_parts = 0x1360a0; // (time, hour, minute, second) splits a time into hour, minute and second. Message 34
constexpr uint32_t options_split = 0x1360f0; // (command line) cuts it into at most 128 options
constexpr uint32_t program_main = 0x1366e0; // (instance, previous, command line, show) start, main loop with frame limit, end
constexpr uint32_t csv_text_next = 0x136af0; // (line, out text) next field up to a comma, with or without quotes; gives the rest of the line
constexpr uint32_t ogg_stream_clear = 0x136fe0; // (stream) libogg: frees a stream
constexpr uint32_t ogg_body_expand = 0x137030; // (stream, bytes) libogg: more room for data
constexpr uint32_t ogg_lacing_expand = 0x1370a0; // (stream, count) libogg: more room for the packet table
constexpr uint32_t ogg_page_checksum_set = 0x137130; // (page) libogg: works out the checksum of a page
constexpr uint32_t ogg_sync_buffer = 0x137200; // (sync, bytes) libogg: place to write file data to
constexpr uint32_t ogg_sync_pageseek = 0x1372c0; // (sync, page) libogg: next page out of the data
constexpr uint32_t ogg_stream_pagein = 0x137430; // (stream, page) libogg: puts a page into its stream
constexpr uint32_t ogg_stream_packetout = 0x1377b0; // (stream, packet) libogg: next packet; 1 if there is one
constexpr uint32_t oggpack_write = 0x1378a0; // (buffer, value, bits) libogg: writes up to 32 bits
constexpr uint32_t oggpack_look = 0x1379f0; // (buffer, bits) libogg: reads bits without moving on
constexpr uint32_t oggpack_read = 0x137ac0; // (buffer, bits) libogg: reads up to 32 bits
constexpr uint32_t th_dec_api_clear = 0x137bb0; // (info) libtheora (films): frees the decoder of the old interface
constexpr uint32_t theora_decode_clear = 0x137c40; // (state) libtheora (films): frees a decoder of the old interface
constexpr uint32_t theora_decode_init = 0x137d20; // (state, info) libtheora (films): decoder of the old interface
constexpr uint32_t theora_clear = 0x137e40; // (state) libtheora (films): ends a decoder of the old interface
constexpr uint32_t theora_info_to_th_info = 0x137ec0; // (out th_info, theora_info) libtheora (films): turns old picture data into new
constexpr uint32_t oc_sb_create_plane_mapping = 0x137fc0; // libtheora (films): order of the blocks of one plane
constexpr uint32_t oc_mb_create_mapping = 0x138320; // libtheora (films): order of the big blocks
constexpr uint32_t oc_state_border_init = 0x138530; // libtheora (films): marks the blocks on the picture's edge
constexpr uint32_t oc_state_frarray_init = 0x138790; // libtheora (films): makes the block lists
constexpr uint32_t oc_state_frarray_clear = 0x138b20; // libtheora (films): frees the block lists
constexpr uint32_t oc_state_ref_bufs_init = 0x138b90; // libtheora (films): makes the picture buffers
constexpr uint32_t oc_state_init = 0x138fd0; // (state, info, buffers) libtheora (films): prepares a decoder state
constexpr uint32_t oc_state_borders_fill_rows = 0x139200; // libtheora (films): widens a picture to left and right
constexpr uint32_t oc_state_borders_fill_caps = 0x1392e0; // libtheora (films): widens a picture to top and bottom
constexpr uint32_t oc_state_get_mv_offsets = 0x1393f0; // libtheora (films): turns a motion into places in the picture
constexpr uint32_t oc_state_frag_recon = 0x1394d0; // libtheora (films): puts one block of a picture together
constexpr uint32_t oc_state_frag_copy_list = 0x139620; // libtheora (films): copies blocks that did not change
constexpr uint32_t oc_loop_filter_h = 0x1396d0; // libtheora (films): smooths a block edge sideways
constexpr uint32_t oc_loop_filter_v = 0x1398d0; // libtheora (films): smooths a block edge up and down
constexpr uint32_t oc_state_loop_filter_init = 0x139af0; // libtheora (films): table for the edge smoothing
constexpr uint32_t oc_state_loop_filter_rows = 0x139bf0; // libtheora (films): smooths the block edges of some rows
constexpr uint32_t oc_sb_run_unpack = 0x139ea0; // libtheora (films): reads a run length of big blocks
constexpr uint32_t oc_block_run_unpack = 0x13a030; // libtheora (films): reads a run length of blocks
constexpr uint32_t oc_dec_init = 0x13a1a0; // (decoder, info, setup) libtheora (films): prepares a decoder
constexpr uint32_t oc_dec_clear = 0x13a470; // (decoder) libtheora (films): frees a decoder
constexpr uint32_t oc_dec_frame_header_unpack = 0x13a510; // libtheora (films): reads the head of a picture
constexpr uint32_t oc_dec_mark_all_intra = 0x13a780; // libtheora (films): marks all blocks as new
constexpr uint32_t oc_dec_partial_sb_flags = 0x13a900; // libtheora (films): reads which big blocks changed in part
constexpr uint32_t oc_dec_coded_sb_flags = 0x13aa20; // libtheora (films): reads which big blocks changed wholly
constexpr uint32_t oc_dec_coded_flags_unpack = 0x13aba0; // libtheora (films): reads which blocks changed
constexpr uint32_t oc_vlc_mode_unpack = 0x13ae80; // libtheora (films): reads a block mode, short code
constexpr uint32_t oc_clc_mode_unpack = 0x13aed0; // libtheora (films): reads a block mode, 3 bits
constexpr uint32_t oc_dec_mb_modes_unpack = 0x13af10; // libtheora (films): reads the modes of all blocks
constexpr uint32_t oc_vlc_mv_comp_unpack = 0x13b090; // libtheora (films): reads a motion value, short code
constexpr uint32_t oc_clc_mv_comp_unpack = 0x13b150; // libtheora (films): reads a motion value, 6 bits
constexpr uint32_t oc_dec_mv_unpack = 0x13b1a0; // libtheora (films): reads the motion of all blocks
constexpr uint32_t oc_dec_block_qis_unpack = 0x13b690; // libtheora (films): reads the quality of each block
constexpr uint32_t oc_dec_dc_coeff_unpack = 0x13b940; // libtheora (films): reads the mean values of the blocks
constexpr uint32_t oc_dec_ac_coeff_unpack = 0x13bd50; // libtheora (films): reads the fine values of the blocks
constexpr uint32_t oc_dec_residual_tokens_unpack = 0x13c0a0; // libtheora (films): reads all values of the blocks
constexpr uint32_t oc_dec_postprocess_init = 0x13c2e0; // libtheora (films): buffers for the smoothing afterwards
constexpr uint32_t oc_dec_pipeline_init = 0x13c630; // libtheora (films): prepares the decoding row by row
constexpr uint32_t oc_dec_dc_unpredict = 0x13c890; // libtheora (films): mean values from those of the neighbours
constexpr uint32_t oc_dec_frags_recon = 0x13ccf0; // libtheora (films): puts the blocks of some rows together
constexpr uint32_t oc_filter_hedge = 0x13cff0; // libtheora (films): smooths a level block edge
constexpr uint32_t oc_filter_vedge = 0x13d340; // libtheora (films): smooths an upright block edge
constexpr uint32_t oc_dec_deblock_frag_rows = 0x13d590; // libtheora (films): smooths the block edges of the shown picture
constexpr uint32_t oc_dering_block = 0x13d9a0; // libtheora (films): takes the ringing out of one block
constexpr uint32_t oc_dec_dering_frag_rows = 0x13dff0; // libtheora (films): takes the ringing out of some rows
constexpr uint32_t oc_dec_init_dummy_frame = 0x13e4b0; // libtheora (films): grey picture if the first one is missing
constexpr uint32_t th_decode_packetin = 0x13e530; // (decoder, packet, out position) libtheora (films): decodes one picture of a film
constexpr uint32_t oc_unpack_octets = 0x13ebf0; // libtheora (films): reads some letters
constexpr uint32_t oc_unpack_length = 0x13ec60; // libtheora (films): reads a length of 4 bytes
constexpr uint32_t oc_info_unpack = 0x13ecd0; // libtheora (films): reads the first header: size, rate, format
constexpr uint32_t oc_comment_unpack = 0x13f0f0; // libtheora (films): reads the comment header
constexpr uint32_t oc_setup_clear = 0x13f2e0; // (setup) libtheora (films): frees the tables of the third header
constexpr uint32_t oc_dec_headerin = 0x13f320; // (buffer, info, comment, setup, packet) libtheora (films): reads one header
constexpr uint32_t oc_set_chroma_mvs01 = 0x13f620; // libtheora (films): motion of the colour planes, half height
constexpr uint32_t oc_set_chroma_mvs10 = 0x13f6b0; // libtheora (films): motion of the colour planes, half width
constexpr uint32_t oc_ycbcr_buffer_flip = 0x13f750; // (out planes, planes) libtheora (films): turns a picture upside down
constexpr uint32_t th_comment_clear = 0x13f7f0; // (comment) libtheora (films): frees the comments of a film
constexpr uint32_t oc_frag_recon_inter = 0x13fa70; // libtheora (films): block from the last picture plus the change
constexpr uint32_t oc_frag_recon_inter2 = 0x13fbd0; // libtheora (films): block from the mean of two places plus the change
constexpr uint32_t oc_idct8 = 0x13fda0; // libtheora (films): inverse cosine transform of 8 values
constexpr uint32_t oc_idct8_4 = 0x13ff90; // libtheora (films): the same if only the first 4 are not 0
constexpr uint32_t oc_idct8_3 = 0x1400f0; // libtheora (films): the same if only the first 3 are not 0
constexpr uint32_t oc_idct8_2 = 0x140210; // libtheora (films): the same if only the first 2 are not 0
constexpr uint32_t oc_idct8x8_3 = 0x1402e0; // libtheora (films): inverse cosine transform of a block with 3 values
constexpr uint32_t oc_idct8x8_10 = 0x140520; // libtheora (films): inverse cosine transform of a block with 10 values
constexpr uint32_t oc_idct8x8_slow = 0x140620; // libtheora (films): inverse cosine transform of a whole block
constexpr uint32_t oc_huff_tree_size = 0x1406f0; // libtheora (films): bytes a code tree needs (likely)
constexpr uint32_t oc_huff_tree_unpack = 0x1407b0; // libtheora (films): reads a code tree
constexpr uint32_t oc_huff_tree_mindepth = 0x1409c0; // (tree) libtheora (films): shortest code of a tree
constexpr uint32_t oc_huff_tree_occupancy = 0x140a10; // (tree, depth) libtheora (films): entries of a tree at a depth
constexpr uint32_t oc_huff_tree_copy = 0x140a70; // libtheora (films): copies a code tree
constexpr uint32_t oc_huff_tree_collapse_size = 0x140b70; // libtheora (films): bytes a flattened code tree needs (likely)
constexpr uint32_t oc_huff_node_fill = 0x140cb0; // libtheora (films): fills one node of a flattened tree (likely)
constexpr uint32_t oc_huff_tree_collapse = 0x140d70; // libtheora (films): makes a flatter, faster code tree
constexpr uint32_t oc_huff_trees_unpack = 0x140ea0; // libtheora (films): reads all 80 code trees
constexpr uint32_t oc_huff_trees_copy = 0x140f40; // libtheora (films): copies all 80 code trees
constexpr uint32_t oc_dequant_tables_init = 0x140fe0; // libtheora (films): tables for the 64 qualities
constexpr uint32_t oc_pack_refill = 0x141640; // (buffer, bits) libtheora (films): fetches more bits
constexpr uint32_t oc_pack_read = 0x1416e0; // (buffer, bits) libtheora (films): reads bits
constexpr uint32_t oc_pack_read1 = 0x141740; // (buffer) libtheora (films): reads one bit
constexpr uint32_t oc_pack_bytes_left = 0x141780; // (buffer) libtheora (films): bytes left
constexpr uint32_t oc_quant_params_unpack = 0x1417a0; // libtheora (films): reads the quality tables
constexpr uint32_t oc_quant_params_clear = 0x1420e0; // libtheora (films): frees the quality tables
constexpr uint32_t dxt_compress = 0x142230; // (pixels RGBA, width, height, out blocks, flags) picture to DXT; flags 1 DXT1, 2 DXT3, 4 DXT5
constexpr uint32_t dxt_decompress = 0x142250; // (out pixels RGBA, width, height, blocks, flags) DXT to picture; same flags
constexpr uint32_t squish_compress_masked = 0x142270; // (pixels[16], mask, out block, flags) libsquish: one block of 4 x 4
constexpr uint32_t dxt_size = 0x1425b0; // (width, height, flags) bytes a DXT picture needs
constexpr uint32_t squish_compress_image = 0x142640; // (pixels, width, height, out blocks, flags) libsquish: what dxt_compress calls
constexpr uint32_t squish_decompress_image = 0x142800; // (out pixels, width, height, blocks, flags) libsquish: what dxt_decompress calls
constexpr uint32_t squish_rangefit_init = 0x142a50; // libsquish: prepares the quick colour search
constexpr uint32_t squish_rangefit_compress3 = 0x1431d0; // libsquish: quick colour search, 3 colours
constexpr uint32_t squish_rangefit_compress4 = 0x143700; // libsquish: quick colour search, 4 colours
constexpr uint32_t squish_alpha3_compress = 0x143e00; // (pixels[16], mask, out block) libsquish: alpha of DXT3
constexpr uint32_t squish_alpha3_decompress = 0x144150; // (out pixels[16], block) libsquish: alpha of DXT3
constexpr uint32_t squish_alpha_block_write = 0x144290; // libsquish: writes the alpha block of DXT5
constexpr uint32_t squish_alpha_block5_write = 0x144320; // libsquish: writes an alpha block with 5 steps
constexpr uint32_t squish_alpha_block7_write = 0x144430; // libsquish: writes an alpha block with 7 steps
constexpr uint32_t squish_alpha5_compress = 0x144540; // (pixels[16], mask, out block) libsquish: alpha of DXT5
constexpr uint32_t squish_alpha5_decompress = 0x1448f0; // (out pixels[16], block) libsquish: alpha of DXT5
constexpr uint32_t colour_to_565 = 0x144b50; // (rgb floats 0..1) 16 bit colour
constexpr uint32_t squish_colour_block3_write = 0x144be0; // libsquish: writes a colour block with 3 colours
constexpr uint32_t squish_colour_block4_write = 0x144d10; // libsquish: writes a colour block with 4 colours
constexpr uint32_t squish_colour_decompress = 0x144e40; // (out pixels[16], block, is DXT1) libsquish: colours of a block
constexpr uint32_t squish_singlefit_compress3 = 0x1450d0; // libsquish: block of one colour, 3 colours
constexpr uint32_t squish_singlefit_compress4 = 0x145190; // libsquish: block of one colour, 4 colours
constexpr uint32_t squish_singlefit_endpoints = 0x145250; // libsquish: best end colours for a block of one colour
constexpr uint32_t squish_clusterfit_order = 0x1453f0; // libsquish: sorts the colours along a direction
constexpr uint32_t squish_clusterfit_compress3 = 0x145720; // libsquish: thorough colour search, 3 colours
constexpr uint32_t squish_clusterfit_compress4 = 0x145dc0; // libsquish: thorough colour search, 4 colours
constexpr uint32_t squish_colourset_init = 0x1465a0; // (set, pixels[16], mask, flags) libsquish: the different colours of a block
constexpr uint32_t covariance_weighted = 0x1467c0; // (out sym 3x3, count, points, weights) how points are spread
constexpr uint32_t eigenvector_single = 0x147000; // (out vector, sym 3x3, eigenvalue) direction that belongs to a single eigenvalue
constexpr uint32_t eigenvector_double = 0x1471c0; // (out vector, sym 3x3, eigenvalue) the same for a double eigenvalue
constexpr uint32_t principal_axis = 0x147320; // (out vector, sym 3x3) main direction of a cloud of points
constexpr uint32_t zlib_deflate_init2 = 0x1476b0; // (stream, level, method, bits, memory, strategy, version, size) zlib 1.2.11: starts packing
constexpr uint32_t zlib_deflate_state_check = 0x147b00; // (stream) zlib: 1 if the stream is not in order
constexpr uint32_t zlib_deflate_reset_keep = 0x147bc0; // (stream) zlib: starts anew, keeps the window
constexpr uint32_t zlib_deflate_reset = 0x147d00; // (stream) zlib: starts anew
constexpr uint32_t zlib_slide_hash = 0x147d40; // (state) zlib: moves the search table on with the window
constexpr uint32_t zlib_deflate = 0x147e50; // (stream, flush) zlib 1.2.11 deflate: packs what is in the stream; below 0 = error
constexpr uint32_t zlib_put_short = 0x149310; // (state, value) writes two bytes, high one first, to the packed output
constexpr uint32_t zlib_flush_pending = 0x149380; // (stream) moves packed bytes that wait into the output of the stream
constexpr uint32_t zlib_deflate_end = 0x149480; // (stream) frees a deflate stream; 0 = done
constexpr uint32_t zlib_match_init = 0x1495c0; // (state) zlib lm_init: empties window and hash, settings of the packing level
constexpr uint32_t zlib_fill_window = 0x149740; // (state) zlib fill_window: takes more input into the window
constexpr uint32_t zlib_read_input = 0x149bc0; // (stream, to, size) zlib read_buf: copies input and counts its checksum; bytes taken
constexpr uint32_t zlib_deflate_stored = 0x149cd0; // (state, flush) packing level 0: stores without packing
constexpr uint32_t zlib_deflate_fast = 0x14a5b0; // (state, flush) packing levels 1 to 3
constexpr uint32_t zlib_deflate_slow = 0x14ae40; // (state, flush) packing levels 4 to 9
constexpr uint32_t zlib_deflate_rle = 0x14bb20; // (state, flush) packing that looks only for repeated bytes
constexpr uint32_t zlib_deflate_huff = 0x14c3a0; // (state, flush) packing with Huffman codes only
constexpr uint32_t zlib_inflate_reset_keep = 0x14c710; // (stream) starts unpacking anew, keeps the window
constexpr uint32_t zlib_inflate_bad = 0x14c850; // (stream) 1 if it is not a proper inflate stream
constexpr uint32_t zlib_inflate_reset = 0x14c8d0; // (stream) starts unpacking anew with an empty window
constexpr uint32_t zlib_inflate_reset2 = 0x14c930; // (stream, window bits) the same with other window bits
constexpr uint32_t zlib_inflate_init = 0x14ca30; // (stream, window bits, '1.2.11', 0x58) starts unpacking; -15 for zip data; 0 = done
constexpr uint32_t zlib_inflate = 0x14cb80; // (stream, flush) unpacks; 0 = fine, 1 = end of the data, below 0 = error
constexpr uint32_t zlib_fixed_tables = 0x14fd10; // (state) sets the fixed code tables of inflate
constexpr uint32_t zlib_update_window = 0x14fd50; // (stream, end, size) keeps the last unpacked bytes in the window; 1 = no memory
constexpr uint32_t zlib_inflate_end = 0x14ff60; // (stream) frees an inflate stream; 0 = done
constexpr uint32_t zlib_alloc = 0x14ffe0; // (unused, count, size) memory for zlib
constexpr uint32_t zlib_free = 0x150010; // (unused, memory) frees memory of zlib
constexpr uint32_t zlib_adler32_long = 0x150030; // (start, bytes, 64 bit size) Adler-32 checksum
constexpr uint32_t zlib_adler32 = 0x1506b0; // (start, bytes, size) Adler-32 checksum
constexpr uint32_t zlib_trees_init = 0x1506e0; // (state) zlib _tr_init: prepares the code trees
constexpr uint32_t zlib_block_init = 0x1507b0; // (state) empties the counts of the trees for a new block
constexpr uint32_t zlib_stored_block = 0x1508a0; // (state, bytes, size, last) writes a block without packing
constexpr uint32_t zlib_tree_flush_bits = 0x150b30; // (state) writes out waiting bits, whole bytes only
constexpr uint32_t zlib_tree_align = 0x150b50; // (state) writes an empty block so that all input so far can be unpacked
constexpr uint32_t zlib_flush_block = 0x150e30; // (state, bytes, size, last) picks the best codes and writes a block
constexpr uint32_t zlib_build_tree = 0x1512c0; // (state, tree) builds one Huffman tree
constexpr uint32_t zlib_heap_down = 0x151740; // (state, tree, node) puts the heap in order while building a tree
constexpr uint32_t zlib_bit_lengths = 0x151950; // (state, tree) best code lengths of a tree
constexpr uint32_t zlib_make_codes = 0x151d50; // (tree, highest code, counts) codes from code lengths
constexpr uint32_t zlib_build_length_tree = 0x151e50; // (state) tree of the code lengths; index of the last one needed
constexpr uint32_t zlib_scan_tree = 0x151f30; // (state, tree, highest code) counts the code lengths of a tree
constexpr uint32_t zlib_send_trees = 0x152130; // (state, literal codes, distance codes, length codes) writes the head of a block
constexpr uint32_t zlib_send_tree = 0x152770; // (state, tree, highest code) writes one tree
constexpr uint32_t zlib_send_block = 0x153470; // (state, literal tree, distance tree) writes the packed data of a block
constexpr uint32_t zlib_data_kind = 0x153e70; // (state) 1 if the data look like text, 0 if not
constexpr uint32_t bits_reverse = 0x153f40; // (code, count) the lowest count bits in reverse order
constexpr uint32_t zlib_bits_flush = 0x153f90; // (state) writes waiting bits, whole bytes only
constexpr uint32_t zlib_bits_windup = 0x1540b0; // (state) writes all waiting bits and goes to a byte border
constexpr uint32_t zlib_crc32_long = 0x1541a0; // (start, bytes, 64 bit size) CRC-32
constexpr uint32_t zlib_crc32 = 0x154480; // (start, bytes, size) CRC-32; start with 0
constexpr uint32_t zlib_crc32_little = 0x1544b0; // (start, bytes, size) CRC-32, four bytes at a time
constexpr uint32_t zlib_crc32_big = 0x154ae0; // (start, bytes, size) CRC-32 for the other byte order, not used
constexpr uint32_t zlib_longest_match = 0x1551b0; // (state, position) longest earlier match in the window
constexpr uint32_t zlib_inflate_fast = 0x155490; // (stream, start of output) quick inner loop of inflate
constexpr uint32_t zlib_inflate_table = 0x155810; // (kind, lengths, count, table, bits, work) builds a table to unpack with
constexpr uint32_t zlib_inflate_fast_asm = 0x156060; // (state) assembler loop used by the quick inflate
constexpr uint32_t cfg_open = 0x156380; // (out, file) opens a cfg file with nested blocks (0 = done; at most 10 at once). Message 44
constexpr uint32_t text_skip_blanks = 0x156480; // (text) pointer to the first letter that is not a blank, tab or line end
constexpr uint32_t text_end = 0x1564f0; // (text) pointer just behind the last letter that is not a blank, tab or line end
constexpr uint32_t cfg_read = 0x156580; // (index, out text, path) every value out of a cfg file
constexpr uint32_t cfg_read_text = 0x156840; // (cfg, out, key) reads one text value by path such as block/key (0 = found). Message 45
constexpr uint32_t cfg_read_ints = 0x1568e0; // (cfg, int* out, n, path) n whole numbers split at commas; 0 = done
constexpr uint32_t cfg_read_int = 0x1569f0; // reads one whole number by path (0 = found). Message 46
constexpr uint32_t cfg_read_ints_f = 0x156a70; // (cfg, int* out, n, format, ...) the same, path put together like printf
constexpr uint32_t cfg_read_floats = 0x156ae0; // (cfg, float* out, n, path) n numbers split at commas; 0 = done
constexpr uint32_t cfg_read_number = 0x156c40; // (cfg, out, key) reads one number by path (0 = found). Message 47
constexpr uint32_t cfg_read_floats_f = 0x156cc0; // (cfg, float* out, n, format, ...) the same, path put together like printf
constexpr uint32_t cfg_close = 0x156d30; // (cfg) closes a cfg file. Message 48
constexpr uint32_t file_cache_drop = 0x156dd0; // (slot) takes a file out of the file memory; open handles get their own copy
constexpr uint32_t file_cache_start = 0x156f20; // (n) room for the last n files in the file memory; 1 if it is there already
constexpr uint32_t file_cache_end = 0x156f90; // () frees the whole file memory
constexpr uint32_t path_slashes = 0x157020; // (path) turns every \ into / in place
constexpr uint32_t file_from_parent_pkz = 0x157080; // (out memory file, path) looks for the file in <folder>.pkz, folder by folder upwards; 0 = found
constexpr uint32_t file_time = 0x157220; // (out FILETIME, path) when the file on disk was last written; 0 = done
constexpr uint32_t file_open = 0x1572b0; // (out handle, path) every file the game reads. 0 = done
constexpr uint32_t file_close = 0x157f90; // (handle) what file_open gave
constexpr uint32_t file_read_word_int = 0x158250; // (handle, int* out) next word of an open file as a whole number
constexpr uint32_t file_read_word_float = 0x158290; // (handle, float* out) next word of an open file as a number
constexpr uint32_t file_read_word = 0x1582d0; // (handle, out text) next word of an open file, up to a blank
constexpr uint32_t file_read_line = 0x158310; // (handle, size of out, out text) next line without its line end
constexpr uint32_t file_at_end = 0x158360; // (handle) 1 at the end of the file, also 1 for a wrong handle
constexpr uint32_t file_seek = 0x158390; // (handle, offset, from) from 0 = start, 1 = here, 2 = end; 0 = done
constexpr uint32_t file_read = 0x158420; // (handle, bytes, out) reads from an open file; returns how many bytes
constexpr uint32_t file_tell = 0x158470; // (handle) position in the file, -1 for a wrong handle
constexpr uint32_t file_list_add = 0x1584a0; // (count*, list*, name, time) adds a name (0x108 bytes each) unless it is there
constexpr uint32_t memfile_new = 0x1590b0; // (memfile, size) memory for a file held in memory; 0 = done
constexpr uint32_t memfile_wrap = 0x159100; // (memfile, data, size) makes a memory file of data that is there already
constexpr uint32_t memfile_read_word = 0x159120; // (memfile, out text) next word, up to a blank
constexpr uint32_t memfile_read_int = 0x1591c0; // (memfile, int* out) next word as a whole number
constexpr uint32_t memfile_read_float = 0x159210; // (memfile, float* out) next word as a number
constexpr uint32_t memfile_seek = 0x159270; // (memfile, offset, from) from 0 = start, 1 = here, 2 = end; 0 = done
constexpr uint32_t memfile_read_line = 0x1592b0; // (memfile, size of out, out text) next line without its line end
constexpr uint32_t memfile_read = 0x159320; // (memfile, bytes, out) copies bytes and goes on; returns how many
constexpr uint32_t memfile_free = 0x159390; // (memfile) frees its data
constexpr uint32_t time_from_zip = 0x15a2f0; // (out time, zip date, zip time) date of a zip entry as Unix time
constexpr uint32_t buffer_start = 0x15aa80; // (buffer, memory, size) sets up reading and writing in a piece of memory
constexpr uint32_t buffer_write_int = 0x15aad0; // (buffer, value) writes 4 bytes and goes on; does not look at the size
constexpr uint32_t buffer_write_float = 0x15ab10; // (buffer, value) writes 4 bytes and goes on; does not look at the size
constexpr uint32_t buffer_write_rotation = 0x15ab60; // (buffer, matrix) writes the rotation as three angles in degrees
constexpr uint32_t buffer_write_direction = 0x15abc0; // (buffer, vector) writes a direction as two angles
constexpr uint32_t buffer_read_int = 0x15ac60; // (buffer, int* out) reads 4 bytes and goes on
constexpr uint32_t buffer_read_float = 0x15acb0; // (buffer, float* out) reads 4 bytes and goes on
constexpr uint32_t buffer_read_rotation = 0x15ad00; // (buffer, out matrix) reads three angles as a rotation
constexpr uint32_t buffer_read_direction = 0x15ad70; // (buffer, out vector) reads two angles as a direction
constexpr uint32_t memory_alloc = 0x15ae80; // (bytes) the game's malloc; free it with memory_free
constexpr uint32_t memory_resize = 0x15aea0; // (memory, bytes) the game's realloc
constexpr uint32_t memory_free = 0x15aed0; // (memory) the game's free
constexpr uint32_t double_min = 0x15af20; // (a, b) the smaller one
constexpr uint32_t double_max = 0x15af70; // (a, b) the larger one
constexpr uint32_t text_trim_left = 0x15afc0; // (text) pointer to the first letter that is not blank
constexpr uint32_t text_trim_right = 0x15b000; // (text) cuts blanks at the end, in place
constexpr uint32_t text_trim = 0x15b070; // (text) cuts blanks at both ends; returns the new start
constexpr uint32_t text_compare_nocase = 0x15b0a0; // (a, b) like stricmp, with the letters of Windows-1252
constexpr uint32_t text_locale_free = 0x15b100; // () frees the Windows-1252 letter table
constexpr uint32_t text_copy = 0x15b120; // (to, from, size of to) copies and always ends the text; returns the length of from
constexpr uint32_t path_folder = 0x15b1f0; // (path) its folder with the last slash; one shared text, gone at the next call
constexpr uint32_t path_name = 0x15b2d0; // (path) file name without folder and ending; one shared text, gone at the next call
constexpr uint32_t path_extension = 0x15b3b0; // (path) pointer behind the last dot, an empty text if there is none
constexpr uint32_t path_next_step = 0x15b410; // (path, out step) copies one folder of the path; returns the rest, 0 at the end
constexpr uint32_t path_up = 0x15b4f0; // (path) cuts the last folder off in place; 1 if there is none
constexpr uint32_t path_clean = 0x15b5d0; // (path, out) the path without ./ and ../ ; 1 if it goes above its start
constexpr uint32_t number_text = 0x15b6b0; // (value, decimals) as text without zeros at the end; one shared text
constexpr uint32_t table_add = 0x15baa0; // (table*, int* out id, size) new zeroed object in a table; returns it, 0 = no memory
constexpr uint32_t table_count = 0x15bca0; // (table) how many objects are in it
constexpr uint32_t table_find = 0x15bcd0; // (table, id) the object with this id, 0 if there is none
constexpr uint32_t table_at = 0x15bdb0; // (table, index, int* out id) object by its place in the table; out id may be 0
constexpr uint32_t table_remove = 0x15be50; // (table*, id) takes a thing out of a table and frees it. Over 50 things of the game go this way
constexpr uint32_t table_free = 0x15bfb0; // (table*) frees all objects and the table
constexpr uint32_t ring_difference = 0x15c060; // (a, b, low, high) a - b the short way round on a ring from low to high
constexpr uint32_t bits_copy_slow = 0x15c180; // (to, to bit, from, from bit, count) copies bits one by one; not used
constexpr uint32_t bits_needed = 0x15c510; // (n) how many bits numbers up to n need
constexpr uint32_t mass_transform = 0x164e10; // (dMass, matrix, offset or 0) turns and moves a mass of the physics
constexpr uint32_t ghost_mass_sum = 0x164f40; // (ghost, matrix, out dMass) adds up the masses of all parts of a ghost bike
constexpr uint32_t ghost_mass_set = 0x1654a0; // (ghost) works out mass and centre and gives them to its body
constexpr uint32_t ghost_shapes_place = 0x165590; // (ghost) puts the collision shapes of the moving parts in place
constexpr uint32_t ghost_wheel_shapes_place = 0x165640; // (ghost) puts the collision shapes of both wheels in place
constexpr uint32_t shapes_set_category = 0x1659f0; // (shapes, bits) collision category of all shapes of a part
constexpr uint32_t ghost_set_contact = 0x165a50; // (ghost, off) 0 = others hit it, 1 = everything goes through it
constexpr uint32_t ghost_no_contact = 0x165cf0; // (ghost, on) Switches the collisions of one ghost off or on. Message 650
constexpr uint32_t ghost_new = 0x165d30; // (out, session, cfg, rules, tyres, rider, id) Makes a bike without own physics that is pulled along by springs to the pose it is given; used for the other riders and for replays. Message 643
constexpr uint32_t ghost_air_lift = 0x166230; // (ghost) air force up and down at a ghost bike (likely)
constexpr uint32_t ghost_step = 0x166470; // (ghost, float dt) pulls a remote or replay bike to its next place, before the step
constexpr uint32_t ghost_set = 0x167900; // (ghost, state) Gives a ghost its next pose. Message 644
constexpr uint32_t ghost_free = 0x168070; // (ghost) Removes a ghost. Message 646
constexpr uint32_t ghost_get = 0x168120; // (ghost, out) Reads the smoothed pose, wheel contacts and surfaces of a ghost. Message 645
constexpr uint32_t ghost_after = 0x1682d0; // (ghost) reads its body back and places its parts, after the step
constexpr uint32_t ghost_setup = 0x1684d0; // (ghost, setup) Setup of a ghost (geometry, springs, tyres). Message 647
constexpr uint32_t ghost_get_setup = 0x168540; // (ghost, out) Reads the setup of a ghost. Message 648
constexpr uint32_t bikecfg_free = 0x16b340; // (cfg) Frees a loaded bike cfg. Message 652
constexpr uint32_t tyrelist_load = 0x16b3e0; // (out, file) Loads the tyre list of a cfg: id, refname, name, number of sets for each wheel, tyre setting. Message 653
constexpr uint32_t tyrelist_free = 0x16b610; // (list) Frees a tyre list. Message 654
constexpr uint32_t tyredata_load = 0x16b630; // (out, file) Loads the complete tyre data (up to 10 per wheel, 0x1330 bytes each). Message 655
constexpr uint32_t tyredata_free = 0x16b870; // (data) Frees tyre data. Message 656
constexpr uint32_t ridercfg_load = 0x16b890; // (out, file) Loads the rider weight from a rider cfg. Message 657
constexpr uint32_t ridercfg_free = 0x16b950; // (rider) Frees a loaded rider cfg. Message 658
constexpr uint32_t bikecfg_ids = 0x16ba90; // (cfg, out_tyres, out_rider) As 608, from a loaded bike cfg. Message 659
constexpr uint32_t bike_tyres_from = 0x16bb10; // (bike, bike data, tyre list, tyre data) tyres of both wheels out of loaded files (likely)
constexpr uint32_t rider_size_from = 0x16c050; // (bike, rider cfg) weight of the rider; his box grows with it; 1 = no such cfg
constexpr uint32_t bike_data_from = 0x16c110; // (bike, cfg, tyre list, tyre data) fills a bike out of loaded files
constexpr uint32_t bikedesc_from = 0x16db00; // (out, cfg, rules, tyres) As 630, from loaded cfgs instead of files. Message 660
constexpr uint32_t ghost_from = 0x16dba0; // (out, session, cfg, rules, tyres, rider, id) As 643, from loaded cfgs instead of files. Message 661
constexpr uint32_t kart_hub_place = 0x16e120; // (kart, wheel) matrices of hub and spindle of a wheel
constexpr uint32_t kart_steering_place = 0x16e790; // (kart) steering column, tie rods and hubs for the steering angle
constexpr uint32_t kart_wheel_place = 0x16ef40; // (kart, wheel) matrices of a wheel
constexpr uint32_t kart_pose = 0x16f080; // (kart, out, pose) matrices of all parts for a given pose
constexpr uint32_t kart_geometry_read = 0x16f680; // (out, out shapes, file) where the parts of a kart sit; 1 = failed
constexpr uint32_t kart_engine_read = 0x16f990; // (kart, file) engine file: mass, curves, idle, limiter, clutch
constexpr uint32_t kart_stiffness_read = 0x1706b0; // (out, cfg, part) up to 10 settings of a chassis part: name and stiffness
constexpr uint32_t kart_damping_read = 0x170770; // (out, cfg, part) up to 10 settings of a chassis part: name, stiffness, damping
constexpr uint32_t kart_chassis_read = 0x170860; // (kart, file) chassis file: frame, tank, axle, steering, spindles
constexpr uint32_t kart_tyre_types_read = 0x171880; // (kart, cfg) up to 6 tyre types with id, name and number of sets
constexpr uint32_t kart_tyres_read = 0x171960; // (kart, cfg, other cfg, file) tyres of a kart out of a tyre file
constexpr uint32_t kart_bumper_read = 0x171be0; // (kart, file, parts, place) one bumper; place 0 front, 1 side pods, 2 rear
constexpr uint32_t kart_bodywork_read = 0x171d50; // (kart, file, front, side, rear file, parts) bodywork and its bumpers
constexpr uint32_t kart_driver_read = 0x171e80; // (kart, file) driver file: id, mass, box
constexpr uint32_t kart_files_read = 0x171f00; // (kart, 10 files) reads all files of a kart; 0 = done
constexpr uint32_t kart_take_off_track = 0x1724e0; // (id) Switches bodies and shapes off (0x1724e0). Message 485
constexpr uint32_t kart_tyre_sets_list = 0x1725b0; // (kart) makes the list of its tyre sets, named 'type 1', 'type 2'
constexpr uint32_t kart_mass_total = 0x172680; // (kart) float: mass of frame, parts, engine, lightest tyres, batteries, driver
constexpr uint32_t kart_ballast_set = 0x172a10; // (kart) ballast up to the minimum mass of the rules
constexpr uint32_t kart_new = 0x172a50; // (out, world, 10 files, expected, tyre_flag, callback) Makes a fully simulated kart (0x172a50, loader 0x171f00). Message 480
constexpr uint32_t kart_auto_shift = 0x1731a0; // (kart) automatic gears: asks for a shift by revs
constexpr uint32_t kart_shift_help_step = 0x173290; // (kart, float dt) closes throttle and pulls the clutch while shifting
constexpr uint32_t kart_gear_change = 0x1735c0; // (kart, gear, force) starts a shift; 1 = not possible
constexpr uint32_t kart_gear_load = 0x173660; // (kart) load on the gear that is in (likely)
constexpr uint32_t kart_gear_speed_gap = 0x173730; // (kart) difference in speed of the shafts for the new gear (likely)
constexpr uint32_t kart_gearbox_step = 0x1737b0; // (kart, float dt) the gearbox
constexpr uint32_t kart_drive_inertia = 0x174010; // (kart) double: inertia behind the clutch in this gear
constexpr uint32_t kart_engine_step = 0x174100; // (kart, float dt) the engine: throttle, curves, limiter, clutch, heat, fuel
constexpr uint32_t kart_engine_reset = 0x174f80; // (kart) engine back to its start, idling or off
constexpr uint32_t kart_drive_step = 0x175090; // (kart) engine torque and inertia as they arrive at the rear axle
constexpr uint32_t kart_drive_reset = 0x175210; // (kart) clears the drive and takes the ratio of the sprockets
constexpr uint32_t kart_rear_axle_step = 0x175290; // (kart, float dt) turning of the rear axle with drive and brake
constexpr uint32_t kart_frame_flex_step = 0x1754f0; // (kart) twist of the frame between front, middle and rear
constexpr uint32_t kart_hub_flex_step = 0x175a60; // (kart, float dt) bending of the four hubs (likely)
constexpr uint32_t kart_wheel_shapes_place = 0x175c20; // (kart) puts the collision shapes of the wheels in place
constexpr uint32_t kart_wheel_hit_add = 0x175e70; // (kart, wheel, force, point, direction) adds a hit of a wheel to this step (likely)
constexpr uint32_t kart_tyre_step = 0x175ef0; // (kart, wheel, float dt) forces of one tyre; 1 = not on the ground
constexpr uint32_t kart_wheel_step = 0x177670; // (kart, wheel, float dt) one wheel: 15 ground rays, then the tyre
constexpr uint32_t kart_steer_step = 0x178990; // (kart, float dt) takes over the steering angle and its speed
constexpr uint32_t kart_ground_plane = 0x1789d0; // (kart) plane through the ground points of the wheels (likely)
constexpr uint32_t kart_air_step = 0x178bf0; // (kart) air drag, downforce and slipstream
constexpr uint32_t kart_wing_force = 0x179410; // (kart, point) force of the wing at a point
constexpr uint32_t kart_wing_step = 0x1797b0; // (kart, float dt) moves the wing and adds its force, unless it broke off
constexpr uint32_t kart_wing_reset = 0x179940; // (kart) wing back to its setup
constexpr uint32_t kart_soft_drag = 0x179990; // (contact) drag of one box of the kart in water or a soft object (likely)
constexpr uint32_t kart_soft_step = 0x179b50; // (kart) boxes of the kart against water and soft objects (likely)
constexpr uint32_t kart_g_forces = 0x179ea0; // (kart, float dt) acceleration in g, seen from the kart
constexpr uint32_t kart_slipstream_set = 0x17a000; // (kart) the slipstream box behind the kart; 1 = kart is off the track
constexpr uint32_t kart_driver_step = 0x17a120; // (kart, float dt) body and arms of the driver
constexpr uint32_t kart_hold_step = 0x17b360; // (kart) force that keeps a held kart at its spot (likely)
constexpr uint32_t kart_step = 0x17b4a0; // (kart, float dt) all forces of one kart, before the step is solved
constexpr uint32_t kart_masses_sum = 0x17c0a0; // (out 3 dMass, kart, matrices) masses of front, middle and rear frame
constexpr uint32_t kart_masses = 0x17c9c0; // (out, kart) masses of the three frame parts about their own centres
constexpr uint32_t kart_mass_sum = 0x17cb50; // (out dMass, kart, matrix, flag) adds up all parts to one mass
constexpr uint32_t kart_mass = 0x17d500; // (out dMass, kart, flag) whole mass about its own centre
constexpr uint32_t kart_masses_set = 0x17d610; // (kart) works out the masses and gives them to its three bodies
constexpr uint32_t kart_steer_torque = 0x17d760; // (kart) torque of the front tyres at the steering wheel, summed for the average
constexpr uint32_t kart_after = 0x17dba0; // (kart, float dt) reads the bodies back into the kart, after the step
constexpr uint32_t kart_wheel_reset = 0x17e5e0; // (kart, wheel) clears turning, ground and forces of a wheel
constexpr uint32_t kart_hub_reset = 0x17e830; // (kart, wheel) clears the bending of a hub
constexpr uint32_t kart_place = 0x17e870; // (id, x, y, z, heading) Puts the kart on the track, zeroes its inputs, clutch 1 (0x17e870). Message 482
constexpr uint32_t kart_reset = 0x17f7b0; // (id) Ready to drive: temperatures, fuel, tyres (0x17f7b0). Message 483
constexpr uint32_t kart_hold = 0x17fb80; // (id, on) Pins the kart where it stands. Message 484
constexpr uint32_t kart_setup_from_kart = 0x17fc20; // (kart, out setup) copies the setup in use
constexpr uint32_t kart_setup_get = 0x17fe50; // (id, out) Reads the setup in use (0x17fc20). Message 490
constexpr uint32_t kart_setup_file_read = 0x17fe80; // (kart id, n, out setup, file) reads a setup file if it is for this kart
constexpr uint32_t kart_setup_save = 0x1802c0; // (id, setup, file) Writes a setup file (0x1802c0). Message 487
constexpr uint32_t kart_setup_to_kart = 0x180770; // (kart, setup) puts the values of a setup into the kart
constexpr uint32_t kart_setup_set = 0x1809c0; // (id, setup) Applies a setup and picks the least worn fitting tyre set. Message 488
constexpr uint32_t kart_setup_change = 0x180ab0; // (id, setup) Applies a setup and refreshes fuel and tyres at once (0x180ab0). Message 489
constexpr uint32_t kart_setup_load = 0x180cb0; // (id, out, file) Reads a setup file (0x17fe80); the standard setup when it fails. Message 486
constexpr uint32_t kart_info_fill = 0x180f90; // (kart, setup, out) all setup choices of a kart with names and ranges
constexpr uint32_t kart_info = 0x181d30; // (id, setup, out) Ranges, names and steps of the setup values (0x180f90). Message 491
constexpr uint32_t kart_condition_get = 0x181d80; // (id, out, set) Fuel or battery charge, heat and wear of a tyre set (0x181d80). Message 492
constexpr uint32_t kart_tyres_renew = 0x1820c0; // (id, set) Clears heat and wear of a tyre set; refused when the tyre flag is set. Message 493
constexpr uint32_t kart_tyre_wear_set = 0x182190; // (id, set, values) Sets the wear values of a tyre set. Message 494
constexpr uint32_t kart_steer = 0x182390; // (id, value) Steering (+0x24dd4). Message 495
constexpr uint32_t kart_throttle = 0x1823f0; // (id, value) Gas (+0x24dd8). Message 496
constexpr uint32_t kart_brake = 0x182450; // (id, value) Brake pedal (+0x24ddc). Message 497
constexpr uint32_t kart_hand_brake = 0x1824b0; // (id, value) Second brake (+0x24de0); with braking system 1 the driver takes a hand to the lever: the front brakes by hand. Message 498
constexpr uint32_t kart_clutch = 0x182510; // (id, value) Clutch (+0x24de4). Message 499
constexpr uint32_t kart_brake_balance = 0x182570; // (id, value) Brake balance while driving (+0x23a2c). Message 503
constexpr uint32_t kart_radiator_set = 0x1825d0; // (id, value) Radiator cover, kept inside engine/RadiatorRange (+0x23d9c). Message 504
constexpr uint32_t kart_wing_move = 0x182650; // (id, direction) Moves the movable wing (Wing/Movable, MoveVelocity). Message 505
constexpr uint32_t kart_gear_up = 0x1826a0; // (id) One gear up. Message 500
constexpr uint32_t kart_gear_down = 0x1826d0; // (id) One gear down. Message 501
constexpr uint32_t kart_gear_set = 0x182700; // (id, gear) Wants a gear directly. Message 502
constexpr uint32_t kart_push = 0x182730; // (id, on, direction) Somebody pushes the standing kart: force on the rear frame, only when slow and without gas (0x17b4a0). Message 506
constexpr uint32_t kart_push_start = 0x182780; // (id, on) Pushes the kart forward to start its engine, ends above a speed; works only while +0x23de0 is set, probably the stalled engine. Message 507
constexpr uint32_t kart_starter = 0x1827b0; // (id, value) Electric starter, when the engine file has one (0x174100). Message 508
constexpr uint32_t kart_tuck = 0x1827e0; // (id, on) Driver ducks for speed; meanwhile steering is limited and brake lever, clutch, gears and choke are blocked. Message 509
constexpr uint32_t kart_choke_airbox = 0x182810; // (id, on) Driver covers the air intake with a hand: richer and cooler mixture; needs airchoking in the kart file. Message 510
constexpr uint32_t kart_cover_radiator = 0x182840; // (id, on) Driver covers the radiator with a hand; needs a radiator range. Message 511
constexpr uint32_t kart_delete = 0x182870; // (id) Removes a kart. Message 481
constexpr uint32_t kart_auto_gears = 0x182990; // (id, on) Automatic gear changes (+0x37bb4, 0x1731a0). Message 520
constexpr uint32_t kart_abs = 0x1829c0; // (id, on) Helps against locked wheels above a speed (+0x37bb8). Message 521
constexpr uint32_t kart_traction_control = 0x1829f0; // (id, on) Helps against spinning wheels (+0x37bcc). Message 522
constexpr uint32_t kart_unused_aid = 0x182a20; // (id, on) Stored at +0x37bd0 and never read: no effect. Message 523
constexpr uint32_t kart_auto_clutch = 0x182a50; // (id, on) Automatic clutch between AutoClutch/MinRPM and MaxRPM (+0x37b84). Message 524
constexpr uint32_t kart_shift_help = 0x182a80; // (id, on) Lifts gas and works the clutch at gear changes (+0x37b90, 0x173290). Message 525
constexpr uint32_t kart_auto_idle = 0x182ab0; // (id, on) Gives a little gas at low rpm so the engine lives (+0x37b74, AutoIdle/*). Message 526
constexpr uint32_t kart_fresh_tyres = 0x182ae0; // (id, on) Tyres lose their wear at every reset (+0x37bd4). Message 527
constexpr uint32_t kart_steer_average = 0x182b10; // (id, slot, out torque, out speed) steering since the last call, starts anew
constexpr uint32_t kart_state_get = 0x182bb0; // (id, out, reader) Everything needed to draw and hear the kart (0x182bb0). Message 513
constexpr uint32_t kart_telemetry_start = 0x184350; // (id) Starts recording: 50,000 records of 0x1034 bytes, 207 MB of memory. Message 563
constexpr uint32_t kart_telemetry_read = 0x1843b0; // (id, out, index) Reads one record. Message 564
constexpr uint32_t kart_telemetry_count = 0x184480; // (id, out) Number of records. Message 565
constexpr uint32_t kart_telemetry_step = 0x1844d0; // (kart) stores one step of telemetry, if it is on
constexpr uint32_t kart_file_parts = 0x184b10; // (kart, bodywork, out x7) Reads which chassis, engine, tyres, driver and bodywork parts two files want. Message 515
constexpr uint32_t kart_data_new = 0x184c80; // (out, 10 files) Loads a kart without a world, for a garage (0x184c80). Message 528
constexpr uint32_t kart_data_setup_default = 0x184e30; // (id, out) Standard setup of loaded kart data. Message 529
constexpr uint32_t kart_data_geometry = 0x185150; // (id, out, out2, setup) Parts and wheels for a given setup, to draw the standing kart (0x185150). Message 530
constexpr uint32_t kart_data_info = 0x185300; // (id, out) Like 491 for loaded data with its own setup. Message 531
constexpr uint32_t kart_data_delete = 0x185340; // (id) Frees loaded kart data. Message 532
constexpr uint32_t kart_driver_gesture = 0x1853c0; // (id, part, gesture, value) Starts or ends a movement of the driver, same shape as 602 (0x1853c0, played by 0x17a120). Message 512
constexpr uint32_t kart_average_new = 0x185560; // (id, slot, what, samples) Average of a value over the last steps, result at +0x37f48 + 0x30*slot (0x185560, 0x17dba0). Message 514
constexpr uint32_t remote_kart_mass_set = 0x185be0; // (kart) works out the mass and gives it to its body
constexpr uint32_t remote_kart_new = 0x185c70; // (out, world, 10 files, expected) Makes a kart that follows given states (0x185c70). Message 533
constexpr uint32_t remote_kart_move_to = 0x1860e0; // (kart, matrix, offset, speed, spin) puts it there at once
constexpr uint32_t remote_kart_step = 0x186250; // (kart, float dt) pulls it to its next place, before the step
constexpr uint32_t remote_kart_set_state = 0x187290; // (id, state) New place, speeds and wheels of a remote kart; first int 0 hides it (0x187290). Message 534
constexpr uint32_t remote_kart_delete = 0x1878d0; // (id) Removes a remote kart. Message 536
constexpr uint32_t remote_kart_get_state = 0x187960; // (id, out) Reads back the current state. Message 535
constexpr uint32_t remote_kart_after = 0x187ac0; // (kart) reads its body back, after the step
constexpr uint32_t remote_kart_setup_set = 0x187bd0; // (id, setup) Applies a setup to a remote kart. Message 537
constexpr uint32_t remote_kart_setup_get = 0x187c10; // (id, out) Reads the setup of a remote kart. Message 538
constexpr uint32_t kart_part_free = 0x188090; // (id) Frees what 539 loaded. Message 540
constexpr uint32_t kart_rules_load = 0x1880b0; // (out, file) Loads the rules of a class: least mass, tyre types and number of sets (0x1880b0). Message 541
constexpr uint32_t kart_rules_free = 0x188220; // (id) Frees them. Message 542
constexpr uint32_t kart_bodywork_free = 0x188350; // (id) Frees what 543 loaded. Message 544
constexpr uint32_t kart_chassis_load = 0x188370; // (out, file) Loads a chassis file with its geom file (0x188370). Message 545
constexpr uint32_t kart_chassis_free = 0x189130; // (id) Frees it. Message 546
constexpr uint32_t kart_engine_load = 0x189150; // (out, file) Loads an engine file with its curves (0x189150). Message 547
constexpr uint32_t kart_engine_free = 0x189bf0; // (id) Frees it. Message 548
constexpr uint32_t kart_tyres_load = 0x189c50; // (out, file) Loads a tyre file with all its tyres (0x189c50). Message 549
constexpr uint32_t kart_tyres_free = 0x189ef0; // (id) Frees it. Message 550
constexpr uint32_t kart_driver_load = 0x189f10; // (out, file) Loads a driver: id, mass, inertiabox (0x189f10). Message 551
constexpr uint32_t kart_driver_free = 0x189ff0; // (id) Frees it. Message 552
constexpr uint32_t kart_bumper_load = 0x18a010; // (out, file, place) Loads a bumper or side pods with its geom and detachable parts (0x18a010). Message 553
constexpr uint32_t kart_bumper_free = 0x18a1f0; // (id) Frees it. Message 554
constexpr uint32_t kart_part_names = 0x18a510; // (kart, bodywork, out x7) Like 515 from loaded parts. Message 555
constexpr uint32_t kart_part_setup_load = 0x18a670; // (kart, engine, out, file) Reads a setup file for loaded parts. Message 556
constexpr uint32_t kart_chassis_from = 0x18a6f0; // (kart, chassis) fills the kart from a loaded chassis; 1 = none
constexpr uint32_t kart_engine_from = 0x18afa0; // (kart, engine) the same for a loaded engine
constexpr uint32_t kart_tyres_from = 0x18b660; // (kart, tyres) the same for loaded tyres
constexpr uint32_t kart_bumper_from = 0x18b8b0; // (kart, bumper, parts) adds the parts of a loaded bumper
constexpr uint32_t kart_bodywork_from = 0x18b980; // (kart, bodywork, front, side, rear, parts) the same for loaded bodywork
constexpr uint32_t kart_driver_from = 0x18ba80; // (kart, driver) the same for a loaded driver
constexpr uint32_t kart_from_parts = 0x18bb00; // (kart, 10 parts) fills a kart from loaded parts
constexpr uint32_t kart_data_new_from_parts = 0x18c140; // (out, 10 parts) 528 from loaded parts (0x18c140). Message 557
constexpr uint32_t remote_kart_new_from_parts = 0x18c2d0; // (out, world, 10 parts, expected) 533 from loaded parts (0x18c2d0). Message 558
constexpr uint32_t rider_body_new = 0x18c730; // (bike) makes the body of the rider and its shapes
constexpr uint32_t rider_body_free = 0x18c850; // (bike) removes the body of the rider and its shapes
constexpr uint32_t rider_body_on = 0x18c880; // (bike) rider body moves, but does not hit anything yet
constexpr uint32_t rider_body_off = 0x18c8b0; // (bike) rider body neither moves nor hits anything
constexpr uint32_t bike_set_contact = 0x18c8e0; // (bike, off) 0 = it hits other riders, 1 = it goes through them
constexpr uint32_t bike_bodies_new = 0x18ca40; // (bike) makes all bodies, shapes and joints of a bike
constexpr uint32_t bike_take_off = 0x18d2f0; // (bike) Switches the bike off: bodies and shapes disabled, it leaves the track but stays loaded. Message 570
constexpr uint32_t bike_free = 0x18d3b0; // (bike) Destroys a bike and its bodies; never sent by the game (it frees the whole session instead). Message 569
constexpr uint32_t bike_geometry_read = 0x18d580; // (out, bike, file) geometry file: where frame, fork, swingarm and wheels sit
constexpr uint32_t engine_curves_read = 0x18e2f0; // (out, file) torque and brake curve of an engine map; 1 = no file
constexpr uint32_t tyre_params_read = 0x18e370; // (tyre, file) the numbers of the tyre model and grip per surface
constexpr uint32_t bike_tyres_read = 0x18f580; // (bike, cfg, tyre list file, tyre file) tyres of both wheels
constexpr uint32_t gear_choices_sort = 0x18fa00; // (bike) chosen gears become places in their list sorted by ratio (likely)
constexpr uint32_t bike_files_read = 0x18ff70; // (bike, file, tyres, tyres) reads the cfg of a bike and all files it names; 0 = done
constexpr uint32_t rider_set_default = 0x192c80; // (bike, what) 0 = weight 75 or 80 kg, 1 = size of his box, by riding style
constexpr uint32_t rider_params_default = 0x192d20; // (bike) standard springs and speeds of the rider body
constexpr uint32_t rider_files_read = 0x192f20; // (bike, file, no params) rider cfg and, if the last is 0, his springs and speeds
constexpr uint32_t directsteer_read = 0x1937f0; // (bike, bike file) directsteer.cfg next to the bike file; 1 = there is none
constexpr uint32_t bike_tyre_sets_list = 0x1938c0; // (bike) makes the lists of tyre sets, named 'tyre 1', 'tyre 2'
constexpr uint32_t bike_new = 0x193a00; // (out, session, cfg, rules, tyres, id, rider, keep_tyres, soft, callback) Loads a bike with all its physics parts and puts it, switched off, into a session; several bikes can exist side by side. Message 567
constexpr uint32_t set_air_steer_reverse = 0x193f40; // (bike, on) Steering direction in the air (option sim/air_steer_reverse). Message 613
constexpr uint32_t bike_set_number = 0x193f70; // (bike, n) Stores a free number in the bike (+0x10) that marks it in the collision list; never sent by the game. Message 568
constexpr uint32_t input_lean = 0x193fa0; // (bike, v) Steer or lean input for the next step. Message 582
constexpr uint32_t input_throttle = 0x194000; // (bike, v) Throttle input. Message 583
constexpr uint32_t input_front_brake = 0x194060; // (bike, v) Front brake input. Message 584
constexpr uint32_t input_rear_brake = 0x1940c0; // (bike, v) Rear brake input. Message 590
constexpr uint32_t input_clutch = 0x194120; // (bike, v) Clutch input. Message 585
constexpr uint32_t input_rider_side = 0x194180; // (bike, v) Rider leans left or right. Message 591
constexpr uint32_t input_rider_forward = 0x1941e0; // (bike, v) Rider leans forward or back. Message 592
constexpr uint32_t input_foot_out = 0x194240; // (bike) Puts a foot out (dab); send every frame while held. Message 593
constexpr uint32_t input_stand = 0x194270; // (bike, on) Rider stands (1) or sits (0); stored at +0x2bc. Message 594
constexpr uint32_t pit_limiter = 0x1942a0; // (bike, kmh) Switches the pit speed limiter on or off if the bike has one and is slow enough; never sent by the game. Message 596
constexpr uint32_t launch_control = 0x194350; // (bike) Switches launch control on or off if the bike has one; never sent by the game. Message 597
constexpr uint32_t engine_map = 0x194390; // (bike, n) Selects an engine map at once, also while riding; never sent by the game. Message 598
constexpr uint32_t ecu_next_page = 0x1943d0; // (bike) Next page of the ECU: map, traction control, engine braking, anti wheelie; needs a bike with an ECU; never sent by the game. Message 599
constexpr uint32_t ecu_change = 0x194470; // (bike, step) Raises or lowers the value on the ECU page; never sent by the game. Message 600
constexpr uint32_t input_starter = 0x1945f0; // (bike, on) Starter button or kick starter. Message 601
constexpr uint32_t input_shift_up = 0x194620; // (bike) Asks for one gear up. Message 586
constexpr uint32_t input_shift_down = 0x194650; // (bike) Asks for one gear down. Message 587
constexpr uint32_t input_shifter = 0x194680; // (bike, dir) Shift pedal that is held, for the preload shifter. Message 588
constexpr uint32_t input_neutral_lock = 0x1946b0; // (bike, on) Neutral lock lever of road gearboxes; never sent by the game. Message 589
constexpr uint32_t input_low_speed = 0x1946f0; // (bike, on, v) Walks the bike forward or back with the feet. Message 595
constexpr uint32_t set_auto_shift = 0x194760; // (bike, on) Automatic gear changes (aids/autoshift). Message 614
constexpr uint32_t set_brake_help = 0x194790; // (bike, on) Brake help (aids/brakehelp). Message 615
constexpr uint32_t set_traction_help = 0x1947c0; // (bike, on) Traction help (aids/tractionhelp). Message 616
constexpr uint32_t set_wheelie_help = 0x1947f0; // (bike, on) Wheelie help with the WheelingHelp settings; still works in the step but the game never sends it. Message 617
constexpr uint32_t set_lean_curve = 0x194820; // (bike, on) Uses another response curve for the fore and aft lean input (+0x244c8); never sent by the game. Message 618
constexpr uint32_t set_auto_lean = 0x194850; // (bike, bits) Rider leans by itself (aids/autoriderlrlean, autoriderfblean, sim/air_riderlrlean). Message 619
constexpr uint32_t set_auto_foot = 0x194880; // (bike, on) Foot out by itself (aids/autoriderdab). Message 620
constexpr uint32_t set_auto_sit = 0x1948b0; // (bike, on) Sits down by itself in corners (aids/autoridersit). Message 621
constexpr uint32_t set_lean_help = 0x1948e0; // (bike, bits, smooth) Lean help (aids/leanhelp, leanhelp_scale). Message 622
constexpr uint32_t set_stability_help = 0x194950; // (bike, on, strength) Stability help (aids/stabilityhelp, stabilityhelp_scale): adds balance torque. Message 623
constexpr uint32_t set_auto_clutch = 0x1949c0; // (bike, on) Automatic clutch (aids/autoclutch). Message 624
constexpr uint32_t set_shift_help = 0x1949f0; // (bike, on) Cuts and blips the throttle while shifting (aids/shifthelp). Message 625
constexpr uint32_t set_fresh_tyres = 0x194a20; // (bike, on) New tyres at every spawn (aids/autotyreschange). Message 626
constexpr uint32_t set_direct_steer = 0x194a50; // (bike, mode) Direct steering without the balance model (hardcore/directsteer). Message 627
constexpr uint32_t input_steer_torque = 0x194a80; // (bike, nm) Torque on the bars in direct steer mode 1. Message 628
constexpr uint32_t input_steer_angle = 0x194ac0; // (bike, deg) Wanted bar angle in direct steer modes 2 and 3. Message 629
constexpr uint32_t engine_reset = 0x194b00; // (bike) revs to idle, or to 0 with the engine off
constexpr uint32_t engine_renew = 0x194ba0; // (bike) engine heat, primary ratio and settings back to their start (likely)
constexpr uint32_t bike_pose = 0x194c70; // (bike, out, pose) matrices of all parts for a given pose
constexpr uint32_t rider_reset = 0x195870; // (bike) clears movement and forces of the rider body (likely)
constexpr uint32_t chassis_mass_set = 0x195bf0; // (bike) mass of the frame with the fuel in the tank, given to its body
constexpr uint32_t bike_bodies_place = 0x195db0; // (bike) puts the bodies in place and sets the joints there
constexpr uint32_t bike_reset = 0x196580; // (bike) clears all movement and works out the values of the setup (likely)
constexpr uint32_t bike_place = 0x1970b0; // (bike, x, z, heading, y) Puts the bike on the ground with speed zero and a fresh state but keeps fuel, tyres and temperatures; the game uses it for every reset. Message 603
constexpr uint32_t bike_start = 0x1982f0; // (id, ...) fills the tank, sets tyres, brakes and engine to their start and places the bike (likely)
constexpr uint32_t setup_from_bike = 0x198860; // (bike, out setup) copies the setup in use
constexpr uint32_t setup_get = 0x198aa0; // (bike, out) Reads the setup choices now stored in the bike. Message 575
constexpr uint32_t setup_out_of_range = 0x198ad0; // (bike, setup) 1 if a value does not exist for this bike
constexpr uint32_t setup_file_read = 0x198eb0; // (id, out setup, file) reads a setup file if it is for this bike; 0 = done
constexpr uint32_t setup_save = 0x1993d0; // (bike, setup, file) Writes a setup file (magic 0x459353c8, version 0x116, bike id, setup version, values). Message 572
constexpr uint32_t setup_to_bike = 0x199910; // (bike, setup) puts the values of a setup into the bike
constexpr uint32_t setup_apply = 0x199b80; // (bike, setup) Stores all setup choices in the bike; most take effect at the next spawn (603-605). Message 574
constexpr uint32_t setup_load = 0x199bb0; // (bike, out, file) Fills a setup from a setup file, or with the default setup when the name is empty. Message 571
constexpr uint32_t setup_fits = 0x199ea0; // (bike, file) Tells if a setup file belongs to this bike and setup version. Message 573
constexpr uint32_t setup_moves_parts = 0x19a000; // (unused, setup, other setup) 1 if they differ in a value that moves parts (likely)
constexpr uint32_t setup_apply_live = 0x19a100; // (bike, setup) Applies a setup without a spawn: rake, offsets, springs, preload, oil, ride height, dampers, pivot, length. Never sent by the game. Does nothing when only dampers, gears, brakes or electronics differ, and does not recalculate gear ratios, final ratio or brake pressure. Message 576
constexpr uint32_t bike_info_fill = 0x19a850; // (bike, setup, out) all setup choices of a bike with names and ranges
constexpr uint32_t bike_info = 0x19b560; // (bike, setup, out) All ranges and choices of the bike for the garage screen: steps, springs, gears, sprockets, tyre names, sets, brakes, maps, rpm limits, rider type. Message 577
constexpr uint32_t bike_status = 0x19b5b0; // (bike, out, front_set, rear_set) Engine and water temperature, thermostat, fuel, tyre surface temperature, wear, pressure, mud, ECU choices, dirt on the bike. Message 578
constexpr uint32_t tyres_new = 0x19b7e0; // (bike, front_set, rear_set) Makes the wear and dirt of a tyre set new; refused when the bike was made with keep_tyres. Message 579
constexpr uint32_t tyres_set_wear = 0x19b900; // (bike, front_set, front_wear, rear_set, rear_wear) Writes the wear of the three tread zones of a tyre set, used to bring a tyre back. Message 580
constexpr uint32_t bike_clean = 0x19b9e0; // (bike) Removes the mud from the bike (+0x24a28). Message 581
constexpr uint32_t wing_force = 0x19ba10; // (bike, point) force of a wing at a point
constexpr uint32_t wings_step = 0x19bd00; // (bike) force of both wings, if the bike has them
constexpr uint32_t air_drag = 0x19bd90; // wind on the bike
constexpr uint32_t wheel_soft_drag = 0x19c940; // (contact) drag of a wheel in water or a soft object
constexpr uint32_t wheels_soft_step = 0x19cb00; // (bike) wheels against water and soft objects
constexpr uint32_t mass_centre_add = 0x19cc20; // (kg*, centre*, body, kg) takes one more body into a common centre of mass
constexpr uint32_t bike_mass_centre = 0x19ccf0; // (bike) centre of mass with and without rider, wheelbase, trail; both wheels on the ground
constexpr uint32_t steering_balance = 0x19d3e0; // steering and balance
constexpr uint32_t drive_inertia = 0x19fd40; // (bike) double: inertia behind the clutch in this gear
constexpr uint32_t engine_step = 0x19fdc0; // the engine: throttle, curve, revs
constexpr uint32_t gear_change = 0x1a10e0; // (bike, gear, force) starts a shift; 1 = not possible
constexpr uint32_t gear_load = 0x1a11f0; // (bike) load on the gear that is in (likely)
constexpr uint32_t gear_speed_gap = 0x1a12c0; // (bike) difference in speed of the shafts for the new gear
constexpr uint32_t gear_engage_torque = 0x1a1340; // (bike, float dt) torque that brings both shafts to one speed in this step (likely)
constexpr uint32_t gearbox_step = 0x1a1400; // the gearbox
constexpr uint32_t fork_work_out = 0x1a2470; // (bike, float dt) travel, spring and damping of the fork
constexpr uint32_t fork_step = 0x1a2a40; // (bike, float dt) works the fork out and gives its force to the joint
constexpr uint32_t shock_work_out = 0x1a2a80; // (bike, float dt) travel, spring and damping of the rear shock
constexpr uint32_t shock_step = 0x1a3050; // (bike, float dt) works the shock out and gives its force to the joint
constexpr uint32_t tyre_force = 0x1a3090; // the forces of one tyre
constexpr uint32_t chain_step = 0x1a52c0; // (bike) pull of the chain at rear wheel and frame
constexpr uint32_t brakes_step = 0x1a5860; // (bike, float dt) brake torque, heating and cooling of both discs
constexpr uint32_t wheel_step = 0x1a5af0; // (bike, wheel, float dt) one wheel: 15 ground rays, soil, then the tyre
constexpr uint32_t rider_fall = 0x1a7ad0; // (bike) the rider falls off
constexpr uint32_t rider_fallen_step = 0x1a7c20; // (bike, float dt) lets the fallen rider slide
constexpr uint32_t rider_move_step = 0x1a8560; // (bike, float dt) rider on the bike: leans, sits, stands; he falls if he touches the ground
constexpr uint32_t auto_shift_step = 0x1ad4f0; // (bike) automatic gears: asks for a shift by revs
constexpr uint32_t shift_help_step = 0x1ad700; // (bike, float dt) closes throttle and pulls the clutch while shifting
constexpr uint32_t bike_forces = 0x1adb20; // (bike, float dt) all forces of one bike, before the step is solved
constexpr uint32_t bike_g_forces = 0x1aec40; // (bike, float dt) acceleration in g, seen from the bike
constexpr uint32_t bike_slide_rates = 0x1aed50; // (bike, float dt) slide and pitch with their speeds; adds the torque of the stability help
constexpr uint32_t rider_step = 0x1af440; // the rider's body, after the step
constexpr uint32_t bike_slipstream_set = 0x1af7d0; // (bike) the slipstream box behind the bike; 1 = bike is off the track
constexpr uint32_t steer_torque_calc = 0x1af8f0; // (bike) torque at the handlebar from front tyre and weights
constexpr uint32_t bike_after = 0x1afcf0; // (bike, float dt) reads the bodies back into the bike, after the step
constexpr uint32_t steer_average = 0x1b0b00; // (id, slot, 3 outs) three steering values averaged since the last call, starts anew (likely)
constexpr uint32_t bike_state = 0x1b0bd0; // (bike, out, reader) Complete live state for views, sound and plugins: 0x760 bytes with every part matrix, wheels, suspension, engine, rider, geometry and even suspension frequency and damping ratio. Message 606
constexpr uint32_t recorder_start = 0x1b2bb0; // + (bike) Outside 567-664: starts the built-in physics recorder of a bike, 50000 steps (100 s), takes 233 MB; never sent by the game. Message 665
constexpr uint32_t recorder_get = 0x1b2c10; // + (bike, out, n) Outside 567-664: one recorded step, 0x1234 bytes. Message 666
constexpr uint32_t recorder_count = 0x1b2cc0; // + (bike, out) Outside 567-664: number of recorded steps. Message 667
constexpr uint32_t recorder_step = 0x1b2d10; // + (bike) stores one step in the recorder of the bike, if it is on
constexpr uint32_t recorder_save = 0x1b3df0; // + (bike, file) Outside 567-664: writes the recording to a file: count, then 0x1234 bytes per step. Message 668
constexpr uint32_t cfg_ids = 0x1b3ef0; // (file, out_tyres, out_rider) Reads tyres/id and rider/id from a bike cfg. Message 608
constexpr uint32_t bikedesc_new = 0x1b3fc0; // (out, cfg, rules, tyres) Loads a bike description without physics (for menus and other riders). Message 630
constexpr uint32_t bikedesc_setup = 0x1b4060; // (desc, out) Default setup of a description. Message 631
constexpr uint32_t bikedesc_springs = 0x1b4250; // (desc, setup, out_front, out_rear) Suspension travel of a described bike for a setup. Message 632
constexpr uint32_t bikedesc_pose = 0x1b4330; // (desc, setup, pose, out) Matrices of all parts of a described bike for a setup and pose, without physics. Message 633
constexpr uint32_t bikedesc_info = 0x1b4530; // (desc, out) Info block of a description, as 577. Message 634
constexpr uint32_t bikedesc_free = 0x1b4570; // (desc) Frees a description. Message 635
constexpr uint32_t ride_corner_speed = 0x1b4610; // (bike, out, radius, bank) Speed the bike can hold in a corner, from its own grip and downforce; part of a computer rider the game does not use. Message 636
constexpr uint32_t ride_pedals_for = 0x1b47c0; // (bike, out, speed, accel) Throttle (0..1) or brake (-1..0) needed for a wanted acceleration at a speed; unused computer rider part. Message 637
constexpr uint32_t ride_brake_speed = 0x1b4ab0; // (bike, out, speed, distance) Highest speed now to be at a given speed after a distance; unused computer rider part. Message 638
constexpr uint32_t rider_gesture = 0x1b4cb0; // (bike, kind, which, v) Makes the rider celebrate, complain, raise an arm, do a trick or turn the head; send every frame. Message 602
constexpr uint32_t bike_average = 0x1b53c0; // (bike, slot, kind, ms) Keeps a running average of a vector in the bike, delivered in 606. Message 607
constexpr uint32_t fork_force = 0x1b54c0; // (bike, travel, out_total, out_spring) Fork force at a travel, for the suspension graph. Message 639
constexpr uint32_t fork_damping = 0x1b5600; // (bike, speed, out) Fork damper force at a speed, for the damper graph. Message 640
constexpr uint32_t shock_damping = 0x1b5810; // (bike, speed, out) Shock damper force at a speed. Message 641
constexpr uint32_t steer_damping = 0x1b5a20; // (bike, speed, out) Steering damper torque at a turning speed; never sent by the game. Message 642
constexpr uint32_t point_distance = 0x1b74a0; // (a, b) float: distance of two points
constexpr uint32_t joint_ball_gap = 0x1b74f0; // (joint) float: how far a ball joint is pulled apart
constexpr uint32_t joint_dball_stretch = 0x1b7530; // (joint) float: how much a rod joint is longer than it should be
constexpr uint32_t body_place = 0x1b7580; // (body, matrix, offset or 0) puts a physics body there and stops it
constexpr uint32_t body_matrix = 0x1b76e0; // (body, out matrix, offset or 0) where a physics body is
constexpr uint32_t pose_to_matrix = 0x1b77c0; // (pose, out matrix) place at +4 and rotation at +0x14 as a matrix
constexpr uint32_t pose_from_matrix = 0x1b7830; // (pose, matrix) the other way round
constexpr uint32_t cfg_read_double = 0x1b7880; // (cfg, double* out, format, ...) one number, path put together like printf
constexpr uint32_t cfg_read_curve = 0x1b7900; // (out, cfg, format, ...) a curve: numpoints and point0, point1, 
constexpr uint32_t shapes_read = 0x1b7a20; // (out shapes, cfg, part) collision balls and boxes from coll/<part>
constexpr uint32_t shapes_new = 0x1b7bb0; // (shapes, space, body, offset or 0, category) makes the balls and boxes in the physics
constexpr uint32_t shapes_set_collide = 0x1b7e90; // (shapes, bits) what all shapes of a part collide with
constexpr uint32_t shapes_place = 0x1b7ef0; // (shapes, centre) puts them in place about a new centre of mass
constexpr uint32_t shapes_place_matrix = 0x1b8020; // (shapes, matrix, base matrix) puts them in place with a moving part
constexpr uint32_t breakparts_read = 0x1b8280; // (parts, cfg) parts that can break off: name, joint, shapes
constexpr uint32_t breakparts_free = 0x1b8380; // (parts) frees the list
constexpr uint32_t breakparts_strength_read = 0x1b83a0; // (parts, cfg, place) their mass, damage levels and break force
constexpr uint32_t breakparts_delete = 0x1b8600; // (parts) takes them out of the physics and frees them
constexpr uint32_t breakparts_new = 0x1b8690; // (parts, world, space, category, kind, owner, bodies, count) makes them in the physics
constexpr uint32_t breakparts_set_collide = 0x1b8960; // (parts, bits) what they collide with
constexpr uint32_t breakparts_reset = 0x1b8a10; // (parts) all whole and back in place
constexpr uint32_t breakpart_detach = 0x1b8a70; // (parts, index, matrix, space, body) lets one break off with the speed of the body
constexpr uint32_t breakparts_hit = 0x1b8b70; // (parts, matrices, force, point, direction, speed, part) adds the damage of a hit
constexpr uint32_t breakparts_matrices = 0x1b8dc0; // (parts, matrices) matrices of all parts
constexpr uint32_t breakparts_step = 0x1b8e70; // (parts, matrices, space, bodies) damage levels, lets parts break off, reads loose ones
constexpr uint32_t breakparts_shapes_place = 0x1b9040; // (parts, centres) shapes of the parts that still hold
constexpr uint32_t breakparts_drag = 0x1b90d0; // (parts) slows loose parts in the air
constexpr uint32_t breakparts_state_get = 0x1b9180; // (parts, out) breakable parts of a car or kart, at most 15: name, broken or not, matrices
constexpr uint32_t tyre_ground_values = 0x1b9310; // (wetness, kind, .., row of the surface, out x6) grip and stiffness, mixed from dry and wet (likely)
constexpr uint32_t tyre_wear_grip = 0x1b9490; // (compound, wear, out) grip factor from the wear curve; 1 without a curve
constexpr uint32_t physics_worlds_create = 0x1b9560; // (step in ms, callback) makes the three physics worlds and the table of contact materials
constexpr uint32_t physics_worlds_destroy = 0x1b9890; // takes the three physics worlds down again
constexpr uint32_t track_load = 0x1ba450; // Loads the physics side of a track into a slot. Message 309
constexpr uint32_t track_unload = 0x1baf50; // Frees the physics side of a track. Message 311
constexpr uint32_t track_flat = 0x1bb050; // Makes a slot an endless flat plane instead of a track. Message 310
constexpr uint32_t weather_set = 0x1bb0a0; // Gives physics its weather. Message 369
constexpr uint32_t shelter_at = 0x1bb180; // (session, x, y, z, out) out = 0 under a roof of the track, else 1
constexpr uint32_t ground_line_values = 0x1bb2c0; // (session, x, z, y, out line, distance, offset, groove, marbles, water) track state at a place
constexpr uint32_t ground_probe = 0x1bb3a0; // (session, x, y, z, flags, out) ground point, normal, surface, wetness; flag 1: without line values
constexpr uint32_t ground_at = 0x1bb520; // Ground under a spot: point, normal, surface number, zone number, ruts included. Message 314
constexpr uint32_t centreline_point = 0x1bb570; // (track, line, distance, offset, out) World point at a distance and offset along a line (already in messages.inc). Message 312
constexpr uint32_t centreline_locate = 0x1bb5b0; // (track, x, z, ...) Nearest place on the centreline for a world point (already in messages.inc). Message 313
constexpr uint32_t groove_add = 0x1bb760; // (session, line, distance, offset, amount) a wheel wears the groove into the track
constexpr uint32_t marbles_add = 0x1bb910; // (session, line, distance, offset, amount, half width) a wheel leaves marbles
constexpr uint32_t marbles_remove = 0x1bb940; // (session, line, distance, offset, amount) a wheel clears marbles away
constexpr uint32_t water_push_away = 0x1bbaf0; // (session, line, distance, offset, amount) a wheel pushes water off the line
constexpr uint32_t water_add_block = 0x1bbc40; // Adds to the global wetness and to one block, never below 0. Message 342
constexpr uint32_t water_changes = 0x1bbcd0; // Wetness 0..1 plus bytes and flags for the picture. Message 343
constexpr uint32_t wheel_dig = 0x1bbde0; // a wheel digs into the ground
constexpr uint32_t line_info = 0x1bc060; // Segments of a line and its grid sizes. Message 346
constexpr uint32_t line_grid_size = 0x1bc0e0; // Columns, rows and block size of a line grid. Message 347
constexpr uint32_t terrain_size = 0x1bc130; // Terrain columns, rows and block size. Message 348
constexpr uint32_t gate_boxes_create = 0x1bc240; // Makes the solid boxes of the start gate, one per grid place. Message 371
constexpr uint32_t gate_boxes_enable = 0x1bc460; // Makes the whole start gate solid or not. Message 372
constexpr uint32_t pit_boxes_create = 0x1bc4b0; // Makes the solid boxes of the pit stalls. Message 373
constexpr uint32_t pit_boxes_enable = 0x1bc6d0; // Makes single pit boxes solid or not (on for a stall whose rider is in the pits). Message 374
constexpr uint32_t line_load = 0x1bc7d0; // Loads a line file (.tl) or makes an empty line. Message 360
constexpr uint32_t contact_pair_begin = 0x1bc810; // (pair) clears its sums before a step
constexpr uint32_t contact_pair_end = 0x1bc870; // (pair) averages the contacts of the step, counts the steps, keeps a new touch
constexpr uint32_t contact_pair_read = 0x1bc970; // (pair, reader, out) what one reader has not seen yet of this pair
constexpr uint32_t contact_pairs_begin = 0x1bcaa0; // (session) all 20 pairs, before a step
constexpr uint32_t contact_pairs_end = 0x1bcae0; // (session) all 20 pairs, after a step
constexpr uint32_t contact_pair_add = 0x1bcb20; // (session, tag, tag, material, material, speed, place, normal, slide) adds a contact to its pair
constexpr uint32_t contact_effects_read = 0x1bcc60; // (world, out, count, max, reader) Fetches the running and finished touches with materials, speed, point and normal, for dust, sparks and sound (0x1bcc60). Message 418
constexpr uint32_t riders_ghost_set = 0x1bcd40; // (world, on) Bikes and remote bikes pass through each other or not (group +0x6140, 0x18c8e0, 0x165a50). Message 419
constexpr uint32_t contact_log_age = 0x1bce70; // (world 1-3, ms) ends log entries untouched for 1 s and moves the world's clock on
constexpr uint32_t contact_log_next = 0x1bd0a0; // (world, cursor, out) Next finished hit of the log; returns 1 when there is none (0x1bd0a0). Message 422
constexpr uint32_t contact_tag_id = 0x1bd220; // (tag, out kind, out id) which vehicle a shape belongs to
constexpr uint32_t contact_material = 0x1bd2d0; // (tag, triangle, place) number in the table of contact materials; 0 = none
constexpr uint32_t contact_mass = 0x1bd580; // (tag, out) mass of the thing touched; 1 if it has none
constexpr uint32_t contact_damage = 0x1bd6a0; // (tag, material, material, speed, place, normal, slide) hands a hit to a car's or kart's parts
constexpr uint32_t contact_decide = 0x1bd880; // (session, shape, shape, contact, out) -1 ignore, 0 contact by materials, 1 plain contact
constexpr uint32_t contact_callback = 0x1be1c0; // (session, shape, shape) makes the contact joints of two shapes that are close
constexpr uint32_t physics_step = 0x1be3e0; // (session, float dt) one step of 2 ms
constexpr uint32_t physics_run = 0x1be8e0; // (session, int ms) as many steps as fit in this time
constexpr uint32_t world_slot = 0x1bec50; // (world 1-3) pointer to that world's data, 0 if the number is wrong
constexpr uint32_t car_slot_new = 0x1bec70; // (out id, world 1-3) room for a car in the table and in that world
constexpr uint32_t car_slot_delete = 0x1bed20; // (id) takes a car out of the table and its world's list
constexpr uint32_t car_object = 0x1bed60; // (id) pointer to the car, 0 if there is none
constexpr uint32_t remote_car_slot_new = 0x1bed90; // (out id, world 1-3) room for a car of another player
constexpr uint32_t remote_car_slot_delete = 0x1bee40; // (id) takes it out of the table and its world's list
constexpr uint32_t remote_car_object = 0x1bee80; // (id) pointer to the car of another player, 0 if there is none
constexpr uint32_t kart_slot_new = 0x1beeb0; // (out id, world 1-3) room for a kart in the table and in that world
constexpr uint32_t kart_slot_delete = 0x1bef60; // (id) takes a kart out of the table and its world's list
constexpr uint32_t kart_object = 0x1befa0; // (id) pointer to the kart, 0 if there is none
constexpr uint32_t remote_kart_slot_new = 0x1befd0; // (out id, world 1-3) room for a kart of another player
constexpr uint32_t remote_kart_slot_delete = 0x1bf080; // (id) takes it out of the table and its world's list
constexpr uint32_t remote_kart_object = 0x1bf0c0; // (id) pointer to the kart of another player, 0 if there is none
constexpr uint32_t bike_slot_new = 0x1bf0f0; // (out id, world 1-3) room for a bike in the table and in that world
constexpr uint32_t bike_slot_delete = 0x1bf1a0; // (id) takes a bike out of the table and its world's list
constexpr uint32_t bike_object = 0x1bf1e0; // (id) pointer to the bike, 0 if there is none
constexpr uint32_t ghost_slot_new = 0x1bf210; // (out id, world 1-3) room for a bike of another player
constexpr uint32_t ghost_slot_delete = 0x1bf2c0; // (id) takes it out of the table and its world's list
constexpr uint32_t ghost_object = 0x1bf300; // (id) pointer to the bike of another player, 0 if there is none
constexpr uint32_t slipstream_add = 0x1bf330; // (slipstream, session) hangs it in the world's list, so that others feel it
constexpr uint32_t slipstream_remove = 0x1bf350; // (slipstream, session) takes it out of the world's list
constexpr uint32_t setting_range_set = 0x1bf380; // (range, first value, step, last value, default click) also counts the clicks
constexpr uint32_t setting_value = 0x1bf3f0; // (range, click) value of a click of a setting, held within the range
constexpr uint32_t setting_offset = 0x1bf410; // (range, click) how far the value is from the default
constexpr uint32_t setting_is_wrong = 0x1bf430; // (range, click) 1 if there is no such click
constexpr uint32_t setting_is_over = 0x1bf450; // (last click, click) 1 if the click is out of range
constexpr uint32_t car_bodies_create = 0x1bf470; // (car) bodies, masses, shapes and joints of a car
constexpr uint32_t car_geom_load = 0x1bfd90; // (car, .., .., file) geometry of the car: axles, masses, wings, driver, places
constexpr uint32_t car_diff_load = 0x1c0110; // (out, cfg, block name) one differential from the car's file
constexpr uint32_t car_tyre_load = 0x1c0320; // (tyre, file) tyre with its Magic Formula numbers
constexpr uint32_t car_tyre_sets_load = 0x1c11e0; // (car, file) the tyre sets a car can have
constexpr uint32_t car_load = 0x1c1480; // (car, car file, tyre file) reads a car's physics
constexpr uint32_t car_take_off_track = 0x1c3d90; // (id) Switches bodies and shapes off, keeps the car (0x1c3d90). Message 431
constexpr uint32_t car_tyre_sets_list = 0x1c3f40; // (car) makes the list of names 'type number' of the tyre sets
constexpr uint32_t car_driveline_inertia = 0x1c4010; // (car, out) inertia the engine side feels in this gear
constexpr uint32_t car_gearbox_drag = 0x1c4070; // (car) friction of the gearbox's first shaft
constexpr uint32_t car_gear_up = 0x1c40a0; // (id) One gear up. Message 448
constexpr uint32_t car_gear_down = 0x1c40d0; // (id) One gear down. Message 449
constexpr uint32_t car_gear_set = 0x1c4100; // (id, gear) Wants a gear directly (H shifter). Message 450
constexpr uint32_t car_shift_allow = 0x1c4140; // (id, on) With gearbox type 2 a shift is refused (+0x25060 = 1) in gears 0-2 while this is 0 (0x1c50b0). Message 451
constexpr uint32_t car_auto_shift_step = 0x1c4170; // (car) asks for a gear up or down by engine speed
constexpr uint32_t car_shift_help_step = 0x1c4340; // (car, dt) works clutch and throttle for the driver during a gear change
constexpr uint32_t car_shift_begin = 0x1c4e80; // (car, gear) starts a gear change; 1 if not possible (to call, not to hook)
constexpr uint32_t car_gear_torque = 0x1c4f30; // (car) torque on the shaft behind the gear that is in (likely)
constexpr uint32_t car_gear_speed_gap = 0x1c4fb0; // (car) speed difference of the shafts for the gear going in
constexpr uint32_t car_synchro_torque = 0x1c5020; // (car, dt) torque that brings both shafts to one speed within the step
constexpr uint32_t car_gearbox_step = 0x1c50b0; // (car, dt) gearbox and clutch of a car for one step
constexpr uint32_t car_driveline_drag = 0x1c6590; // (car) friction of the shaft behind the gearbox
constexpr uint32_t wheel_brake_torque = 0x1c65c0; // (torque now, brake, speed, inertia, .., dt) brake torque that at most stops the wheel (likely)
constexpr uint32_t car_diff_step = 0x1c6690; // (car, dt) differential of a car with one driven axle
constexpr uint32_t car_diff4_begin = 0x1c6f40; // (car, 0 or 1 = axle, -1 = centre, ..) four-wheel drive: start values of one differential
constexpr uint32_t car_diff4_solve = 0x1c7080; // (car, 0 or 1 = axle, -1 = centre, dt) one differential; the game goes round all three 5 times
constexpr uint32_t car_diff4_apply = 0x1c7590; // (car, 0 or 1 = axle, -1 = centre, dt) hands the result to the wheels
constexpr uint32_t car_drive4_step = 0x1c7710; // (car, dt) differentials of a car with four driven wheels
constexpr uint32_t car_turbo_step = 0x1c7990; // (car, dt) speed and pressure of the turbo
constexpr uint32_t car_engine_step = 0x1c7b30; // (car, dt) engine torque, revs, limiter, starting and stalling
constexpr uint32_t car_engine_reset = 0x1c84b0; // (car) engine stopped, or idling if the clutch is automatic
constexpr uint32_t car_wheel_shapes_place = 0x1c85b0; // (car) puts the shapes of the wheels where the wheels are on the body
constexpr uint32_t car_wheel_hit = 0x1c8920; // (car, wheel, speed) adds a hit to what the wheel has taken
constexpr uint32_t car_axle_pose = 0x1c8950; // (car, axle, out, wheels) matrices of an axle and its wheels from travel and steering
constexpr uint32_t car_rollbar_force = 0x1c8bb0; // (car, axle, dt) anti-roll bar, from the difference in travel left and right
constexpr uint32_t car_axle_step = 0x1c8c30; // (car, axle, dt) springs and dampers of an axle
constexpr uint32_t car_rollbar_reset = 0x1c9b80; // (car, axle) anti-roll bar back to rest
constexpr uint32_t car_axle_reset = 0x1c9bc0; // (car, axle) springs and dampers as the setup says, at rest
constexpr uint32_t car_tyre_force = 0x1c9f60; // (car, wheel, dt) slip and forces of a tyre, put on the bodies
constexpr uint32_t car_wheel_step = 0x1cb740; // (car, wheel, dt) looks for the ground under a wheel in 15 points, then its forces
constexpr uint32_t car_wheel_reset = 0x1ccab0; // (car, wheel) wheel at rest, not touching
constexpr uint32_t car_steering_step = 0x1ccbe0; // (car, dt) turns the wheels, front and rear, towards the wanted angle
constexpr uint32_t car_ground_plane = 0x1cd000; // (car) plane through the four contact points
constexpr uint32_t car_aero_step = 0x1cd260; // (car, dt) drag, lift and diffuser, less in the slipstream of others
constexpr uint32_t car_wing_force = 0x1cdc10; // (car, wing, place) force of a wing at a place
constexpr uint32_t car_wing_step = 0x1ce0c0; // (car, wing, dt) force of a wing; none if it is broken off
constexpr uint32_t car_wing_reset = 0x1ce430; // (car, wing) wing as the setup says
constexpr uint32_t car_acceleration = 0x1ce4a0; // (car, dt) acceleration in g along the car's own axes
constexpr uint32_t car_slipstream_update = 0x1ce600; // (car) place, direction and strength of the slipstream it leaves for others
constexpr uint32_t car_driver_gestures_step = 0x1ce720; // (car, dt) what the driver's hands do: shifting, handbrake and more
constexpr uint32_t car_pit_stop_step = 0x1cec40; // (car, dt) refuels and changes the tyres once the time is up
constexpr uint32_t car_hold_step = 0x1cefe0; // (car, dt) while the car is held: brakes it and keeps the tyres at blanket temperature
constexpr uint32_t car_forces = 0x1cf1c0; // (car, dt) everything a car does before a physics step
constexpr uint32_t mass_add_placed = 0x1cfa00; // (total, mass, matrix, matrix) turns and moves a mass, then adds it to the total
constexpr uint32_t car_mass_update = 0x1cfa90; // (car, ..) mass and balance point of the body with fuel and driver
constexpr uint32_t car_acceleration_average = 0x1d0220; // (car) mean over 50 steps, kept in a ring of 50
constexpr uint32_t car_after = 0x1d0800; // (car, dt) reads everything back after a physics step
constexpr uint32_t car_telemetry_start = 0x1d22f0; // (id) Starts recording: 50,000 records of 0x197c bytes, 325 MB of memory. Message 476
constexpr uint32_t car_telemetry_read = 0x1d2350; // (id, out, index) Reads one record. Message 477
constexpr uint32_t car_telemetry_count = 0x1d2420; // (id, out) Number of records. Message 478
constexpr uint32_t car_telemetry_write = 0x1d2470; // (car) one more record of the running telemetry
constexpr uint32_t car_telemetry_save = 0x1d3310; // (id, file) Writes the recording to a file. Message 479
constexpr uint32_t car_pose_apply = 0x1d3410; // (car, out, pose) sets travel, steering and wheels from a pose and works out all matrices
constexpr uint32_t car_joints_place = 0x1d3f00; // (car) sets the anchors and lengths of all joints of the car
constexpr uint32_t car_place = 0x1d55f0; // (id, x, y, z, heading) Puts the car on the track, zeroes its inputs and switches its bodies on (0x1d55f0). Message 426
constexpr uint32_t car_reset = 0x1d6700; // (id) Makes it ready to drive: full tank as in the setup, normal temperatures, whole engine, tyres of the setup (0x1d6700). Message 427
constexpr uint32_t pit_service_start = 0x1d6c10; // (id, job) Starts a pit stop: fuel, tyres, repair, worked off by the step (0x1d6c10, 0x1cec40). Message 428
constexpr uint32_t pit_service_progress = 0x1d6d70; // (id, active, done, total) How far the pit stop is. Message 429
constexpr uint32_t car_hold = 0x1d6e00; // (id, on) Pins the car where it stands, for a start grid. Message 430
constexpr uint32_t car_setup_read = 0x1d6ea0; // (car, out) the setup the car has now
constexpr uint32_t car_setup_get = 0x1d71f0; // (id, out) Reads the setup in use (0x1d6ea0). Message 436
constexpr uint32_t car_setup_file_read = 0x1d7220; // (id, out, file) reads a setup file; 1 if it is wrong or of another car
constexpr uint32_t car_setup_save = 0x1d76d0; // (id, setup, file) Writes a setup file (0x1d76d0). Message 433
constexpr uint32_t car_setup_write = 0x1d7ba0; // (car, setup) puts the clicks of a setup into the car
constexpr uint32_t car_setup_set = 0x1d7ef0; // (id, setup) Applies a setup (0x1d7ba0). Message 434
constexpr uint32_t car_setup_differs = 0x1d7f20; // (car, setup, setup) 1 if the two are not the same
constexpr uint32_t car_setup_change = 0x1d8200; // (id, setup) Applies a setup only when it differs and refreshes fuel, tyres and suspension (0x1d8200). Message 435
constexpr uint32_t car_setup_load = 0x1d8880; // (id, out, file) Reads a setup file into a setup block (0x1d8880). Message 432
constexpr uint32_t car_info_fill = 0x1d8cd0; // (car, setup or 0, out) what the setup page shows about a car
constexpr uint32_t car_info = 0x1d9b90; // (id, setup, out) Ranges, names and numbers of steps for every setup value: what a garage screen needs (0x1d8cd0). Message 437
constexpr uint32_t car_condition_get = 0x1d9be0; // (id, out, set) Temperatures, engine state, fuel, and heat and wear of a tyre set (0x1d9be0). Message 438
constexpr uint32_t car_tyres_renew = 0x1d9f90; // (id, set) Clears heat and wear of one tyre set. Message 439
constexpr uint32_t car_tyre_wear_set = 0x1da060; // (id, set, values) Sets the three wear values of each tyre of a set (0x1da060). Message 440
constexpr uint32_t car_distance_reset = 0x1da260; // (id) Sets the travelled distance (+0x3df88) to 0. Message 441
constexpr uint32_t car_steer = 0x1da290; // (id, value) Steering. Message 442
constexpr uint32_t car_rear_steer = 0x1da2f0; // (id, direction) Turns the rear axle, for cars with steer/rear/speed in the file. Message 443
constexpr uint32_t car_throttle = 0x1da340; // (id, value) Gas. Message 444
constexpr uint32_t car_brake = 0x1da3a0; // (id, value) Foot brake. Message 445
constexpr uint32_t car_clutch = 0x1da400; // (id, value) Clutch. Message 446
constexpr uint32_t car_handbrake = 0x1da460; // (id, value) Hand brake. Message 447
constexpr uint32_t car_brake_balance = 0x1da4c0; // (id, value) Moves the brake balance while driving. Message 452
constexpr uint32_t car_wing_move = 0x1da520; // (id, direction) Moves the movable wing (file: Wing%d/Movable and MoveVelocity), for a wing that opens on straights (0x1da520). Message 453
constexpr uint32_t car_pit_limiter_toggle = 0x1da570; // (id, speed) Pit speed limiter on or off, only with ECU/PitLimiter in the file. Message 454
constexpr uint32_t car_starter = 0x1da620; // (id, on) Holds the starter button. Message 455
constexpr uint32_t car_delete = 0x1da650; // (id) Removes a car with bodies, joints and shapes. Message 425
constexpr uint32_t car_steering_force_take = 0x1da730; // (id, reader, out, out) mean force on the steering since this reader's last call (likely)
constexpr uint32_t car_auto_gears = 0x1da7d0; // (id, on) Automatic gear changes (+0x3df9c). Message 464
constexpr uint32_t car_abs = 0x1da800; // (id, on) Helps against locked wheels (+0x3dfdc). Message 465
constexpr uint32_t car_traction_control = 0x1da830; // (id, on) Helps against spinning wheels (+0x3dfec). Message 466
constexpr uint32_t car_unused_aid = 0x1da860; // (id, on) Stored at +0x3dff0 and never read by any function: no effect. Message 467
constexpr uint32_t car_auto_clutch = 0x1da890; // (id, on) Automatic clutch between AutoClutch/MinRPM and MaxRPM (+0x3df90). Message 468
constexpr uint32_t car_shift_help = 0x1da8c0; // (id, on) Lifts gas and works the clutch at gear changes (+0x3dfa0). Message 469
constexpr uint32_t car_fresh_tyres = 0x1da8f0; // (id, on) Tyres lose their wear at every reset and pit stop (+0x3dff4), unless the tyre flag of 424 is set. Message 470
constexpr uint32_t car_state_get = 0x1da920; // (id, out, reader) Everything needed to draw and hear the car (0x1da920). Message 458
constexpr uint32_t car_wheel_positions = 0x1dc420; // (id, out, out2) Two values per axle side from the suspension geometry: the lowest points for ride height and balance (0x1dc420). Message 459
constexpr uint32_t car_mass_and_balance = 0x1dc950; // (id, out x5) Mass and its share per wheel, axle and side, with fuel, driver and ballast (0x1dc950). Message 460
constexpr uint32_t car_data_setup_default = 0x1dd080; // (id, out) Standard setup of loaded car data (0x1dd080). Message 472
constexpr uint32_t car_data_geometry = 0x1dd500; // (id, ...) Matrices of the parts for a given setup, to draw the standing car (0x1dd500). Message 473
constexpr uint32_t car_data_info = 0x1dda30; // (id, setup, out) Like 437 for loaded data. Message 474
constexpr uint32_t car_data_delete = 0x1dda70; // (id) Frees loaded car data. Message 475
constexpr uint32_t car_driver_gesture = 0x1ddaf0; // (id, part, gesture, value) Starts or ends a movement of the driver, same shape as the bike message 602 (0x1ddaf0, played by 0x1ce720). Message 456
constexpr uint32_t car_wiper = 0x1ddc60; // (id, speed) Chooses the wiper speed; the phase goes to the state at +0x1814. Message 457
constexpr uint32_t car_average_new = 0x1ddca0; // (id, slot, what, samples) Lets the engine average a value over the last steps, as a calm camera needs it (0x1ddca0). Message 461
constexpr uint32_t car_file_tyres_id = 0x1ddd40; // (file, out) Reads which tyre id a car file wants. Message 462
constexpr uint32_t car_suspension_ratios = 0x1ddfc0; // (car) motion ratios of springs and dampers, by moving each axle in 20 steps
constexpr uint32_t car_new = 0x1de5f0; // (out, world, car, tyres, expected, tyre_flag, callback) Makes a fully simulated car (0x1de5f0, bodies in 0x1bf470). Message 424
constexpr uint32_t car_data_new = 0x1dea00; // (out, car, tyres) Loads a car without a world, for a garage (0x1dea00). Message 471
constexpr uint32_t remote_car_new = 0x1deb50; // (out, world, car, tyres, expected) Makes a car that follows given states: one body with collision shapes (0x1deb50). Message 405
constexpr uint32_t remote_car_forces = 0x1df020; // (car, dt) pulls the car of another player towards where it should be
constexpr uint32_t remote_car_set_state = 0x1e0110; // (id, state) Gives a remote car its new place, speeds and wheels; hides it when the first int is 0 (0x1e0110). Message 406
constexpr uint32_t remote_car_delete = 0x1e0970; // (id) Removes a remote car with body and shapes. Message 408
constexpr uint32_t remote_car_get_state = 0x1e0a00; // (id, out) Reads back the current state (0x1e0a00). Message 407
constexpr uint32_t remote_car_after = 0x1e0b40; // (car) reads place, speed and wheels back after a physics step
constexpr uint32_t remote_car_setup_set = 0x1e0dc0; // (id, setup) Applies a setup to a remote car. Message 409
constexpr uint32_t remote_car_setup_get = 0x1e0e00; // (id, setup) Reads the setup of a remote car. Message 410
constexpr uint32_t curve_value = 0x1e0e40; // (curve, x, out) value of a curve; its kind: 1 steps, 2 straight lines, 4 smooth
constexpr uint32_t number_sign = 0x1e1160; // (number) -1, 0 or 1
constexpr uint32_t car_tyre_best_slip = 0x1e1190; // (tyre, in, out) slip and angle at which a car's tyre grips most (likely)
constexpr uint32_t car_tyre_formula = 0x1e1490; // (tyre, in, out) Magic Formula of cars and karts: forces and moments
constexpr uint32_t tyre_best_slip = 0x1e2210; // (tyre+0xc0, in, out) stiffness of a bike's tyre and the slip and angle where it grips most
constexpr uint32_t tyre_side_force_plain = 0x1e2540; // (tyre+0xc0, in and out) side force of a bike's tyre without slip along (likely)
constexpr uint32_t tyre_side_force = 0x1e28d0; // (tyre+0xc0, in and out) side force of a bike's tyre with slip along (likely)
constexpr uint32_t tyre_formula = 0x1e2ad0; // (tyre+0xc0, {slip, angle, camber, load, speed}, out) forces and moments of a bike's tyre
constexpr uint32_t fork_hinge_angle = 0x1e34a0; // (bike+0x4c, length, out) angle of a front suspension that turns on a hinge; 1 if impossible
constexpr uint32_t rear_linkage_place = 0x1e36f0; // (out, bike+0x4c, chassis, swingarm, joint, joint) matrices of the links, ends of the shock
constexpr uint32_t rear_linkage_solve = 0x1e39b0; // (bike+0x4c, rest, chassis, swingarm, out x5) links and shock of the rear; 1 if impossible
constexpr uint32_t rear_swingarm_angle = 0x1e3e50; // (bike+0x4c, pivot 0-1, shock length, rest, out) swingarm angle; 1 if impossible
constexpr uint32_t rear_ratio_table_make = 0x1e5970; // (bike+0x4c, pivot 0-1, swingarm length, .., .., out) lever ratio and direction at 100 points
constexpr uint32_t rear_ratio_at = 0x1e5c20; // (bike, travel 0-1, out direction or 0) lever ratio of the rear suspension at a point of its travel
constexpr uint32_t car_axle_geom_load = 0x1e5d40; // (axle, cfg, name) geometry of one axle from the car's file
constexpr uint32_t car_steer_draglink_solve = 0x1e6830; // (car, axle, matrix) wheel angles of a solid axle steered by a drag link
constexpr uint32_t car_steer_rods_solve = 0x1e7380; // (car, axle, 0 front or 1 rear steering) wheel angles of a solid axle with a rod to each wheel
constexpr uint32_t car_steer_rack_solve = 0x1e7990; // (car, axle, matrix) wheel angles from where the steering rack stands
constexpr uint32_t car_axle_solve = 0x1e7f40; // (car, axle, matrix, out) all links of an axle, for all four kinds of axle
constexpr uint32_t car_steering_force_add = 0x1eb1e0; // (car) adds the forces of the wheels on the steering to the sums of the three readers (likely)
constexpr uint32_t line_file_free = 0x1ec520; // (line) frees what line_file_read made
constexpr uint32_t line_file_read = 0x1ec560; // (line, file) reads a .tl file: 'TL ', count, pairs of distance and offset
constexpr uint32_t line_offset_find = 0x1ec680; // (line, distance, out) side offset of the line at a distance along the centreline
constexpr uint32_t line_point_find = 0x1ec7a0; // (line, distance, out) world place of the line at a distance along the centreline
constexpr uint32_t line_path_point = 0x1ec980; // (line, own distance, out) world place at a distance along the line itself
constexpr uint32_t line_path_direction = 0x1ecac0; // (line, own distance, out) direction of the line there, over 1 m
constexpr uint32_t line_segments_fit = 0x1ecb40; // (line, list, from, to, ..) cuts a stretch into straights and bends
constexpr uint32_t line_segments_make = 0x1ed6f0; // (line, list) the whole line as straights and bends
constexpr uint32_t line_segments_nearest = 0x1ed760; // (list, x, z, out segment, out) nearest place on the segments
constexpr uint32_t line_segments_next = 0x1edeb0; // (list, segment, out number, out) the segment after this one, round to the first
constexpr uint32_t line_segments_free = 0x1edf60; // (list) frees the segments
constexpr uint32_t line_free = 0x1edf90; // Frees a loaded line. Message 362
constexpr uint32_t line_new = 0x1ee080; // (track, out id, file, ..) reads a line file into the table of 100 lines
constexpr uint32_t line_nearest = 0x1ee320; // Nearest place on a line for a world point (function 0x1ed760 only skimmed). Message 363
constexpr uint32_t line_next_segment = 0x1ee360; // Next segment of a line: type, length, signed radius, one more value. Message 364
constexpr uint32_t line_points = 0x1ee3c0; // All points of a line in world space. Message 368
constexpr uint32_t noise_normalise = 0x1ee490; // (xy) makes a direction of two numbers 1 long
constexpr uint32_t noise_start = 0x1ee4f0; // fills the tables of the noise functions
constexpr uint32_t fixed_to_number = 0x1ee660; // (int) a stored track value (16.16) as a float
constexpr uint32_t number_to_fixed = 0x1ee680; // (float) a float as a stored track value (16.16)
constexpr uint32_t fixed_add = 0x1ee6b0; // (a, b) sum of two stored values, held at the limits
constexpr uint32_t line_grid_add = 0x1ee6f0; // (grid, data, distance, offset, line length, amount, marks) adds to the four cells round a place
constexpr uint32_t line_grid_add_wide = 0x1eea10; // (grid, data, distance, offset, line length, amount, half width, marks) adds across a width
constexpr uint32_t line_grid_value = 0x1eecb0; // (grid, data, distance, offset, out) value between the cells
constexpr uint32_t track_groove_at = 0x1eee90; // (track, line, distance, offset) groove there, 0 to 1
constexpr uint32_t track_marbles_at = 0x1eef80; // (track, line, distance, offset) marbles there, 0 to 1
constexpr uint32_t track_water_at = 0x1ef070; // (track, line, distance, offset) water there, 0 to 1
constexpr uint32_t track_groove_add = 0x1ef190; // (track, line, distance, offset, amount) adds groove and marks the block as changed
constexpr uint32_t track_groove_set_block = 0x1ef230; // (track, line, values, block) puts in the values of one block
constexpr uint32_t track_groove_set_loaded = 0x1ef2c0; // (track, line, values, block) one block of the state that a reset goes back to
constexpr uint32_t track_groove_add_block = 0x1ef330; // (track, line, values, block) adds the values of one block
constexpr uint32_t track_groove_reset = 0x1ef400; // (track) groove back to as it was loaded
constexpr uint32_t track_marbles_add = 0x1ef480; // (track, line, distance, offset, amount, half width) adds marbles, marks the block as changed
constexpr uint32_t track_marbles_remove = 0x1ef530; // (track, line, distance, offset, amount) takes marbles away
constexpr uint32_t track_marbles_set_block = 0x1ef5e0; // (track, line, values, block) puts in the values of one block
constexpr uint32_t track_marbles_set_loaded = 0x1ef670; // (track, line, values, block) one block of the state that a reset goes back to
constexpr uint32_t track_marbles_add_block = 0x1ef6e0; // (track, line, values, block) adds the values of one block
constexpr uint32_t track_marbles_reset = 0x1ef7c0; // (track) marbles back to as they were loaded
constexpr uint32_t track_water_remove = 0x1ef840; // (track, line, distance, offset, amount) takes water away
constexpr uint32_t track_water_set_block = 0x1ef8f0; // (track, line, values, block) puts in the values of one block
constexpr uint32_t track_water_set_loaded = 0x1ef980; // (track, line, values, block) one block of the state that a reset goes back to
constexpr uint32_t track_water_add_block = 0x1ef9f0; // (track, line, values, block) adds the values of one block
constexpr uint32_t track_water_change = 0x1efad0; // (track, amount) rain (more) or drying (less) everywhere at once
constexpr uint32_t track_water_set = 0x1efc50; // (track, 0 to 1) the same water everywhere
constexpr uint32_t track_water_reset = 0x1efd00; // (track) water back to as it was loaded
constexpr uint32_t track_groove_picture = 0x1efdb0; // (track, line, out bytes, out changed blocks) groove as a picture, one byte a cell
constexpr uint32_t track_marbles_picture = 0x1eff40; // (track, line, out bytes, out changed blocks) marbles as a picture, one byte a cell
constexpr uint32_t track_water_picture = 0x1f00d0; // (track, line, out bytes, out changed blocks) water as a picture, one byte a cell
constexpr uint32_t track_line_info = 0x1f0240; // (track, line, out x7) number of segments, the segments, measures of its grid
constexpr uint32_t track_line_grid_size = 0x1f0440; // (track, line, out x4) columns, rows, 4 and rows of a block; all 0 without grids
constexpr uint32_t track_grid_widths_free = 0x1f04c0; // (track) frees the tables of the edges of its four line grids
constexpr uint32_t track_groove_load = 0x1f0530; // (track, file) reads a .grv as the state to start from
constexpr uint32_t track_groove_save = 0x1f0620; // (track, file) writes the groove of now as .grv
constexpr uint32_t track_groove_load_live = 0x1f0710; // (track, file) reads a .grv into the running track
constexpr uint32_t track_marbles_load = 0x1f0850; // (track, file) reads a .mrb as the state to start from
constexpr uint32_t track_marbles_save = 0x1f0940; // (track, file) writes the marbles of now as .mrb
constexpr uint32_t track_marbles_load_live = 0x1f0a30; // (track, file) reads a .mrb into the running track
constexpr uint32_t track_water_load = 0x1f0b60; // (track, file) reads a .wet as the state to start from
constexpr uint32_t track_water_save = 0x1f0c80; // (track, file) writes the water of now as .wet
constexpr uint32_t terrain_size_read = 0x1f0da0; // (track, out ..) columns, rows and blocks of the ground, size of a block
constexpr uint32_t track_changes_take = 0x1f0df0; // (track, what, out marks, range or 0) blocks changed since last time; clears the marks
constexpr uint32_t bend_angle = 0x1f1100; // (out, length, radius) angle of a bend, in degrees
constexpr uint32_t track_line_length = 0x1f1150; // (track, out) length of the centreline
constexpr uint32_t segment_direction = 0x1f11d0; // (track, out along, out across, segment, distance in it) directions of the centreline
constexpr uint32_t segment_point = 0x1f12e0; // (line, out xz, segment, distance in it, offset) world place
constexpr uint32_t ground_mesh_hits = 0x1f1420; // (track, node, x, z) all heights of the ground mesh there, at most 10, kept in the track
constexpr uint32_t ground_mesh_nearest = 0x1f1740; // (track, out height, normal, surface, zone, x, z, y) of all heights there the one nearest to y
constexpr uint32_t ground_mesh_below = 0x1f1870; // (track, out height, normal, surface, zone, x, z, y) highest one at most 0.5 m above y; 0 if none
constexpr uint32_t ground_point = 0x1f19a0; // height and slope of the ground at a point
constexpr uint32_t terrain_surface_at = 0x1f1f90; // (track, out surface, out zone, x, z) surface of the ground there, ruts included; 1 outside
constexpr uint32_t track_line_point = 0x1f2670; // (track, line, distance, offset, out) world place and directions of a place on a line
constexpr uint32_t segment_locate = 0x1f29d0; // (line, segment, x, z, out distance, out offset, out share) 1 if it lies beside the segment
constexpr uint32_t track_line_locate = 0x1f2d30; // (track, x, z, with y, y, flags, out line, distance, offset) nearest line; 1 if there is none
constexpr uint32_t line_position = 0x1f3320; // (line, distance, offset, out x, out z) world place, without height
constexpr uint32_t line_position_height = 0x1f3440; // (line, distance, offset, out xyz) world place with height
constexpr uint32_t track_line_values = 0x1f35b0; // (track, x, z, y, out line, distance, offset, groove, marbles, water) all at one place
constexpr uint32_t box_half_sizes = 0x1f36d0; // (box) half sizes of a turned box along the world's axes
constexpr uint32_t soft_obstacle_prepare = 0x1f3840; // (obstacle) matrices and limits from its place, size and axes
constexpr uint32_t soft_obstacle_add = 0x1f3920; // (track, material, softness, size, place, axes) one more thing that brakes who runs into it
constexpr uint32_t box_overlap = 0x1f3ae0; // (box, box, out low, out high) common part of two turned boxes; 1 if there is none
constexpr uint32_t soft_obstacle_hits = 0x1f3d00; // (track, box, callback) calls back for each soft obstacle the box is in
constexpr uint32_t line_check_open = 0x1f4070; // (line) looks whether the line is open or closes to a circle
constexpr uint32_t line_prepare = 0x1f4130; // (line) distances, matrices and length after reading
constexpr uint32_t line_read = 0x1f43d0; // (line, file) one line of the track's file, with its segments
constexpr uint32_t line_grid_read = 0x1f4580; // (grid, file, length) grid of a line from the track's file
constexpr uint32_t soft_obstacles_read = 0x1f46e0; // (track, file) the soft obstacles from the track's file
constexpr uint32_t track_trp_read = 0x1f48e0; // (track, file) ground with mesh and lines from a .trp
constexpr uint32_t track_trh_read = 0x1f51d0; // (track, file) ground as heights from a .trh
constexpr uint32_t terrain_dig = 0x1f5d40; // (track, x, z, amount) digs a rut, by surface and wetness; comes into the ground later
constexpr uint32_t track_ruts_set_block = 0x1f61a0; // (track, values, block) puts in the ruts of one block
constexpr uint32_t track_ruts_add_block = 0x1f6340; // (track, values, block) adds the ruts of one block
constexpr uint32_t track_ruts_reset = 0x1f6530; // (track) ruts back to as they were loaded
constexpr uint32_t track_ruts_picture = 0x1f6630; // (track, out bytes, out changed blocks) ruts as a picture
constexpr uint32_t track_ruts_load = 0x1f67d0; // (track, file) reads a .dfm as the state to start from
constexpr uint32_t track_ruts_save = 0x1f68c0; // (track, file) writes the ruts of now as .dfm
constexpr uint32_t track_ruts_load_live = 0x1f69b0; // (track, file) reads a .dfm into the running track
constexpr uint32_t line_grid_new = 0x1f7480; // (grid, with pending) memory for groove, marbles and water of a line
constexpr uint32_t track_extra_load = 0x1f7840; // (track, file) keeps a file of at most 100 bytes; the game itself never gives one
constexpr uint32_t track_extra_get = 0x1f78f0; // (track, out, out size) hands out those bytes
constexpr uint32_t track_ground_load = 0x1f7930; // (track, ground, grv, mrb, wet, dfm, pending, light, extra) the whole ground of a track
constexpr uint32_t track_meshes_free = 0x1f7cc0; // (track) frees the ground meshes
constexpr uint32_t track_line_free = 0x1f7d90; // (line) frees the segments of a line
constexpr uint32_t track_data_free = 0x1f7dc0; // (track) frees meshes, heights and lines
constexpr uint32_t line_grid_free = 0x1f7f00; // (grid) frees groove, marbles and water of a line
constexpr uint32_t track_free = 0x1f8120; // (track) frees everything of the track
constexpr uint32_t noise_at = 0x1f8240; // (xy) smooth noise at a place
constexpr uint32_t noise_at_xy = 0x1f8460; // (x, y) the same with two numbers
constexpr uint32_t surface_bumps = 0x1f8480; // (out, surface, x, z) height of the small bumps of a surface: four waves of noise
constexpr uint32_t track_ground_at = 0x1f8520; // (track, x, y, z, flags, out) ground with bumps, normal, surface and wetness
constexpr uint32_t menu_pointer_over = 0x1f8980; // (rect, thing) 1 if the mouse is over it and nothing else took it; then it is the one
constexpr uint32_t menu_sprite_load = 0x1f89d0; // (name, out) picture from the menu folder
constexpr uint32_t menu_font_load = 0x1f8a30; // (out, name) font from the menu folder
constexpr uint32_t menu_text_draw = 0x1f8aa0; // (down, text, colour, rect, style) a text in a menu
constexpr uint32_t menu_text_width = 0x1f8be0; // (font, size, text) width of a text
constexpr uint32_t menu_sound_load = 0x1f8c10; // (out number, file) sound from the menu folder; the same file counts users
constexpr uint32_t menu_sound_free = 0x1f8d90; // (number) one user less; frees it with the last
constexpr uint32_t menu_sound_play = 0x1f8e30; // (number) stops the other menu sounds and plays this one
constexpr uint32_t text_get = 0x1f8ef0; // + gives the text of a key in the current language (1 = missing). Message 257
constexpr uint32_t button_load = 0x1f8fc0; // + (button) its pictures and font
constexpr uint32_t button_free = 0x1f9050; // + (button) frees its pictures and font
constexpr uint32_t button_input = 0x1f9090; // + (button, repeat, out {over, held, clicks}) mouse for one frame; repeat: clicks go on while held
constexpr uint32_t slider_load = 0x1f92e0; // + (slider) its pictures and arrow buttons
constexpr uint32_t slider_position_get = 0x1f94a0; // + (slider, out) step it stands at
constexpr uint32_t slider_position_set = 0x1f94c0; // + (slider, step) puts it there
constexpr uint32_t slider_limits_set = 0x1f9530; // + (slider, {lowest, highest}) steps it may move between
constexpr uint32_t slider_input = 0x1f95f0; // + (slider, .., out changed) mouse and wheel for one frame
constexpr uint32_t slider_steps_set = 0x1f9890; // + (slider, steps) number of steps
constexpr uint32_t slider_free = 0x1f98f0; // + (slider) frees its pictures
constexpr uint32_t menu_get = 0x1f9940; // + (menu id) pointer to a menu, 0 if there is none
constexpr uint32_t menu_event = 0x1f9980; // + (menu, event, value, element or 0) everything the player does in a menu goes through here. The name of the element begins 4 bytes into it
constexpr uint32_t guide_rect = 0x1f9a30; // + (out rect) place of the help balloon; 0 while one shows
constexpr uint32_t guide_input = 0x1f9da0; // + a click on the help balloon tells its menu (event 0x14)
constexpr uint32_t guide_draw = 0x1f9e20; // + draws the help balloon with its text and arrow
constexpr uint32_t element_slider_input = 0x1fa390; // + (element) mouse for a slider for one frame, sends its event
constexpr uint32_t element_slider_get = 0x1fa410; // + (element, out) step the slider stands at
constexpr uint32_t element_slider_set = 0x1fa430; // + (element, step) puts the slider there and sends the event
constexpr uint32_t element_slider_steps = 0x1fa460; // + (element, steps) number of steps of a slider
constexpr uint32_t element_slider_limits = 0x1fa480; // + (element, {lowest, highest}) steps a slider may move between
constexpr uint32_t list_input = 0x1fa4b0; // + (list, out {.., clicked, row, double click, column}) mouse and wheel for a list for one frame
constexpr uint32_t tab_input = 0x1fa6f0; // + (tab, out) mouse for a tab for one frame
constexpr uint32_t bitmap_load = 0x1fa790; // + (bitmap) its picture
constexpr uint32_t bitmap_free = 0x1fa7b0; // + (bitmap) frees its picture
constexpr uint32_t bitmap_change = 0x1fa7d0; // + (bitmap, file, skin) puts another picture in
constexpr uint32_t element_bitmap_load = 0x1fa810; // + (element) its picture
constexpr uint32_t element_bitmap_free = 0x1fa830; // + (element) frees its picture
constexpr uint32_t element_bitmap_change = 0x1fa850; // + (element, file, skin) puts another picture in
constexpr uint32_t checkbox_input = 0x1fa870; // + (checkbox, out) mouse for a tick box for one frame
constexpr uint32_t radio_clear = 0x1fa920; // + (radio) switches it off
constexpr uint32_t radio_input = 0x1fa940; // + (radio, out) mouse for a radio button for one frame
constexpr uint32_t element_list_input = 0x1fa9e0; // + (element) list and its slider for one frame, sends the events
constexpr uint32_t element_button_input = 0x1fab00; // + (element) button for one frame, sends the click
constexpr uint32_t tab_clear = 0x1fab60; // + (tab) no longer the chosen one
constexpr uint32_t element_tab_clear = 0x1fab80; // + (element, group) clears the tab if it is of this group
constexpr uint32_t element_tab_input = 0x1fabf0; // + (element) tab for one frame; a click chooses it and sends the event
constexpr uint32_t element_tab_select = 0x1faca0; // + (element) chooses this tab and clears the others of its group
constexpr uint32_t spin_input = 0x1fad30; // + (spin, out) both arrow buttons of a spin box for one frame
constexpr uint32_t element_spin_input = 0x1fadd0; // + (element) spin box for one frame, sends the clicks
constexpr uint32_t element_checkbox_input = 0x1fae70; // + (element) tick box for one frame, sends the event
constexpr uint32_t element_checkbox_get = 0x1faee0; // + (element, out) ticked or not
constexpr uint32_t element_radio_clear = 0x1faf00; // + (element, group) clears the radio button if it is of this group
constexpr uint32_t element_radio_input = 0x1faf50; // + (element) radio button for one frame, sends the event
constexpr uint32_t element_radio_select = 0x1fb000; // + (element) chooses this one and clears the others of its group
constexpr uint32_t editbox_focus = 0x1fb080; // + (edit box) starts typing in it
constexpr uint32_t editbox_wrap = 0x1fb180; // + (edit box, from character, from line) breaks its text into lines
constexpr uint32_t editbox_set_text = 0x1fb350; // + (edit box, text) puts a text in
constexpr uint32_t editbox_copy_text = 0x1fb530; // + (edit box, size, out) copies its text
constexpr uint32_t editbox_append = 0x1fb570; // + (edit box, text, colour) adds a text at the end
constexpr uint32_t editbox_line_of = 0x1fb6c0; // + (edit box, character) line this character stands in
constexpr uint32_t editbox_width_to = 0x1fb700; // + (edit box, line, letters) width of the first letters of a line
constexpr uint32_t editbox_line_length = 0x1fb790; // + (edit box, line) letters of a line
constexpr uint32_t editbox_line_get = 0x1fb810; // + (edit box, line, out, out colour) copies one line
constexpr uint32_t editbox_input = 0x1fb8e0; // + (edit box, ..) mouse and keys for one frame
constexpr uint32_t element_editbox_input = 0x1fc1e0; // + (element) edit box and its slider for one frame, sends the events
constexpr uint32_t element_editbox_set = 0x1fc2e0; // + (element, text) puts a text in
constexpr uint32_t element_editbox_get = 0x1fc300; // + (element, size, out) copies the text
constexpr uint32_t element_editbox_append = 0x1fc320; // + (element, text, colour) adds a text at the end
constexpr uint32_t element_editbox_flag = 0x1fc340; // + (element) switches one option of the edit box on
constexpr uint32_t element_editbox_focus = 0x1fc360; // + (element) starts typing in it
constexpr uint32_t element_editbox_limit = 0x1fc380; // + (element, letters) most letters one can type
constexpr uint32_t list_sort_rows = 0x1fc3b0; // + (list) puts the rows in order by the chosen column
constexpr uint32_t list_row_add = 0x1fc5d0; // + (list, out row, text) one more row
constexpr uint32_t list_cell_set_text = 0x1fc7f0; // + (list, row, column, text) text of a cell
constexpr uint32_t list_cell_get_text = 0x1fc9c0; // + (list, row, column, size, out) copies the text of a cell
constexpr uint32_t list_row_set_value = 0x1fca60; // + (list, row, value) a number of your own kept with the row
constexpr uint32_t list_row_get_value = 0x1fca90; // + (list, row, out) the number kept with the row
constexpr uint32_t list_cell_set_colour = 0x1fcac0; // + (list, row, column, colour) colour of a cell
constexpr uint32_t list_cell_set_colour_no = 0x1fcb50; // + (list, row, column, 0-2) one of the list's own three colours
constexpr uint32_t list_cell_set_picture = 0x1fcc00; // + (list, row, column, picture) picture in a cell
constexpr uint32_t list_cell_set_value = 0x1fccc0; // + (list, row, column, value) a number kept with the cell
constexpr uint32_t list_cell_get_value = 0x1fcd40; // + (list, row, column, out) the number kept with the cell
constexpr uint32_t list_row_select = 0x1fcdc0; // + (list, row) marks a row; -1 = none
constexpr uint32_t list_row_selected = 0x1fce10; // + (list, out) the marked row
constexpr uint32_t list_row_remove = 0x1fce30; // + (list, row) takes a row out
constexpr uint32_t list_rows_keep = 0x1fcfc0; // + (list, count) keeps only the first rows
constexpr uint32_t list_sort_by = 0x1fd050; // + (list, column, ..) sorts by a column from now on
constexpr uint32_t element_list_flag = 0x1fd080; // + (element, value) sets one option of the list
constexpr uint32_t element_list_add_row = 0x1fd0a0; // + (element, out row, text) one more row
constexpr uint32_t element_list_set_text = 0x1fd0c0; // + (element, row, column, text) text of a cell
constexpr uint32_t element_list_get_text = 0x1fd0e0; // + (element, row, column, size, out) copies the text of a cell
constexpr uint32_t element_list_set_value = 0x1fd110; // + (element, row, value) a number of your own kept with the row
constexpr uint32_t element_list_get_value = 0x1fd130; // + (element, row, out) the number kept with the row
constexpr uint32_t element_list_cell_colour = 0x1fd150; // + (element, row, column, colour) colour of a cell
constexpr uint32_t element_list_cell_colour_no = 0x1fd170; // + (element, row, column, 0-2) one of the list's own three colours
constexpr uint32_t element_list_cell_picture = 0x1fd190; // + (element, row, column, picture) picture in a cell
constexpr uint32_t element_list_cell_set_value = 0x1fd1b0; // + (element, row, column, value) a number kept with the cell
constexpr uint32_t element_list_cell_get_value = 0x1fd1d0; // + (element, row, column, out) the number kept with the cell
constexpr uint32_t element_list_select = 0x1fd1f0; // + (element, row) marks a row; -1 = none
constexpr uint32_t element_list_selected = 0x1fd210; // + (element, out) the marked row
constexpr uint32_t element_list_remove = 0x1fd230; // + (element, row) takes a row out
constexpr uint32_t element_list_keep = 0x1fd250; // + (element, count) keeps only the first rows
constexpr uint32_t element_list_sort = 0x1fd270; // + (element, column, ..) sorts by a column from now on
constexpr uint32_t element_pull_add = 0x1fd290; // + (element, text) one more choice of a pull-down
constexpr uint32_t element_pull_select = 0x1fd3e0; // + (element, text) chooses the entry with this text; 1 if there is none
constexpr uint32_t element_pull_get = 0x1fd4d0; // + (element, out text) text of the chosen entry, empty if there is none
constexpr uint32_t element_pull_clear = 0x1fd530; // + (element) takes all choices out
constexpr uint32_t pull_sort_rows = 0x1fd5a0; // + (pull-down) order in which the choices show
constexpr uint32_t element_pull_sort = 0x1fd6d0; // + (element, ..) shows the choices in order of their text
constexpr uint32_t pull_show_choice = 0x1fd700; // + (pull-down) puts the text of the choice into its field
constexpr uint32_t element_pull_open = 0x1fd790; // + (element, typing) opens the list; with typing the field takes keys at once
constexpr uint32_t element_pull_input = 0x1fd910; // + (element) closed pull-down for one frame: a click opens it
constexpr uint32_t element_pull_list_input = 0x1fde00; // + (element) the opened list for one frame: wheel, choice, closing
constexpr uint32_t element_bitmap_input = 0x1fe120; // + (element) picture for one frame
constexpr uint32_t element_text_input = 0x1fe160; // + (element) text or dark box for one frame: only whether the mouse is over it
constexpr uint32_t element_input = 0x1fe190; // + (element) mouse for any kind of element for one frame, sets the tooltip
constexpr uint32_t button_draw = 0x1fe2c0; // + (button, disabled) draws a button
constexpr uint32_t tab_draw = 0x1fe380; // + (tab, ..) draws a tab
constexpr uint32_t slider_draw = 0x1fe420; // + (slider, greyed) draws a slider: bar, handle and its two buttons
constexpr uint32_t tickbox_draw = 0x1fe5c0; // + (data) draws the picture of a checkbox or radio button, the one for on or for off
constexpr uint32_t bitmap_draw = 0x1fe630; // + (data) draws the picture of a picture element
constexpr uint32_t darkbox_draw = 0x1fe690; // + (data) draws a box filled with one colour
constexpr uint32_t label_draw = 0x1fe6f0; // + (rect, label) draws an element's text with its own font, size, place and colour
constexpr uint32_t editbox_draw = 0x1fe730; // + (editbox, greyed) draws an edit box: background, text (stars for a password), cursor
constexpr uint32_t button_element_draw = 0x1feb00; // + (element) draws a button: picture for normal, under the mouse or pressed, then its text
constexpr uint32_t button_set_text = 0x1feba0; // + (element, text) copies a text into a button; no check of the length
constexpr uint32_t tab_element_draw = 0x1febe0; // + (element) draws a tab, chosen or not, and its text
constexpr uint32_t spin_buttons_draw = 0x1fec60; // + (spin, greyed) draws the two buttons of a spin element
constexpr uint32_t spin_element_draw = 0x1feca0; // + (element) draws a spin element: two buttons and the text between them
constexpr uint32_t spin_set_text = 0x1fed30; // + (element, text) copies a text into a spin element; no check of the length
constexpr uint32_t slider_element_draw = 0x1fed60; // + (element) draws a slider element
constexpr uint32_t checkbox_element_draw = 0x1fed80; // + (element) draws a checkbox and its text
constexpr uint32_t radio_element_draw = 0x1fee20; // + (element) draws a radio button and its text
constexpr uint32_t editbox_element_draw = 0x1feec0; // + (element) draws an edit box and its slider if it has one
constexpr uint32_t pull_open_draw = 0x1fef10; // + (element) draws the opened list of a pull-down, on top of the menus
constexpr uint32_t pull_element_draw = 0x1ff100; // + (element) draws a pull-down while it is closed
constexpr uint32_t list_draw = 0x1ff220; // + (list) draws a list: heading, column colours, the rows in sight, texts and pictures
constexpr uint32_t list_element_draw = 0x1ff8c0; // + (element) draws a list and its slider if it has one
constexpr uint32_t text_element_draw = 0x1ff910; // + (element) draws a text element with the colour behind it
constexpr uint32_t text_element_set_text = 0x1ff980; // + (element, text) copies a text into a text element; no check of the length
constexpr uint32_t bitmap_element_draw = 0x1ff9c0; // + (element) draws a picture element
constexpr uint32_t darkbox_element_draw = 0x1ff9e0; // + (element) draws a darkbox element
constexpr uint32_t element_draw = 0x1ffa00; // + (element) draws one element of any type, then sends event 0x13 if it draws itself; 1 = hidden
constexpr uint32_t menu_elements_input = 0x1ffb40; // + (menu) mouse and keys for all elements of a menu, the last one first
constexpr uint32_t menu_elements_draw = 0x1ffb80; // + (menu) draws all elements of a menu in the order of the file
constexpr uint32_t menu_input_read = 0x1ffbc0; // + () reads mouse, wheel and the back/enter/previous/next keys for the menus of this frame
constexpr uint32_t tooltip_update = 0x1ffcb0; // + (ms) decides if the tooltip shows: after one second on the same element
constexpr uint32_t tooltip_draw = 0x1ffdc0; // + () draws the tooltip of the element under the mouse; /r in its text is a new line
constexpr uint32_t menus_input = 0x200190; // + (ms) input of all menus on screen for one frame, and the calls of their functions
constexpr uint32_t pointer_draw = 0x2003f0; // + () draws the mouse pointer and its shadow, unless it is hidden
constexpr uint32_t menus_draw = 0x200540; // + () draws all menus on screen, then open pull-down, help balloon, tooltip and pointer
constexpr uint32_t button_sounds_free = 0x2006b0; // + (button) lets go of the two sounds of a button
constexpr uint32_t tab_sounds_free = 0x2006f0; // + (tab) lets go of the two sounds of a tab
constexpr uint32_t tickbox_sounds_free = 0x200730; // + (data) lets go of the two sounds of a checkbox or radio button
constexpr uint32_t spin_sounds_free = 0x200770; // + (spin) lets go of the sounds of both buttons of a spin element
constexpr uint32_t slider_sounds_free = 0x2007a0; // + (slider) lets go of the sounds of a slider and its two buttons
constexpr uint32_t button_element_sounds_free = 0x2007e0; // + (element) lets go of the sounds of a button element
constexpr uint32_t tab_element_sounds_free = 0x200800; // + (element) lets go of the sounds of a tab element
constexpr uint32_t spin_element_sounds_free = 0x200820; // + (element) lets go of the sounds of a spin element
constexpr uint32_t slider_element_sounds_free = 0x200840; // + (element) lets go of the sounds of a slider element
constexpr uint32_t tickbox_element_sounds_free = 0x200860; // + (element) lets go of the sounds of a checkbox or radio element
constexpr uint32_t pull_element_sounds_free = 0x200880; // + (element) lets go of the sounds of a pull-down and its slider
constexpr uint32_t element_sounds_free = 0x2008c0; // + (element) lets go of the sounds of an element of any type
constexpr uint32_t element_unload = 0x200970; // + (element) frees what an element of a layout file holds, not the element itself
constexpr uint32_t menu_unload = 0x2009b0; // + (menu) frees all elements of one menu of a layout file
constexpr uint32_t menu_file_unload = 0x200a10; // + (file) frees all menus of one layout file
constexpr uint32_t texts_free = 0x200a70; // + () frees the text table of the current language
constexpr uint32_t ui_unload = 0x200aa0; // + frees all menus, texts and pointers. Message 249
constexpr uint32_t mnu_read_rect = 0x200b70; // + (file, out) reads left, top, right, bottom; stored as left, right, top, bottom. 1 = file ended
constexpr uint32_t mnu_read_colour = 0x200cd0; // + (file, out) reads four numbers alpha, blue, green, red into 0xAABBGGRR. 1 = file ended
constexpr uint32_t mnu_read_text = 0x200e20; // + (file, out) reads a block text { pos, font, fontsize, align }. 0 = done
constexpr uint32_t mnu_read_button = 0x200fe0; // + (file, out) reads a block button { rect, sprite1-3, sample1-2 }. 0 = done
constexpr uint32_t mnu_read_item_button = 0x201180; // + (element, file) reads a block item_button of a layout file. 0 = done
constexpr uint32_t mnu_read_spin = 0x2013c0; // + (file, out) reads a block spin { buttonssize, type, button1, button2 }. 0 = done
constexpr uint32_t mnu_read_item_spin = 0x2014d0; // + (element, file) reads a block item_spin of a layout file. 0 = done
constexpr uint32_t mnu_read_slider = 0x2016a0; // + (file, out) reads a block slider: rect, size, pictures, buttons, sound. 0 = done
constexpr uint32_t mnu_read_item_slider = 0x2018b0; // + (element, file) reads a block item_slider of a layout file. 0 = done
constexpr uint32_t mnu_read_item_tab = 0x201a30; // + (element, file) reads a block item_tab of a layout file. 0 = done
constexpr uint32_t mnu_read_item_checkbox = 0x201d00; // + (element, file) reads a block item_checkbox of a layout file. 0 = done
constexpr uint32_t mnu_read_item_radio = 0x202000; // + (element, file) reads a block item_radio of a layout file. 0 = done
constexpr uint32_t mnu_read_item_bitmap = 0x202300; // + (element, file) reads a block item_bitmap of a layout file. 0 = done
constexpr uint32_t mnu_read_item_darkbox = 0x2024a0; // + (element, file) reads a block item_darkbox of a layout file. 0 = done
constexpr uint32_t mnu_read_editbox = 0x202620; // + (file, out) reads a block editbox: password, text, colours, readonly, multiline. 0 = done
constexpr uint32_t mnu_read_item_editbox = 0x202800; // + (element, file) reads a block item_editbox of a layout file. 0 = done
constexpr uint32_t mnu_read_list = 0x2029e0; // + (file, out) reads a block list: rect, columns, colours, sortbar. 0 = done
constexpr uint32_t mnu_read_item_list = 0x202e70; // + (element, file) reads a block item_list of a layout file. 0 = done
constexpr uint32_t mnu_read_item_pull = 0x203020; // + (element, file) reads a block item_pull of a layout file. 0 = done
constexpr uint32_t mnu_read_item_text = 0x203440; // + (element, file) reads a block item_text of a layout file. 0 = done
constexpr uint32_t menu_element_new = 0x203640; // + (menu id) makes an empty element in the first free of a menu's 100 places; the element
constexpr uint32_t mnu_read_dialog = 0x2036d0; // + (menu id, file) reads one block dialog with all its elements. 0 = done
constexpr uint32_t menu_file_get = 0x2039d0; // + (id) the layout file record a menu or element id belongs to; no check
constexpr uint32_t menu_file_load = 0x2039f0; // + (id, name) reads a .mnu file of the ui folder into the place id >> 20. 0 = done
constexpr uint32_t menu_files_add = 0x203b60; // + (handle) reads { addmenu name.mnu } from an open file and loads those layout files. 0 = done
constexpr uint32_t ui_read_pointer_picture = 0x203cc0; // + (out, file) reads sprite, shadow, sizex, sizey of a mouse pointer. 0 = done
constexpr uint32_t ui_read_pointers = 0x203e40; // + (file) reads the block pointer of ui.ui. 0 = done
constexpr uint32_t ui_read_tooltip = 0x203f00; // + (file) reads the block tooltip of ui.ui: font, size, colours. 0 = done
constexpr uint32_t ui_read_guide = 0x204060; // + (file) reads the block guide of ui.ui: font, size, colours, arrows. 0 = done
constexpr uint32_t languages_find = 0x204290; // + () lists the .str files of the ui folder as languages, at most 20
constexpr uint32_t language_load = 0x204390; // + (name) reads name.str into the text table; the first language if the name is unknown
constexpr uint32_t button_sounds_load = 0x204600; // + (button) loads the two sounds a button names
constexpr uint32_t tab_sounds_load = 0x204680; // + (tab) loads the two sounds a tab names
constexpr uint32_t tickbox_sounds_load = 0x204700; // + (data) loads the two sounds a checkbox or radio button names
constexpr uint32_t spin_sounds_load = 0x204780; // + (spin) loads the sounds of both buttons of a spin element
constexpr uint32_t slider_sounds_load = 0x2047b0; // + (slider) loads the sounds of a slider and its two buttons
constexpr uint32_t button_element_sounds_load = 0x204810; // + (element) loads the sounds of a button element
constexpr uint32_t tab_element_sounds_load = 0x204830; // + (element) loads the sounds of a tab element
constexpr uint32_t spin_element_sounds_load = 0x204850; // + (element) loads the sounds of a spin element
constexpr uint32_t slider_element_sounds_load = 0x204870; // + (element) loads the sounds of a slider element
constexpr uint32_t tickbox_element_sounds_load = 0x204890; // + (element) loads the sounds of a checkbox or radio element
constexpr uint32_t pull_element_sounds_load = 0x2048b0; // + (element) loads the sounds of a pull-down and its slider
constexpr uint32_t element_sounds = 0x204900; // + (element) loads the sounds an element of a new layout file names
constexpr uint32_t ui_load = 0x2049b0; // + loads the main layout file with all dialogs, pointers and languages. Message 248
constexpr uint32_t element_get = 0x204ce0; // + (element id) the record of a menu element, 0 = no such element
constexpr uint32_t label_open = 0x204d30; // + (label) loads the font named in a text block
constexpr uint32_t label_close = 0x204d50; // + (label) lets go of the font of a text block
constexpr uint32_t button_element_open = 0x204d70; // + (element) loads pictures and font of a button, sets its text
constexpr uint32_t button_element_close = 0x204dc0; // + (element) lets go of pictures and font of a button
constexpr uint32_t tab_sprites_load = 0x204df0; // + (tab) loads the two pictures of a tab, sets it to not chosen
constexpr uint32_t tab_sprites_free = 0x204e30; // + (tab) lets go of the two pictures of a tab
constexpr uint32_t tickbox_sprites_free = 0x204e60; // + (data) lets go of the two pictures of a checkbox or radio button
constexpr uint32_t tickbox_sprites_load = 0x204e90; // + (data) loads the two pictures of a checkbox or radio button, sets it to off
constexpr uint32_t editbox_open = 0x204ed0; // + (editbox) makes an empty text, loads the font, works out how many lines fit
constexpr uint32_t editbox_close = 0x205000; // + (editbox) frees the text memory and font of an edit box
constexpr uint32_t list_open = 0x205080; // + (list) makes an empty list, loads fonts, works out how many rows fit
constexpr uint32_t list_close = 0x2051f0; // + (list) frees the cells, order, fonts and pictures of a list
constexpr uint32_t tab_element_open = 0x205270; // + (element) loads pictures and font of a tab, sets its text
constexpr uint32_t tab_element_close = 0x2052d0; // + (element) lets go of pictures and font of a tab
constexpr uint32_t spin_open = 0x205300; // + (spin) places the two buttons of a spin element and loads their pictures
constexpr uint32_t spin_close = 0x2053a0; // + (spin) lets go of the pictures of both buttons
constexpr uint32_t spin_element_open = 0x2053d0; // + (element) makes a spin element ready: buttons, font, start text
constexpr uint32_t spin_element_close = 0x205430; // + (element) lets go of buttons and font of a spin element
constexpr uint32_t slider_element_open = 0x205460; // + (element) loads the pictures of a slider and places its parts
constexpr uint32_t slider_element_close = 0x205480; // + (element) lets go of the pictures of a slider
constexpr uint32_t checkbox_element_open = 0x2054a0; // + (element) loads pictures and font of a checkbox, sets its text
constexpr uint32_t checkbox_element_close = 0x2054f0; // + (element) lets go of pictures and font of a checkbox
constexpr uint32_t radio_element_open = 0x205520; // + (element) loads pictures and font of a radio button, sets its text
constexpr uint32_t radio_element_close = 0x205570; // + (element) lets go of pictures and font of a radio button
constexpr uint32_t editbox_element_open = 0x2055a0; // + (element) makes an edit box ready, with its slider if it has one
constexpr uint32_t editbox_element_close = 0x205630; // + (element) frees an edit box and its slider
constexpr uint32_t list_element_open = 0x205670; // + (element) makes a list ready, with its slider if it has one
constexpr uint32_t list_element_close = 0x205710; // + (element) frees a list and its slider
constexpr uint32_t pull_element_open = 0x205750; // + (element) makes a pull-down ready: box, font, pictures, list, slider
constexpr uint32_t pull_element_close = 0x205ae0; // + (element) frees a pull-down: texts, font, pictures, slider
constexpr uint32_t text_element_open = 0x205b90; // + (element) loads the font of a text element, sets text and colour
constexpr uint32_t text_element_close = 0x205bf0; // + (element) lets go of the font of a text element
constexpr uint32_t element_open = 0x205c10; // + (element) makes an element of any type ready when its menu opens; shown and enabled
constexpr uint32_t element_close = 0x205d10; // + (element) lets go of what an element of any type loaded when its menu opened
constexpr uint32_t menu_elements_open = 0x205e00; // + (menu) makes all elements of a menu ready
constexpr uint32_t menu_elements_close = 0x205e60; // + (menu) lets go of what all elements of a menu loaded
constexpr uint32_t element_show = 0x205eb0; // + shows an element. Message 267
constexpr uint32_t element_hide = 0x205ee0; // + hides an element. Message 268
constexpr uint32_t menu_set_text = 0x205f10; // + (element, text) sets the text of a button, spin, editbox or text element. Message 274
constexpr uint32_t element_set_number = 0x205f80; // + sets a number as the text of an element. Message 275
constexpr uint32_t editbox_get = 0x205fe0; // + gives what was typed in an editbox. Message 278
constexpr uint32_t element_set_text_id = 0x206020; // + sets the text of an element by a key of the language file. Message 276
constexpr uint32_t text_set_colour = 0x2060d0; // + sets the colour of a text element. Message 277
constexpr uint32_t element_set_on = 0x206100; // + switches a button, tab, checkbox, radio or editbox on or off. Message 271
constexpr uint32_t checkbox_get = 0x2061b0; // + tells whether a checkbox is on (not used by the game). Message 272
constexpr uint32_t element_enable = 0x2061e0; // + makes an element usable or greyed out. Message 269
constexpr uint32_t editbox_limit = 0x206210; // + sets how many characters fit in an editbox. Message 279
constexpr uint32_t editbox_add_line = 0x206240; // + adds a coloured line to a multi-line editbox. Message 280
constexpr uint32_t editbox_flag = 0x206280; // + sets the number at +0x24 of the editbox data to 1; the chat uses it before opening its line, meaning unclear. Message 281
constexpr uint32_t list_rows = 0x2062b0; // + gives the number of rows of a list. Message 282
constexpr uint32_t list_flag = 0x2062f0; // + sets the flag at +0xe0 of a list (not used by the game). Message 297
constexpr uint32_t list_set_text = 0x206330; // + sets the text of a cell; writing to the row after the last adds a row. Message 283
constexpr uint32_t list_get_text = 0x206380; // + gives the text of a cell. Message 284
constexpr uint32_t list_set_row_value = 0x2063e0; // + keeps a number with a row. Message 285
constexpr uint32_t list_get_row_value = 0x206420; // + gives the number kept with a row. Message 286
constexpr uint32_t list_set_cell_colour = 0x206460; // + gives a cell its own colour (not used by the game). Message 289
constexpr uint32_t list_set_cell_colour_number = 0x2064b0; // + picks one of the three list colours for a cell. Message 290
constexpr uint32_t list_set_cell_picture = 0x206500; // + puts a sprite in a picture column. Message 291
constexpr uint32_t list_set_cell_value = 0x206550; // + keeps a number with a cell. Message 287
constexpr uint32_t list_get_cell_value = 0x2065a0; // + gives the number kept with a cell. Message 288
constexpr uint32_t list_select = 0x2065f0; // + selects a row (-1 none). Message 292
constexpr uint32_t list_get_selected = 0x206630; // + gives the selected row (-1 none). Message 293
constexpr uint32_t list_remove_row = 0x206670; // + removes a row. Message 294
constexpr uint32_t list_keep_rows = 0x2066b0; // + cuts the list to a number of rows (0 clears it). Message 295
constexpr uint32_t list_sort = 0x2066f0; // + sorts the rows by a column. Message 296
constexpr uint32_t pull_add = 0x206740; // + adds a choice to a pull-down. Message 298
constexpr uint32_t pull_select = 0x206780; // + selects a choice by its text. Message 299
constexpr uint32_t pull_get = 0x2067c0; // + gives the text of the chosen one. Message 300
constexpr uint32_t pull_clear = 0x206800; // + empties a pull-down. Message 301
constexpr uint32_t pull_sort = 0x206840; // + sorts the choices of a pull-down. Message 302
constexpr uint32_t slider_get = 0x206880; // + gives the position of a slider. Message 304
constexpr uint32_t slider_set = 0x2068c0; // + sets the position of a slider. Message 303
constexpr uint32_t slider_set_steps = 0x2068f0; // + sets the number of steps of a slider. Message 305
constexpr uint32_t slider_set_limits = 0x206920; // + limits how far a slider can go. Message 306
constexpr uint32_t picture_set = 0x206950; // + puts another picture in a bitmap element. Message 270
constexpr uint32_t element_draw_yourself = 0x206990; // + lets the owner draw this element: event 0x13 comes when it is its turn. Message 264
constexpr uint32_t guide_show = 0x2069c0; // + shows the help balloon of an element. Message 307
constexpr uint32_t guide_hide = 0x2069f0; // + hides the help balloon of an element. Message 308
constexpr uint32_t menu_find_by_name = 0x206a30; // + (out menu, name, out id) looks for a dialog by name in all layout files. 0 = found
constexpr uint32_t menu_open = 0x206b10; // + (out, name) makes a menu from a dialog of the layout files. Message 260
constexpr uint32_t menu_show = 0x206bc0; // + puts a menu on the screen. Message 262
constexpr uint32_t menu_hide = 0x206e00; // + takes a menu off the screen. Message 263
constexpr uint32_t menu_close = 0x2070e0; // + (menu) removes a menu. Message 261
constexpr uint32_t menu_find = 0x207150; // + (menu, out, name). message 266 has them in another order: menu_find(menu,name,out)
constexpr uint32_t rect_to_units = 0x2071f0; // + (rect, out int[4]) turns parts of the screen (0-1) into menu units (1600 x 900)
constexpr uint32_t button_element_rect = 0x207290; // + (element, out int[4]) place of a button in menu units
constexpr uint32_t tab_element_rect = 0x2072b0; // + (element, out int[4]) place of a tab in menu units
constexpr uint32_t plain_element_rect = 0x2072d0; // + (element, out int[4]) place of a spin, edit box, text or darkbox in menu units
constexpr uint32_t slider_element_rect = 0x2072f0; // + (element, out int[4]) place of a slider in menu units
constexpr uint32_t tickbox_element_rect = 0x207310; // + (element, out int[4]) place of a checkbox or radio button in menu units
constexpr uint32_t list_element_rect = 0x207330; // + (element, out int[4]) place of a list in menu units
constexpr uint32_t pull_element_rect = 0x207350; // + (element, out int[4]) place of a pull-down in menu units
constexpr uint32_t bitmap_element_rect = 0x207370; // + (element, out int[4]) place of a picture element in menu units
constexpr uint32_t element_rect_units = 0x207390; // + (element id, out int[4]) place of any element: left, right, top, bottom. 1 = no such one
constexpr uint32_t language_set = 0x207560; // + switches the language and reloads all texts. Message 256
constexpr uint32_t text_find = 0x207580; // + collects all text keys that begin with a prefix. Message 258
constexpr uint32_t element_pressed = 0x207730; // + tells whether a button or picture is held down. Message 273
constexpr uint32_t element_rect = 0x207770; // + gives the place of an element, 0-1 of the screen. Message 265
constexpr uint32_t path_point = 0x207840; // + (path, from, to, t, out xyz) point on the curve between two points of a path, t 0-1
constexpr uint32_t path_direction = 0x207960; // + (path, from, to, t, out xyz) direction of the curve there, not of length 1
constexpr uint32_t path_nearest = 0x207ae0; // + (path, point, out distance, out sideways) place on a path nearest to a point; for path_place
constexpr uint32_t path_place = 0x208560; // + (path, distance, sideways, out xyz) place at a distance along a path, moved sideways
constexpr uint32_t path_measure = 0x2087a0; // + (path) works out the distance along the path of every point; whole length at +0x114
constexpr uint32_t plane_from_points = 0x208c50; // + (out float[4], a, b, c) plane through three points: direction and distance
constexpr uint32_t segment_distance = 0x208d10; // + (point, a, b, out distance, out nearest xyz) from a point to the line between a and b
constexpr uint32_t line_distance = 0x208e90; // + (point, a, b, out distance, out t) to the endless line through a and b; t 0 at a, 1 at b
constexpr uint32_t line_distance_dir = 0x208fc0; // + (point, start, direction, out distance, out t) to an endless line given by a direction
constexpr uint32_t font_load = 0x2090f0; // + (out, file) loads a .fnt font, or counts one more user if it is loaded
constexpr uint32_t text_draw_raw = 0x209a10; // + (font, x, y, z, size, x scale, y scale, colour, text) draws a text in the current OpenGL space
constexpr uint32_t text_draw_screen = 0x209e40; // + (font, x, y, size, colour, text, keep shape) draws a text, places as parts of the screen
constexpr uint32_t text_draw_full = 0x209fc0; // + (font, x, y, size, colour, text) draws text, places 0..1 of the whole window. Message 189
constexpr uint32_t text_draw = 0x20a0b0; // + (font, x, y, size, colour, text, align) draws text on the window, 4:3 units kept in the middle of a wide window. Message 187
constexpr uint32_t text_width_raw = 0x20a0e0; // + (out, font, size, scale, text) width of a text in the units of text_draw_raw
constexpr uint32_t text_width = 0x20a280; // + (out, font, size, text) width of a text as part of the screen width. 1 = no such font
constexpr uint32_t font_release = 0x20a420; // + (font) gives a font back. Message 188
constexpr uint32_t objects_init = 0x20a520; // + () empties the lists of objects, model textures and model corners
constexpr uint32_t object_find_roots = 0x20a540; // + (object) lists the nodes without a parent, for each level of detail
constexpr uint32_t texture_new = 0x20a630; // + (out, description) finds the same model texture or adds it to the list. 1 = was there
constexpr uint32_t texture_free_card = 0x20a990; // + (texture) deletes a model texture and its versions from the graphics card
constexpr uint32_t texture_release = 0x20aa30; // + (texture) one user less of a model texture; frees it when nobody uses it
constexpr uint32_t pnt_read_model = 0x20ab70; // + (out, file) reads which model a .pnt skin file belongs to. Message 152
constexpr uint32_t paints_init = 0x20ad30; // + (paints) empties a set of paints (0x60 bytes) before paints_add
constexpr uint32_t paints_add = 0x20ad50; // + (paints, file) opens a .pnt paint and adds its textures to the set, at most 10. 0 = done
constexpr uint32_t paints_close = 0x20afb0; // + (paints) closes the files of a set of paints
constexpr uint32_t paints_find = 0x20b010; // + (paints, description) number of the texture of that name in the paints, 0 = none
constexpr uint32_t paints_read = 0x20b280; // + (paints, number, out size, out data, ...) reads one texture of a paint. 0 = done
constexpr uint32_t texture_to_card = 0x20b350; // + (texture) puts a model texture and its versions on the graphics card
constexpr uint32_t textures_to_card = 0x20b6b0; // + () puts all new model textures on the card; the texture size setting halves the biggest
constexpr uint32_t vertices_build = 0x20bb30; // + (vertices, out mesh, no triangles) packs corners and triangles the way the card wants them
constexpr uint32_t vertices_to_card = 0x20c570; // + () puts all shared model corners on the graphics card that are not there yet
constexpr uint32_t vertices_new = 0x20c6d0; // + (out, file, part) finds the corners of a model part or adds an empty set. 1 = was there
constexpr uint32_t vertices_release = 0x20c830; // + (vertices) one user less of a set of corners; frees it when nobody uses it
constexpr uint32_t vertices_light = 0x20c980; // + (vertices, count, groups, materials) works out the colours baked into the corners from the lights
constexpr uint32_t track_light_vertices = 0x20ce50; // + (object) works out the baked light of all three sets of corners of a track
constexpr uint32_t object_vertices_update = 0x20ced0; // + (object) packs changed corners of an object again and sends them to the card
constexpr uint32_t object_vertices_to_card = 0x20d310; // + (object) puts the object's own corners on the graphics card
constexpr uint32_t object_vertices_free_card = 0x20d7d0; // + (object) takes the object's own corners off the graphics card
constexpr uint32_t object_find_mirrors = 0x20dfe0; // + (object) finds surfaces whose texture is called MIRROR, at most 5; place and size
constexpr uint32_t track_find_screens = 0x20e720; // + (object) finds surfaces of a track whose texture is called SCREEN_LIVE, at most 11
constexpr uint32_t object_finish = 0x20f1e0; // + (object) last step of loading: box, mirrors, screens, textures and corners to the card
constexpr uint32_t texture_read = 0x2101b0; // + (paints, file, cache number, out, out extra) reads a material's pictures from a model file (likely)
constexpr uint32_t material_skip = 0x211190; // + (file) jumps over one material in a model file
constexpr uint32_t map2_read_base = 0x2116e0; // + (object, file, paints) reads the main part of a track model of the newer kind (MP2) (likely)
constexpr uint32_t map2_read = 0x212610; // + (object, file, paints) reads a track model of the newer kind (MP2) from an open file
constexpr uint32_t map_load = 0x2128a0; // + (object, file, paints) reads a .map track model, old kind (MAP) or newer
constexpr uint32_t edf_load = 0x213cf0; // + (object, level, file, part, paints, ...) reads an .edf model into one level of detail
constexpr uint32_t object_load_file = 0x214c70; // + (object, file, part, skins, flags) loads .map, .edf or .hrc by the ending; skins joined by a bar
constexpr uint32_t object_free = 0x2151e0; // + (object) frees everything an object holds; used by object_delete
constexpr uint32_t template_read_material = 0x215bf0; // + (file, out) reads one material of a model file into a template
constexpr uint32_t template_load_edf = 0x216930; // + (template, level, file, part) reads an .edf model into one level of a template
constexpr uint32_t template_load_part = 0x2174d0; // + (out, file, part) the same for a named part. Message 154
constexpr uint32_t animset_load = 0x2177a0; // + (out, file) loads an .anm once for more objects. Message 159
constexpr uint32_t template_free_material = 0x2179c0; // + (material) lets go of the textures of one material of a template
constexpr uint32_t template_free_data = 0x217a50; // + (template) frees everything a template holds; used by template_free
constexpr uint32_t template_free = 0x217d40; // + (template) frees it. Message 155
constexpr uint32_t animset_free = 0x217d90; // + (set) frees it. Message 160
constexpr uint32_t template_copy_level = 0x217e70; // + (object, level, template) copies one level of detail from a template to an object
constexpr uint32_t template_copy_material = 0x2186f0; // + (out, material) makes an object's material from one of a template (likely)
constexpr uint32_t template_copy_layer = 0x2189e0; // + (out, layer) makes an object's extra texture layer from one of a template (likely)
constexpr uint32_t object_fill_from_template = 0x218cf0; // + (object, template, flag) builds an object from a template. 1 = no such template
constexpr uint32_t object_add_animset = 0x219060; // + (id, set) gives an object the animations of a set. Message 161
constexpr uint32_t object_set_skin = 0x219350; // + (id, files) repaints an object in place with .pnt files. Message 158
constexpr uint32_t object_delete = 0x219810; // + (id) deletes an object; children stay and lose their parent. Message 92
constexpr uint32_t object_set_hidden = 0x2198c0; // + (id, hidden) hides or shows. Message 93
constexpr uint32_t object_hide_in_view = 0x219910; // + (id, view) not drawn in one view. Message 94
constexpr uint32_t object_show_only_in_view = 0x219950; // + (id, view) drawn only in one view. Message 95
constexpr uint32_t object_set_opacity = 0x219990; // + (id, opacity) opacity of the whole object. Message 96
constexpr uint32_t object_set_matrix = 0x219a10; // + (id, matrix) places an object. Message 90
constexpr uint32_t object_set_position = 0x219a60; // + (id, x, y, z) changes only the position part of the object's matrix (+0x128,+0x138,+0x148). Message 91
constexpr uint32_t object_new_helper = 0x219b70; // + (out) makes an empty object. Message 85
constexpr uint32_t object_new_sphere = 0x219c70; // + (out, radius, segments, colour) makes a sphere. Message 86
constexpr uint32_t object_new_cylinder = 0x21a3a0; // + (out, radius, height, segments, colour, matrix) makes a cylinder. Message 87
constexpr uint32_t object_resize_cylinder = 0x21adc0; // + (id, radius, height) changes a cylinder made with 87. Message 88
constexpr uint32_t object_new_slice = 0x21b2d0; // + (out, radius, height, segments, from, to, colour) part of a cylinder between two angles
constexpr uint32_t object_new_box = 0x21c160; // + (out, x, y, z, colour, matrix) makes a box. Message 89
constexpr uint32_t node_find = 0x21c9a0; // + (out, id, name) finds a node/bone by name. Message 120
constexpr uint32_t node_set_hidden_tree = 0x21ca30; // + (nodes, node, hidden) hides or shows a node and everything below it
constexpr uint32_t node_set_hidden = 0x21cae0; // + (id, node, hidden) hides one node. Message 121
constexpr uint32_t node_rotate = 0x21cb40; // + (id, node, x, y, z) turns a node (angles at node +0xa8). Message 122
constexpr uint32_t node_move = 0x21cbf0; // + (id, node, x, y, z) shifts a node from its rest place (node +0xb4). Message 123
constexpr uint32_t node_place = 0x21cca0; // + (id, node, place, place_base) places a node by full matrix, overriding pose (node flag 0x4000). Message 125
constexpr uint32_t node_unplace = 0x21cd80; // + (id, node) ends 125. Message 126
constexpr uint32_t node_layer_set_frame = 0x21ce00; // + (id, node, layer, frame) lowest picture number of one of the first three material layers, for this node only (node +0x284,+0x288,+0x28c; used in 0x24e9c0). Message 127
constexpr uint32_t node_set_morph = 0x21ce90; // + (id, node, channel, value) 119 for one node. Message 128
constexpr uint32_t anim_load = 0x21cf40; // + (id, file) adds the animations of an .anm file to an object. Message 129
constexpr uint32_t anim_find = 0x21d320; // + (id, out, name) finds an animation by name. Message 130
constexpr uint32_t anim_play = 0x21d3b0; // + (id, anim, mode) starts an animation. Message 131
constexpr uint32_t anim_stop = 0x21d430; // + (id, anim) stops it. Message 132
constexpr uint32_t anim_set_position = 0x21d490; // + (id, anim, position) jumps to a place in the animation. Message 133
constexpr uint32_t anim_set_weight = 0x21d540; // + (id, anim, weight) how much the animation counts. Message 134
constexpr uint32_t anim_set_layer = 0x21d5b0; // + (id, anim, layer) puts an animation on a layer; layers are made as needed. Message 135
constexpr uint32_t layer_set_weight = 0x21d690; // + (id, layer, weight) how much a layer counts. Message 136
constexpr uint32_t object_use_probe = 0x21d6f0; // + (object, probe) the object mirrors that picture (+0x2d0). Message 213
constexpr uint32_t object_use_cubemap = 0x21d730; // + (object, cubemap) the object mirrors that picture (+0x2d4). Message 216
constexpr uint32_t track_set_wet_reflection = 0x21d770; // + (track, on, a, b, amount) mirror effect of the wet ground. Message 217
constexpr uint32_t object_set_frame_all = 0x21d820; // + (id, frame) shows picture number <frame> in every material that has more pictures, also in the track's plants. Message 98
constexpr uint32_t material_set_frame = 0x21d8f0; // + (id, material, frame) shows picture number <frame> of a texture with more pictures. Message 112
constexpr uint32_t material_scroll = 0x21d960; // + (id, material, x, y, z) sets the material's own light (glow) colour; messages.inc calls it material_scroll, which is wrong. Message 113
constexpr uint32_t material_set_offset = 0x21da40; // + (id, material, u, v) moves the texture on the surface (material +0x2c = 1, +0x30, +0x34). Message 114
constexpr uint32_t material_find = 0x21dad0; // + (out, id, name) finds a material by name. Message 99
constexpr uint32_t material_add_stencil = 0x21db70; // + (id, material, file, glyph_width, out) loads a picture to be stamped onto the material's texture. Message 100
constexpr uint32_t texture_restore_glyph = 0x21ddd0; // + (id, material, x, y, stencil) puts the original pixels back under one stamp. Message 101
constexpr uint32_t texture_stamp = 0x21df30; // + (id, material, x, y, stencil, glyph, blend) stamps one letter/picture over the ORIGINAL texture, alpha of the texture kept. Message 102
constexpr uint32_t texture_stamp_alpha = 0x21e280; // + (id, material, x, y, stencil, glyph, blend) as 102 but writes alpha too. Message 103
constexpr uint32_t texture_stamp_raw = 0x21e5d0; // + (id, material, x, y, stencil, glyph) copies the pixels without mixing. Message 104
constexpr uint32_t texture_stamp_over = 0x21e740; // + (id, material, x, y, stencil, glyph, blend) stamps over the CURRENT picture, so stamps add up. Message 105
constexpr uint32_t texture_patches_raw = 0x21ea60; // + (id, material, stencil, amount) as 106, plain copy. Message 108
constexpr uint32_t texture_patches_add = 0x21ed20; // + (id, material, stencil, amount, blend) as 106, over the current picture and without restoring. Message 109
constexpr uint32_t texture_patches = 0x21f040; // + (id, material, stencil, amount, blend) draws the first part of a list of small pictures (.spr) and restores the others, alpha kept. Message 106
constexpr uint32_t texture_patches_alpha = 0x21f470; // + (id, material, stencil, amount, blend) as 106, writes alpha. Message 107
constexpr uint32_t texture_fill = 0x21f8d0; // + (id, material, rgba) fills an editable texture with one colour. Message 110
constexpr uint32_t texture_restore_rect = 0x21f970; // + (id, material, x, y, w, h) puts the original pixels back in a rectangle. Message 111
constexpr uint32_t material_layer_set_frame = 0x21faa0; // + (id, material, layer, frame) picture number of one extra layer of a material. Message 115
constexpr uint32_t material_layer_set_colour = 0x21fb40; // + (id, material, layer, r, g, b) colour of one extra layer of a material. Message 116
constexpr uint32_t object_layer_set_frame = 0x21fbf0; // + (id, layer, frame) 115 for every material. Message 117
constexpr uint32_t object_layer_set_colour = 0x21fc90; // + (id, layer, r, g, b) 116 for every material. Message 118
constexpr uint32_t track_shapes_loop = 0x21fd40; // + (object) shape-changing parts of a track go from their last shape back to the first; 1 = not one (likely)
constexpr uint32_t object_set_morph = 0x21fdb0; // + (id, channel, value) moves a shape channel (morph) in all nodes that have one. Message 119
constexpr uint32_t object_make_sky = 0x21fe60; // + (object, a, b) marks an object as sky: drawn first, without depth test
constexpr uint32_t object_make_background = 0x21ff10; // + (object, a, b, c) marks an object as background: drawn after the sky, behind all else
constexpr uint32_t object_receive_shadows = 0x21ff80; // + (id) lets the moving shadows fall on this object as they do on the ground (object flag 0x400, bit 1 at +8 of every piece); no message takes it back. Message 97
constexpr uint32_t object_blend_anims = 0x220050; // + (object) mixes the playing animations by layer and weight into the nodes
constexpr uint32_t ik_add = 0x2206c0; // + (id, out, end, offset, axis, middle, root) adds a limb solver of three bones. Message 137
constexpr uint32_t ik_set = 0x220820; // + (id, ik, mode, target, second, axis, loose) sets the goal of a limb solver. Message 138
constexpr uint32_t node_set_limits = 0x220920; // + (id, node, xmin, xmax, ymin, ymax, zmin, zmax) angle limits of a node, used by the limb solvers. Message 140
constexpr uint32_t ik_mark_static = 0x220a10; // + prepares a chain for another solver (never sent by the game). Message 139
constexpr uint32_t node_update_tree = 0x220d60; // + (nodes, node, parent matrix) works out the matrices of a node and everything below it
constexpr uint32_t object_solve_ik = 0x220e30; // + (object) pulls limbs to their targets, for example the hands to the bars
constexpr uint32_t object_animate = 0x221e10; // + (object) one frame of an object: animations, nodes, limbs, then its box
constexpr uint32_t ground_search = 0x222300; // + (ground, tree node, x, z, y) looks for the triangle nearest above or below; 1 = found
constexpr uint32_t ground_find = 0x222660; // + (ground, terrain, out xyz, out normal, x, y, z) nearest drawn ground straight up or down; 1 = found
constexpr uint32_t track_set_wind = 0x2227a0; // + (id, speed, direction) wind for the flags: picks each flag's animation by speed and turns the flags (track model +0x24fc,+0x2500; used in 0x222810). Message 149
constexpr uint32_t track_animate = 0x222810; // + (track, ms) moves a track's turning parts, flags in the wind and changing pictures
constexpr uint32_t centreline_build = 0x222da0; // + (out, out length, count, pieces) builds the track's centre line from straights and curves (likely)
constexpr uint32_t centreline_project = 0x223080; // + (line, piece, x, z, out distance, out sideways) point to centre line. 1 = not beside it (likely)
constexpr uint32_t loop_difference = 0x2232c0; // + (a, b, length) a - b on a closed lap of that length, from -half to +half
constexpr uint32_t vertex_cut = 0x223300; // + (out, a, b, distance, length) corner between two others at a distance along the lap; 1 = made (likely)
constexpr uint32_t polygon_cut = 0x2235d0; // + (corners, count, out, out, out count, distance, length) cuts a polygon in two at a distance (likely)
constexpr uint32_t track_set_terrain = 0x223810; // + (id, columns, rows, ...) builds the ground of the drawn track from the physics height grid. Message 141
constexpr uint32_t track_update_terrain = 0x225ee0; // + (id, data, dirty) uploads the changed blocks of the first ground picture. Message 142
constexpr uint32_t track_update_wetness = 0x2260a0; // + (id, data, dirty) uploads the second ground picture (water). Message 143
constexpr uint32_t track_add_marbles = 0x226260; // + (id, columns, data, ..., file) creates the loose dirt lying on the ground. Message 144
constexpr uint32_t track_update_marbles = 0x226340; // + (id, data, dirty) uploads changed loose dirt. Message 145
constexpr uint32_t track_set_plant_blocks = 0x226440; // + (id, columns, rows, block_columns, block_rows) cuts the plant map in blocks so that it can be changed (0x2600c0). Message 146
constexpr uint32_t track_update_plants = 0x2264b0; // + (id, data, dirty) uploads changed plant blocks (0x260340). Message 147
constexpr uint32_t track_cover_vertices = 0x226510; // + (vertices, count, groups, areas, area list) marks corners inside covered areas: they stay dry (likely)
constexpr uint32_t track_set_covered_areas = 0x2267f0; // + (id, count, boxes) areas under a roof, from message 370. Message 150
constexpr uint32_t track_set_screens = 0x226970; // + (track, fov, matrix, near, far, x, r, g, b) camera whose picture is shown live on the TV screens of the track. Message 151
constexpr uint32_t object_load_part = 0x226ae0; // + (out, file, part, skin, flags) makes an object from one named model inside an .edf (the file's EXT list). Message 82
constexpr uint32_t object_load = 0x226b90; // + (out, file, skin, flags) loads a model file into the scene and makes an object. Message 81
constexpr uint32_t object_from_template = 0x226bb0; // + (out, template, flag) makes an object from a template (cheap copies). Message 156
constexpr uint32_t object_from_template_attached = 0x226c60; // + (out, template, parent, node, flag) the same as child of a node. Message 157
constexpr uint32_t object_load_part_attached = 0x226d40; // + (out, file, part, skin, parent, node, flags) 82 and 83 together. Message 84
constexpr uint32_t object_load_attached = 0x226e90; // + (out, file, skin, parent, node, flags) loads a model as a child of a node of another object. Message 83
constexpr uint32_t node_world_matrix = 0x226ec0; // + (object, node, out matrix) matrix of a node in the world, parents included. 1 = none
constexpr uint32_t node_get_matrix = 0x226fa0; // + (id, node, out) reads a node's matrix. Message 124
constexpr uint32_t track_load_scenery = 0x227090; // + (id, file, flag_folder) loads the extra scenery listed in a .scr file (keys obj%d/name, obj%d/flag ...). Message 148
constexpr uint32_t text3d_new = 0x227ac0; // + (out, font, near, near_fade, far, far_fade) makes a set of texts standing in the world. Message 204
constexpr uint32_t text3d_show = 0x227b70; // + (set, on) shows or hides the set. Message 208
constexpr uint32_t text3d_delete = 0x227bb0; // + (set) deletes the set. Message 209
constexpr uint32_t text3d_add = 0x227c10; // + (set, out) adds one text. Message 205
constexpr uint32_t text3d_set = 0x227c90; // + (set, item, pos, size, text, colour, back) place, size, words, colour of a text; it always faces the camera. Message 206
constexpr uint32_t text3d_remove = 0x227d40; // + (set, item) removes one text. Message 207
constexpr uint32_t text3d_draw = 0x227d80; // + (view) draws the floating texts in the world
constexpr uint32_t window_ratio_update = 0x228280; // + () works out the shape (width / height) of the picture from window or setting
constexpr uint32_t framebuffer_set_side = 0x228630; // + (framebuffer, side) draw into one side 0-5 of a cube texture
constexpr uint32_t framebuffer_resolve = 0x228740; // + (framebuffer) copies the multisample picture into its plain one
constexpr uint32_t framebuffer_use = 0x228830; // + (framebuffer) draw into this framebuffer. 1 = no such one
constexpr uint32_t framebuffer_leave = 0x228880; // + (framebuffer) back to drawing into the window
constexpr uint32_t target_push = 0x2288c0; // + (entry of 3 pointers) draw into another picture; at most 10 deep. 1 = full
constexpr uint32_t target_pop = 0x2289a0; // + () back to the picture drawn into before
constexpr uint32_t gl_set_texture = 0x228aa0; // + (on) switches textures on or off
constexpr uint32_t gl_bind_texture = 0x228ca0; // + (texture) texture to draw with; remembers the last one
constexpr uint32_t gl_set_blend = 0x228d00; // + (on) switches see-through drawing on or off
constexpr uint32_t gl_set_alpha_test = 0x228d70; // + (on, limit) leaves out points whose alpha is below the limit
constexpr uint32_t gl_set_no_depth_write = 0x228df0; // + (on) 1 = what is drawn does not hide what comes later, 0 = normal
constexpr uint32_t gl_set_no_depth_test = 0x228e50; // + (on) 1 = draw over everything without a depth test, 0 = normal
constexpr uint32_t gl_set_light = 0x228eb0; // + (on) switches OpenGL lighting on or off
constexpr uint32_t gl_set_fog = 0x228f10; // + (on) switches fog on or off
constexpr uint32_t gl_set_fog_colour = 0x228f70; // + (rgb) sets the colour of the fog
constexpr uint32_t shader_use = 0x228fc0; // + (int program) puts a shader program to use
constexpr uint32_t gl_use_material = 0x229010; // + (mesh, settings int[33]) puts a shader program and up to 8 textures to use
constexpr uint32_t mesh_bind = 0x229640; // + (mesh) makes a mesh's corner buffer the current one
constexpr uint32_t mesh_use = 0x2296c0; // + (mesh, flags) puts a mesh's corners to use; flag 1 no normals, 2 no colours
constexpr uint32_t gl_has_extension = 0x229e90; // + (name, list) looks for an OpenGL extension; 0 = it is there
constexpr uint32_t gl_read_abilities = 0x229f50; // + () reads what the graphics card can do and gets the OpenGL functions
constexpr uint32_t vertex_buffer_new = 0x22a990; // + (mesh, out keep) puts corners on the card; keep 1 = the copy in memory is still needed
constexpr uint32_t vertex_buffer_replace = 0x22aae0; // + (buffer, corners, data, kind) replaces all corners of a buffer
constexpr uint32_t mesh_write_positions = 0x22ac10; // + (mesh, first, count, xyz) replaces places of corners
constexpr uint32_t mesh_write_normals = 0x22acf0; // + (mesh, first, count, xyz) replaces normals of corners
constexpr uint32_t mesh_write_tangents = 0x22ade0; // + (mesh, first, count, float[4]) replaces tangents of corners
constexpr uint32_t mesh_write_begin = 0x22aed0; // + (mesh) memory to write the corners of a mesh into
constexpr uint32_t mesh_write_end = 0x22af40; // + (mesh, first, count) sends the corners written since mesh_write_begin to the card
constexpr uint32_t vertex_buffer_delete = 0x22b210; // + (buffer) deletes a corner buffer
constexpr uint32_t index_buffer_new = 0x22b260; // + (out, bytes, data) puts a list of triangles on the card. 0 = done
constexpr uint32_t index_buffer_delete = 0x22b330; // + (buffer) deletes a triangle buffer
constexpr uint32_t shader_make = 0x22b380; // + (int out[3], vertex text, fragment text) makes a shader program. 0 = done
constexpr uint32_t shaders_dark_load = 0x22b500; // + () makes the shaders with a darkening texture, or counts one more user
constexpr uint32_t shaders_dark_free = 0x22b700; // + () one user less of the shaders with a darkening texture
constexpr uint32_t shaders_bump_load = 0x22b7a0; // + () makes the bump map shaders, or counts one more user
constexpr uint32_t shaders_bump_free = 0x22d3b0; // + () one user less of the bump map shaders
constexpr uint32_t shader_drop_use = 0x22d970; // + () shader that draws one drop into the visor's height picture. 1 = no shaders
constexpr uint32_t shader_drops_use = 0x22d9c0; // + (scene, threshold, reflect min, reflect, power) shader that bends the scene behind visor drops
constexpr uint32_t shader_drops_end = 0x22db10; // + () ends the visor drop shader
constexpr uint32_t shaders_blur_load = 0x22db60; // + () makes the two blur shaders, or counts one more user
constexpr uint32_t shaders_blur_free = 0x22dbd0; // + () one user less of the blur shaders
constexpr uint32_t shader_bright_load = 0x22dc70; // + () makes the shader that keeps only bright parts (glow), and the blur
constexpr uint32_t shader_bright_free = 0x22dcd0; // + () one user less of the bright part shader
constexpr uint32_t shaders_basic_free = 0x22ea40; // + () one user less of the plain and terrain shaders
constexpr uint32_t vr_screen_place = 0x22eee0; // + (matrix, size) places the flat 2D screen in the 3D world of the headset. Message 80
constexpr uint32_t screens_setup = 0x22ef40; // + (file) lists the screen modes, reads the multi-monitor file and opens the extra monitors
constexpr uint32_t gl_state_reset = 0x22f4e0; // + (state, width, height, colours above 1) sets OpenGL and the remembered state to the start
constexpr uint32_t shaders_shine_free = 0x22fba0; // + () deletes the shaders for shine and mirror
constexpr uint32_t screen_read_pixels = 0x22fd70; // + (width, height, out rgba) reads the finished picture, bottom row first
constexpr uint32_t gl_set_clear_colour = 0x22fdd0; // + (r, g, b) colour the picture is cleared with
constexpr uint32_t gl_set_clear_colour4 = 0x22fe20; // + (r, g, b, a) colour and alpha the picture is cleared with
constexpr uint32_t display_sizes_count = 0x22fe90; // + (count) counts the screen sizes the monitor can show. Message 75
constexpr uint32_t display_sizes = 0x22ff20; // + (list, capacity) lists the screen sizes the monitor can show. Message 76
constexpr uint32_t display_depths = 0x22ffe0; // + (width, height, count, list) lists the colour depths for one screen size. Message 77
constexpr uint32_t display_rates = 0x230080; // + (width, height, bpp, count, list) lists the refresh rates for one screen size and depth. Message 78
constexpr uint32_t gl_clear = 0x230130; // + () clears colour and depth of the current picture
constexpr uint32_t gl_clear_colour = 0x2301a0; // + () clears only the colour
constexpr uint32_t gl_clear_depth = 0x2301c0; // + () clears only the depth
constexpr uint32_t gl_clear_rect = 0x230230; // + (x, y, width, height) clears a part of the picture, as parts 0-1; leaves the viewport there
constexpr uint32_t gl_texture_level = 0x230420; // + (target, level, format, width, height, kind, pixels) uploads one level, compresses if asked
constexpr uint32_t gl_texture_levels = 0x230580; // + (target, format, width, height, pixels, ...) uploads a picture with all smaller levels
constexpr uint32_t gl_cube_new = 0x2308c0; // + (out, size, mipmaps) makes an empty cube texture. 0 = done
constexpr uint32_t gl_cube_fill = 0x230a00; // + (texture, size, pixels, side, mipmaps) uploads one side of the current cube texture
constexpr uint32_t gl_texture_new_empty = 0x230c80; // + (out, clamp, mipmaps) makes a texture without a picture; clamp 1 across, 2 down
constexpr uint32_t gl_texture_new_rgba = 0x230db0; // + (out, width, height, pixels, clamp, mipmaps) makes an RGBA texture, never compressed
constexpr uint32_t gl_texture_new_live = 0x231110; // + (out, width, height, pixels, ...) RGBA texture for a picture that keeps changing (likely)
constexpr uint32_t gl_texture_new_alpha = 0x231380; // + (out, width, height, bytes) makes a texture with one 8 bit channel
constexpr uint32_t pixel_buffer_new = 0x2314c0; // + (out, width, height) buffer for quick picture updates. 1 = not supported
constexpr uint32_t pixel_buffer_delete = 0x231560; // + (buffer) deletes a pixel buffer
constexpr uint32_t gl_texture_update = 0x231590; // + (texture, pixel buffer, width, height, rgba) replaces the whole picture of a texture
constexpr uint32_t gl_texture_update_rect = 0x231730; // + (texture, x, y, width, height, row length, bytes) replaces part of a one channel texture
constexpr uint32_t screen_read_bgra = 0x2318c0; // + (pixel buffer or 0, width, height, out) copies the current picture to memory as BGRA
constexpr uint32_t gl_texture_delete = 0x2319a0; // + (texture) deletes a texture and forgets it in the remembered state
constexpr uint32_t gl_texture_new = 0x231a00; // + (out, width, height, pixels, clamp, mipmaps, ...) makes a texture, compressed as set
constexpr uint32_t gl_texture_new_packed = 0x231d30; // + (out, width, height, ...) makes a texture from ready S3TC levels (DXT1, DXT1 with alpha, DXT5)
constexpr uint32_t gl_texture_new_dxt1 = 0x232030; // + (out, width, height, data, bytes) makes a texture from ready DXT1 data. 1 = failed
constexpr uint32_t mesh_draw = 0x2321b0; // + (mesh, first, triangles, first vertex, vertices) every mesh ends here
constexpr uint32_t draw_texture = 0x232390; // + (mesh, first, triangles, first corner, corners, texture) texture with OpenGL light
constexpr uint32_t draw_sun = 0x232440; // + (mesh.., texture, light, shadow, matrix) texture with sun light and shadow
constexpr uint32_t draw_two_sun = 0x232570; // + (mesh.., texture, texture 2, over, light, shadow, matrix) two textures, sun and shadow
constexpr uint32_t draw_texture_moved = 0x2326f0; // + (mesh.., texture, u, v) texture moved by u and v
constexpr uint32_t draw_wet_unlit = 0x2327f0; // + (mesh.., texture, ...) wet ground with mirror picture, light from corner colours
constexpr uint32_t draw_wet = 0x232970; // + (mesh.., texture, light, ...) wet ground with mirror picture, light and shadow
constexpr uint32_t draw_wet_bump = 0x232b40; // + (mesh.., texture, ...) wet ground with bump map, mirror picture and shadow
constexpr uint32_t draw_wet_bump_two = 0x232e70; // + (mesh.., texture, texture 2, ...) wet ground with two textures, bump map, mirror picture, shadow
constexpr uint32_t draw_dark = 0x233120; // + (mesh.., texture, dark texture, light, shadow, matrix) with a darkening texture
constexpr uint32_t draw_dark_bump = 0x233290; // + (mesh.., texture, dark texture, bump map, ...) darkening texture and bump map
constexpr uint32_t draw_dark_bump_two = 0x233480; // + (mesh.., texture, texture 2, ...) two textures, darkening texture and bump map
constexpr uint32_t draw_wet_dark = 0x2336a0; // + (mesh.., texture, ...) wet, with darkening texture, wet map and mirror picture
constexpr uint32_t draw_wet_dark_bump = 0x233990; // + (mesh.., texture, ...) wet, with darkening texture, wet map, mirror picture and bump map
constexpr uint32_t draw_wet_dark_bump_two = 0x233d30; // + (mesh.., texture, texture 2, ...) as draw_wet_dark_bump, with two textures
constexpr uint32_t draw_bump_noshadow = 0x234040; // + (mesh.., texture, bump map, light, repeats) bump map without shadow
constexpr uint32_t draw_bump = 0x2341d0; // + (mesh.., texture, bump map, light, repeats, shadow, matrix) bump map with shadow
constexpr uint32_t draw_bump_cube_mix = 0x2343d0; // + (mesh.., texture, bump map, ...) bump map, surroundings mixed in
constexpr uint32_t draw_bump_cube_add = 0x234600; // + (mesh.., texture, bump map, ...) bump map, surroundings added on top
constexpr uint32_t draw_shine_over = 0x234830; // + (mesh.., texture, shine map, light) plain first, then the shine on top; see-through things
constexpr uint32_t draw_shine_noshadow = 0x234a00; // + (mesh.., texture, shine map, light) shine map without shadow
constexpr uint32_t draw_shine_noshadow2 = 0x234b20; // + (mesh.., texture, shine map, light) the same with a second program (material flag 0x100)
constexpr uint32_t draw_shine = 0x234c40; // + (mesh.., texture, shine map, light, shadow, matrix) shine map with shadow
constexpr uint32_t draw_shine_cube_over = 0x234db0; // + (mesh.., texture, shine map, ...) plain, then surroundings and shine on top; see-through
constexpr uint32_t draw_shine_cube = 0x235120; // + (mesh.., texture, shine map, light, surroundings, ...) shine map and surroundings
constexpr uint32_t draw_shine_cube2 = 0x235380; // + (mesh.., texture, shine map, ...) the same with a second program (material flag 0x100)
constexpr uint32_t shadow_on_track_begin = 0x2355e0; // + (track mesh, shadow picture, matrix, strength) then draw the track where a shadow falls
constexpr uint32_t shadow_on_ground_end = 0x235750; // + () ends drawing shadows of moving objects
constexpr uint32_t shadow_on_terrain_begin = 0x235780; // + () starts drawing shadows of moving objects on the terrain
constexpr uint32_t draw_shadow_on_terrain = 0x2357d0; // + (mesh.., shadow picture, matrix, strength) a piece of terrain with a shadow laid on it
constexpr uint32_t soft_shadow_track_begin = 0x235950; // + (track mesh, picture, matrix, strength) shadow_on_track_begin for soft shadows; keeps the bigger
constexpr uint32_t soft_shadow_terrain_begin = 0x235ab0; // + () starts drawing soft shadows on the terrain
constexpr uint32_t soft_shadow_end = 0x235b00; // + () ends drawing soft shadows
constexpr uint32_t shadow_map_track_begin = 0x235b40; // + (track mesh) starts drawing the ready made shadows of the track
constexpr uint32_t draw_shadow_map_none = 0x235bf0; // + (mesh..) a track piece without ready made shadows
constexpr uint32_t draw_shadow_map_track = 0x235c70; // + (mesh.., shadow texture) a track piece with its ready made shadows
constexpr uint32_t shadow_map_terrain_begin = 0x235d10; // + () starts drawing the ready made shadows of the terrain
constexpr uint32_t draw_shape = 0x235db0; // + (mesh..) only the shape: no texture
constexpr uint32_t draw_shadow_map_terrain = 0x235e40; // + (mesh.., shadow texture) a piece of terrain with its ready made shadows
constexpr uint32_t draw_shadow_caster = 0x235ef0; // + (mesh.., texture) something that throws a shadow, with holes from its texture
constexpr uint32_t draw_texture_coloured = 0x235fa0; // + (mesh.., texture) texture times corner colours, without light (likely)
constexpr uint32_t draw_two_unlit = 0x236050; // + (mesh.., texture, texture 2, over) two textures, light from corner colours
constexpr uint32_t draw_bump_two_noshadow = 0x236170; // + (mesh.., texture, texture 2, over, bump map, light, repeats) two textures, no shadow
constexpr uint32_t draw_bump_two = 0x236360; // + (mesh.., texture, texture 2, over, bump map, light, repeats, shadow, matrix) two textures
constexpr uint32_t draw_ground_noshadow = 0x236550; // + (mesh.., texture, repeats, light) terrain, bottom layer, no shadow
constexpr uint32_t draw_ground = 0x236650; // + (mesh.., texture, repeats, light, shadow, matrix) terrain, bottom layer
constexpr uint32_t draw_ground_mask_noshadow = 0x2367a0; // + (mesh.., texture, repeats, mask, light) terrain layer with one mask, no shadow
constexpr uint32_t draw_ground_masks_noshadow = 0x2368d0; // + (mesh.., texture, repeats, mask, mask 2, light) terrain layer, two masks, no shadow
constexpr uint32_t draw_ground_mask = 0x236a30; // + (mesh.., texture, repeats, mask, light, shadow, matrix) terrain layer with one mask
constexpr uint32_t draw_ground_masks = 0x236ba0; // + (mesh.., texture, repeats, mask, mask 2, light, shadow, matrix) terrain layer, two masks
constexpr uint32_t draw_ground_mix_noshadow = 0x236d40; // + (mesh.., texture, base, repeats, base repeats, mask, light) mixed with base, no shadow
constexpr uint32_t draw_ground_mix2_noshadow = 0x236ec0; // + (mesh.., texture, base, repeats, base repeats, mask, mask 2, light) mixed, no shadow
constexpr uint32_t draw_ground_mix = 0x237070; // + (mesh.., texture, base, repeats, base repeats, mask, light, shadow, matrix) mixed with base
constexpr uint32_t draw_ground_mix2 = 0x237230; // + (mesh.., texture, base, repeats, base repeats, mask, mask 2, light, shadow, matrix) mixed
constexpr uint32_t draw_ground_bump = 0x237420; // + (mesh.., texture, repeats, bump map, light, bump repeats, shadow, matrix) terrain, bump map
constexpr uint32_t draw_ground_bump_mask = 0x237640; // + (mesh.., texture, repeats, mask, bump map, ...) terrain, bump map, one mask
constexpr uint32_t draw_ground_bump_masks = 0x2378a0; // + (mesh.., texture, repeats, mask, mask 2, bump map, ...) terrain, bump map, two masks
constexpr uint32_t draw_ground_cube = 0x237b30; // + (mesh.., texture, repeats, bump map, ...) terrain, bump map and surroundings
constexpr uint32_t draw_ground_cube_mask = 0x237e20; // + (mesh.., texture, repeats, mask, ...) terrain, bump map, surroundings, one mask
constexpr uint32_t draw_ground_cube_masks = 0x238140; // + (mesh.., texture, repeats, mask, mask 2, ...) terrain, bump, surroundings, two masks
constexpr uint32_t draw_no_texture = 0x2384a0; // + (mesh..) a piece of an object without a texture
constexpr uint32_t draw_facing_no_texture = 0x238530; // + (mesh..) camera-facing pictures without a texture (likely)
constexpr uint32_t draw_particles = 0x2385c0; // + (mesh.., texture, light, shadow, matrix) particles with sun light and shadow
constexpr uint32_t grass_shader_begin = 0x2386f0; // + (mesh, texture, light, shadow, matrix) makes ready for 3D grass; draws nothing itself
constexpr uint32_t marbles_begin = 0x2387f0; // + (mesh, texture) makes ready for loose dirt on the ground; draws nothing itself
constexpr uint32_t mesh_draw_same = 0x238870; // + (mesh, first, triangles, first corner, corners) only passes on to mesh_draw
constexpr uint32_t target_begin = 0x238890; // + (target) draw into this picture until target_end
constexpr uint32_t picture_block_begin = 0x2388d0; // + (block) draw into the picture of a block, with its shadow mask, until target_end
constexpr uint32_t target_set_side = 0x238920; // + (side) side 0-5 of the cube picture being drawn into; -1 for a flat one
constexpr uint32_t target_resolve = 0x238960; // + () makes the drawn picture ready as a texture (joins multisample)
constexpr uint32_t target_copy = 0x238990; // + (target, x0, y0, x1, y1, upside down) copies a picture into the current one. 1 = none
constexpr uint32_t shadow_mask_begin = 0x238a70; // + () starts drawing the shadow mask of the current picture. 1 = it has none
constexpr uint32_t shadow_mask_end = 0x238b00; // + () ends drawing the shadow mask
constexpr uint32_t shadow_mask_texture = 0x238b50; // + () texture with the shadows of the current picture, 0 = none
constexpr uint32_t target_end = 0x238c00; // + () back to the picture drawn into before target_begin
constexpr uint32_t screen_quad_texture = 0x238cb0; // + (texture) draws a texture over the whole picture
constexpr uint32_t screen_quad = 0x238e90; // + () draws a plain rectangle over the whole picture, in the current colour
constexpr uint32_t screen_quad_tiled = 0x238f70; // + (texture, alpha texture or 0, repeat x, repeat y) fills the picture with a repeated texture
constexpr uint32_t hdr_begin = 0x239410; // + (rgb) starts drawing into the HDR picture, cleared; its block, or 0 when HDR is off
constexpr uint32_t hdr_finish = 0x239510; // + glow, and the finished picture to the window
constexpr uint32_t picture_blur = 0x23a030; // + (texture, target, target 2) blurs sideways into the first, then up and down into the second
constexpr uint32_t fbo_new = 0x23a490; // + (out id, texture, own texture, w, h, cube, samples, float, depth, mipmaps) framebuffer object; 0 = ok
constexpr uint32_t fbo_delete = 0x23a920; // + (id) deletes a framebuffer object with its buffers and its own texture
constexpr uint32_t visor_shaders_build = 0x23a9d0; // + builds the two shaders of the visor drops and counts one more user; 0 if it worked
constexpr uint32_t visor_shaders_free = 0x23aa50; // + one user less; the last one frees the shaders of the visor drops
constexpr uint32_t target_delete = 0x23aaf0; // + (target) deletes a picture that can be drawn into
constexpr uint32_t target_new = 0x23ab20; // + (target, texture or 0, w, h, cube, samples, float, depth, mipmaps) makes a picture to draw into; 0 = ok
constexpr uint32_t target_set_hdr_new = 0x23ac90; // + (target set) adds the float picture, the half copy and the two quarter pictures for HDR
constexpr uint32_t target_set_hdr_delete = 0x23ae20; // + (target set) deletes the four HDR pictures of a set
constexpr uint32_t target_set_new = 0x23afd0; // + (set, texture, w, h, cube, samples, hdr) makes a picture to draw into, its plain copy and the HDR ones
constexpr uint32_t target_set_delete = 0x23b0b0; // + (set) deletes all pictures of such a set
constexpr uint32_t big_picture_new = 0x23b270; // + (w, h, samples) makes the picture for a big screenshot at any size (0x5846a0)
constexpr uint32_t renderer_targets_free = 0x23b820; // + frees HDR, shadow mask, VR and extra monitor pictures and the basic shaders, before the window closes
constexpr uint32_t glow_new = 0x23ba70; // + (out, count, file) makes a set of flare pictures that face the camera. Message 229
constexpr uint32_t glow_set_update = 0x23bb50; // + (set number, camera) builds the glow spots of one set that face the camera
constexpr uint32_t glow_update_all = 0x23bdb0; // + (camera) does glow_set_update for all 100 sets of glow spots
constexpr uint32_t glow_set = 0x23be00; // + (set, data) places the flares. Message 230
constexpr uint32_t glow_delete = 0x23bea0; // + (set) deletes the set. Message 231
constexpr uint32_t sprite_read = 0x23bfa0; // + (file, out sprite, pnt) loads a 2D picture: image, .frm (frames) or .arr (grid); loaded ones are shared
constexpr uint32_t sprite_load = 0x23cab0; // + (out, file) loads a 2D picture or a .frm list of pictures; shared by name. Message 233
constexpr uint32_t sprite_load_skin = 0x23cac0; // + (out, file, pnt) the same, with the pictures replaced from a .pnt skin. Message 234
constexpr uint32_t sprite_free_frames = 0x23cb30; // + (sprite record) deletes the textures and the frame list of a 2D picture
constexpr uint32_t sprite_release = 0x23cba0; // + (sprite) gives it back. Message 238
constexpr uint32_t sprite_set_time = 0x23cc00; // + (sprite, time) place in a moving sprite (+0x118), limited to 0..1. Message 237
constexpr uint32_t sprite_restart = 0x23cc70; // + (sprite) sets the time of a 2D picture with frames back to 0
constexpr uint32_t sprite_draw_full = 0x23ccb0; // + (sprite, left, top, right, bottom, colour) draws a 2D picture; 0..1 is the whole window
constexpr uint32_t sprite_draw_tinted = 0x23d0f0; // + (sprite, left, top, right, bottom, colour) 2D picture; 0..1 is the area with the game's shape
constexpr uint32_t sprite_draw = 0x23d1c0; // + (sprite, left, top, right, bottom) draws it, places in 4:3 units kept in the middle of a wide window. Message 235
constexpr uint32_t sprite_draw_part = 0x23d290; // + (sprite, frame, left, top, right, bottom) as 235 with a chosen picture (+0x140). Message 236
constexpr uint32_t sprites_animate = 0x23d4c0; // + (seconds) moves on the time of all 2D pictures with several frames
constexpr uint32_t rect_draw_3d = 0x23d5c0; // + (left, top, right, bottom, depth, colour) filled box in the matrix set now; behind text in the world
constexpr uint32_t rect_draw_full = 0x23d720; // + (left, top, right, bottom, colour) filled rectangle, 0..1 of the whole window. Message 243
constexpr uint32_t rect_draw = 0x23d8e0; // + (left, top, right, bottom, colour) filled rectangle in 4:3 units. Message 241
constexpr uint32_t frame_draw_full = 0x23d9b0; // + (left, top, right, bottom, colour) outline of a box; 0..1 is the whole window
constexpr uint32_t frame_draw = 0x23db90; // + (left, top, right, bottom, colour) outline of a rectangle in 4:3 units. Message 242
constexpr uint32_t line_draw_full = 0x23dc60; // + (x1, y1, x2, y2, colour) line, 0..1 of the whole window. Message 245
constexpr uint32_t line_draw = 0x23ddf0; // + (x1, y1, x2, y2, colour) line in 4:3 units. Message 244
constexpr uint32_t quad_draw_full = 0x23dec0; // + (float points[4][3], colour) filled four-sided shape; 0..1 is the whole window
constexpr uint32_t quad_draw = 0x23e0e0; // + (points, colour) filled shape with 4 corners. Message 239
constexpr uint32_t sprite_draw_quad_full = 0x23e1c0; // + (sprite, float points[4][3], colour) 2D picture on a four-sided shape; 0..1 is the whole window
constexpr uint32_t sprite_draw_quad = 0x23e530; // + (sprite, points, colour) picture on 4 free corners (turned, slanted). Message 240
constexpr uint32_t light_set_direction = 0x23e830; // + (light, x, y, z) direction of a sun or spot light. Message 180
constexpr uint32_t light_delete = 0x23e8a0; // + (light) deletes it. Message 183
constexpr uint32_t lights_load = 0x23e8e0; // + (out, file, glow) loads a light set (.lgh) and its glow pictures. Message 184
constexpr uint32_t lights_release = 0x23f110; // + (set) deletes a light set. Message 185
constexpr uint32_t light_strength_at = 0x23f180; // + (light, point, normal or 0, out strength, out direction) one light at a point
constexpr uint32_t light_at = 0x23f440; // + how much light arrives at a point
constexpr uint32_t lights_mean_at = 0x23f530; // + (point, out float[6]) mean direction and sum of the colours of all lights at a point
constexpr uint32_t suns_mean = 0x23f6c0; // + (out float[6]) mean direction and sum of the colours of the lights without a place (the sun)
constexpr uint32_t skid_tree_build = 0x23f810; // + (set, cell size, min, max, counter) builds the tree of cells for a set of marks
constexpr uint32_t skid_buffers_new = 0x23fbf0; // + (set) makes the vertex and index buffer of a set of marks
constexpr uint32_t skid_buffers_delete = 0x23fe60; // + (set) deletes the vertex and index buffer of a set of marks
constexpr uint32_t skid_new = 0x23fed0; // + (out, max, file, length, box_min, box_max, cell, late) makes a set of marks on the ground, 10 sets at most. Message 198
constexpr uint32_t skid_tree_find = 0x240200; // + (cell, point) the smallest cell of the tree that holds the point, or 0
constexpr uint32_t skid_remove = 0x2402b0; // + (set from 0, mark) removes one mark; the game itself never calls it
constexpr uint32_t skid_put = 0x240360; // + (set from 0, mark, data) writes one mark (corners, colour, texture) and puts it in its cell; 0 = ok
constexpr uint32_t skid_tree_clear = 0x240740; // + (cell) empties a cell and all below it
constexpr uint32_t skid_clear = 0x2407b0; // + (set id from 1) removes all marks of a set
constexpr uint32_t skid_put_all = 0x240820; // + (set, count, marks) erases all and writes a list. Message 201
constexpr uint32_t skid_cell_in_view = 0x240890; // + (cell, view) 0 when the box of the cell lies outside what the view sees
constexpr uint32_t skid_tree_draw = 0x240a10; // + (set, cell, view) puts the marks of all cells in view into the vertex buffer
constexpr uint32_t skid_draw = 0x240c50; // + (set from 0, view, shadow mask) draws one set of marks
constexpr uint32_t skid_draw_all = 0x241040; // + (view, shadow mask, for a screen) draws all sets of marks that are on (10 at most)
constexpr uint32_t skid_delete = 0x2410c0; // + (set) deletes it. Message 199
constexpr uint32_t reflection_probe_new = 0x241330; // + (out, size) a live picture of the surroundings, for mirrors on objects (paint, helmet). Message 210
constexpr uint32_t reflection_probe_set_centre = 0x2414c0; // + (probe, object) object the picture is taken from (probe +4). Message 211
constexpr uint32_t reflection_probe_delete = 0x241500; // + (probe) deletes it. Message 212
constexpr uint32_t cubemap_load = 0x2416c0; // + (out, file) loads a fixed surroundings picture. Message 214
constexpr uint32_t cubemap_delete = 0x241b60; // + (cubemap) deletes it. Message 215
constexpr uint32_t views_init = 0x241c00; // + start of the renderer: clears the view table (only its first 0x750 bytes)
constexpr uint32_t view_new = 0x241c20; // + (out) makes a view, 10 at most. Message 162
constexpr uint32_t visor_trail_buffers_new = 0x241e60; // + (overlay slot) makes the buffers for the trails of the visor drops
constexpr uint32_t view_delete = 0x2420c0; // + (view) deletes a view. Message 170
constexpr uint32_t view_overlay_load = 0x242250; // + (view, slot, file) loads the look of a layer of drops on the lens. Message 171
constexpr uint32_t view_overlay_set = 0x2429e0; // + (view, slot, strength, count, drops, trail_count, trails) this frame's drops on the lens. Message 174
constexpr uint32_t visor_trails_draw = 0x242f20; // + (overlay slot) draws the trails of the visor drops
constexpr uint32_t node_apply_offset = 0x243290; // + (model, node) adds the node's own three angles and shift to its matrix
constexpr uint32_t node_tree_pose = 0x243370; // + (model, node, parent matrix) from the start pose: matrices of a node and all below it
constexpr uint32_t object_nodes_pose = 0x2434a0; // + (object) works out the matrices of all nodes from the start pose and their angles
constexpr uint32_t node_tree_world = 0x243520; // + (model, node, parent matrix) world matrices from the local ones; skips nodes placed by hand (0x4000)
constexpr uint32_t object_nodes_world = 0x243600; // + (object) world matrices of all nodes, if not done yet for this frame
constexpr uint32_t frame_begin = 0x243680; // + starts a picture: begins the VR frame or clears the window
constexpr uint32_t sky_load = 0x243740; // + (sky, angle, height, background, b_angle, b_height, b_size, colour) loads the sky model and the background model (the far hills) and shows them; fails when a sky is already on. Message 69
constexpr uint32_t sky_remove = 0x243860; // + removes the sky models. Message 70
constexpr uint32_t track_relight = 0x2439a0; // + works out the light baked into the track's vertices again, from shade colour, sun colour and direction; the game sends it after a weather change (0x9a50). Message 73
constexpr uint32_t renderer_open = 0x243ad0; // + (12 numbers from core.ini [hacks]) starts the renderer: e3dlog.txt, tables, first settings
constexpr uint32_t renderer_step = 0x243ca0; // + (ms) moves on the time of the 2D pictures with several frames
constexpr uint32_t renderer_close = 0x243cc0; // + end of the renderer: writes the list of the texture cache, closes e3dlog.txt
constexpr uint32_t vr_mode = 0x243db0; // + (on) switches the headset between 3D view and flat screen. Message 64
constexpr uint32_t window_fit_area = 0x243e10; // + (out left, top, right, bottom) the part of the window with the game's shape, 0..1
constexpr uint32_t clip_set_full = 0x243e90; // + (left, top, right, bottom) from now on draws only inside this box; 0..1 is the whole picture
constexpr uint32_t clip_set = 0x243f50; // + (left, top, right, bottom) draws only inside this box; 0..1 is the area with the game's shape
constexpr uint32_t clip_off = 0x244020; // + draws everywhere again
constexpr uint32_t shadow_tables_init = 0x244040; // + start: forgets both tables of shadow groups
constexpr uint32_t shadow_targets_delete = 0x244110; // + (shadow) deletes the pictures of a shadow group and its meshes on the graphics card
constexpr uint32_t shadow_casters_free = 0x244180; // + (shadow) frees the models and node lists of all casters of a group
constexpr uint32_t shadow_new = 0x2441f0; // + (out, size) a shadow for up to 20 objects (messages.inc calls this group particles). Message 218
constexpr uint32_t ambient_shadow_new = 0x2442b0; // + (out, size) as 218 for the soft shadow under objects. Message 223
constexpr uint32_t shadow_caster_add = 0x244380; // + (shadow, object, file, part) adds a shadow model; nodes are matched by name; 20 at most; 0 = ok
constexpr uint32_t shadow_add = 0x244540; // + (shadow, object, file) adds an object that throws this shadow, with its own shadow model. Message 219
constexpr uint32_t shadow_add_part = 0x2445a0; // + (shadow, object, file, part) the same with a named part of the file. Message 220
constexpr uint32_t ambient_shadow_add = 0x244610; // + (shadow, object, file) as 219. Message 224
constexpr uint32_t ambient_shadow_add_part = 0x244670; // + (shadow, object, file, part) as 220. Message 225
constexpr uint32_t shadow_caster_add_template = 0x2446e0; // + (shadow, object, template) adds a loaded shadow model; 20 at most; 0 = ok
constexpr uint32_t shadow_add_template = 0x244890; // + (shadow, object, template) as 219 with a loaded template (153). Message 227
constexpr uint32_t ambient_shadow_add_template = 0x2448e0; // + (shadow, object, template) as 227 for the soft shadow. Message 228
constexpr uint32_t shadow_hide = 0x244930; // + (shadow, object, hidden) leaves an object out. Message 221
constexpr uint32_t shadow_delete = 0x2449b0; // + (shadow) deletes it. Message 222
constexpr uint32_t ambient_shadow_delete = 0x244a10; // + (shadow) deletes it. Message 226
constexpr uint32_t shadow_caster_box_update = 0x244c50; // + (shadow model, its object) box around all nodes, for objects whose nodes move (likely)
constexpr uint32_t node_tree_mark_placed = 0x245060; // + (model, node, 0) marks all nodes below a placed one (0x4000) as placed too
constexpr uint32_t shadow_prepare = 0x245110; // + (shadow, sun direction) copies the poses of the casters and works out the box seen from the sun
constexpr uint32_t shadow_piece_material = 0x245de0; // + (piece, colour) sets texture and transparency for a piece drawn into a shadow picture (likely)
constexpr uint32_t shadow_draw_pictures = 0x245f30; // + (shadow, view) draws the shadow pictures this view needs
constexpr uint32_t track_shadow_buffers_new = 0x246680; // + (track object) puts the fixed shadows of the track on the graphics card
constexpr uint32_t track_shadow_buffers_delete = 0x2469b0; // + (track object) takes the fixed shadows of the track off the graphics card
constexpr uint32_t track_shadow_free = 0x246a60; // + (track shadow data) frees the fixed shadows of the track in memory
constexpr uint32_t shade_block_read = 0x246b70; // + (shade map, offset, corner) reads one point out of a packed block of the shade map, 0..1
constexpr uint32_t shade_tree_find = 0x246c70; // + (shade map, node, corner, size) goes down the tree to the point; 1 and value at +0x5c if found
constexpr uint32_t shade_at = 0x246e30; // + (shade map, x, y, z) how dark the track's shade is at this place, 0..1; 0 without a map
constexpr uint32_t particles_buffers_new = 0x246eb0; // + (particle record) makes the vertex and index buffer of a set of camera-facing pictures
constexpr uint32_t particles_buffers_delete = 0x2470c0; // + (particle record) deletes the buffers of a set of camera-facing pictures
constexpr uint32_t particles_new = 0x247120; // + (out, max) makes a drawn cloud of points (messages.inc calls this group meshes). Message 191
constexpr uint32_t particles_draw = 0x2471c0; // + (view) draws all camera-facing pictures
constexpr uint32_t particles_set = 0x247f60; // + (id, data, count) this frame's points. Message 192
constexpr uint32_t particles_set_texture = 0x247fd0; // + (id, file, log2) picture of the points. Message 193
constexpr uint32_t particles_set_stretch = 0x248160; // + (id, scale) stretches points along their velocity. Message 194
constexpr uint32_t particles_set_own_facing = 0x2481b0; // + (id) each picture of this set faces along its own direction, not to the camera (rain on the screen)
constexpr uint32_t particles_set_unlit = 0x2481e0; // + (id) this set is drawn without light, as the glow spots are
constexpr uint32_t particles_delete = 0x2483b0; // + (id) deletes it. Message 195
constexpr uint32_t object_skin_update = 0x248610; // + (object, flags) works out the corners that follow bones, on the processor
constexpr uint32_t object_morph_update = 0x248f50; // + (object, flags) works out the corners of morph shapes, on the processor
constexpr uint32_t view_update = 0x249790; // + (view) works out matrices, near and far rectangle, corners and 6 planes, if not done yet (+0x10)
constexpr uint32_t box_outside_view_placed = 0x24a090; // + (matrix, min, max, view) 1 when a box in an object's own space lies outside the view
constexpr uint32_t box_outside_view = 0x24a180; // + (min, max, view) 1 when a box in the world lies outside the view
constexpr uint32_t track_shadow_collect = 0x24a250; // + (track shadow data, cell, view) lists the fixed shadows of the cells in view
constexpr uint32_t piece_sort_key = 0x24a320; // + (piece, out texture, out kind) what pieces are sorted by; kind 0 solid, 1 cut out, 2 see-through
constexpr uint32_t pieces_queue_tree = 0x24a3c0; // + (tree, cell, view) puts the pieces of all cells in view into the drawing list
constexpr uint32_t pieces_queue_objects = 0x24a4d0; // + (view, ?, group, ?, detail) puts pieces of all seen objects in the drawing list; 1 sky, 2 background
constexpr uint32_t shadow_cast_track_tree = 0x24b030; // + (shadow, track shadow data, cell, view) one moving shadow on the track pieces of a cell and below
constexpr uint32_t shadows_cast_track = 0x24b4c0; // + (track shadow data, view) draws all moving shadows on the track model into the shadow mask
constexpr uint32_t soft_shadows_cast_track = 0x24b5a0; // + (track shadow data, view) draws all soft contact shadows on the track model
constexpr uint32_t track_shadows_draw = 0x24b6b0; // + (track shadow data, matrix) sorts and draws the listed fixed shadows into the shadow mask
constexpr uint32_t draw_stats_get = 0x24b7e0; // + (9 out ints) triangles, 3 kinds of batches, terrain, texture changes, 3 texture counts; 1 if off
constexpr uint32_t piece_compare = 0x24b8a0; // + (a, b) order of two pieces in the drawing list: solid by texture, see-through far to near
constexpr uint32_t piece_draw = 0x24b960; // + (piece, material block, view, noShadow, noShaders) draws one piece of an object. *(void**)piece is the object
constexpr uint32_t sort_range = 0x24e6a0; // + (first, end, size, compare) sorts things of any size; end is behind the last one
constexpr uint32_t ground_details_draw = 0x24e7b0; // + (view, flags, flat) marks, loose dirt and 3D grass, between solid and see-through pieces
constexpr uint32_t pieces_draw_queue = 0x24e9c0; // + sorts the drawing list and draws its pieces, with the ground details in between
constexpr uint32_t scene_draw_pass = 0x24f200; // + (view, flags, pass, detail) sets fog and camera, then draws sky, background, or terrain and objects
constexpr uint32_t view_draw = 0x24f9c0; // + (view, flags, flat mirror, detail) draws the scene as one view sees it
constexpr uint32_t mirror_in_view = 0x250da0; // + (view, object, mirror) 1 when this mirror of the object is in view
constexpr uint32_t mirror_camera_make = 0x250f10; // + (view, object, mirror, out view, out camera) the camera behind a mirror; 0 if it is needed
constexpr uint32_t mirrors_draw = 0x2513a0; // + (view) draws the pictures of all mirrors this view sees
constexpr uint32_t screen_in_view = 0x2515f0; // + (view, object, screen) 1 when this screen of the object is in view and faces the camera
constexpr uint32_t screens_draw = 0x251800; // + draws the pictures of all screens inside the scene (TV screens)
constexpr uint32_t reflection_terrain_detail = 0x251a60; // + (track object, probe) tells the terrain the detail needed by the six sides of a reflection
constexpr uint32_t reflection_probe_draw = 0x2520a0; // + (probe) draws the six pictures of a live reflection
constexpr uint32_t visor_draw = 0x252790; // + (view) draws dirt, rain drops and trails on the visor
constexpr uint32_t render_frame = 0x252e30; // + (time_ms) draws all views of the 3D scene for this frame. Message 66
constexpr uint32_t flat_screen_draw = 0x2550c0; // + draws the flat 2D picture (menus) as a board in space, for VR and several monitors
constexpr uint32_t camera_new = 0x255ea0; // + (out) makes a camera, 12 at most. Message 178
constexpr uint32_t camera_delete = 0x255f60; // + (camera) deletes it. Message 179
constexpr uint32_t camera_set_matrix = 0x255fe0; // + (camera, matrix) places the camera. Message 177
constexpr uint32_t cameras_init = 0x256020; // + start and end of the renderer: forgets all cameras (0x57c0a0, 12 of 0xe4 bytes)
constexpr uint32_t image_halve_column = 0x256040; // + (from, to, 1, new height, bytes per point) next smaller level of a picture one point wide
constexpr uint32_t image_halve_row = 0x2560b0; // + (from, to, new width, 1, bytes per point) next smaller level of a picture one point high
constexpr uint32_t image_halve = 0x256120; // + (from, to, new width, new height, bytes per point) next smaller level of a picture
constexpr uint32_t image_alpha_scale = 0x2561d0; // + (pixels, w, h, kind, factor) multiplies the alpha; the result is written behind the picture
constexpr uint32_t image_alpha_cover = 0x2562d0; // + (pixels, w, h, kind, limit, factor) share of points whose alpha times factor is over the limit
constexpr uint32_t image_alpha_keep_cover = 0x2563b0; // + (pixels, w, h, kind, share, limit) scales alpha so that smaller levels stay as covered
constexpr uint32_t texture_cache_read_file = 0x256600; // + (entry) reads the list of textures in one file of the cache; 0 if it worked
constexpr uint32_t texture_cache_open = 0x2568f0; // + (folder) turns on the folder with ready-compressed textures. Message 68
constexpr uint32_t texture_cache_save_index = 0x256b00; // + writes the list of cached files ('main'), if something changed
constexpr uint32_t texture_cache_new_name = 0x256d20; // + (out text) random name of 8 letters that is still free in the cache folder
constexpr uint32_t texture_cache_find = 0x256e00; // + (out entry from 1, model file) finds or makes the cache entry of a model file
constexpr uint32_t texture_cache_write_file = 0x256fc0; // + (entry) writes the cached textures of one model file
constexpr uint32_t texture_cache_release = 0x257390; // + (entry from 1) writes the file if it changed and frees the textures in memory
constexpr uint32_t texture_unpack = 0x257510; // + (out pixels, data, bytes, w, h, out kind, copy) unpacks a texture of a model file (zlib)
constexpr uint32_t texture_read_cached = 0x257670; // + (file, cache entry, out bytes, out data, out S3TC kind, record, number) texture by the cache
constexpr uint32_t texture_upload_packed = 0x257f70; // + (out texture, w, h, ?, ?, data, bytes, S3TC kind, ...) puts such a texture on the graphics card
constexpr uint32_t oculus_load = 0x258390; // + loads Oculus.dll and starts it; 0 if a headset is there
constexpr uint32_t oculus_window_size = 0x258590; // + (out w, out h) size the window gets with an Oculus; 1 without one (likely)
constexpr uint32_t oculus_picture_size = 0x2585c0; // + (out w, out h) size of the eye pictures; 1 without an Oculus
constexpr uint32_t oculus_shutdown = 0x258640; // + calls OculusShutdown; 1 without an Oculus
constexpr uint32_t oculus_stereo = 0x258660; // + calls OculusStereo: the scene in 3D
constexpr uint32_t oculus_flat = 0x258680; // + calls Oculus2D: only a flat picture
constexpr uint32_t oculus_begin_frame = 0x2586c0; // + calls OculusBeginFrame; 1 without an Oculus
constexpr uint32_t oculus_end_frame = 0x2586e0; // + calls OculusEndFrame; 1 without an Oculus
constexpr uint32_t oculus_head_pose = 0x258710; // + (out angles[3], out place[3]) where the head is, from the last recentring
constexpr uint32_t oculus_recentre = 0x2588e0; // Makes the present head pose the middle. Message 737
constexpr uint32_t oculus_unload = 0x258970; // ends and unloads Oculus.dll
constexpr uint32_t wgl_load = 0x2589b0; // (HDC) finds the wgl functions: vsync, pbuffers, pixel formats, multisample
constexpr uint32_t monitor_add = 0x258be0; // (HMONITOR, HDC, rectangle, ...) called by Windows per monitor: adds it to the list 0x57b300
constexpr uint32_t display_modes_read = 0x258cc0; // (list, next mode, count, room) reads screen modes from 640x480 and 16 bit up; 1 when done
constexpr uint32_t extra_monitor_add = 0x258e30; // (out number, display, w, h, bpp, refresh) adds a window for an extra monitor
constexpr uint32_t extra_monitor_picture = 0x258e80; // (number, out memory) memory for the picture of an extra monitor; marks it as new
constexpr uint32_t extra_monitors_close = 0x2592e0; // closes the windows of the extra monitors and gives them their screen mode back
constexpr uint32_t extra_monitors_show = 0x259380; // copies the pictures of the extra monitors to their windows
constexpr uint32_t pbuffer_make = 0x259660; // (record, w, h, cube, float, mipmaps) makes a pbuffer with its context and texture; 0 = ok
constexpr uint32_t pbuffer_new = 0x259a60; // (out id, out texture, out state, w, h, cube, samples, float, mipmaps) new pbuffer; 0 = ok
constexpr uint32_t pbuffer_delete = 0x259b10; // (id) deletes a pbuffer
constexpr uint32_t pbuffer_texture_release = 0x259ca0; // (id) takes the pbuffer off its texture, before drawing into it
constexpr uint32_t pbuffer_side_choose = 0x259d10; // (id, side 0-5) which side of a cube pbuffer is drawn into
constexpr uint32_t pbuffer_copy_to_texture = 0x259de0; // (id) copies the pbuffer to its texture, if it cannot be used as one directly
constexpr uint32_t pbuffer_texture_bind = 0x259ef0; // (id) uses the pbuffer itself as texture
constexpr uint32_t pbuffer_make_current = 0x259f60; // (id) OpenGL draws into this pbuffer from now on
constexpr uint32_t gl_window_make_current = 0x259fa0; // OpenGL draws into the window from now on
constexpr uint32_t gl_make_none_current = 0x259fc0; // takes the OpenGL context away from this thread
constexpr uint32_t graphics_probe = 0x259ff0; // (instance, monitor, setup file) finds monitors and what the graphics card can, by a hidden window
constexpr uint32_t gl_window_close = 0x25aa10; // (function) frees targets, context and extra monitors, calls the function, resets the screen mode
constexpr uint32_t frame_end = 0x25aa50; // (HDC) ends the VR frame, swaps the buffers, shows the extra monitors
constexpr uint32_t openvr_load = 0x25ab80; // loads OpenVR.dll and starts it; 0 if a headset is there
constexpr uint32_t openvr_window_size = 0x25ad60; // (out w, out h) size the window gets with OpenVR; 1 without it (likely)
constexpr uint32_t openvr_picture_size = 0x25ad90; // (out w, out h) size of the eye pictures; 1 without OpenVR
constexpr uint32_t openvr_setup = 0x25adc0; // (texture, w, h) calls OpenVRSetup; 1 without OpenVR
constexpr uint32_t openvr_shutdown = 0x25ade0; // calls OpenVRShutdown; 1 without OpenVR
constexpr uint32_t openvr_stereo = 0x25ae00; // calls OpenVR3D: the scene in 3D
constexpr uint32_t openvr_flat = 0x25ae20; // calls OpenVR2D: only a flat picture
constexpr uint32_t openvr_begin_frame = 0x25ae60; // calls OpenVRBeginFrame; 1 without OpenVR
constexpr uint32_t openvr_end_frame = 0x25ae80; // calls OpenVREndFrame; 1 without OpenVR
constexpr uint32_t openvr_head_pose = 0x25aeb0; // (out angles[3], out place[3]) where the head is, from the last recentring
constexpr uint32_t openvr_recentre = 0x25b080; // Makes the present head pose the middle. Message 737
constexpr uint32_t openvr_unload = 0x25b100; // ends and unloads OpenVR.dll
constexpr uint32_t polygon_edge_cut = 0x25b140; // (out corner, a, b, value, tolerance) where the edge from a to b crosses the value; 1 if it does (likely)
constexpr uint32_t shape_cut = 0x25b240; // (corners, count, out one side, out other side, out counts, value, tolerance) cuts a shape in two (likely)
constexpr uint32_t marbles_buffers_new = 0x25b460; // (marbles) makes the buffers for the loose dirt beside the line
constexpr uint32_t marbles_buffers_delete = 0x25b6e0; // (marbles) deletes the buffers and the texture of the loose dirt
constexpr uint32_t marbles_free = 0x25b760; // (marbles) deletes the buffers and all lists of the loose dirt
constexpr uint32_t marbles_draw_tree = 0x25b7a0; // (marbles, cell, view) builds the loose dirt of all cells in view
constexpr uint32_t marbles_draw = 0x25bfe0; // (marbles, view) draws the loose dirt near the camera
constexpr uint32_t marbles_new = 0x25c310; // (marbles, points, line, ...) spreads loose dirt beside a line, as its text file says
constexpr uint32_t triangle_normal = 0x25d5b0; // (out, a, b, c) unit normal of a triangle: (c - a) x (b - a)
constexpr uint32_t grass_read = 0x25d620; // (grass, file) reads the 3D grass of a model: kinds, triangles, cells, textures
constexpr uint32_t grass_buffers_new = 0x25db90; // (grass) makes the buffers and textures of a model's 3D grass
constexpr uint32_t grass_buffers_delete = 0x25de90; // (grass) deletes the buffers and textures of a model's 3D grass
constexpr uint32_t grass_free = 0x25df50; // (grass) frees a model's 3D grass
constexpr uint32_t grass_collect = 0x25dff0; // (grass, kind, cell, view) lists the triangles with grass that are near and in view
constexpr uint32_t grass_draw = 0x25e120; // (grass, view, shadow mask) draws a model's 3D grass
constexpr uint32_t terrain_blocks_prepare = 0x25f030; // (terrain) lowest heights along the edges of each block, and the lists for the levels of detail
constexpr uint32_t terrain_read = 0x25f400; // (track object, file, version) reads heights, layers, plants and blocks into object +0x18f8
constexpr uint32_t terrain_make_diggable = 0x2600c0; // (terrain, points x, points z, block x, block z) prepares a terrain whose heights change; 0 = ok
constexpr uint32_t terrain_update_dug = 0x260340; // (terrain, rut depths, changed blocks or 0) lowers the heights and uncovers the next layers
constexpr uint32_t terrain_block_layers = 0x260d90; // (terrain, block, object, view) lists the layers of a block to draw at this distance
constexpr uint32_t terrain_collect = 0x261350; // (terrain, cell, object, view, ...) lists the layers of all blocks in view
constexpr uint32_t terrain_draw = 0x2614a0; // (terrain, track object, view, matrix, flags) draws the terrain with its layers
constexpr uint32_t terrain_detail_reset = 0x261ba0; // (terrain) forgets which detail the blocks need; start of a frame
constexpr uint32_t terrain_detail_want_tree = 0x261be0; // (terrain, cell, object, view, bias) notes the detail this view needs, for a cell and below
constexpr uint32_t terrain_detail_want = 0x261f60; // (terrain, object, view, bias) notes the detail this view needs, for all blocks
constexpr uint32_t terrain_build_blocks = 0x261fc0; // (terrain) builds the corners of the blocks at the detail that was asked for
constexpr uint32_t terrain_block_shadow_draw = 0x262e80; // (terrain, block) draws the fixed shadow of one block into the shadow mask
constexpr uint32_t terrain_blocks_in_view = 0x262f30; // (terrain, cell, view) lists the blocks in view at +0x1a0, count +0x198
constexpr uint32_t terrain_shadows_draw = 0x263030; // (terrain, view, matrix) draws the fixed shadows on the terrain into the shadow mask
constexpr uint32_t shadow_cast_terrain_tree = 0x2630f0; // (terrain, cell, shadow, view) one moving shadow on the blocks of a cell and below
constexpr uint32_t shadows_cast_terrain = 0x263610; // (terrain, view) draws all moving shadows on the terrain into the shadow mask
constexpr uint32_t soft_shadows_cast_terrain = 0x2636b0; // (terrain, view) draws all soft contact shadows on the terrain
constexpr uint32_t terrain_height_unchecked = 0x263750; // (terrain, x, z, out height) as terrain_height, but does not check the edges
constexpr uint32_t terrain_height = 0x2638c0; // (terrain, x, z, out height) height of the drawn ground, without the base height +0x28; 1 outside
constexpr uint32_t terrain_plants_buffers_new = 0x263900; // (plants) makes the buffers and textures of the plants on the terrain
constexpr uint32_t terrain_plants_buffers_delete = 0x263c00; // (plants) deletes the buffers and textures of the plants on the terrain
constexpr uint32_t terrain_plants_draw_tree = 0x263cc0; // (terrain, plants, kind, cell, view) builds the plants of all cells in view
constexpr uint32_t random_int = 0x268240; // gives a random whole number. Message 18
constexpr uint32_t random_unit = 0x268280; // (out) gives a random number from 0 to 1. Message 17
constexpr uint32_t ini_skip_blanks = 0x285d60; // (text) pointer to the first letter that is no space or tab; 0 if there is none
constexpr uint32_t text_find_end = 0x285dd0; // (text) pointer behind the last letter that is no blank or line end; 0 if there is none
constexpr uint32_t ini_read = 0x285e60; // (file, section, key, out, size) every value out of an ini file
constexpr uint32_t ini_read_float = 0x286110; // reads one number from an ini file (0 = found). Message 40
constexpr uint32_t ini_read_int = 0x2861c0; // reads one whole number from an ini file (0 = found). Message 39
constexpr uint32_t ini_write_text = 0x286230; // writes one text value to an ini file. Message 41
constexpr uint32_t ini_write_int = 0x286850; // writes one whole number to an ini file. Message 42
constexpr uint32_t ini_write_float = 0x2868d0; // writes one number to an ini file. Message 43
constexpr uint32_t stream_init = 0x286980; // clears the state of the one stream of sound; volume 1
constexpr uint32_t stream_fill = 0x2869c0; // (OpenAL buffer) asks the reader for 0x8000 bytes and puts them in; 1 when nothing came
constexpr uint32_t stream_begin = 0x286a70; // makes the 7 buffers of the stream, takes the last sound channel for it and plays
constexpr uint32_t stream_end = 0x286c90; // stops the stream and gives its buffers and channel back
constexpr uint32_t stream_open = 0x286d30; // (channels, rate, int read(buffer, bytes, user), user) opens the one stream, 16 bit; 1 if taken
constexpr uint32_t stream_update = 0x286db0; // refills the stream and starts it again if it ran dry; each sound step
constexpr uint32_t stream_play = 0x286f60; // plays the stream; 1 if none is open
constexpr uint32_t stream_pause = 0x286fa0; // halts the stream; 1 if none is open
constexpr uint32_t stream_volume = 0x286fe0; // (0..1) volume of the stream
constexpr uint32_t stream_is_playing = 0x287040; // 1 while the stream is open and has not ended
constexpr uint32_t stream_close = 0x287060; // ends the stream; another one can be opened then
constexpr uint32_t stream_time = 0x287090; // (out seconds) how far the stream has played
constexpr uint32_t sound_device_open = 0x2870f0; // (device from 1, ?, ?, channels, effects) opens the sound device and makes the channels; 0 = ok
constexpr uint32_t sound_library_unload = 0x287640; // + forgets the sound tables and unloads the OpenAL library
constexpr uint32_t sound_library_load = 0x2876a0; // + loads soft_oal.dll, else openal32.dll, and its functions; writes sllog.txt; 1 if none
constexpr uint32_t channel_is_playing = 0x287dc0; // + (channel) true while OpenAL plays it
constexpr uint32_t sound_loudness = 0x287e00; // + (source record) how loud it is at the ear; under 0.001 it gets no channel
constexpr uint32_t sound_send = 0x287ec0; // + (source record) gives place, speed, volume and pitch to its OpenAL channel
constexpr uint32_t sound_release_channel = 0x2880a0; // + (source record) stops it and gives its channel back; 1 if it had none
constexpr uint32_t channels_sort = 0x2880f0; // + sorts the channels (list 0x399590): free and quiet ones first
constexpr uint32_t channel_give = 0x288430; // + (channel, source record) gives a channel to a sound: samples, loop, reverb
constexpr uint32_t sound_buffers_new = 0x2885a0; // + Makes empty buffers. Message 684
constexpr uint32_t sound_buffers_delete = 0x288630; // + Deletes buffers. Message 685
constexpr uint32_t sound_buffer_fill = 0x288760; // + (buffer, channels, bits, data, bytes, rate, flags) puts samples in a buffer; equal ones are shared
constexpr uint32_t sound_sources_new = 0x288960; // + Makes sources. Message 682
constexpr uint32_t sound_sources_delete = 0x288a70; // + Deletes sources. Message 683
constexpr uint32_t sound_set_buffer = 0x288b30; // + Gives a source its sample and stops the source. Message 676
constexpr uint32_t sound_play = 0x288b90; // + Starts a source. Message 671
constexpr uint32_t sound_stop = 0x288cc0; // + Stops a source. Message 681
constexpr uint32_t sound_loop = 0x288d20; // + Loops a source or not. Message 673
constexpr uint32_t sound_is_playing = 0x288d60; // + Tells whether a source plays. Message 680
constexpr uint32_t sound_min_distance = 0x288d90; // + Sets the distance where a source starts to get quieter. Message 674
constexpr uint32_t sound_rolloff = 0x288dd0; // + Sets how fast a source gets quieter with distance. Message 675
constexpr uint32_t sound_volume = 0x288e10; // + Sets a source's volume. Message 672
constexpr uint32_t sound_position = 0x288e50; // + Sets a source's place in the world. Message 678
constexpr uint32_t sound_velocity = 0x288eb0; // + Sets a source's speed, for doppler. Message 679
constexpr uint32_t sound_pitch = 0x288f10; // + Sets a source's pitch. Message 677
constexpr uint32_t reverb_select = 0x289100; // + (environment number, -1 none) switches the reverb
constexpr uint32_t reverb_box_outside = 0x289160; // + (point, box) 1 when the point lies outside a reverb box
constexpr uint32_t reverb_update = 0x2892a0; // + (x, y, z) switches to the reverb of the box this point is in
constexpr uint32_t float_clamp = 0x289330; // + (value, min, max) the value, kept between min and max
constexpr uint32_t reverb_load = 0x289350; // + Loads a .env file: reverb environments and the boxes where they count. Message 697
constexpr uint32_t reverb_unload = 0x289e30; // + Removes the reverb environments and boxes. Message 698
constexpr uint32_t sound_update = 0x289ef0; // + (ms) sound step of a frame, does its work every 30 ms: gives the loudest sounds a channel
constexpr uint32_t sound_buffer_load = 0x28a2f0; // + Loads a .wav file (PCM) into a buffer. Message 686
constexpr uint32_t sound_wav_load = 0x28a3b0; // + Loads a .wav file into memory only. Message 687
constexpr uint32_t sound_wav_free = 0x28a4a0; // + Frees a loaded wav. Message 688
constexpr uint32_t sound_buffer_from_wav = 0x28a4f0; // + Fills a buffer from a loaded wav. Message 689
constexpr uint32_t soundset_load = 0x28a560; // + Loads a .ssc set: a list of looped sounds with places. Message 693
constexpr uint32_t soundset_free = 0x28a890; // + Frees a set. Message 694
constexpr uint32_t soundset_play = 0x28a930; // + Starts every source of a set. Message 695
constexpr uint32_t soundset_stop = 0x28a9a0; // + Stops every source of a set. Message 696
constexpr uint32_t wav_parse = 0x28aa10; // + (reader, out samples or 0) goes through the pieces of a wav file: channels, bits, rate, samples
constexpr uint32_t wav_open = 0x28ac10; // + (reader, file) opens a wav file and reads its form; 0 if it worked
constexpr uint32_t wav_close = 0x28ac80; // + (reader) closes the file; the reader of pictures uses this same function
constexpr uint32_t control_new = 0x28aca0; // Makes a named control. Message 739
constexpr uint32_t control_delete = 0x28ad50; // Deletes a control. Message 741
constexpr uint32_t control_find = 0x28ade0; // (control from 1) its record of 0x150 bytes at 0x586ec0, or 0
constexpr uint32_t control_name_get = 0x28ae10; // (control, out text) name of a control; 1 if there is none
constexpr uint32_t control_copy = 0x28ae50; // Copies binding and settings. Message 757
constexpr uint32_t control_unbind = 0x28aff0; // (control record) forgets its key or axis, smoothing, curve and force
constexpr uint32_t control_clear = 0x28b060; // Removes the binding. Message 758
constexpr uint32_t forcefeedback_settings_get = 0x28b090; // Reads them. Message 760
constexpr uint32_t forcefeedback_settings_set = 0x28b0e0; // Sets a control's force settings. Message 759
constexpr uint32_t control_smoothing_get = 0x28b130; // Reads it. Message 770
constexpr uint32_t control_smoothing_set = 0x28b170; // Sets how fast the value may rise and fall. Message 769
constexpr uint32_t control_linearity_get = 0x28b1a0; // Reads it. Message 764
constexpr uint32_t control_linearity_set = 0x28b1d0; // Sets the curve: value to the power 1 + linearity. Message 763
constexpr uint32_t control_deadzone_get = 0x28b200; // Reads it. Message 766
constexpr uint32_t control_deadzone_set = 0x28b230; // Sets the dead zone. Message 765
constexpr uint32_t control_gain_get = 0x28b260; // Reads it. Message 768
constexpr uint32_t control_gain_set = 0x28b290; // Sets the gain: value times 2 to the power gain. Message 767
constexpr uint32_t control_input_name = 0x28b2c0; // (out, control record, slot) name of the key, axis, button or hat a control is bound to
constexpr uint32_t control_inputs_needed = 0x28b420; // (control record) how many inputs its binding has: 0, 1 or 2
constexpr uint32_t control_binding_get = 0x28b4f0; // Reads a binding, with readable device and input names. Message 752
constexpr uint32_t control_binding_set = 0x28b5d0; // Writes a binding. Message 753
constexpr uint32_t control_listen_start = 0x28b770; // Remembers the state of all devices, to wait for a new binding. Message 750
constexpr uint32_t control_listen_poll = 0x28b7a0; // Looks for a moved axis or pressed button and binds it. Returns 0 = bound, 1 = nothing yet, 2 = first of two keys bound. Message 751
constexpr uint32_t control_update = 0x28ba70; // (control record, seconds) works out one control: dead zone, smoothing, curve, force, rumble
constexpr uint32_t controls_update = 0x28c160; // (ms, frozen) works out all controls; when frozen only those that also work then
constexpr uint32_t control_value = 0x28c200; // (control, out) Value after dead zone, smoothing, curve and gain. Message 742
constexpr uint32_t control_value_linear = 0x28c230; // Value before smoothing, curve and gain. Message 743
constexpr uint32_t control_input_differs = 0x28c260; // (binding, slot, two ways, control, slot, two ways) 0 when both use the same input
constexpr uint32_t control_same_input = 0x28c330; // Compares the bindings of two controls; returns 0 when they share an input. Message 754
constexpr uint32_t control_check = 0x28c4c0; // (control record) unbinds it when its device or input is not there; 1 if so
constexpr uint32_t controls_check_all = 0x28c500; // does control_check for all controls; after a new controller was found
constexpr uint32_t control_read_line = 0x28c560; // (FILE*, control record) reads the binding of one control from controls.txt
constexpr uint32_t controls_load = 0x28cc20; // Reads all bindings from a file. Message 755
constexpr uint32_t control_write_line = 0x28cd80; // (FILE*, control record) writes the binding of one control to controls.txt
constexpr uint32_t controls_save = 0x28d030; // Writes all bindings to a file. Message 756
constexpr uint32_t forcefeedback_set = 0x28d0e0; // Sets the wanted force. The game sends it every frame while riding. Message 748
constexpr uint32_t control_has_forcefeedback = 0x28d120; // Tells whether the control's device can do force feedback. Message 749
constexpr uint32_t forcefeedback_create = 0x28d160; // Makes the constant force effect on the control's device. Message 744
constexpr uint32_t forcefeedback_start = 0x28d1d0; // Starts the effect. Message 746
constexpr uint32_t forcefeedback_stop = 0x28d220; // Stops the effect. Message 747
constexpr uint32_t forcefeedback_destroy = 0x28d280; // Removes the effect. Message 745
constexpr uint32_t rumble_mode = 0x28d2d0; // Rumble on or off for a control's device. Message 761
constexpr uint32_t rumble_play = 0x28d360; // Runs the two rumble motors. Message 762
constexpr uint32_t control_wheel_lights = 0x28d620; // Sends three numbers to the device by DirectInput Escape, at most once per core.ini ledsupdateperiod. Not used by the game. That they are rpm lights (rpm, first light, red) is a guess. Message 772
constexpr uint32_t control_raw = 0x28d670; // Reads the bound input without dead zone or curve. Not used by the game. Message 771
constexpr uint32_t input_reset = 0x28d730; // clears keyboard, mouse and head tracking
constexpr uint32_t input_update = 0x28d880; // (ms) input step of a frame: keyboard, mouse, controllers, head tracking, controls
constexpr uint32_t key_pressed = 0x28de10; // (scancode) Tells whether a key went down this frame. Message 721
constexpr uint32_t typing_mode_set = 0x28de30; // (on) while on, keys are typed text and not controls
constexpr uint32_t mouse_get = 0x28de50; // (out) pointer x, y, 3 buttons (bytes at +8), 3 clicks (bytes at +0xb), wheel (float at +0x10)
constexpr uint32_t mouse_area_set = 0x28dec0; // (left, top, right, bottom) the part of the window in which the pointer runs from 0 to 1
constexpr uint32_t guid_to_text = 0x28e1a0; // (out text, guid) writes a GUID as text
constexpr uint32_t keyboard_window_message = 0x28e250; // (message, wparam) typed letters, special keys and pasting, for the text input
constexpr uint32_t mouse_window_message = 0x28e470; // (message, wparam, lparam) pointer, buttons and wheel
constexpr uint32_t device_axis_found = 0x28e5d0; // (object info) called by DirectInput per axis: adds it to the newest device
constexpr uint32_t device_found = 0x28e8f0; // (device info) called by DirectInput per device: adds it to the list; 16 at most
constexpr uint32_t dli_update = 0x28ecd0; // (ms, out new) reads all .dli controllers; every 2000 ms looks for new ones
constexpr uint32_t dli_name_get = 0x28f2e0; // (controller, out text) name of a .dli controller as its plugin gives it
constexpr uint32_t dli_id_get = 0x28f330; // (controller, out text) id text of a .dli controller
constexpr uint32_t dli_shown_name_set = 0x28f380; // (controller, text) name under which a .dli controller is shown
constexpr uint32_t dli_axis_name_set = 0x28f3c0; // (controller, 'axis1'..'axis6' or 'slider1'..'slider6', text) shown name of an axis
constexpr uint32_t dli_button_name_set = 0x28f7a0; // (controller, button, text) shown name of a button
constexpr uint32_t dli_pov_name_set = 0x28f7f0; // (controller, hat, text, kind) shown name of a hat; kind 1: up, down, left, right
constexpr uint32_t dli_dial_name_set = 0x28f860; // (controller, dial, text) shown name of a dial
constexpr uint32_t dli_shown_name_get = 0x28f8b0; // (controller, out text) name under which a .dli controller is shown
constexpr uint32_t dli_axis_name_get = 0x28f900; // (controller, axis, out text) shown name of an axis
constexpr uint32_t dli_slider_name_get = 0x28f960; // (controller, slider, out text) shown name of a slider
constexpr uint32_t dli_button_name_get = 0x28f9c0; // (controller, button, out text) shown name of a button
constexpr uint32_t dli_pov_name_get = 0x28fa20; // (controller, hat, out text, out kind) shown name of a hat
constexpr uint32_t dli_dial_name_get = 0x28fa90; // (controller, dial, out text) shown name of a dial
constexpr uint32_t dli_all_still = 0x28faf0; // (out) 1 when no .dli controller was moved
constexpr uint32_t dli_load_file = 0x28fb30; // (path) loads one input plugin (.dli, version 3 or 4); 0 if it worked
constexpr uint32_t dli_load = 0x28fd30; // Loads every .dli input plugin of a folder. Message 705
constexpr uint32_t dli_unload_all = 0x28fe00; // shuts down and unloads all input plugins
constexpr uint32_t dli_rumble = 0x28fe90; // (binding, two strengths) passes rumble on to the plugin of a .dli controller
constexpr uint32_t calibration_init = 0x28fef0; // makes the calibration list 0x3a8340 from the devices and points their axes at it
constexpr uint32_t key_letter = 0x290170; // (out letter, scancode) the letter of a key; 1 if it has none
constexpr uint32_t keyboard_read = 0x2904c0; // asks DirectInput for the state of the keyboard
constexpr uint32_t keyboard_copy = 0x290510; // (out 256 bytes) the state just read, 1 = down, by scancode
constexpr uint32_t mouse_read = 0x290540; // asks DirectInput for the movement of the mouse
constexpr uint32_t mouse_movement_get = 0x2905a0; // (out x, out y, out 3 bytes) movement and buttons just read
constexpr uint32_t devices_all_still = 0x2905e0; // (out) 1 when no DirectInput device was moved
constexpr uint32_t binding_axis_find = 0x290620; // (binding, out device, out offset) record of the DirectInput axis a binding uses, or 0
constexpr uint32_t force_effect_new = 0x290780; // (axis, device, offset, two axes) makes the constant force of an axis; 0 if it worked
constexpr uint32_t force_effect_start = 0x290940; // (axis) starts the force of an axis
constexpr uint32_t force_effect_stop = 0x290970; // (axis) stops the force of an axis
constexpr uint32_t force_effect_delete = 0x2909a0; // (axis, device) deletes the force of an axis and gives the wheel its own spring back
constexpr uint32_t force_effect_set = 0x290a60; // (axis, force -1..1, float[2] direction or 0) changes the force of an axis
constexpr uint32_t device_axis_code = 0x290b40; // (device, axis, out text) which axis it is: X, Y, Z, RX, RY, RZ, Slider1, Slider2
constexpr uint32_t axis_to_unit = 0x290c30; // (raw value, axis) -1..1, 0 at the centre of its range
constexpr uint32_t binding_has_force = 0x290c90; // (binding) 1 when the bound device has force feedback
constexpr uint32_t binding_force_new = 0x290cc0; // (binding, two axes) makes the force for the bound axis; 0 if it worked
constexpr uint32_t binding_force_start = 0x290d10; // (binding) starts the force on the bound axis
constexpr uint32_t binding_force_stop = 0x290d40; // (binding) sets the force on the bound axis to 0 and stops it
constexpr uint32_t binding_force_delete = 0x290d80; // (binding) deletes the force on the bound axis
constexpr uint32_t binding_force_set = 0x290dd0; // (binding, force, direction or 0) changes the force on the bound axis
constexpr uint32_t device_count = 0x290e10; // Number of DirectInput devices. Message 718
constexpr uint32_t device_name_get = 0x290e20; // (device, out text) name of a DirectInput device
constexpr uint32_t device_id_get = 0x290ec0; // (device, out text) GUID of a DirectInput device as text
constexpr uint32_t device_axis_count = 0x290ef0; // Number of axes of a DirectInput device. Message 709
constexpr uint32_t device_axis_name = 0x290f10; // Name of an axis. Message 710
constexpr uint32_t axis_apply_direction = 0x290f20; // (binding, value, two ways) turns the value round if wanted; limits it to 0..1 or -1..1
constexpr uint32_t binding_read_raw = 0x290f80; // (out value, binding, slot, two ways) present value of a key, axis, button, hat or dial
constexpr uint32_t calibration_apply = 0x2918e0; // Makes the edited ranges the saved ones. Message 717
constexpr uint32_t inputs_remember = 0x2920e0; // keeps the state of all controllers, before waiting for one to be moved
constexpr uint32_t inputs_find_moved = 0x2922d0; // (out binding, ...) which axis, button or hat was moved since then
constexpr uint32_t binding_is_dead = 0x2933b0; // (binding, two ways) 1 when its device or input is not there; also looks up the device number
constexpr uint32_t guid_from_text = 0x293920; // (out guid, text) reads a GUID from text
constexpr uint32_t calibration_save = 0x2939d0; // Writes the ranges to a file. Message 719
constexpr uint32_t calibration_same_device = 0x293e00; // (a, b) 0 when two calibrations are of the same device with the same axes
constexpr uint32_t calibration_load = 0x293e90; // Reads the ranges from a file. Message 720
constexpr uint32_t device_has_calibration = 0x294410; // (device) 1 when a saved calibration was found for this DirectInput device
constexpr uint32_t device_axis_range_set = 0x294430; // (device, 'x'..'rz' or 'slider1', min, max, centre) range of an axis
constexpr uint32_t device_shown_name_set = 0x2946a0; // (device, text) name under which a DirectInput device is shown
constexpr uint32_t device_axis_name_set = 0x2946e0; // (device, 'x'..'rz' or 'slider1', text) shown name of an axis
constexpr uint32_t device_button_name_set = 0x294980; // (device, button, text) shown name of a button
constexpr uint32_t device_pov_name_set = 0x2949d0; // (device, hat, text, kind) shown name of a hat; kind 1: up, down, left, right
constexpr uint32_t device_shown_name_get = 0x294a30; // (device, out text) name under which a DirectInput device is shown
constexpr uint32_t device_axis_name_get = 0x294a80; // (device, axis, out text) shown name of an axis
constexpr uint32_t device_button_name_get = 0x294ce0; // (device, button, out text) shown name of a button
constexpr uint32_t device_pov_name_get = 0x294d40; // (device, hat, out text, out kind) shown name of a hat
constexpr uint32_t wheel_lights_send = 0x294dc0; // (binding, three numbers) sends the rev lights to a wheel (DirectInput Escape)
constexpr uint32_t freetrack_load = 0x294e80; // loads FreeTrackClient64.dll, found by the registry
constexpr uint32_t freetrack_read = 0x295030; // reads the head from Freetrack; 1 without it
constexpr uint32_t freetrack_get = 0x295060; // (out float[6]) the head as Freetrack gave it last
constexpr uint32_t freetrack_unload = 0x2950b0; // unloads Freetrack
constexpr uint32_t kinect_load = 0x2950e0; // loads kinect.dll and starts it; 0 if it worked
constexpr uint32_t kinect_read = 0x2951c0; // reads the Kinect; 1 without it
constexpr uint32_t kinect_get = 0x2951f0; // (out float[3]) what the Kinect gave last
constexpr uint32_t kinect_unload = 0x295220; // ends and unloads kinect.dll
constexpr uint32_t trackir_load = 0x295260; // loads NPClient64.dll (TrackIR), found by the registry
constexpr uint32_t trackir_read = 0x295600; // reads the head from TrackIR; 1 without it or when nothing is new
constexpr uint32_t trackir_get = 0x295660; // (out float[6]) the head as TrackIR gave it last: 3 angles, 3 places
constexpr uint32_t trackir_unload = 0x295720; // unloads TrackIR
constexpr uint32_t input_open = 0x295750; // (instance, force period ms, lights period ms, spring, joysticks.cfg) DirectInput and head tracking
constexpr uint32_t devices_update = 0x295a00; // reads all DirectInput devices; inputs named in joysticks.cfg are ignored
constexpr uint32_t input_close = 0x296040; // ends head tracking, input plugins and DirectInput
constexpr uint32_t controller_profiles_init = 0x296080; // start: forgets all layouts of known controllers
constexpr uint32_t controller_profile_read = 0x2960f0; // (cfg, name, kind, device, number, out profile) reads a layout: ranges, names, bindings
constexpr uint32_t controller_profile_load = 0x2968e0; // (file) loads one file of the controllers folder, for each connected controller it fits
constexpr uint32_t controller_profile_give = 0x296c40; // (layout, name, controller, number) gives a .dli controller its layout and shown names
constexpr uint32_t controller_profiles_match = 0x296eb0; // looks for a layout for every .dli controller; each frame
constexpr uint32_t dMultiply2_333 = 0x2abcc0; // physics library
constexpr uint32_t dMassRotate = 0x2abfe0; // physics library
constexpr uint32_t dMassAdd = 0x2ac0c0; // physics library
constexpr uint32_t dMassCheck = 0x2ac1c0; // physics library
constexpr uint32_t dMassSetZero = 0x2ac380; // physics library
constexpr uint32_t dMassSetParameters = 0x2ac3c0; // physics library
constexpr uint32_t dMassSetCylinderTotal = 0x2ac490; // physics library
constexpr uint32_t dMassSetBoxTotal = 0x2ac540; // physics library
constexpr uint32_t dMassTranslate = 0x2ac5e0; // physics library
constexpr uint32_t dBodyDestroy = 0x2ac8b0; // physics library
constexpr uint32_t dBodySetPosition = 0x2aca10; // physics library
constexpr uint32_t dBodySetRotation = 0x2aca60; // physics library
constexpr uint32_t dBodySetLinearVel = 0x2acae0; // physics library
constexpr uint32_t dBodySetAngularVel = 0x2acb00; // physics library
constexpr uint32_t dBodyGetPosition = 0x2acb20; // physics library
constexpr uint32_t dBodyGetRotation = 0x2acb30; // physics library
constexpr uint32_t dBodyGetQuaternion = 0x2acb40; // physics library
constexpr uint32_t dBodyGetLinearVel = 0x2acb50; // physics library
constexpr uint32_t dBodyGetAngularVel = 0x2acb60; // physics library
constexpr uint32_t dBodySetMass = 0x2acb70; // physics library
constexpr uint32_t dBodyGetMass = 0x2acbe0; // physics library
constexpr uint32_t dBodyAddForce = 0x2acc00; // physics library
constexpr uint32_t dBodyAddTorque = 0x2acc40; // physics library
constexpr uint32_t dBodyAddRelForce = 0x2acc80; // physics library
constexpr uint32_t dBodyAddRelTorque = 0x2acd50; // physics library
constexpr uint32_t dBodyAddForceAtPos = 0x2ace20; // physics library
constexpr uint32_t dBodyGetTorque = 0x2ad000; // physics library
constexpr uint32_t dBodyGetRelPointPos = 0x2ad010; // physics library
constexpr uint32_t dBodyGetPointVel = 0x2ad0d0; // physics library
constexpr uint32_t dBodyGetPosRelPoint = 0x2ad190; // physics library
constexpr uint32_t dBodyVectorToWorld = 0x2ad250; // physics library
constexpr uint32_t dBodyEnable = 0x2ad300; // physics library
constexpr uint32_t dBodyDisable = 0x2ad320; // physics library
constexpr uint32_t dBodySetAutoDisableAverageSamplesCount = 0x2ad330; // physics library
constexpr uint32_t dJointDestroy = 0x2ad420; // physics library
constexpr uint32_t dJointGroupCreate = 0x2ad480; // physics library
constexpr uint32_t dJointGroupEmpty = 0x2ad4c0; // physics library
constexpr uint32_t dJointAttach = 0x2ad670; // physics library
constexpr uint32_t dJointSetFeedback = 0x2ad710; // physics library
constexpr uint32_t dWorldCreate = 0x2ad720; // physics library
constexpr uint32_t dWorldDestroy = 0x2ad750; // physics library
constexpr uint32_t dWorldSetGravity = 0x2ad830; // physics library
constexpr uint32_t dWorldSetERP = 0x2ad840; // physics library
constexpr uint32_t dWorldSetCFM = 0x2ad850; // physics library
constexpr uint32_t dWorldQuickStep = 0x2ad860; // physics library
constexpr uint32_t dGeomSetCategoryBits = 0x2ad8f0; // physics library
constexpr uint32_t dBodyCreate = 0x2adda0; // physics library
constexpr uint32_t dJointCreateBall = 0x2ae0c0; // physics library
constexpr uint32_t dJointCreateHinge = 0x2ae0d0; // physics library
constexpr uint32_t dJointCreateSlider = 0x2ae0e0; // physics library
constexpr uint32_t dJointCreateContact = 0x2ae0f0; // physics library
constexpr uint32_t dJointCreateHinge2 = 0x2ae130; // physics library
constexpr uint32_t dJointCreateAMotor = 0x2ae140; // physics library
constexpr uint32_t dJointCreateDBall = 0x2ae150; // physics library
constexpr uint32_t dJointGroupDestroy = 0x2ae160; // physics library
constexpr uint32_t dGeomGetBodyNext = 0x2ae410; // physics library
constexpr uint32_t dGeomDestroy = 0x2ae420; // physics library
constexpr uint32_t dGeomSetData = 0x2ae440; // physics library
constexpr uint32_t dGeomGetData = 0x2ae450; // physics library
constexpr uint32_t dGeomGetBody = 0x2ae460; // physics library
constexpr uint32_t dGeomSetPosition = 0x2ae470; // physics library
constexpr uint32_t dGeomIsSpace = 0x2ae5a0; // physics library
constexpr uint32_t dGeomGetSpace = 0x2ae5c0; // physics library
constexpr uint32_t dGeomSetCollideBits = 0x2ae5d0; // physics library
constexpr uint32_t dGeomEnable = 0x2ae5e0; // physics library
constexpr uint32_t dGeomDisable = 0x2ae5f0; // physics library
constexpr uint32_t dGeomIsEnabled = 0x2ae600; // physics library
constexpr uint32_t dCollide = 0x2ae620; // physics library
constexpr uint32_t dGeomSetBody = 0x2aead0; // physics library
constexpr uint32_t dGeomSetRotation = 0x2aeca0; // physics library
constexpr uint32_t dGeomGetPosition = 0x2aed80; // physics library
constexpr uint32_t dGeomGetRotation = 0x2aedb0; // physics library
constexpr uint32_t dGeomGetQuaternion = 0x2aede0; // physics library
constexpr uint32_t dGeomSetOffsetPosition = 0x2aeee0; // physics library
constexpr uint32_t dGeomSetOffsetRotation = 0x2aef50; // physics library
constexpr uint32_t dCreateCylinder = 0x2afb50; // physics library
constexpr uint32_t dGeomCylinderGetParams = 0x2afbb0; // physics library
constexpr uint32_t dSpaceAdd = 0x2b00a0; // physics library
constexpr uint32_t dSpaceRemove = 0x2b00b0; // physics library
constexpr uint32_t dSpaceCollide = 0x2b00c0; // physics library
constexpr uint32_t dSpaceCollide2 = 0x2b00f0; // physics library
constexpr uint32_t dSimpleSpaceCreate = 0x2b05a0; // physics library
constexpr uint32_t dJointGetBallAnchor2 = 0x2b0a80; // physics library
constexpr uint32_t dJointGetHingeAxis = 0x2b0aa0; // physics library
constexpr uint32_t dJointSetHingeParam = 0x2b0ab0; // physics library
constexpr uint32_t dJointGetHingeAngle = 0x2b0ac0; // physics library
constexpr uint32_t dJointAddHingeTorque = 0x2b0b10; // physics library
constexpr uint32_t dJointSetHingeAnchor = 0x2b0da0; // physics library
constexpr uint32_t dJointSetHingeAxis = 0x2b0de0; // physics library
constexpr uint32_t dCreateSphere = 0x2b0fb0; // physics library
constexpr uint32_t dGeomSpherePointDepth = 0x2b1000; // physics library
constexpr uint32_t dJointGetSliderPosition = 0x2b1620; // physics library
constexpr uint32_t dJointGetSliderAxis = 0x2b1ef0; // physics library
constexpr uint32_t dJointSetSliderParam = 0x2b1f00; // physics library
constexpr uint32_t dJointAddSliderForce = 0x2b1f10; // physics library
constexpr uint32_t dJointSetSliderAxis = 0x2b2340; // physics library
constexpr uint32_t dJointSetAMotorAxis = 0x2b3270; // physics library
constexpr uint32_t dJointSetAMotorParam = 0x2b3400; // physics library
constexpr uint32_t dJointSetAMotorMode = 0x2b3430; // physics library
constexpr uint32_t dJointGetAMotorAngle = 0x2b3460; // physics library
constexpr uint32_t dJointAddAMotorTorques = 0x2b3490; // physics library
constexpr uint32_t dJointSetBallAnchor = 0x2b37d0; // physics library
constexpr uint32_t dJointGetBallAnchor = 0x2b3800; // physics library
constexpr uint32_t dJointSetHinge2Anchor = 0x2b4390; // physics library
constexpr uint32_t dJointSetHinge2Axis1 = 0x2b43d0; // physics library
constexpr uint32_t dJointSetHinge2Axis2 = 0x2b4440; // physics library
constexpr uint32_t dJointSetHinge2Param = 0x2b44b0; // physics library
constexpr uint32_t dJointGetHinge2Axis1 = 0x2b4500; // physics library
constexpr uint32_t dJointGetHinge2Axis2 = 0x2b45c0; // physics library
constexpr uint32_t dJointGetHinge2Angle1 = 0x2b4680; // physics library
constexpr uint32_t dJointSetDBallAnchor1 = 0x2b4c50; // physics library
constexpr uint32_t dJointSetDBallAnchor2 = 0x2b4d00; // physics library
constexpr uint32_t dJointSetDBallDistance = 0x2b4db0; // physics library
constexpr uint32_t dJointGetDBallDistance = 0x2b4e00; // physics library
constexpr uint32_t dJointGetDBallAnchor1 = 0x2b4e10; // physics library
constexpr uint32_t dJointGetDBallAnchor2 = 0x2b4ed0; // physics library
constexpr uint32_t dJointSetDBallParam = 0x2b4f90; // physics library
constexpr uint32_t dCreateBox = 0x2b57f0; // physics library
constexpr uint32_t dGeomBoxGetLengths = 0x2b5860; // physics library
constexpr uint32_t dGeomBoxPointDepth = 0x2b5880; // physics library
constexpr uint32_t dMultiply1_333 = 0x2b8f90; // physics library
constexpr uint32_t dGeomHeightfieldDataCreate = 0x2ba010; // physics library
constexpr uint32_t dGeomHeightfieldDataBuildShort = 0x2ba0a0; // physics library
constexpr uint32_t dGeomHeightfieldDataSetBounds = 0x2ba1e0; // physics library
constexpr uint32_t dCreateHeightfield = 0x2ba210; // physics library
constexpr uint32_t dGeomTriMeshDataCreate = 0x2bc500; // physics library
constexpr uint32_t dGeomTriMeshDataBuildSingle = 0x2bc550; // physics library
constexpr uint32_t dGeomTriMeshDataDestroy = 0x2bc8a0; // physics library
constexpr uint32_t dCreateTriMesh = 0x2bca90; // physics library
constexpr uint32_t dInvertPDMatrix = 0x2bd140; // physics library
constexpr uint32_t dNormalize3 = 0x2bd330; // physics library
constexpr uint32_t dNormalize4 = 0x2bd460; // physics library
constexpr uint32_t dPlaneSpace = 0x2bd530; // physics library
constexpr uint32_t dOrthogonalizeR = 0x2bd680; // physics library
constexpr uint32_t dAlloc = 0x2bd7f0; // physics library
constexpr uint32_t dRealloc = 0x2bd810; // physics library
constexpr uint32_t dFree = 0x2bd830; // physics library
constexpr uint32_t dRSetIdentity = 0x2bf730; // physics library
constexpr uint32_t dQMultiply0 = 0x2bf770; // physics library
constexpr uint32_t dQMultiply1 = 0x2bf860; // physics library
constexpr uint32_t dQMultiply2 = 0x2bf950; // physics library
constexpr uint32_t dQMultiply3 = 0x2bfa40; // physics library
constexpr uint32_t dRfromQ = 0x2bfb30; // physics library
constexpr uint32_t dQfromR = 0x2bfc80; // physics library
constexpr uint32_t dMultiply0_333 = 0x2c5290; // physics library
constexpr uint32_t dWorldSetQuickStepNumIterations = 0x2ad8f0; // physics library
}

// Pointers the game keeps to functions of the graphics and sound drivers, and calls them through. Call through them as well, or patch() one to step in between.
//   auto use = *reinterpret_cast<void(__stdcall**)(unsigned)>(mx::looks() + driver::glUseProgramObjectARB);
namespace driver {
constexpr uint32_t glBlendEquationEXT = 0x398ee0;
constexpr uint32_t glCompressedTexImage2DARB = 0x398ee8;
constexpr uint32_t glLockArraysEXT = 0x398ef0;
constexpr uint32_t glUnlockArraysEXT = 0x398ef8;
constexpr uint32_t glDrawRangeElementsEXT = 0x398f00;
constexpr uint32_t glDrawRangeElementsBaseVertex = 0x398f08;
constexpr uint32_t glBindBufferARB = 0x398f10;
constexpr uint32_t glGenBuffersARB = 0x398f18;
constexpr uint32_t glDeleteBuffersARB = 0x398f20;
constexpr uint32_t glBufferDataARB = 0x398f28;
constexpr uint32_t glBufferSubDataARB = 0x398f30;
constexpr uint32_t glMapBufferARB = 0x398f38;
constexpr uint32_t glUnmapBufferARB = 0x398f40;
constexpr uint32_t glGenFramebuffersEXT = 0x398f48;
constexpr uint32_t glBindFramebufferEXT = 0x398f50;
constexpr uint32_t glFramebufferTexture2DEXT = 0x398f58;
constexpr uint32_t glDeleteFramebuffersEXT = 0x398f60;
constexpr uint32_t glGenRenderbuffersEXT = 0x398f68;
constexpr uint32_t glBindRenderbufferEXT = 0x398f70;
constexpr uint32_t glRenderbufferStorageEXT = 0x398f78;
constexpr uint32_t glFramebufferRenderbufferEXT = 0x398f80;
constexpr uint32_t glDeleteRenderbuffersEXT = 0x398f88;
constexpr uint32_t glRenderbufferStorageMultisampleEXT = 0x398f90;
constexpr uint32_t glBlitFramebufferEXT = 0x398f98;
constexpr uint32_t glActiveTextureARB = 0x398fa0;
constexpr uint32_t glClientActiveTextureARB = 0x398fa8;
constexpr uint32_t glMultiTexCoord2fvARB = 0x398fb0;
constexpr uint32_t glCreateProgramObjectARB = 0x398fb8;
constexpr uint32_t glCreateShaderObjectARB = 0x398fc0;
constexpr uint32_t glShaderSourceARB = 0x398fc8;
constexpr uint32_t glCompileShaderARB = 0x398fd0;
constexpr uint32_t glGetInfoLogARB = 0x398fd8;
constexpr uint32_t glAttachObjectARB = 0x398fe0;
constexpr uint32_t glLinkProgramARB = 0x398fe8;
constexpr uint32_t glUseProgramObjectARB = 0x398ff0;
constexpr uint32_t glGetUniformLocationARB = 0x398ff8;
constexpr uint32_t glGetAttribLocationARB = 0x399000;
constexpr uint32_t glUniform1iARB = 0x399008;
constexpr uint32_t glUniform1fARB = 0x399010;
constexpr uint32_t glUniform2fvARB = 0x399018;
constexpr uint32_t glUniform3fARB = 0x399020;
constexpr uint32_t glUniformMatrix3fvARB = 0x399028;
constexpr uint32_t glUniformMatrix4fvARB = 0x399030;
constexpr uint32_t glEnableVertexAttribArrayARB = 0x399038;
constexpr uint32_t glDisableVertexAttribArrayARB = 0x399040;
constexpr uint32_t glVertexAttribPointerARB = 0x399048;
constexpr uint32_t glDeleteObjectARB = 0x399050;
constexpr uint32_t glClampColorARB = 0x399058;
constexpr uint32_t wglGetExtensionsStringARB = 0x399240;
constexpr uint32_t wglGetPixelFormatAttribivARB = 0x399248;
constexpr uint32_t wglChoosePixelFormatARB = 0x399250;
constexpr uint32_t wglCreatePbufferARB = 0x399258;
constexpr uint32_t wglReleasePbufferDCARB = 0x399260;
constexpr uint32_t wglGetPbufferDCARB = 0x399268;
constexpr uint32_t wglDestroyPbufferARB = 0x399270;
constexpr uint32_t wglSetPbufferAttribARB = 0x399278;
constexpr uint32_t wglBindTexImageARB = 0x399280;
constexpr uint32_t wglReleaseTexImageARB = 0x399288;
constexpr uint32_t wglSwapIntervalEXT = 0x57b2d8;
constexpr uint32_t wglGetSwapIntervalEXT = 0x57b2e0;
constexpr uint32_t alBufferData = 0x585940;
constexpr uint32_t alGenBuffers = 0x585948;
constexpr uint32_t alGenSources = 0x585950;
constexpr uint32_t alDeleteSources = 0x585958;
constexpr uint32_t alSourceStop = 0x585960;
constexpr uint32_t alSourcei = 0x585968;
constexpr uint32_t alSourceQueueBuffers = 0x585970;
constexpr uint32_t alSourcef = 0x585978;
constexpr uint32_t alSource3f = 0x585980;
constexpr uint32_t alSourcePlay = 0x585988;
constexpr uint32_t alSourceUnqueueBuffers = 0x585990;
constexpr uint32_t alDeleteBuffers = 0x585998;
constexpr uint32_t alGetSourcei = 0x5859a0;
constexpr uint32_t alGetSourcef = 0x5859a8;
constexpr uint32_t alSourcePause = 0x5859b0;
constexpr uint32_t alGetString = 0x5859b8;
constexpr uint32_t alGetError = 0x5859c0;
constexpr uint32_t alListener3f = 0x5859c8;
constexpr uint32_t alListenerfv = 0x5859d0;
constexpr uint32_t alSource3i = 0x5859d8;
constexpr uint32_t alcOpenDevice = 0x5859e0;
constexpr uint32_t alcIsExtensionPresent = 0x5859e8;
constexpr uint32_t alcGetIntegerv = 0x5859f0;
constexpr uint32_t alcCreateContext = 0x5859f8;
constexpr uint32_t alcMakeContextCurrent = 0x585a00;
constexpr uint32_t alcGetError = 0x585a08;
constexpr uint32_t alcDestroyContext = 0x585a10;
constexpr uint32_t alcCloseDevice = 0x585a18;
constexpr uint32_t alcGetString = 0x585a20;
constexpr uint32_t alGetProcAddress = 0x585a28;
constexpr uint32_t alGenEffects = 0x585a30;
constexpr uint32_t alDeleteEffects = 0x585a38;
constexpr uint32_t alIsEffect = 0x585a40;
constexpr uint32_t alEffecti = 0x585a48;
constexpr uint32_t alEffectf = 0x585a50;
constexpr uint32_t alGenFilters = 0x585a58;
constexpr uint32_t alDeleteFilters = 0x585a60;
constexpr uint32_t alIsFilter = 0x585a68;
constexpr uint32_t alFilteri = 0x585a70;
constexpr uint32_t alFilterf = 0x585a78;
constexpr uint32_t alGenAuxiliaryEffectSlots = 0x585a80;
constexpr uint32_t alDeleteAuxiliaryEffectSlots = 0x585a88;
constexpr uint32_t alIsAuxiliaryEffectSlot = 0x585a90;
constexpr uint32_t alAuxiliaryEffectSloti = 0x585a98;
constexpr uint32_t glGetError = 0x3215a0;
constexpr uint32_t glDisable = 0x3215a8;
constexpr uint32_t glEnable = 0x3215b0;
constexpr uint32_t glBindTexture = 0x3215b8;
constexpr uint32_t glBlendFunc = 0x3215c0;
constexpr uint32_t glAlphaFunc = 0x3215c8;
constexpr uint32_t glDepthMask = 0x3215d0;
constexpr uint32_t glFogfv = 0x3215d8;
constexpr uint32_t glDisableClientState = 0x3215e0;
constexpr uint32_t glTexGeni = 0x3215e8;
constexpr uint32_t glTexCoordPointer = 0x3215f0;
constexpr uint32_t glEnableClientState = 0x3215f8;
constexpr uint32_t glColorPointer = 0x321600;
constexpr uint32_t glNormalPointer = 0x321608;
constexpr uint32_t glVertexPointer = 0x321610;
constexpr uint32_t glGetFloatv = 0x321618;
constexpr uint32_t glGetIntegerv = 0x321620;
constexpr uint32_t wglGetProcAddress = 0x321628;
constexpr uint32_t glGetString = 0x321630;
constexpr uint32_t glViewport = 0x321638;
constexpr uint32_t glTexEnvi = 0x321640;
constexpr uint32_t glClearColor = 0x321648;
constexpr uint32_t glCullFace = 0x321650;
constexpr uint32_t glFrontFace = 0x321658;
constexpr uint32_t glDepthFunc = 0x321660;
constexpr uint32_t glReadPixels = 0x321668;
constexpr uint32_t glFlush = 0x321670;
constexpr uint32_t glReadBuffer = 0x321678;
constexpr uint32_t glClear = 0x321680;
constexpr uint32_t glVertex3f = 0x321688;
constexpr uint32_t glColor3fv = 0x321690;
constexpr uint32_t glTexImage2D = 0x321698;
constexpr uint32_t glTexParameterf = 0x3216a0;
constexpr uint32_t glTexParameteri = 0x3216a8;
constexpr uint32_t glGenTextures = 0x3216b0;
constexpr uint32_t glPixelStorei = 0x3216b8;
constexpr uint32_t glTexSubImage2D = 0x3216c0;
constexpr uint32_t glDeleteTextures = 0x3216c8;
constexpr uint32_t glDrawElements = 0x3216d0;
constexpr uint32_t glColor3f = 0x3216d8;
constexpr uint32_t glTexGenfv = 0x3216e0;
constexpr uint32_t glColor4f = 0x3216e8;
constexpr uint32_t glPolygonMode = 0x3216f0;
constexpr uint32_t glScissor = 0x3216f8;
constexpr uint32_t glMultMatrixf = 0x321700;
constexpr uint32_t glOrtho = 0x321708;
constexpr uint32_t glNormal3f = 0x321710;
constexpr uint32_t glMaterialfv = 0x321718;
constexpr uint32_t glColorMaterial = 0x321720;
constexpr uint32_t glFrustum = 0x321728;
constexpr uint32_t glMaterialf = 0x321730;
constexpr uint32_t glLightfv = 0x321738;
constexpr uint32_t glLightModelfv = 0x321740;
constexpr uint32_t glFogf = 0x321748;
constexpr uint32_t glFogi = 0x321750;
constexpr uint32_t wglMakeCurrent = 0x321758;
constexpr uint32_t wglGetCurrentContext = 0x321760;
constexpr uint32_t wglShareLists = 0x321768;
constexpr uint32_t wglCreateContext = 0x321770;
constexpr uint32_t wglGetCurrentDC = 0x321778;
constexpr uint32_t wglDeleteContext = 0x321780;
constexpr uint32_t glCopyTexSubImage2D = 0x321788;
constexpr uint32_t glLoadMatrixf = 0x321790;
constexpr uint32_t glMatrixMode = 0x321798;
constexpr uint32_t glEnd = 0x3217a0;
constexpr uint32_t glVertex3fv = 0x3217a8;
constexpr uint32_t glTexCoord2fv = 0x3217b0;
constexpr uint32_t glColor4ubv = 0x3217b8;
constexpr uint32_t glBegin = 0x3217c0;
constexpr uint32_t glLoadIdentity = 0x3217c8;
}

// The same for what the game takes from Windows and from its C runtime. Memory that the game is to free must come from its own malloc or operator_new.
namespace windows {
constexpr uint32_t timeEndPeriod = 0x321940; // WINMM
constexpr uint32_t timeBeginPeriod = 0x321948; // WINMM
constexpr uint32_t timeGetTime = 0x321950; // WINMM
constexpr uint32_t CloseClipboard = 0x3217f8; // USER32
constexpr uint32_t OpenClipboard = 0x321800; // USER32
constexpr uint32_t DispatchMessageA = 0x321808; // USER32
constexpr uint32_t SetWindowLongPtrA = 0x321810; // USER32
constexpr uint32_t ShowWindow = 0x321818; // USER32
constexpr uint32_t SetWindowPos = 0x321820; // USER32
constexpr uint32_t GetDesktopWindow = 0x321828; // USER32
constexpr uint32_t DefWindowProcA = 0x321830; // USER32
constexpr uint32_t EmptyClipboard = 0x321838; // USER32
constexpr uint32_t EnumDisplaySettingsA = 0x321840; // USER32
constexpr uint32_t GetMonitorInfoA = 0x321848; // USER32
constexpr uint32_t ChangeDisplaySettingsExA = 0x321850; // USER32
constexpr uint32_t SetWindowTextA = 0x321858; // USER32
constexpr uint32_t MessageBoxA = 0x321860; // USER32
constexpr uint32_t EnumDisplayMonitors = 0x321868; // USER32
constexpr uint32_t ChangeDisplaySettingsA = 0x321870; // USER32
constexpr uint32_t GetClipboardData = 0x321878; // USER32
constexpr uint32_t MapVirtualKeyA = 0x321880; // USER32
constexpr uint32_t CallWindowProcA = 0x321888; // USER32
constexpr uint32_t AdjustWindowRect = 0x321890; // USER32
constexpr uint32_t LoadCursorA = 0x321898; // USER32
constexpr uint32_t DestroyWindow = 0x3218a0; // USER32
constexpr uint32_t RegisterClassExA = 0x3218a8; // USER32
constexpr uint32_t ReleaseDC = 0x3218b0; // USER32
constexpr uint32_t PeekMessageA = 0x3218b8; // USER32
constexpr uint32_t LoadImageA = 0x3218c0; // USER32
constexpr uint32_t UpdateWindow = 0x3218c8; // USER32
constexpr uint32_t FillRect = 0x3218d0; // USER32
constexpr uint32_t SetClipboardData = 0x3218d8; // USER32
constexpr uint32_t CreateWindowExA = 0x3218e0; // USER32
constexpr uint32_t GetWindowLongA = 0x3218e8; // USER32
constexpr uint32_t UnregisterClassA = 0x3218f0; // USER32
constexpr uint32_t ShowCursor = 0x3218f8; // USER32
constexpr uint32_t TranslateMessage = 0x321900; // USER32
constexpr uint32_t GetDC = 0x321908; // USER32
constexpr uint32_t SendMessageA = 0x321910; // USER32
constexpr uint32_t GetClientRect = 0x321918; // USER32
constexpr uint32_t LoadIconA = 0x321920; // USER32
constexpr uint32_t PostQuitMessage = 0x321928; // USER32
constexpr uint32_t GetWindowLongPtrA = 0x321930; // USER32
constexpr uint32_t GetTickCount = 0x321148; // KERNEL32
constexpr uint32_t QueryPerformanceCounter = 0x321150; // KERNEL32
constexpr uint32_t Sleep = 0x321178; // KERNEL32
constexpr uint32_t GetStockObject = 0x321030; // GDI32
constexpr uint32_t SelectObject = 0x321038; // GDI32
constexpr uint32_t CreateCompatibleDC = 0x321040; // GDI32
constexpr uint32_t CreateDIBSection = 0x321048; // GDI32
constexpr uint32_t BitBlt = 0x321050; // GDI32
constexpr uint32_t SetPixelFormat = 0x321058; // GDI32
constexpr uint32_t DescribePixelFormat = 0x321060; // GDI32
constexpr uint32_t ChoosePixelFormat = 0x321068; // GDI32
constexpr uint32_t CreateSolidBrush = 0x321078; // GDI32
constexpr uint32_t DeleteObject = 0x321080; // GDI32
constexpr uint32_t SetTextColor = 0x321088; // GDI32
constexpr uint32_t GetDeviceCaps = 0x321090; // GDI32
constexpr uint32_t SetBkColor = 0x321098; // GDI32
constexpr uint32_t malloc = 0x3211f8; // MSVCR90
constexpr uint32_t fopen = 0x321228; // MSVCR90
constexpr uint32_t fclose = 0x321238; // MSVCR90
constexpr uint32_t fwrite = 0x321258; // MSVCR90
constexpr uint32_t fread = 0x321260; // MSVCR90
constexpr uint32_t free = 0x321290; // MSVCR90
constexpr uint32_t calloc = 0x3212f8; // MSVCR90
constexpr uint32_t realloc = 0x321300; // MSVCR90
constexpr uint32_t rand = 0x321400; // MSVCR90
constexpr uint32_t srand = 0x321408; // MSVCR90
constexpr uint32_t operator_new = 0x3211b0; // MSVCR90
constexpr uint32_t operator_delete = 0x321490; // MSVCR90
constexpr uint32_t DirectInput8Create = 0x321020; // DINPUT8
}

// The shader programs of the game. To put one of your own in its place: compile it, write its number to `program` and where its variables are to every `at`.
namespace shaders {
struct Program { uint32_t program, vertex, fragment; const char* draws; }; // where its number is kept (0 until it is made), and its two texts (0: OpenGL does that part itself)
constexpr Program all[] = {
    {0x5831a0, 0x391050, 0x391210, "darkening texture, light and shadow"},
    {0x398508, 0x38cf60, 0x38d140, "wet: darkening texture, wet map, mirror picture, shadow"},
    {0x3984b8, 0, 0x391fb0, "blur sideways (bloom, visor drops)"},
    {0x398cd8, 0, 0x392310, "blur up and down (bloom, visor drops)"},
    {0x398e30, 0, 0x391e20, "bloom: keeps only what is brighter than 1.0"},
    {0x398a58, 0x385cb0, 0x387440, "shine map and cube reflection"},
    {0x3986d0, 0x385cb0, 0x387b40, "shine map and cube reflection (second set)"},
    {0x398a88, 0x385cb0, 0x385dd0, "shine map, no shadow"},
    {0x398c78, 0x385cb0, 0x386270, "shine map, no shadow (second set)"},
    {0x398560, 0x386710, 0x386870, "shine map with shadow"},
    {0x398c90, 0x385cb0, 0x386d90, "only the shine (extra drawing on top)"},
    {0x398e40, 0x385cb0, 0x3870a0, "only the cube reflection (extra drawing on top)"},
    {0x398d10, 0x38ffe0, 0x390180, "plain surface, sun light and shadow"},
    {0x398a40, 0x390440, 0x390500, "two textures multiplied, no light (vertex colour)"},
    {0x398640, 0x390440, 0x390690, "second texture laid over the first by its alpha, no light"},
    {0x398948, 0x390840, 0x390a00, "two textures multiplied, light and shadow"},
    {0x398dc0, 0x390840, 0x390d20, "second texture over the first by its alpha, light and shadow"},
    {0x398de0, 0x388850, 0x388950, "wet surface with flat mirror picture, no light (vertex colour)"},
    {0x3985b0, 0x388c70, 0x388e40, "wet surface with flat mirror picture, light and shadow"},
    {0x398b58, 0x391550, 0x391700, "particles, light and shadow"},
    {0x398928, 0x3919a0, 0x391ad0, "3D grass, light per pixel and shadow"},
    {0x398748, 0x38fe60, 0x38ff00, "texture times colour"},
    {0x3988b0, 0x37f0b0, 0x37f3a0, "terrain: bottom layer, no shadow"},
    {0x398540, 0x37f200, 0x37f5f0, "terrain: bottom layer with shadow"},
    {0x398ae8, 0x37f0b0, 0x37f8d0, "terrain: layer with one mask, no shadow"},
    {0x398aa0, 0x37f0b0, 0x37fb80, "terrain: layer with two masks, no shadow"},
    {0x398e08, 0x37f200, 0x37fea0, "terrain: layer with one mask and shadow"},
    {0x398bd0, 0x37f200, 0x3801f0, "terrain: layer with two masks and shadow"},
    {0x398ac0, 0x37f0b0, 0x3805b0, "terrain: layer mixed with the base texture by one mask, no shadow"},
    {0x398658, 0x37f0b0, 0x380910, "terrain: layer mixed with the base texture by two masks, no shadow"},
    {0x398850, 0x37f200, 0x380cd0, "terrain: mixed with base texture, one mask, shadow"},
    {0x398ca8, 0x37f200, 0x3810c0, "terrain: mixed with base texture, two masks, shadow"},
    {0x3989b8, 0, 0x38f880, "visor drops: draws one drop into the height picture"},
    {0x398918, 0x38f800, 0x38f960, "visor drops: bends the scene behind the drops"},
    {0x398c48, 0, 0x37c520, "blur towards the left and right edge of the picture"},
    {0x398c58, 0x37c710, 0x37c980, "bump map, no shadow"},
    {0x3985e0, 0x37ce40, 0x37d0f0, "bump map with shadow"},
    {0x398eb8, 0x37d620, 0x37d8b0, "bump map, two textures multiplied, no shadow"},
    {0x398ce8, 0x37d620, 0x37dda0, "bump map, second texture over by alpha, no shadow"},
    {0x3984d8, 0x37e2a0, 0x37e570, "bump map, two textures multiplied, shadow"},
    {0x398608, 0x37e2a0, 0x37eb10, "bump map, second texture over by alpha, shadow"},
    {0x398880, 0x37ce40, 0x381510, "terrain: bump map, one mask, shadow"},
    {0x398480, 0x37ce40, 0x381ae0, "terrain: bump map, two masks, shadow"},
    {0x3989d8, 0x37ce40, 0x382110, "terrain: bump map, no mask, shadow"},
    {0x398c00, 0x382670, 0x382b50, "terrain: bump map and cube reflection, one mask, shadow"},
    {0x398b80, 0x382670, 0x3834b0, "terrain: bump map and cube reflection, two masks, shadow"},
    {0x398700, 0x382670, 0x383e80, "terrain: bump map and cube reflection, no mask, shadow"},
    {0x398a08, 0x384770, 0x384c10, "bump map and cube reflection (reflection mixed in)"},
    {0x398d30, 0x384770, 0x385460, "bump map and cube reflection (reflection added)"},
    {0x3984c8, 0x388240, 0x3883e0, "bump map with flat mirror picture"},
    {0x3988d0, 0x3892f0, 0x3895e0, "wet surface: bump map, flat mirror picture, shadow"},
    {0x398e70, 0x389dd0, 0x38a0e0, "wet surface: bump, two textures multiplied, mirror picture, shadow"},
    {0x398b10, 0x389dd0, 0x38a930, "wet surface: bump, second texture over by alpha, mirror picture, shadow"},
    {0x3989c8, 0, 0x38b190, "bump map with flat mirror picture and one fixed factor"},
    {0x398580, 0x38b7c0, 0x38ba90, "bump map with darkening texture and shadow"},
    {0x584840, 0x38c040, 0x38c330, "bump map with darkening texture, shadow, two textures multiplied"},
    {0x583680, 0x38c040, 0x38c940, "bump map with darkening texture, shadow, second texture over by alpha"},
    {0x398970, 0x38d690, 0x38d9a0, "wet: bump, darkening texture, wet map, mirror picture, shadow"},
    {0x398d70, 0x38e260, 0x38e590, "wet: bump, darkening texture, wet map, mirror picture, shadow, two textures multiplied"},
    {0x398680, 0x38e260, 0x38eec0, "wet: bump, darkening texture, wet map, mirror picture, shadow, second texture over by alpha"},
};
struct Variable { int of; uint32_t at; const char* name; bool attribute; }; // of: which of the programs above
constexpr Variable variables[] = {
    {0, 0x5831ac, "tex", false},
    {0, 0x5831b0, "alphaMul", false},
    {0, 0x5831b4, "LightPosition", false},
    {0, 0x5831b8, "shadowMap", false},
    {0, 0x5831bc, "TexCoordProj", false},
    {1, 0x398514, "tex", false},
    {1, 0x398518, "alphaMul", false},
    {1, 0x39851c, "LightPosition", false},
    {1, 0x398520, "shadowMap", false},
    {1, 0x398524, "glossMap", false},
    {1, 0x398528, "WetMap", false},
    {1, 0x39852c, "WetFactor", false},
    {1, 0x398530, "reflectionMap", false},
    {1, 0x398534, "RefFactor", false},
    {1, 0x398538, "TexCoordProj", false},
    {5, 0x398a64, "tex", false},
    {5, 0x398a68, "specMap", false},
    {5, 0x398a6c, "cubeMap", false},
    {5, 0x398a70, "RefMap", false},
    {5, 0x398a74, "CameraRot", false},
    {5, 0x398a78, "LightPosition", false},
    {5, 0x398a7c, "RefFactor", false},
    {5, 0x398a80, "RefFactorMin", false},
    {5, 0x398a84, "FresExp", false},
    {6, 0x3986dc, "tex", false},
    {6, 0x3986e0, "specMap", false},
    {6, 0x3986e4, "cubeMap", false},
    {6, 0x3986e8, "RefMap", false},
    {6, 0x3986ec, "CameraRot", false},
    {6, 0x3986f0, "LightPosition", false},
    {6, 0x3986f4, "RefFactor", false},
    {6, 0x3986f8, "RefFactorMin", false},
    {6, 0x3986fc, "FresExp", false},
    {7, 0x398a94, "tex", false},
    {7, 0x398a98, "specMap", false},
    {7, 0x398a9c, "LightPosition", false},
    {8, 0x398c84, "tex", false},
    {8, 0x398c88, "specMap", false},
    {8, 0x398c8c, "LightPosition", false},
    {9, 0x39856c, "tex", false},
    {9, 0x398570, "specMap", false},
    {9, 0x398574, "LightPosition", false},
    {9, 0x398578, "shadowMap", false},
    {9, 0x39857c, "TexCoordProj", false},
    {10, 0x398c9c, "specMap", false},
    {10, 0x398ca0, "LightPosition", false},
    {11, 0x398e4c, "CameraRot", false},
    {11, 0x398e50, "cubeMap", false},
    {11, 0x398e54, "RefMap", false},
    {11, 0x398e58, "RefFactor", false},
    {11, 0x398e5c, "RefFactorMin", false},
    {11, 0x398e60, "FresExp", false},
    {12, 0x398d1c, "tex", false},
    {12, 0x398d20, "LightPosition", false},
    {12, 0x398d24, "shadowMap", false},
    {12, 0x398d28, "TexCoordProj", false},
    {13, 0x398a4c, "tex", false},
    {13, 0x398a50, "tex2", false},
    {14, 0x39864c, "tex", false},
    {14, 0x398650, "tex2", false},
    {15, 0x398954, "tex", false},
    {15, 0x398958, "tex2", false},
    {15, 0x39895c, "LightPosition", false},
    {15, 0x398960, "shadowMap", false},
    {15, 0x398964, "TexCoordProj", false},
    {16, 0x398dcc, "tex", false},
    {16, 0x398dd0, "tex2", false},
    {16, 0x398dd4, "LightPosition", false},
    {16, 0x398dd8, "shadowMap", false},
    {16, 0x398ddc, "TexCoordProj", false},
    {17, 0x398dec, "tex", false},
    {17, 0x398df0, "reflectionMap", false},
    {17, 0x398df4, "glossMap", false},
    {17, 0x398df8, "TexCoordProj", false},
    {17, 0x398dfc, "Wet", false},
    {17, 0x398e00, "WetFactor", false},
    {17, 0x398e04, "RefFactor", false},
    {18, 0x3985bc, "tex", false},
    {18, 0x3985c0, "shadowMap", false},
    {18, 0x3985c4, "reflectionMap", false},
    {18, 0x3985c8, "glossMap", false},
    {18, 0x3985cc, "LightPosition", false},
    {18, 0x3985d0, "TexCoordProj", false},
    {18, 0x3985d4, "Wet", false},
    {18, 0x3985d8, "WetFactor", false},
    {18, 0x3985dc, "RefFactor", false},
    {19, 0x398b64, "tex", false},
    {19, 0x398b68, "LightPosition", false},
    {19, 0x398b6c, "shadowMap", false},
    {19, 0x398b70, "TexCoordProj", false},
    {20, 0x398934, "tex", false},
    {20, 0x398938, "LightPosition", false},
    {20, 0x39893c, "shadowMap", false},
    {20, 0x398940, "TexCoordProj", false},
    {21, 0x398754, "tex", false},
    {21, 0x398758, "TexCoordProj", false},
    {22, 0x3988bc, "tex", false},
    {22, 0x3988c0, "repetitions", false},
    {22, 0x3988c4, "LightPosition", false},
    {23, 0x39854c, "tex", false},
    {23, 0x398550, "repetitions", false},
    {23, 0x398554, "LightPosition", false},
    {23, 0x398558, "shadowMap", false},
    {23, 0x39855c, "TexCoordProj", false},
    {24, 0x398af4, "tex", false},
    {24, 0x398af8, "repetitions", false},
    {24, 0x398afc, "mask", false},
    {24, 0x398b00, "LightPosition", false},
    {25, 0x398aac, "tex", false},
    {25, 0x398ab0, "repetitions", false},
    {25, 0x398ab4, "mask", false},
    {25, 0x398ab8, "mask2", false},
    {25, 0x398abc, "LightPosition", false},
    {26, 0x398e14, "tex", false},
    {26, 0x398e18, "repetitions", false},
    {26, 0x398e1c, "mask", false},
    {26, 0x398e20, "LightPosition", false},
    {26, 0x398e24, "shadowMap", false},
    {26, 0x398e28, "TexCoordProj", false},
    {27, 0x398bdc, "tex", false},
    {27, 0x398be0, "repetitions", false},
    {27, 0x398be4, "mask", false},
    {27, 0x398be8, "mask2", false},
    {27, 0x398bec, "LightPosition", false},
    {27, 0x398bf0, "shadowMap", false},
    {27, 0x398bf4, "TexCoordProj", false},
    {28, 0x398acc, "tex", false},
    {28, 0x398ad0, "basetex", false},
    {28, 0x398ad4, "repetitions", false},
    {28, 0x398ad8, "baserepetitions", false},
    {28, 0x398adc, "mask", false},
    {28, 0x398ae0, "LightPosition", false},
    {29, 0x398664, "tex", false},
    {29, 0x398668, "basetex", false},
    {29, 0x39866c, "repetitions", false},
    {29, 0x398670, "baserepetitions", false},
    {29, 0x398674, "mask", false},
    {29, 0x398678, "mask2", false},
    {29, 0x39867c, "LightPosition", false},
    {30, 0x39885c, "tex", false},
    {30, 0x398860, "basetex", false},
    {30, 0x398864, "repetitions", false},
    {30, 0x398868, "baserepetitions", false},
    {30, 0x39886c, "mask", false},
    {30, 0x398870, "LightPosition", false},
    {30, 0x398874, "shadowMap", false},
    {30, 0x398878, "TexCoordProj", false},
    {31, 0x398cb4, "tex", false},
    {31, 0x398cb8, "basetex", false},
    {31, 0x398cbc, "repetitions", false},
    {31, 0x398cc0, "baserepetitions", false},
    {31, 0x398cc4, "mask", false},
    {31, 0x398cc8, "mask2", false},
    {31, 0x398ccc, "LightPosition", false},
    {31, 0x398cd0, "shadowMap", false},
    {31, 0x398cd4, "TexCoordProj", false},
    {35, 0x398c64, "tex", false},
    {35, 0x398c68, "bumpMap", false},
    {35, 0x398c6c, "LightPosition", false},
    {35, 0x398c70, "repetitions", false},
    {35, 0x398c74, "Tangent", true},
    {36, 0x3985ec, "tex", false},
    {36, 0x3985f0, "bumpMap", false},
    {36, 0x3985f4, "shadowMap", false},
    {36, 0x3985f8, "LightPosition", false},
    {36, 0x3985fc, "repetitions", false},
    {36, 0x398600, "TexCoordProj", false},
    {36, 0x398604, "Tangent", true},
    {37, 0x398ec4, "tex", false},
    {37, 0x398ec8, "tex2", false},
    {37, 0x398ecc, "bumpMap", false},
    {37, 0x398ed0, "LightPosition", false},
    {37, 0x398ed4, "repetitions", false},
    {37, 0x398ed8, "Tangent", true},
    {38, 0x398cf4, "tex", false},
    {38, 0x398cf8, "tex2", false},
    {38, 0x398cfc, "bumpMap", false},
    {38, 0x398d00, "LightPosition", false},
    {38, 0x398d04, "repetitions", false},
    {38, 0x398d08, "Tangent", true},
    {39, 0x3984e4, "tex", false},
    {39, 0x3984e8, "tex2", false},
    {39, 0x3984ec, "bumpMap", false},
    {39, 0x3984f0, "shadowMap", false},
    {39, 0x3984f4, "LightPosition", false},
    {39, 0x3984f8, "repetitions", false},
    {39, 0x3984fc, "TexCoordProj", false},
    {39, 0x398500, "Tangent", true},
    {40, 0x398614, "tex", false},
    {40, 0x398618, "tex2", false},
    {40, 0x39861c, "bumpMap", false},
    {40, 0x398620, "shadowMap", false},
    {40, 0x398624, "LightPosition", false},
    {40, 0x398628, "repetitions", false},
    {40, 0x39862c, "TexCoordProj", false},
    {40, 0x398630, "Tangent", true},
    {41, 0x39888c, "tex", false},
    {41, 0x398890, "repetitions", false},
    {41, 0x398894, "mask", false},
    {41, 0x398898, "bumpMap", false},
    {41, 0x39889c, "shadowMap", false},
    {41, 0x3988a0, "LightPosition", false},
    {41, 0x3988a4, "bumpRepetitions", false},
    {41, 0x3988a8, "TexCoordProj", false},
    {41, 0x3988ac, "Tangent", true},
    {42, 0x39848c, "tex", false},
    {42, 0x398490, "repetitions", false},
    {42, 0x398494, "mask", false},
    {42, 0x398498, "mask2", false},
    {42, 0x39849c, "bumpMap", false},
    {42, 0x3984a0, "shadowMap", false},
    {42, 0x3984a4, "LightPosition", false},
    {42, 0x3984a8, "bumpRepetitions", false},
    {42, 0x3984ac, "TexCoordProj", false},
    {42, 0x3984b0, "Tangent", true},
    {43, 0x3989e4, "tex", false},
    {43, 0x3989e8, "repetitions", false},
    {43, 0x3989ec, "bumpMap", false},
    {43, 0x3989f0, "shadowMap", false},
    {43, 0x3989f4, "LightPosition", false},
    {43, 0x3989f8, "bumpRepetitions", false},
    {43, 0x3989fc, "TexCoordProj", false},
    {43, 0x398a00, "Tangent", true},
    {44, 0x398c0c, "tex", false},
    {44, 0x398c10, "repetitions", false},
    {44, 0x398c14, "mask", false},
    {44, 0x398c18, "bumpMap", false},
    {44, 0x398c1c, "cubeMap", false},
    {44, 0x398c20, "RefMap", false},
    {44, 0x398c24, "shadowMap", false},
    {44, 0x398c28, "LightPosition", false},
    {44, 0x398c2c, "bumpRepetitions", false},
    {44, 0x398c30, "RefFactor", false},
    {44, 0x398c34, "RefFactorMin", false},
    {44, 0x398c38, "FresExp", false},
    {44, 0x398c3c, "ObjToCubeSpace", false},
    {44, 0x398c40, "TexCoordProj", false},
    {44, 0x398c44, "Tangent", true},
    {45, 0x398b8c, "tex", false},
    {45, 0x398b90, "repetitions", false},
    {45, 0x398b94, "mask", false},
    {45, 0x398b98, "mask2", false},
    {45, 0x398b9c, "bumpMap", false},
    {45, 0x398ba0, "cubeMap", false},
    {45, 0x398ba4, "RefMap", false},
    {45, 0x398ba8, "shadowMap", false},
    {45, 0x398bac, "LightPosition", false},
    {45, 0x398bb0, "bumpRepetitions", false},
    {45, 0x398bb4, "RefFactor", false},
    {45, 0x398bb8, "RefFactorMin", false},
    {45, 0x398bbc, "FresExp", false},
    {45, 0x398bc0, "ObjToCubeSpace", false},
    {45, 0x398bc4, "TexCoordProj", false},
    {45, 0x398bc8, "Tangent", true},
    {46, 0x39870c, "tex", false},
    {46, 0x398710, "repetitions", false},
    {46, 0x398714, "bumpMap", false},
    {46, 0x398718, "cubeMap", false},
    {46, 0x39871c, "RefMap", false},
    {46, 0x398720, "shadowMap", false},
    {46, 0x398724, "LightPosition", false},
    {46, 0x398728, "bumpRepetitions", false},
    {46, 0x39872c, "RefFactor", false},
    {46, 0x398730, "RefFactorMin", false},
    {46, 0x398734, "FresExp", false},
    {46, 0x398738, "ObjToCubeSpace", false},
    {46, 0x39873c, "TexCoordProj", false},
    {46, 0x398740, "Tangent", true},
    {47, 0x398a14, "tex", false},
    {47, 0x398a18, "bumpMap", false},
    {47, 0x398a1c, "cubeMap", false},
    {47, 0x398a20, "RefMap", false},
    {47, 0x398a24, "LightPosition", false},
    {47, 0x398a28, "repetitions", false},
    {47, 0x398a2c, "RefFactor", false},
    {47, 0x398a30, "RefFactorMin", false},
    {47, 0x398a34, "FresExp", false},
    {47, 0x398a38, "ObjToCubeSpace", false},
    {47, 0x398a3c, "Tangent", true},
    {48, 0x398d3c, "tex", false},
    {48, 0x398d40, "bumpMap", false},
    {48, 0x398d44, "cubeMap", false},
    {48, 0x398d48, "RefMap", false},
    {48, 0x398d4c, "LightPosition", false},
    {48, 0x398d50, "repetitions", false},
    {48, 0x398d54, "RefFactor", false},
    {48, 0x398d58, "RefFactorMin", false},
    {48, 0x398d5c, "FresExp", false},
    {48, 0x398d60, "ObjToCubeSpace", false},
    {48, 0x398d64, "Tangent", true},
    {50, 0x3988dc, "tex", false},
    {50, 0x3988e0, "shadowMap", false},
    {50, 0x3988e4, "reflectionMap", false},
    {50, 0x3988e8, "glossMap", false},
    {50, 0x3988ec, "bumpMap", false},
    {50, 0x3988f0, "LightPosition", false},
    {50, 0x3988f4, "repetitions", false},
    {50, 0x3988f8, "TexCoordProj", false},
    {50, 0x3988fc, "Wet", false},
    {50, 0x398900, "WetFactor", false},
    {50, 0x398904, "RefFactorMin", false},
    {50, 0x398908, "RefFactor", false},
    {50, 0x39890c, "FresExp", false},
    {50, 0x398910, "Tangent", true},
    {51, 0x398e7c, "tex", false},
    {51, 0x398e80, "tex2", false},
    {51, 0x398e84, "shadowMap", false},
    {51, 0x398e88, "reflectionMap", false},
    {51, 0x398e8c, "glossMap", false},
    {51, 0x398e90, "bumpMap", false},
    {51, 0x398e94, "LightPosition", false},
    {51, 0x398e98, "repetitions", false},
    {51, 0x398e9c, "TexCoordProj", false},
    {51, 0x398ea0, "Wet", false},
    {51, 0x398ea4, "WetFactor", false},
    {51, 0x398ea8, "RefFactorMin", false},
    {51, 0x398eac, "RefFactor", false},
    {51, 0x398eb0, "FresExp", false},
    {51, 0x398eb4, "Tangent", true},
    {52, 0x398b1c, "tex", false},
    {52, 0x398b20, "tex2", false},
    {52, 0x398b24, "shadowMap", false},
    {52, 0x398b28, "reflectionMap", false},
    {52, 0x398b2c, "glossMap", false},
    {52, 0x398b30, "bumpMap", false},
    {52, 0x398b34, "LightPosition", false},
    {52, 0x398b38, "repetitions", false},
    {52, 0x398b3c, "TexCoordProj", false},
    {52, 0x398b40, "Wet", false},
    {52, 0x398b44, "WetFactor", false},
    {52, 0x398b48, "RefFactorMin", false},
    {52, 0x398b4c, "RefFactor", false},
    {52, 0x398b50, "FresExp", false},
    {52, 0x398b54, "Tangent", true},
    {54, 0x39858c, "tex", false},
    {54, 0x398590, "alphaMul", false},
    {54, 0x398594, "bumpMap", false},
    {54, 0x398598, "shadowMap", false},
    {54, 0x39859c, "LightPosition", false},
    {54, 0x3985a0, "repetitions", false},
    {54, 0x3985a4, "TexCoordProj", false},
    {54, 0x3985a8, "Tangent", true},
    {55, 0x58484c, "tex", false},
    {55, 0x584850, "tex2", false},
    {55, 0x584854, "alphaMul", false},
    {55, 0x584858, "bumpMap", false},
    {55, 0x58485c, "shadowMap", false},
    {55, 0x584860, "LightPosition", false},
    {55, 0x584864, "repetitions", false},
    {55, 0x584868, "TexCoordProj", false},
    {55, 0x58486c, "Tangent", true},
    {56, 0x58368c, "tex", false},
    {56, 0x583690, "tex2", false},
    {56, 0x583694, "alphaMul", false},
    {56, 0x583698, "bumpMap", false},
    {56, 0x58369c, "shadowMap", false},
    {56, 0x5836a0, "LightPosition", false},
    {56, 0x5836a4, "repetitions", false},
    {56, 0x5836a8, "TexCoordProj", false},
    {56, 0x5836ac, "Tangent", true},
    {57, 0x39897c, "tex", false},
    {57, 0x398980, "alphaMul", false},
    {57, 0x398984, "bumpMap", false},
    {57, 0x398988, "LightPosition", false},
    {57, 0x39898c, "shadowMap", false},
    {57, 0x398990, "glossMap", false},
    {57, 0x398994, "WetMap", false},
    {57, 0x398998, "WetFactor", false},
    {57, 0x39899c, "reflectionMap", false},
    {57, 0x3989a0, "repetitions", false},
    {57, 0x3989a4, "RefFactorMin", false},
    {57, 0x3989a8, "RefFactor", false},
    {57, 0x3989ac, "FresExp", false},
    {57, 0x3989b0, "TexCoordProj", false},
    {57, 0x3989b4, "Tangent", true},
    {58, 0x398d7c, "tex", false},
    {58, 0x398d80, "tex2", false},
    {58, 0x398d84, "alphaMul", false},
    {58, 0x398d88, "bumpMap", false},
    {58, 0x398d8c, "LightPosition", false},
    {58, 0x398d90, "shadowMap", false},
    {58, 0x398d94, "glossMap", false},
    {58, 0x398d98, "WetMap", false},
    {58, 0x398d9c, "WetFactor", false},
    {58, 0x398da0, "reflectionMap", false},
    {58, 0x398da4, "repetitions", false},
    {58, 0x398da8, "RefFactorMin", false},
    {58, 0x398dac, "RefFactor", false},
    {58, 0x398db0, "FresExp", false},
    {58, 0x398db4, "TexCoordProj", false},
    {58, 0x398db8, "Tangent", true},
    {59, 0x39868c, "tex", false},
    {59, 0x398690, "tex2", false},
    {59, 0x398694, "alphaMul", false},
    {59, 0x398698, "bumpMap", false},
    {59, 0x39869c, "LightPosition", false},
    {59, 0x3986a0, "shadowMap", false},
    {59, 0x3986a4, "glossMap", false},
    {59, 0x3986a8, "WetMap", false},
    {59, 0x3986ac, "WetFactor", false},
    {59, 0x3986b0, "reflectionMap", false},
    {59, 0x3986b4, "repetitions", false},
    {59, 0x3986b8, "RefFactorMin", false},
    {59, 0x3986bc, "RefFactor", false},
    {59, 0x3986c0, "FresExp", false},
    {59, 0x3986c4, "TexCoordProj", false},
    {59, 0x3986c8, "Tangent", true},
};
}

namespace msg { // for engine and engine_hook. A + in front: online too. Behind the arguments their kinds: i number, f decimal, p pointer. Then what it does, and what the arguments want
constexpr int title_count_add = 5; // : counts one more unseen message; the window title shows (n) MX Bikes (system)
constexpr int random_unit = 17; // (out) p: gives a random number from 0 to 1 [out float] (random)
constexpr int random_int = 18; // p: gives a random whole number [out int] (random)
constexpr int fps_show = 20; // ii: shows or hides the frame-rate counter [on, corner (bit0 right, bit1 bottom)] (system)
constexpr int version_show = 21; // ii: shows or hides the version text [on, corner] (system)
constexpr int render_stats_show = 22; // ii: shows or hides the drawing statistics [on, corner] (system)
constexpr int screenshot = 29; // p: saves a screenshot in a folder [folder] (system)
constexpr int screenshot_large = 30; // p: saves a high-resolution screenshot, size from core.ini [hrs] [folder] (system)
constexpr int time_now = 32; // p: gives the current time as a number [out time] (system)
constexpr int date_parts = 33; // (time, year, month, day) pppp: splits a time into day, month and year [time, out three numbers] (system)
constexpr int time_parts = 34; // (time, hour, minute, second) pppp: splits a time into hour, minute and second [time, out three numbers] (system)
constexpr int quit = 35; // : ends the game at the end of the frame (system)
constexpr int ini_read_text = 38; // (file, section, key, out) ppppi: reads one text value from an ini file (0 = found) [file, section, key, out text, capacity] (ini files)
constexpr int ini_read_int = 39; // pppp: reads one whole number from an ini file (0 = found) [file, section, key, out int] (ini files)
constexpr int ini_read_float = 40; // pppp: reads one number from an ini file (0 = found) [file, section, key, out float] (ini files)
constexpr int ini_write_text = 41; // pppp: writes one text value to an ini file [file, section, key, text] (ini files)
constexpr int ini_write_int = 42; // pppi: writes one whole number to an ini file [file, section, key, int] (ini files)
constexpr int ini_write_float = 43; // pppf: writes one number to an ini file [file, section, key, float] (ini files)
constexpr int cfg_open = 44; // (out, file) pp: opens a cfg file with nested blocks (0 = done; at most 10 at once) [out handle, file] (cfg files)
constexpr int cfg_read_text = 45; // (cfg, out, key) ipp: reads one text value by path such as block/key (0 = found) [handle, out text, path format, values...] (cfg files)
constexpr int cfg_read_int = 46; // ipp: reads one whole number by path (0 = found) [handle, out int, path format, values...] (cfg files)
constexpr int cfg_read_number = 47; // (cfg, out, key) ipp: reads one number by path (0 = found) [handle, out float, path format, values...] (cfg files)
constexpr int cfg_close = 48; // (cfg) i: closes a cfg file [handle] (cfg files)
constexpr int report_new = 49; // (out, file, title) ppp: Begins a report page (10 slots); 55 writes it as an HTML file [out handle; file path; title] (html reports)
constexpr int report_text = 50; // (report, size, align, format, ...) iiip: Adds a line of text, printf style [report; size in percent; alignment (guess); format; values] (html reports)
constexpr int report_break = 51; // (report) i: Adds a line break [report] (html reports)
constexpr int report_table = 52; // (out, report, columns, widths, aligns, a, b, c) piippiii: Adds a table [out table number; report; columns; widths; alignments; three style numbers, the game gives 100, 100, 2 (meaning is a guess: width, size, spacing)] (html reports)
constexpr int report_cell = 53; // (report, table, row, column, style, text) iiiiip: Fills one cell [report; table; row, -1 for the heading (guess); column; style; text] (html reports)
constexpr int report_table_title = 54; // (report, table, text, size, align) iipii: Puts a title over a table [report; table; text; size; alignment] (html reports)
constexpr int report_write = 55; // (report) i: Writes the page to its HTML file and frees it [report] (html reports)
constexpr int display_ratio = 62; // + (mode) i: sets the picture shape used for cameras and 2D drawing [mode: 0 from the window size, 1-5 fixed shapes (stored 0x57cbcc, result 0x57cbd0)] (renderer)
constexpr int vr_kind = 63; // + : tells which headset system is running [returns 0 none, 1 Oculus, 2 OpenVR (0x565e30)] (renderer)
constexpr int vr_mode = 64; // + (on) i: switches the headset between 3D view and flat screen [on: 1 = a picture per eye, 0 = flat picture (0x5844c4)] (renderer)
constexpr int vr_recentre = 65; // + : takes the present head position as straight ahead [none] (renderer)
constexpr int render_frame = 66; // + (time_ms) i: draws all views of the 3D scene for this frame [time_ms: the time of the frame, stored at 0x399080, used for moving parts and animation] (renderer)
constexpr int graphics_settings = 67; // + (values) p: gives the renderer all its quality settings [values: 19 four-byte values: texture quality, texture size, filter, anisotropy (float), detail bias (float), terrain detail bias (float), mirrors off, screens off, reflections off, shaders off, map shadows off, shadows off, wet-ground reflections off, 3D grass off, marbles off, HDR on, three mirror-view values. Copied to 0x57cb80-0x57cbc8] (renderer)
constexpr int texture_cache_open = 68; // + (folder) p: turns on the folder with ready-compressed textures [folder: path ending in a backslash; its index file is main (magic CCH). The game passes <cache folder>textures\] (renderer)
constexpr int sky_load = 69; // + (sky, angle, height, background, b_angle, b_height, b_size, colour) pffpfffp: loads the sky model and the background model (the far hills) and shows them; fails when a sky is already on [sky: model file; angle, height: its turn and place; background: model file or null; b_angle, b_height, b_size: its turn, place and size (names as in the track's .amb file); colour: float[3], the sky colour (0x57cc2c-34)] (renderer)
constexpr int sky_remove = 70; // + : removes the sky models [none] (renderer)
constexpr int ambient_set = 71; // + (r, g, b) fff: sets the colour of the light in the shade [r,g,b: floats, cut to 0..1 (0x57cc40/44/48)] (renderer)
constexpr int fog_set = 72; // + (density, r, g, b) ffff: sets thickness and colour of the fog and turns it on [density: float, picture fades with exp(-density*distance); r,g,b: floats (0x57cb70, 0x57cc10-18)] (renderer)
constexpr int track_relight = 73; // + : works out the light baked into the track's vertices again, from shade colour, sun colour and direction; the game sends it after a weather change (0x9a50) [none] (renderer)
constexpr int screen_get = 74; // + (width, height, multisample, mode) pppp: reads the size and kind of the game window [all are outputs: width and height in pixels; multisample samples (may be null); window mode (may be null)] (renderer)
constexpr int display_sizes_count = 75; // + (count) p: counts the screen sizes the monitor can show [count: output] (renderer)
constexpr int display_sizes = 76; // + (list, capacity) pi: lists the screen sizes the monitor can show [list: output, pairs width,height; capacity: how many pairs fit] (renderer)
constexpr int display_depths = 77; // + (width, height, count, list) iipp: lists the colour depths for one screen size [width,height: size; count: output; list: output] (renderer)
constexpr int display_rates = 78; // + (width, height, bpp, count, list) iiipp: lists the refresh rates for one screen size and depth [width,height,bpp: mode; count: output; list: output, Hz] (renderer)
constexpr int max_anisotropy = 79; // + (out) p: tells the strongest texture sharpening the graphics card can do [out: float output (0x5847e0)] (renderer)
constexpr int vr_screen_place = 80; // + (matrix, size) pf: places the flat 2D screen in the 3D world of the headset [matrix: 4x4 floats (0x5844fc); size: float (0x58453c)] (renderer)
constexpr int object_load = 81; // + (out, file, skin, flags) pppi: loads a model file into the scene and makes an object [out id; file .map/.edf/.hrc (chosen by extension); skin: list of up to 10 .pnt files separated by '|', or 0; flags: not 0 = leave out the extra layers of the materials. A flat model such as misc\pitboard\pitboard.edf is seen from one side only, this one from its -z] (scene objects)
constexpr int object_load_part = 82; // + (out, file, part, skin, flags) ppppi: makes an object from one named model inside an .edf (the file's EXT list) [out id; file; part = model name in the file; skin list; flags as 81] (scene objects)
constexpr int object_load_attached = 83; // + (out, file, skin, parent, node, flags) pppipi: loads a model as a child of a node of another object [out id; file; skin list; parent object id; node name in the parent; flags as 81] (scene objects)
constexpr int object_load_part_attached = 84; // + (out, file, part, skin, parent, node, flags) ppppipi: 82 and 83 together [out id; file; part name; skin list; parent id; node name; flags] (scene objects)
constexpr int object_new_helper = 85; // + (out) p: makes an empty object [out id] (scene objects)
constexpr int object_new_sphere = 86; // + (out, radius, segments, colour) pfii: makes a sphere (scene objects)
constexpr int object_new_cylinder = 87; // + (out, radius, height, segments, colour, matrix) pffiip: makes a cylinder [out id; radius; height; segments; 0xrrggbb; matrix: where it sits inside its object, never 0] (scene objects)
constexpr int object_resize_cylinder = 88; // + (id, radius, height) iff: changes a cylinder made with 87 (scene objects)
constexpr int object_new_box = 89; // + (out, x, y, z, colour, matrix) pfffip: makes a box [out id; full size; 0xrrggbb; matrix: where the box sits inside its object, never 0. Message 90 places the object itself] (scene objects)
constexpr int object_set_matrix = 90; // + (id, matrix) ip: places an object [id; matrix as in messages.inc] (scene objects)
constexpr int object_set_position = 91; // + (id, x, y, z) ifff: changes only the position part of the object's matrix (+0x128,+0x138,+0x148) [id; position in metres. The game never sends it] (scene objects)
constexpr int object_delete = 92; // + (id) i: deletes an object; children stay and lose their parent [id] (scene objects)
constexpr int object_set_hidden = 93; // + (id, hidden) ii: hides or shows [id; 0/1] (scene objects)
constexpr int object_hide_in_view = 94; // + (id, view) ii: not drawn in one view [id; view index] (scene objects)
constexpr int object_show_only_in_view = 95; // + (id, view) ii: drawn only in one view [id; view index] (scene objects)
constexpr int object_set_opacity = 96; // + (id, opacity) if: opacity of the whole object [id; 0..1; third argument, missing in messages.inc: 0 = the object does not hide what is drawn after it, 1 = it does (object +0x26c)] (scene objects)
constexpr int object_receive_shadows = 97; // + (id) i: lets the moving shadows fall on this object as they do on the ground (object flag 0x400, bit 1 at +8 of every piece); no message takes it back [id. The game uses it for the start gate (0x5180); the drawing test is 0x24b960] (scene objects)
constexpr int object_set_frame_all = 98; // + (id, frame) ii: shows picture number <frame> in every material that has more pictures, also in the track's plants [id; frame, limited to the picture count of each texture. The game: 0 dry, 1 wet track] (scene objects)
constexpr int material_find = 99; // + (out, id, name) pip: finds a material by name [out index; id; name] (scene objects)
constexpr int material_add_stencil = 100; // + (id, material, file, glyph_width, out) iipip: loads a picture to be stamped onto the material's texture [id; material index; image or .spr file; width of one letter in pixels, 0 = the whole picture; out stencil index. The texture must be editable (flag 0x40)] (scene objects)
constexpr int texture_restore_glyph = 101; // + (id, material, x, y, stencil) iiiii: puts the original pixels back under one stamp [id; material; pixel x, y from the top; stencil] (scene objects)
constexpr int texture_stamp = 102; // + (id, material, x, y, stencil, glyph, blend) iiiiiii: stamps one letter/picture over the ORIGINAL texture, alpha of the texture kept [id; material; x; y; stencil; glyph number; blend 0 = cut at half alpha, 1 = mix by alpha] (scene objects)
constexpr int texture_stamp_alpha = 103; // + (id, material, x, y, stencil, glyph, blend) iiiiiii: as 102 but writes alpha too [as 102. The game never sends it] (scene objects)
constexpr int texture_stamp_raw = 104; // + (id, material, x, y, stencil, glyph) iiiiii: copies the pixels without mixing [as 102 without blend. The game never sends it] (scene objects)
constexpr int texture_stamp_over = 105; // + (id, material, x, y, stencil, glyph, blend) iiiiiii: stamps over the CURRENT picture, so stamps add up [as 102] (scene objects)
constexpr int texture_patches = 106; // + (id, material, stencil, amount, blend) iiifi: draws the first part of a list of small pictures (.spr) and restores the others, alpha kept [id; material; stencil from a .spr file; amount 0..1 of the list; blend. Never sent by the game] (scene objects)
constexpr int texture_patches_alpha = 107; // + (id, material, stencil, amount, blend) iiifi: as 106, writes alpha [as 106. Never sent by the game] (scene objects)
constexpr int texture_patches_raw = 108; // + (id, material, stencil, amount) iiif: as 106, plain copy [as 106 without blend. Never sent by the game] (scene objects)
constexpr int texture_patches_add = 109; // + (id, material, stencil, amount, blend) iiifi: as 106, over the current picture and without restoring [as 106. Never sent by the game] (scene objects)
constexpr int texture_fill = 110; // + (id, material, rgba) iii: fills an editable texture with one colour [id; material; colour. Never sent by the game] (scene objects)
constexpr int texture_restore_rect = 111; // + (id, material, x, y, w, h) iiiiii: puts the original pixels back in a rectangle [id; material; pixels from the top left. Never sent by the game] (scene objects)
constexpr int material_set_frame = 112; // + (id, material, frame) iii: shows picture number <frame> of a texture with more pictures (scene objects)
constexpr int material_scroll = 113; // + (id, material, x, y, z) iifff: sets the material's own light (glow) colour; messages.inc calls it material_scroll, which is wrong [id; material; colour written to material +0x20..0x28 and, when the shader has a glow map (flag 0x80), to shader +0x3c..0x44] (scene objects)
constexpr int material_set_offset = 114; // + (id, material, u, v) iiff: moves the texture on the surface (material +0x2c = 1, +0x30, +0x34) [id; material index; offset in texture widths. The game moves the drive chain with it (0x522d0)] (scene objects)
constexpr int material_layer_set_frame = 115; // + (id, material, layer, frame) iiii: picture number of one extra layer of a material [id; material; layer; frame] (scene objects)
constexpr int material_layer_set_colour = 116; // + (id, material, layer, r, g, b) iiifff: colour of one extra layer of a material [id; material; layer; colour 0..1] (scene objects)
constexpr int object_layer_set_frame = 117; // + (id, layer, frame) iii: 115 for every material [id; layer; frame] (scene objects)
constexpr int object_layer_set_colour = 118; // + (id, layer, r, g, b) iifff: 116 for every material [id; layer; colour] (scene objects)
constexpr int object_set_morph = 119; // + (id, channel, value) iif: moves a shape channel (morph) in all nodes that have one [id; channel; value on the channel's time line] (scene objects)
constexpr int node_find = 120; // + (out, id, name) pip: finds a node/bone by name [out number; id; name] (scene objects)
constexpr int node_set_hidden = 121; // + (id, node, hidden) iii: hides one node (scene objects)
constexpr int node_rotate = 122; // + (id, node, x, y, z) iifff: turns a node (angles at node +0xa8) (scene objects)
constexpr int node_move = 123; // + (id, node, x, y, z) iifff: shifts a node from its rest place (node +0xb4) (scene objects)
constexpr int node_get_matrix = 124; // + (id, node, out) iip: reads a node's matrix (scene objects)
constexpr int node_place = 125; // + (id, node, place, place_base) iipp: places a node by full matrix, overriding pose (node flag 0x4000) [id; node; matrix; base matrix. Never sent by the game] (scene objects)
constexpr int node_unplace = 126; // + (id, node) ii: ends 125 [id; node. Never sent by the game] (scene objects)
constexpr int node_layer_set_frame = 127; // + (id, node, layer, frame) iiii: lowest picture number of one of the first three material layers, for this node only (node +0x284,+0x288,+0x28c; used in 0x24e9c0) [id; node; layer 1..3; frame. Never sent by the game.] (scene objects)
constexpr int node_set_morph = 128; // + (id, node, channel, value) iiif: 119 for one node [id; node; channel; value. Never sent by the game] (scene objects)
constexpr int anim_load = 129; // + (id, file) ip: adds the animations of an .anm file to an object [id; file] (scene objects)
constexpr int anim_find = 130; // + (id, out, name) ipp: finds an animation by name [id; out index; name] (scene objects)
constexpr int anim_play = 131; // + (id, anim, mode) iii: starts an animation [id; animation; mode 1..5] (scene objects)
constexpr int anim_stop = 132; // + (id, anim) ii: stops it (scene objects)
constexpr int anim_set_position = 133; // + (id, anim, position) iif: jumps to a place in the animation [id; animation; 0..1] (scene objects)
constexpr int anim_set_weight = 134; // + (id, anim, weight) iif: how much the animation counts [id; animation; weight] (scene objects)
constexpr int anim_set_layer = 135; // + (id, anim, layer) iii: puts an animation on a layer; layers are made as needed [id; animation; layer number] (scene objects)
constexpr int layer_set_weight = 136; // + (id, layer, weight) iif: how much a layer counts (scene objects)
constexpr int ik_add = 137; // + (id, out, end, offset, axis, middle, root) ipppppp: adds a limb solver of three bones [id; out number; end bone name; offset vec3; axis vec3 or 0; middle bone; root bone] (scene objects)
constexpr int ik_set = 138; // + (id, ik, mode, target, second, axis, loose) iiipppf: sets the goal of a limb solver [id; solver; mode 0 off, 1 point, 2 nearest reachable point on the line target-second, 3 plane through target with normal second, 4 the same plane but only when past it; target vec3; second vec3; axis vec3 or 0; looseness] (scene objects)
constexpr int ik_mark_static = 139; // + ii: prepares a chain for another solver (never sent by the game) [object, chain] (scene objects)
constexpr int node_set_limits = 140; // + (id, node, xmin, xmax, ymin, ymax, zmin, zmax) iiffffff: angle limits of a node, used by the limb solvers [id; node; six angles (node +0x3d8 on, +0x3dc..)] (scene objects)
constexpr int track_set_terrain = 141; // + (id, columns, rows, ...) iipffiii: builds the ground of the drawn track from the physics height grid [id; grid data from message 346] (scene objects)
constexpr int track_update_terrain = 142; // + (id, data, dirty) ipp: uploads the changed blocks of the first ground picture [id; data; one byte per block or 0 = all] (scene objects)
constexpr int track_update_wetness = 143; // + (id, data, dirty) ipp: uploads the second ground picture (water) [id; data; changed flags or 0] (scene objects)
constexpr int track_add_marbles = 144; // + (id, columns, data, ..., file) iipffiiip: creates the loose dirt lying on the ground [id; grid; ...; settings file effects\marbles\marbles.cfg] (scene objects)
constexpr int track_update_marbles = 145; // + (id, data, dirty) ipp: uploads changed loose dirt [id; data; changed flags] (scene objects)
constexpr int track_set_plant_blocks = 146; // + (id, columns, rows, block_columns, block_rows) iiiii: cuts the plant map in blocks so that it can be changed (0x2600c0) [track id; size of the plant map, must match; size of one block. Which value is columns and which rows was not proved] (scene objects)
constexpr int track_update_plants = 147; // + (id, data, dirty) ipp: uploads changed plant blocks (0x260340) [track id; block data from the physics; one byte per block or 0 = all] (scene objects)
constexpr int track_load_scenery = 148; // + (id, file, flag_folder) ipp: loads the extra scenery listed in a .scr file (keys obj%d/name, obj%d/flag ...) [id of the track; .scr file; folder of flag pictures (misc\flags\)] (scene objects)
constexpr int track_set_wind = 149; // + (id, speed, direction) iff: wind for the flags: picks each flag's animation by speed and turns the flags (track model +0x24fc,+0x2500; used in 0x222810) [track id; speed, compared with channel%d/max_wind_speed; direction as an angle] (scene objects)
constexpr int track_set_covered_areas = 150; // + (id, count, boxes) iip: areas under a roof, from message 370 [id; count; 0x18 bytes each] (scene objects)
constexpr int track_set_screens = 151; // + (track, fov, matrix, near, far, x, r, g, b) ifpffffff: camera whose picture is shown live on the TV screens of the track [track id; angle; camera matrix; near; far; one value not made out; glow colour of the screens] (scene objects)
constexpr int pnt_read_model = 152; // + (out, file) pp: reads which model a .pnt skin file belongs to [out text of 100 chars; file] (scene objects)
constexpr int template_load = 153; // + (out, file, part) ppp: loads a model once without making an object [out template id; file; part name or 0] (scene objects)
constexpr int template_load_part = 154; // + (out, file, part) pppp: the same for a named part [out; file; part name] (scene objects)
constexpr int template_free = 155; // + (template) i: frees it [template id] (scene objects)
constexpr int object_from_template = 156; // + (out, template, flag) pii: makes an object from a template (cheap copies) [out id; template; flags] (scene objects)
constexpr int object_from_template_attached = 157; // + (out, template, parent, node, flag) piipi: the same as child of a node [out id; template; parent id; node name; flags] (scene objects)
constexpr int object_set_skin = 158; // + (id, files) ip: repaints an object in place with .pnt files [id; '|' separated list] (scene objects)
constexpr int animset_load = 159; // + (out, file) pp: loads an .anm once for more objects [out set id; file] (scene objects)
constexpr int animset_free = 160; // + (set) i: frees it [set id] (scene objects)
constexpr int object_add_animset = 161; // + (id, set) ii: gives an object the animations of a set [id; set id] (scene objects)
constexpr int view_new = 162; // + (out) p: makes a view, 10 at most [out index 0..9] (views)
constexpr int view_set_camera = 163; // + (view, camera) ii: camera of a view (+0x30) [view; camera id] (views)
constexpr int view_set_area = 164; // + (view, left, right, top, bottom, near, far) iffffff: part of the window and depth range [view; 0..1 of the window, top and bottom counted from its upper edge (handler 0x241d10; the view itself keeps them from the lower edge); metres] (views)
constexpr int view_set_main = 165; // + (view, on) ii: view +0xb4: this is the view that is spread over more monitors when those are set up (0x5836dc > 0, used in 0x252e30) [view; 0/1. The game sets it for its 3D view (0xf6640, 0xfbed0)] (views)
constexpr int view_set_flipped = 166; // + (view, on) ii: mirror image (view +0xbc) [view; 0/1. Never sent by the game.] (views)
constexpr int view_set_4_3 = 167; // + (view, on) ii: view +0xb8: keeps the area in a 4:3 box in the middle of a wide window (0x252e30) [view; 0/1. Never sent by the game.] (views)
constexpr int view_set_skip = 168; // + (view, no_wet_reflection, no_plants, no_marbles) iiii: leaves out expensive parts in one view [view; three 0/1 (+0x190,+0x194,+0x198). Never sent by the game.] (views)
constexpr int view_set_off = 169; // + (view, off) ii: view +8: the frame loop 0x252e30 skips the view [view; 0/1. Never sent by the game.] (views)
constexpr int view_delete = 170; // + (view) i: deletes a view [view] (views)
constexpr int view_overlay_load = 171; // + (view, slot, file) iip: loads the look of a layer of drops on the lens [view; slot 0/1; .cfg (type 1 sprites, 2 bending drops; texture, tex0..9, threshold, factormin, factormax, factorexp, buffer_width, buffer_height, trail)] (visor and lens)
constexpr int view_overlay_set = 174; // + (view, slot, strength, count, drops, trail_count, trails) iifipip: this frame's drops on the lens [view; slot; 0..1; count; 0x18 bytes each {x,y,angle,size,picture 0..1,alpha}; trail count; 0x30 bytes each] (visor and lens)
constexpr int view_overlay_clear = 175; // + (view, slot) ii: removes the layer [view; slot] (visor and lens)
constexpr int camera_set_fov = 176; // + (camera, degrees) if: opening angle [camera; degrees] (cameras)
constexpr int camera_set_matrix = 177; // + (camera, matrix) ip: places the camera [camera; matrix] (cameras)
constexpr int camera_new = 178; // + (out) p: makes a camera, 12 at most [out id 1..12] (cameras)
constexpr int camera_delete = 179; // + (camera) i: deletes it [camera] (cameras)
constexpr int light_set_direction = 180; // + (light, x, y, z) ifff: direction of a sun or spot light [light id; vector] (lights and effects)
constexpr int light_set_colour = 181; // + (light, r, g, b) ifff: colour and strength [light id; colour] (lights and effects)
constexpr int light_new = 182; // + (out, type) pi: makes a light, 100 at most [out id; 0 sun, 1 point, 2 spot] (lights and effects)
constexpr int light_delete = 183; // + (light) i: deletes it [light id] (lights and effects)
constexpr int lights_load = 184; // + (out, file, glow) ppp: loads a light set (.lgh) and its glow pictures [out set id; .lgh file; glow.cfg or 0] (lights and effects)
constexpr int lights_release = 185; // + (set) i: deletes a light set [set id] (lights and effects)
constexpr int font_load = 186; // + (out, file) pp: loads a .fnt font, shared by name [out id; file] (text)
constexpr int text_draw = 187; // + (font, x, y, size, colour, text, align) ifffipi: draws text on the window, 4:3 units kept in the middle of a wide window [as named; 0..1 places] (text)
constexpr int font_release = 188; // + (font) i: gives a font back [font] (text)
constexpr int text_draw_full = 189; // + (font, x, y, size, colour, text) ifffip: draws text, places 0..1 of the whole window [as named. Never sent by the game.] (text)
constexpr int text_width = 190; // + (out, font, size, text) pifp: measures text, letter pairs included [out width in the units of 187; font; size; text] (text)
constexpr int particles_new = 191; // + (out, max) pi: makes a drawn cloud of points (messages.inc calls this group meshes) [out id; most points] (particles)
constexpr int particles_set = 192; // + (id, data, count) ipi: this frame's points [id; records of 0x24 bytes {pos3, rgba, velocity3, size, picture byte}; count] (particles)
constexpr int particles_set_texture = 193; // + (id, file, log2) ipi: picture of the points [id; image; log2 of the number of pictures in it, 0..8] (particles)
constexpr int particles_set_stretch = 194; // + (id, scale) if: stretches points along their velocity [id; scale] (particles)
constexpr int particles_delete = 195; // + (id) i: deletes it [id] (particles)
constexpr int skid_new = 198; // + (out, max, file, length, box_min, box_max, cell, late) pipfppfi: makes a set of marks on the ground, 10 sets at most [out id; most marks; picture; metres per picture; box of the area vec3 or 0; vec3 or 0; smallest cell of the search tree; 1 = left out in some passes (+0x34)] (skid marks)
constexpr int skid_delete = 199; // + (set) i: deletes it [set id] (skid marks)
constexpr int skid_put = 200; // + (set, index, mark) iip: writes one mark, 0 = erases it [set; index; 0x58 bytes or 0] (skid marks)
constexpr int skid_put_all = 201; // + (set, count, marks) iip: erases all and writes a list [set; count; 0x58 bytes each] (skid marks)
constexpr int skid_show = 202; // + (set, on) ii: shows or hides a set (+0x30). Never sent by the game [set; 0/1] (skid marks)
constexpr int skid_set_colour = 203; // + (set, colour) ii: one colour for all marks (+0x24,+0x28). Never sent by the game [set; rgba] (skid marks)
constexpr int text3d_new = 204; // + (out, font, near, near_fade, far, far_fade) ppffff: makes a set of texts standing in the world [out set id; .fnt file; metres: hidden closer than near, fades in over near_fade, hidden beyond far (0 = never), fades out over far_fade] (3D text)
constexpr int text3d_add = 205; // + (set, out) ip: adds one text [set; out number] (3D text)
constexpr int text3d_set = 206; // + (set, item, pos, size, text, colour, back) iipfpii: place, size, words, colour of a text; it always faces the camera [set; item; vec3; height; text (99 characters fit); rgba, alpha 0 = hidden; colour of a filled box behind the text, alpha 0 = none] (3D text)
constexpr int text3d_remove = 207; // + (set, item) ii: removes one text [set; item] (3D text)
constexpr int text3d_show = 208; // + (set, on) ii: shows or hides the set [set; 0/1] (3D text)
constexpr int text3d_delete = 209; // + (set) i: deletes the set [set] (3D text)
constexpr int reflection_probe_new = 210; // + (out, size) pi: a live picture of the surroundings, for mirrors on objects (paint, helmet) [out id; size in pixels (the game's setting is at 0xe54018)] (reflections)
constexpr int reflection_probe_set_centre = 211; // + (probe, object) ii: object the picture is taken from (probe +4) [probe; object id] (reflections)
constexpr int reflection_probe_delete = 212; // + (probe) i: deletes it [probe] (reflections)
constexpr int object_use_probe = 213; // + (object, probe) ii: the object mirrors that picture (+0x2d0) [object id; probe or 0] (reflections)
constexpr int cubemap_load = 214; // + (out, file) pp: loads a fixed surroundings picture [out id; .cfg with environment/right,left,top,bottom,front,rear. Never sent by the game] (reflections)
constexpr int cubemap_delete = 215; // + (cubemap) i: deletes it [id. Never sent by the game] (reflections)
constexpr int object_use_cubemap = 216; // + (object, cubemap) ii: the object mirrors that picture (+0x2d4) [object id; cubemap. Never sent by the game] (reflections)
constexpr int track_set_wet_reflection = 217; // + (track, on, a, b, amount) iifff: mirror effect of the wet ground [track object id; 0/1; two values not made out; amount (track model +0x153c..0x1548)] (scene effects)
constexpr int shadow_new = 218; // + (out, size) pi: a shadow for up to 20 objects (messages.inc calls this group particles) [out id; picture size] (shadows)
constexpr int shadow_add = 219; // + (shadow, object, file) iip: adds an object that throws this shadow, with its own shadow model [shadow; object id; model file] (shadows)
constexpr int shadow_add_part = 220; // + (shadow, object, file, part) iipp: the same with a named part of the file [shadow; object id; file; part] (shadows)
constexpr int shadow_hide = 221; // + (shadow, object, hidden) iii: leaves an object out [shadow; object id; 0/1. Never sent by the game] (shadows)
constexpr int shadow_delete = 222; // + (shadow) i: deletes it [shadow] (shadows)
constexpr int ambient_shadow_new = 223; // + (out, size) pi: as 218 for the soft shadow under objects [out id; size] (shadows)
constexpr int ambient_shadow_add = 224; // + (shadow, object, file) iip: as 219 [as 219] (shadows)
constexpr int ambient_shadow_add_part = 225; // + (shadow, object, file, part) iipp: as 220 [as 220] (shadows)
constexpr int ambient_shadow_delete = 226; // + (shadow) i: deletes it [shadow] (shadows)
constexpr int shadow_add_template = 227; // + (shadow, object, template) iii: as 219 with a loaded template (153) [shadow; object id; template] (shadows)
constexpr int ambient_shadow_add_template = 228; // + (shadow, object, template) iii: as 227 for the soft shadow [as 227] (shadows)
constexpr int glow_new = 229; // + (out, count, file) pip: makes a set of flare pictures that face the camera [out id (100 at most); count; picture. Sent only by the engine itself for .lgh light sets. Only reached through 184 inside the engine; the game itself never sends it] (2D drawing)
constexpr int glow_set = 230; // + (set, data) ip: places the flares [set; 0x1c bytes each {pos3, direction3, size}. Only reached through 184 inside the engine; the game itself never sends it] (2D drawing)
constexpr int glow_delete = 231; // + (set) i: deletes the set [set. Only reached through 184 inside the engine; the game itself never sends it] (2D drawing)
constexpr int glow_set_hidden = 232; // + (set, hidden) ii: hides the set (+0x128) [set; 0/1. Never sent by the game] (2D drawing)
constexpr int sprite_load = 233; // + (out, file) pp: loads a 2D picture or a .frm list of pictures; shared by name [out id; file] (2D drawing)
constexpr int sprite_load_skin = 234; // + (out, file, pnt) ppp: the same, with the pictures replaced from a .pnt skin [out id; file; .pnt file] (2D drawing)
constexpr int sprite_draw = 235; // + (sprite, left, top, right, bottom) iffff: draws it, places in 4:3 units kept in the middle of a wide window [sprite; 0..1] (2D drawing)
constexpr int sprite_draw_part = 236; // + (sprite, frame, left, top, right, bottom) iiffff: as 235 with a chosen picture (+0x140) [sprite; frame; 0..1] (2D drawing)
constexpr int sprite_set_time = 237; // + (sprite, time) if: place in a moving sprite (+0x118), limited to 0..1 [sprite; time. Never sent by the game] (2D drawing)
constexpr int sprite_release = 238; // + (sprite) i: gives it back [sprite] (2D drawing)
constexpr int quad_draw = 239; // + (points, colour) pi: filled shape with 4 corners [4 corners of 3 floats {x,y,z} in 0..1; colour] (2D drawing)
constexpr int sprite_draw_quad = 240; // + (sprite, points, colour) ipi: picture on 4 free corners (turned, slanted) [sprite; 4 corners of 3 floats; colour] (2D drawing)
constexpr int rect_draw = 241; // + (left, top, right, bottom, colour) ffffi: filled rectangle in 4:3 units [0..1; colour] (2D drawing)
constexpr int frame_draw = 242; // + (left, top, right, bottom, colour) ffffi: outline of a rectangle in 4:3 units [0..1; colour] (2D drawing)
constexpr int rect_draw_full = 243; // + (left, top, right, bottom, colour) ffffi: filled rectangle, 0..1 of the whole window [0..1; colour. Never sent by the game] (2D drawing)
constexpr int line_draw = 244; // + (x1, y1, x2, y2, colour) ffffi: line in 4:3 units [0..1; colour] (2D drawing)
constexpr int line_draw_full = 245; // + (x1, y1, x2, y2, colour) ffffi: line, 0..1 of the whole window [0..1; colour. Never sent by the game] (2D drawing)
constexpr int window_event_get = 246; // + (out sender, out event, out value, out text) pppp: inside a window callback: which control sent what. Not drawing at all: belongs to the menus [four outputs; read from 0xe4b364,0xe4b348,0xe4b340,0xe4b350; the game hands them on to its own callback table 0xe54048 (0xf18e0)] (2D drawing)
constexpr int menu_keys_set = 247; // + iiii: tells the menus which pad or keyboard buttons mean back, previous and next [back, 1, previous, next] (2D drawing)
constexpr int ui_load = 248; // + pp: loads the main layout file with all dialogs, pointers and languages [file, language, input function] (menus)
constexpr int ui_unload = 249; // + : frees all menus, texts and pointers (menus)
constexpr int ui_ratio_get = 250; // + p: gives the width/height ratio the menus are laid out for [out float] (menus)
constexpr int pointer_show = 251; // + i: shows or hides the mouse pointer [on] (menus)
constexpr int ui_volume_set = 252; // + f: sets the loudness of menu sounds [volume 0-1] (menus)
constexpr int language_count = 253; // + p: gives the number of languages (.str files) found [out int] (menus)
constexpr int language_name = 254; // + ip: gives the name of a language [index, out text] (menus)
constexpr int language_current = 255; // + p: gives the index of the current language [out int] (menus)
constexpr int language_set = 256; // + p: switches the language and reloads all texts [name] (menus)
constexpr int text_get = 257; // + pp: gives the text of a key in the current language (1 = missing) [out text, key] (menus)
constexpr int text_find = 258; // + pp: collects all text keys that begin with a prefix [prefix, out count] (menus)
constexpr int text_key = 259; // + ip: gives one of the keys found by text_find [index, out key] (menus)
constexpr int menu_open = 260; // + (out, name) pp: makes a menu from a dialog of the layout files [out menu, dialog name, callback] (menus)
constexpr int menu_close = 261; // + (menu) i: removes a menu [menu] (menus)
constexpr int menu_show = 262; // + iii: puts a menu on the screen [menu, flags (bit0 menus below inactive, bit1 menus below hidden), layer] (menus)
constexpr int menu_hide = 263; // + i: takes a menu off the screen [menu] (menus)
constexpr int element_draw_yourself = 264; // + i: lets the owner draw this element: event 0x13 comes when it is its turn [element] (menus)
constexpr int element_rect = 265; // + ipppp: gives the place of an element, 0-1 of the screen [element, out left, out right, out top, out bottom] (menus)
constexpr int menu_find = 266; // + (menu, name, out) ipp: gives an element by its name [menu, out element, name] (menus)
constexpr int element_show = 267; // + i: shows an element [element] (menus)
constexpr int element_hide = 268; // + i: hides an element [element] (menus)
constexpr int element_enable = 269; // + ii: makes an element usable or greyed out [element, on] (menus)
constexpr int picture_set = 270; // + ipp: puts another picture in a bitmap element [element, file, mask] (menus)
constexpr int element_set_on = 271; // + ii: switches a button, tab, checkbox, radio or editbox on or off [element, on] (menus)
constexpr int checkbox_get = 272; // + ip: tells whether a checkbox is on (not used by the game) [element, out int] (menus)
constexpr int element_pressed = 273; // + ip: tells whether a button or picture is held down [element, out int] (menus)
constexpr int menu_set_text = 274; // + (element, text) ip: sets the text of a button, spin, editbox or text element [element, text] (menus)
constexpr int element_set_number = 275; // + ii: sets a number as the text of an element [element, number] (menus)
constexpr int element_set_text_id = 276; // + ip: sets the text of an element by a key of the language file [element, key] (menus)
constexpr int text_set_colour = 277; // + ii: sets the colour of a text element [element, colour] (menus)
constexpr int editbox_get = 278; // + iip: gives what was typed in an editbox [element, capacity, out text] (menus)
constexpr int editbox_limit = 279; // + ii: sets how many characters fit in an editbox [element, characters] (menus)
constexpr int editbox_add_line = 280; // + ipi: adds a coloured line to a multi-line editbox [element, text, colour] (menus)
constexpr int editbox_flag = 281; // + i: sets the number at +0x24 of the editbox data to 1; the chat uses it before opening its line, meaning unclear [element] (menus)
constexpr int list_rows = 282; // + ipp: gives the number of rows of a list [element, out int] (menus)
constexpr int list_set_text = 283; // + iiip: sets the text of a cell; writing to the row after the last adds a row [element, row, column, text] (menus)
constexpr int list_get_text = 284; // + iiiip: gives the text of a cell [element, row, column, capacity, out text] (menus)
constexpr int list_set_row_value = 285; // + iii: keeps a number with a row [element, row, value] (menus)
constexpr int list_get_row_value = 286; // + iip: gives the number kept with a row [element, row, out value] (menus)
constexpr int list_set_cell_value = 287; // + iiii: keeps a number with a cell [element, row, column, value] (menus)
constexpr int list_get_cell_value = 288; // + iiip: gives the number kept with a cell [element, row, column, out value] (menus)
constexpr int list_set_cell_colour = 289; // + iiii: gives a cell its own colour (not used by the game) [element, row, column, colour] (menus)
constexpr int list_set_cell_colour_number = 290; // + iiii: picks one of the three list colours for a cell [element, row, column, 0-2] (menus)
constexpr int list_set_cell_picture = 291; // + iiii: puts a sprite in a picture column [element, row, column, sprite] (menus)
constexpr int list_select = 292; // + ii: selects a row (-1 none) [element, row] (menus)
constexpr int list_get_selected = 293; // + ip: gives the selected row (-1 none) [element, out int] (menus)
constexpr int list_remove_row = 294; // + ii: removes a row [element, row] (menus)
constexpr int list_keep_rows = 295; // + ii: cuts the list to a number of rows (0 clears it) [element, count] (menus)
constexpr int list_sort = 296; // + iiii: sorts the rows by a column [element, column, a, b] (menus)
constexpr int list_flag = 297; // + i: sets the flag at +0xe0 of a list (not used by the game) [element, value] (menus)
constexpr int pull_add = 298; // + ip: adds a choice to a pull-down [element, text] (menus)
constexpr int pull_select = 299; // + ip: selects a choice by its text [element, text] (menus)
constexpr int pull_get = 300; // + ip: gives the text of the chosen one [element, out text] (menus)
constexpr int pull_clear = 301; // + i: empties a pull-down [element] (menus)
constexpr int pull_sort = 302; // + ii: sorts the choices of a pull-down [element, mode] (menus)
constexpr int slider_set = 303; // + ii: sets the position of a slider [element, position] (menus)
constexpr int slider_get = 304; // + ip: gives the position of a slider [element, out position] (menus)
constexpr int slider_set_steps = 305; // + ii: sets the number of steps of a slider [element, steps] (menus)
constexpr int slider_set_limits = 306; // + ip: limits how far a slider can go [element, two limits] (menus)
constexpr int guide_show = 307; // + i: shows the help balloon of an element [element] (menus)
constexpr int guide_hide = 308; // + i: hides the help balloon of an element [element] (menus)
constexpr int track_load = 309; // ippppppppiip: Loads the physics side of a track into a slot [track = 1 client copy, 2 in-process server copy (3 exists, unused); .trp/.trh file; .grv; .mrb; water file; .dfm; .lyt; objs.cfg; .roc; int 1 = client copy with pending grids; int light load (no deformation; also stops water changing over time); last pointer usually 0, meaning unknown. Handler 0x1ba450] (track physics)
constexpr int track_flat = 310; // ipp: Makes a slot an endless flat plane instead of a track [track = 1 client copy, 2 in-process server copy (3 exists, unused); float[4] plane. Never used by the game] (track physics)
constexpr int track_unload = 311; // i: Frees the physics side of a track [track = 1 client copy, 2 in-process server copy (3 exists, unused)] (track physics)
constexpr int centreline_point = 312; // (track, line, distance, offset, out) iiffp: World point at a distance and offset along a line (already in messages.inc) [track = 1 client copy, 2 in-process server copy (3 exists, unused); line 0-3; distance; offset; out: x, y, z first] (track physics)
constexpr int centreline_locate = 313; // (track, x, z, ...) ifffpp: Nearest place on the centreline for a world point (already in messages.inc) [track = 1 client copy, 2 in-process server copy (3 exists, unused); x; z; height; out distance; out offset; answer 0 = found] (track physics)
constexpr int ground_at = 314; // ifffp: Ground under a spot: point, normal, surface number, zone number, ruts included [track = 1 client copy, 2 in-process server copy (3 exists, unused); x; z; height to start from (0x1f8520); out float[18]: 0-2 point, 3-5 normal, 6 surface, 7 zone, 8 is 1 on terrain; 9-11 and 15-17 stay unfilled. Never used by the game] (track physics)
constexpr int centreline_length = 315; // ip: Length of the centreline in metres [track = 1 client copy, 2 in-process server copy (3 exists, unused); out float] (track physics)
constexpr int track_bounds = 316; // ipp: Box around the whole track [track = 1 client copy, 2 in-process server copy (3 exists, unused); out float[3] min; out float[3] max] (track physics)
constexpr int groove_reset = 317; // i: Puts groove back to none [track = 1 client copy, 2 in-process server copy (3 exists, unused)] (track physics)
constexpr int groove_pending = 318; // iip: Pointer to the groove the client has added but not handed over [track = 1 client copy, 2 in-process server copy (3 exists, unused); line; out pointer] (track physics)
constexpr int groove_current = 319; // iip: Pointer to the groove grid in use [track = 1 client copy, 2 in-process server copy (3 exists, unused); line; out pointer] (track physics)
constexpr int groove_set_block = 320; // iipi: Overwrites one block of the groove [track = 1 client copy, 2 in-process server copy (3 exists, unused); line; data laid out as the whole grid; block number] (track physics)
constexpr int groove_set_block_packed = 321; // iipi: Overwrites one block of the groove from a packed block [track = 1 client copy, 2 in-process server copy (3 exists, unused); line; packed data; block number] (track physics)
constexpr int groove_add_block = 322; // iipi: Adds a packed block to the groove [track = 1 client copy, 2 in-process server copy (3 exists, unused); line; packed data; block number] (track physics)
constexpr int groove_changes = 323; // iipp: Bytes and changed-block flags for the picture; clears the changed marks [track = 1 client copy, 2 in-process server copy (3 exists, unused); line; out bytes; out flags. Handed to 142] (track physics)
constexpr int groove_save = 324; // ip: Saves groove to a file (header GRV) [track = 1 client copy, 2 in-process server copy (3 exists, unused); file name. Returns 0 on success] (track physics)
constexpr int groove_load = 325; // ip: Loads groove from a file [track = 1 client copy, 2 in-process server copy (3 exists, unused); file name] (track physics)
constexpr int groove_multiplier = 326; // if: How fast groove builds up [track = 1 client copy, 2 in-process server copy (3 exists, unused); float factor, stored at T+0x5d8] (track physics)
constexpr int marbles_reset = 327; // i: Puts loose material (marbles) back to none [track = 1 client copy, 2 in-process server copy (3 exists, unused)] (track physics)
constexpr int marbles_pending = 328; // iip: Pointer to the marbles added but not handed over [track = 1 client copy, 2 in-process server copy (3 exists, unused); line; out pointer] (track physics)
constexpr int marbles_current = 329; // iip: Pointer to the marbles grid in use [track = 1 client copy, 2 in-process server copy (3 exists, unused); line; out pointer] (track physics)
constexpr int marbles_set_block = 330; // iipi: Overwrites one block of marbles [track = 1 client copy, 2 in-process server copy (3 exists, unused); line; data laid out as the whole grid; block number] (track physics)
constexpr int marbles_set_block_packed = 331; // iipi: Overwrites one block of marbles from packed data [track = 1 client copy, 2 in-process server copy (3 exists, unused); line; packed data; block number] (track physics)
constexpr int marbles_add_block = 332; // iipi: Adds a packed block of marbles [track = 1 client copy, 2 in-process server copy (3 exists, unused); line; packed data; block number] (track physics)
constexpr int marbles_changes = 333; // iipp: Bytes and changed-block flags of the marbles for the picture [track = 1 client copy, 2 in-process server copy (3 exists, unused); line; out bytes; out flags. Handed to 145] (track physics)
constexpr int marbles_save = 334; // ip: Saves marbles to a file (header MRB) [track = 1 client copy, 2 in-process server copy (3 exists, unused); file name] (track physics)
constexpr int marbles_load = 335; // ip: Loads marbles from a file [track = 1 client copy, 2 in-process server copy (3 exists, unused); file name] (track physics)
constexpr int water_reset = 336; // i: Puts water back to the state at load [track = 1 client copy, 2 in-process server copy (3 exists, unused)] (track physics)
constexpr int water_set = 337; // if: Sets the wetness of the whole track [track = 1 client copy, 2 in-process server copy (3 exists, unused); 0 dry .. 1 wet, as double] (track physics)
constexpr int water_pending = 338; // iip: Water change not handed over yet [track = 1 client copy, 2 in-process server copy (3 exists, unused); line; out pointer to the global change (T+0x12c); out pointer to the grid (may be 0)] (track physics)
constexpr int water_current = 339; // iipp: Wetness in use [track = 1 client copy, 2 in-process server copy (3 exists, unused); line; out pointer to the global value (T+0x128, 0x7fffffff = 1.0); out pointer to the grid (may be 0)] (track physics)
constexpr int water_set_block = 340; // iippi: Sets the global wetness and one block [track = 1 client copy, 2 in-process server copy (3 exists, unused); line; pointer to the global value or 0; data laid out as the whole grid; block number] (track physics)
constexpr int water_set_block_packed = 341; // iippi: Same from packed data [track = 1 client copy, 2 in-process server copy (3 exists, unused); line; pointer to the global value or 0; packed data; block number] (track physics)
constexpr int water_add_block = 342; // iippi: Adds to the global wetness and to one block, never below 0 [track = 1 client copy, 2 in-process server copy (3 exists, unused); line; pointer to the global change or 0; packed data; block number] (track physics)
constexpr int water_changes = 343; // iippp: Wetness 0..1 plus bytes and flags for the picture [track = 1 client copy, 2 in-process server copy (3 exists, unused); line; out pointer to float 0..1 (T+0x134); out bytes or 0; out flags. Handed to 143] (track physics)
constexpr int water_save = 344; // ip: Saves wetness to a file (header WET) [track = 1 client copy, 2 in-process server copy (3 exists, unused); file name] (track physics)
constexpr int water_multiplier = 345; // if: How strongly wheels push water away [track = 1 client copy, 2 in-process server copy (3 exists, unused); float factor, stored at T+0x5dc] (track physics)
constexpr int line_info = 346; // iippppppp: Segments of a line and its grid sizes [track = 1 client copy, 2 in-process server copy (3 exists, unused); line 0-3; out segment count; out pointer to exported segments of 0x1c bytes; out 5 grid numbers] (track physics)
constexpr int line_grid_size = 347; // iipppp: Columns, rows and block size of a line grid [track = 1 client copy, 2 in-process server copy (3 exists, unused); line; out sizes] (track physics)
constexpr int terrain_size = 348; // ippppp: Terrain columns, rows and block size [track = 1 client copy, 2 in-process server copy (3 exists, unused); out columns; out rows; out block width; out block height] (track physics)
constexpr int ruts_reset = 349; // i: Removes all ruts [track = 1 client copy, 2 in-process server copy (3 exists, unused)] (track physics)
constexpr int ruts_pending = 350; // ip: Pointer to the digging not handed over yet (client copy only) [track = 1 client copy, 2 in-process server copy (3 exists, unused); out pointer to int32 16.16 per point] (track physics)
constexpr int ruts_current = 351; // ip: Pointer to the ruts in use [track = 1 client copy, 2 in-process server copy (3 exists, unused); out pointer to int32 16.16 per point] (track physics)
constexpr int ruts_set_block = 352; // ipi: Overwrites one 64x64 block of ruts and lowers the ground there [track = 1 client copy, 2 in-process server copy (3 exists, unused); data laid out as the whole grid; block number. Used by 0x61130] (track physics)
constexpr int ruts_add_block = 353; // ipi: Adds a packed block of digging to the ruts and lowers the ground [track = 1 client copy, 2 in-process server copy (3 exists, unused); packed int32 block; block number. Used by 0x88df0] (track physics)
constexpr int ruts_changes = 354; // ipp: Shorts and changed-block flags for the drawn ground; clears the changed marks [track = 1 client copy, 2 in-process server copy (3 exists, unused); out shorts; out flags. Handed to 147 every frame] (track physics)
constexpr int ruts_save = 355; // ip: Saves the ruts to a file (header DFM) [track = 1 client copy, 2 in-process server copy (3 exists, unused); file name. Returns 0 on success. Developer key writes temp.dfm (0xf5fc0)] (track physics)
constexpr int ruts_load = 356; // ip: Loads ruts from a file; same columns and rows needed [track = 1 client copy, 2 in-process server copy (3 exists, unused); file name] (track physics)
constexpr int ruts_multiplier = 357; // if: How deep wheels dig [track = 1 client copy, 2 in-process server copy (3 exists, unused); float factor, stored at T+0x7f8] (track physics)
constexpr int track_extra_block = 359; // ipp: Copies an unknown block of track data (empty on the live track, unused by the game) [track = 1 client copy, 2 in-process server copy (3 exists, unused); out buffer; source T+0x828, size T+0x820] (track physics)
constexpr int line_load = 360; // ippii: Loads a line file (.tl) or makes an empty line [track = 1 client copy, 2 in-process server copy (3 exists, unused); out line id (1-100); file name; int 1 = make a line of zero offsets if the file is missing; int 1 = skip the curvature step. Handler 0x1ee080] (track physics)
constexpr int line_offset_at = 361; // ifp: Sideways offset of a line at a centreline distance [line id; distance; out float offset. Handler 0x1ec680] (track physics)
constexpr int line_free = 362; // i: Frees a loaded line [line id] (track physics)
constexpr int line_nearest = 363; // iffpp: Nearest place on a line for a world point (function 0x1ed760 only skimmed) [line id; x; z; out segment; out values] (track physics)
constexpr int line_next_segment = 364; // iipp: Next segment of a line: type, length, signed radius, one more value [line id; segment; out next segment; out {type, length, radius, value at +0x5c}. Function 0x1edeb0] (track physics)
constexpr int line_length = 365; // ip: Length of the line itself [line id; out float. Handler 0x1ee030] (track physics)
constexpr int line_point = 366; // ifp: World point at a distance measured along the line itself [line id; distance; out float[3]. Function 0x1ec980] (track physics)
constexpr int line_count = 367; // ip: Number of points of a line [line id; out int. Handler 0x1ee390] (track physics)
constexpr int line_points = 368; // ipp: All points of a line in world space [line id; out float[3] per point; out int 1 = closed. Function 0x1ee3c0. The game uses it for the map] (track physics)
constexpr int weather_set = 369; // ip: Gives physics its weather [track = 1 client copy, 2 in-process server copy (3 exists, unused); weather record of 0x18 bytes: conditions 0 clear 1 cloudy 2 rain, air temperature, ground temperature, air density, wind speed, wind direction in degrees] (track physics)
constexpr int shelters_get = 370; // ipp: Places kept dry by a roof (.roc) [track = 1 client copy, 2 in-process server copy (3 exists, unused); out count; out 6 floats each: position, angle, size x, size z] (track physics)
constexpr int gate_boxes_create = 371; // iip: Makes the solid boxes of the start gate, one per grid place [track = 1 client copy, 2 in-process server copy (3 exists, unused); count (max 50); 7 floats each: position, heading, size] (track physics)
constexpr int gate_boxes_enable = 372; // ii: Makes the whole start gate solid or not [track = 1 client copy, 2 in-process server copy (3 exists, unused); 1 solid, 0 gone. Sent each frame from the gate state (0x106f50): 1 while it is above 0.1] (track physics)
constexpr int pit_boxes_create = 373; // iip: Makes the solid boxes of the pit stalls [track = 1 client copy, 2 in-process server copy (3 exists, unused); count (max 50); 7 floats each] (track physics)
constexpr int pit_boxes_enable = 374; // ip: Makes single pit boxes solid or not (on for a stall whose rider is in the pits) [track = 1 client copy, 2 in-process server copy (3 exists, unused); int per box] (track physics)
constexpr int overjump_crash_off = 375; // ii: Switches off the crash from landing too hard (event setting overjump_crash) [track = 1 client copy, 2 in-process server copy (3 exists, unused); 1 = no such crash. Stored at S+0x613c, read by the bike step 0x1a8560; 1 live] (track physics)
constexpr int particle_system_new = 377; // + pp: makes a particle system from a definition (max number, life, size, colour and transparency keys) [out handle, definition ints] (particles)
constexpr int particle_system_delete = 378; // + i: removes a particle system [handle] (particles)
constexpr int particle_emitter_new = 379; // + ip: adds an emitter to a particle system [system, out emitter] (particles)
constexpr int particle_emitter_delete = 380; // + ii: removes an emitter [system, emitter] (particles)
constexpr int particle_emitter_place = 381; // + iippf: places an emitter and points it; no position = stop [system, emitter, position[3] or 0, direction[3], number] (particles)
constexpr int particle_emitter_strength = 382; // + iiff: sets two numbers of an emitter, the second limited to 1 (probably rate and strength) [system, emitter, number, number] (particles)
constexpr int particle_emitter_velocity = 383; // + iipf: gives the emitter a speed that new particles inherit [system, emitter, velocity[3], number] (particles)
constexpr int particle_read = 384; // + ippi: lists the living particles of a system: position, size, colour, frame [system, out count, out array of 0x24 bytes, max] (particles)
constexpr int screen_rain_load = 387; // + pppip: loads a glass surface (WSS file) with wipers for rain drops; never used by the game [out, WSS file, picture, number, wiper settings file or 0] (rain on glass)
constexpr int screen_rain_update = 388; // + ippffp: moves the rain glass: matrix, speed and air values [handle, matrix, vector[3], number, number, vector[3]] (rain on glass)
constexpr int screen_rain_clear = 389; // + i: removes all drops [handle] (rain on glass)
constexpr int screen_rain_draw = 390; // + ip: places the living drops in the world for drawing [handle, matrix] (rain on glass)
constexpr int screen_rain_hide = 391; // + i: draws no drops [handle] (rain on glass)
constexpr int screen_rain_delete = 392; // + i: removes the rain glass [handle] (rain on glass)
constexpr int camera_track_load = 393; // + pipif: loads the track side cameras [file, number of centreline points, points, closed, track length] (game cameras)
constexpr int camera_compute = 394; // + iip: computes matrix, field of view and speed of one camera for one target; 0 = automatic track side camera [camera index, target, out 0x50 bytes] (game cameras)
constexpr int camera_target_new = 395; // + ppp: makes something cameras can follow, with on-board and helmet cameras from files [out target, on-board file or 0, helmet file or 0] (game cameras)
constexpr int camera_target_delete = 396; // + i: removes a camera target [target] (game cameras)
constexpr int camera_count = 397; // + ip: number of cameras a target can be seen with [target, out number] (game cameras)
constexpr int camera_name = 398; // + iip: name of camera n [target, index, out text] (game cameras)
constexpr int camera_target_update = 399; // + iipippppf: moves a camera target: place, chassis, steering, helmet, speed, track distance [target, active, position[3], surface, chassis matrix, steering matrix or 0, helmet matrix or 0, velocity[3], track distance] (game cameras)
constexpr int camera_track_unload = 400; // + : removes the track side cameras (game cameras)
constexpr int camera_onboard_load = 401; // + pp: loads a file of on-board cameras as template [out template, file] (game cameras)
constexpr int camera_helmet_load = 402; // + pp: loads a file of helmet cameras as template [out template, file] (game cameras)
constexpr int camera_target_new_from = 403; // + pii: makes a camera target from templates [out target, on-board template, helmet template] (game cameras)
constexpr int camera_template_delete = 404; // + i: (the general `table_remove`) removes an on-board or helmet camera template [template] (game cameras)
constexpr int remote_car_new = 405; // (out, world, car, tyres, expected) pippp: Makes a car that follows given states: one body with collision shapes (0x1deb50) [out handle; world 1-3; car .cfg path; tyres .cfg path; id the file must have or 0] (other vehicles)
constexpr int remote_car_set_state = 406; // (id, state) ip: Gives a remote car its new place, speeds and wheels; hides it when the first int is 0 (0x1e0110) [remote car handle; state: int shown, matrix 16f at +4, speeds at +0x44, spin at +0x50, more vehicle and wheel values] (other vehicles)
constexpr int remote_car_get_state = 407; // (id, out) ip: Reads back the current state (0x1e0a00) [remote car handle; out in the same layout] (other vehicles)
constexpr int remote_car_delete = 408; // (id) i: Removes a remote car with body and shapes [remote car handle] (other vehicles)
constexpr int remote_car_setup_set = 409; // (id, setup) ip: Applies a setup to a remote car [remote car handle; setup block 0x36c bytes] (other vehicles)
constexpr int remote_car_setup_get = 410; // (id, setup) ip: Reads the setup of a remote car [remote car handle; out setup block] (other vehicles)
constexpr int contact_effects_read = 418; // (world, out, count, max, reader) ippii: Fetches the running and finished touches with materials, speed, point and normal, for dust, sparks and sound (0x1bcc60) [world; out records of 0x3c bytes; out count; most records (game: 20); reader 0 or 1, each has its own memory: the game always sends 1, so 0 is free] (other vehicles)
constexpr int riders_ghost_set = 419; // (world, on) ii: Bikes and remote bikes pass through each other or not (group +0x6140, 0x18c8e0, 0x165a50) [world; 0 = they hit each other (collide bits 0xf03), else not (0x303)] (other vehicles)
constexpr int contact_log_start = 420; // (world, mode) ii: Switches the log of vehicle hits on, once; a second call changes nothing while it runs (0x1bce30) [world; mode 1 vehicles only, above 1 also vehicles with objects] (other vehicles)
constexpr int contact_log_reset = 421; // (world, clock) ii: Empties the log and sets its clock (0x1bd160) [world; new clock in ms] (other vehicles)
constexpr int contact_log_next = 422; // (world, cursor, out) ipp: Next finished hit of the log; returns 1 when there is none (0x1bd0a0) [world; in/out index, start with 0; out 7 values: type and handle of both, impact speed, start ms, ms since the start (types 1 object, 4 bike, 5 remote bike, 6 kart, 7 remote kart)] (other vehicles)
constexpr int contact_log_clear_finished = 423; // (world) i: Resets the finished mark of all entries of the log (0x1bd1b0) [world] (other vehicles)
constexpr int car_new = 424; // (out, world, car, tyres, expected, tyre_flag, callback) pipppii: Makes a fully simulated car (0x1de5f0, bodies in 0x1bf470) [out handle; world; car .cfg path; tyres .cfg path; id the file must have or 0; flag at car +0x22e48: 1 blocks renewing tyre wear; 1 = call the 10 ms callback for it] (other vehicles)
constexpr int car_delete = 425; // (id) i: Removes a car with bodies, joints and shapes [car handle] (other vehicles)
constexpr int car_place = 426; // (id, x, y, z, heading) iffff: Puts the car on the track, zeroes its inputs and switches its bodies on (0x1d55f0) [car handle; three place values and a heading (order of the four taken from the bike message 603)] (other vehicles)
constexpr int car_reset = 427; // (id) iffff: Makes it ready to drive: full tank as in the setup, normal temperatures, whole engine, tyres of the setup (0x1d6700) [car handle] (other vehicles)
constexpr int pit_service_start = 428; // (id, job) ip: Starts a pit stop: fuel, tyres, repair, worked off by the step (0x1d6c10, 0x1cec40) [car handle; job {fuel amount, tyre set, further values such as wing}] (other vehicles)
constexpr int pit_service_progress = 429; // (id, active, done, total) ippp: How far the pit stop is [car handle; out active; out ms done; out ms total] (other vehicles)
constexpr int car_hold = 430; // (id, on) ii: Pins the car where it stands, for a start grid [car handle; 0/1] (other vehicles)
constexpr int car_take_off_track = 431; // (id) i: Switches bodies and shapes off, keeps the car (0x1c3d90) [car handle] (other vehicles)
constexpr int car_setup_load = 432; // (id, out, file) ipp: Reads a setup file into a setup block (0x1d8880) [car handle; out 0x36c bytes; path] (other vehicles)
constexpr int car_setup_save = 433; // (id, setup, file) ipp: Writes a setup file (0x1d76d0) [car handle; setup block; path] (other vehicles)
constexpr int car_setup_set = 434; // (id, setup) ip: Applies a setup (0x1d7ba0) [car handle; setup block] (other vehicles)
constexpr int car_setup_change = 435; // (id, setup) ip: Applies a setup only when it differs and refreshes fuel, tyres and suspension (0x1d8200) [car handle; setup block] (other vehicles)
constexpr int car_setup_get = 436; // (id, out) ip: Reads the setup in use (0x1d6ea0) [car handle; out 0x36c bytes] (other vehicles)
constexpr int car_info = 437; // (id, setup, out) ipp: Ranges, names and numbers of steps for every setup value: what a garage screen needs (0x1d8cd0) [car handle; setup block; out block] (other vehicles)
constexpr int car_condition_get = 438; // (id, out, set) ipi: Temperatures, engine state, fuel, and heat and wear of a tyre set (0x1d9be0) [car handle; out floats: [0],[1] temperatures, [2] engine state 0..1, [3] fuel, then tyres; tyre set from 1, 0 = the fitted one] (other vehicles)
constexpr int car_tyres_renew = 439; // (id, set) ii: Clears heat and wear of one tyre set [car handle; tyre set from 1] (other vehicles)
constexpr int car_tyre_wear_set = 440; // (id, set, values) iip: Sets the three wear values of each tyre of a set (0x1da060) [car handle; tyre set from 1; 3 floats per tyre] (other vehicles)
constexpr int car_distance_reset = 441; // (id) i: Sets the travelled distance (+0x3df88) to 0 [car handle] (other vehicles)
constexpr int car_steer = 442; // (id, value) if: Steering [car handle; -1..1] (other vehicles)
constexpr int car_rear_steer = 443; // (id, direction) ii: Turns the rear axle, for cars with steer/rear/speed in the file [car handle; -1, 0, 1] (other vehicles)
constexpr int car_throttle = 444; // (id, value) if: Gas [car handle; 0..1] (other vehicles)
constexpr int car_brake = 445; // (id, value) if: Foot brake [car handle; 0..1] (other vehicles)
constexpr int car_clutch = 446; // (id, value) if: Clutch [car handle; 0..1] (other vehicles)
constexpr int car_handbrake = 447; // (id, value) if: Hand brake [car handle; 0..1] (other vehicles)
constexpr int car_gear_up = 448; // (id) i: One gear up [car handle] (other vehicles)
constexpr int car_gear_down = 449; // (id) i: One gear down [car handle] (other vehicles)
constexpr int car_gear_set = 450; // (id, gear) ii: Wants a gear directly (H shifter) [car handle; gear number] (other vehicles)
constexpr int car_shift_allow = 451; // (id, on) ii: With gearbox type 2 a shift is refused (+0x25060 = 1) in gears 0-2 while this is 0 (0x1c50b0) [car handle; 0/1] (other vehicles)
constexpr int car_brake_balance = 452; // (id, value) if: Moves the brake balance while driving [car handle; 0..1] (other vehicles)
constexpr int car_wing_move = 453; // (id, direction) if: Moves the movable wing (file: Wing%d/Movable and MoveVelocity), for a wing that opens on straights (0x1da520) [car handle; speed factor, sign = direction] (other vehicles)
constexpr int car_pit_limiter_toggle = 454; // (id, speed) if: Pit speed limiter on or off, only with ECU/PitLimiter in the file [car handle; speed in km/h] (other vehicles)
constexpr int car_starter = 455; // (id, on) ii: Holds the starter button [car handle; 1 start, 0 released] (other vehicles)
constexpr int car_driver_gesture = 456; // (id, part, gesture, value) iiif: Starts or ends a movement of the driver, same shape as the bike message 602 (0x1ddaf0, played by 0x1ce720) [car handle; part 0 arms, 2 head; gesture number, 0 ends; amount] (other vehicles)
constexpr int car_wiper = 457; // (id, speed) ii: Chooses the wiper speed; the phase goes to the state at +0x1814 [car handle; 0 off, 1 on] (other vehicles)
constexpr int car_state_get = 458; // (id, out, reader) ipi: Everything needed to draw and hear the car (0x1da920) [car handle; out 0x2cec bytes; reader 0-1, each gets one-time events once, other values none] (other vehicles)
constexpr int car_wheel_positions = 459; // (id, out, out2) ipp: Two values per axle side from the suspension geometry: the lowest points for ride height and balance (0x1dc420) [car handle; out floats; out floats] (other vehicles)
constexpr int car_mass_and_balance = 460; // (id, out x5) ippppp: Mass and its share per wheel, axle and side, with fuel, driver and ballast (0x1dc950) [car handle; five out pointers, any may be 0; only with all wheels on the ground] (other vehicles)
constexpr int car_average_new = 461; // (id, slot, what, samples) iiii: Lets the engine average a value over the last steps, as a calm camera needs it (0x1ddca0) [car handle; slot 0-4; 0 direction, 3 acceleration (2 speed only for karts); number of steps] (other vehicles)
constexpr int car_file_tyres_id = 462; // (file, out) pp: Reads which tyre id a car file wants [path; out text] (other vehicles)
constexpr int car_auto_gears = 464; // (id, on) ii: Automatic gear changes (+0x3df9c) [car handle; 0/1] (other vehicles)
constexpr int car_abs = 465; // (id, on) ii: Helps against locked wheels (+0x3dfdc) [car handle; 0/1] (other vehicles)
constexpr int car_traction_control = 466; // (id, on) ii: Helps against spinning wheels (+0x3dfec) [car handle; 0/1] (other vehicles)
constexpr int car_unused_aid = 467; // (id, on) ii: Stored at +0x3dff0 and never read by any function: no effect [car handle; 0/1] (other vehicles)
constexpr int car_auto_clutch = 468; // (id, on) ii: Automatic clutch between AutoClutch/MinRPM and MaxRPM (+0x3df90) [car handle; 0/1] (other vehicles)
constexpr int car_shift_help = 469; // (id, on) ii: Lifts gas and works the clutch at gear changes (+0x3dfa0) [car handle; 0/1] (other vehicles)
constexpr int car_fresh_tyres = 470; // (id, on) ii: Tyres lose their wear at every reset and pit stop (+0x3dff4), unless the tyre flag of 424 is set [car handle; 0/1] (other vehicles)
constexpr int car_data_new = 471; // (out, car, tyres) ppp: Loads a car without a world, for a garage (0x1dea00) [out data handle; car .cfg; tyres .cfg] (other vehicles)
constexpr int car_data_setup_default = 472; // (id, out) ip: Standard setup of loaded car data (0x1dd080) [data handle; out 0x36c bytes] (other vehicles)
constexpr int car_data_geometry = 473; // (id, ...) ippp: Matrices of the parts for a given setup, to draw the standing car (0x1dd500) [data handle; setup block; out block] (other vehicles)
constexpr int car_data_info = 474; // (id, setup, out) ip: Like 437 for loaded data [data handle; setup block; out block] (other vehicles)
constexpr int car_data_delete = 475; // (id) i: Frees loaded car data [data handle] (other vehicles)
constexpr int car_telemetry_start = 476; // (id) i: Starts recording: 50,000 records of 0x197c bytes, 325 MB of memory [car handle] (other vehicles)
constexpr int car_telemetry_read = 477; // (id, out, index) ipi: Reads one record [car handle; out 0x197c bytes; index, below 0 = latest] (other vehicles)
constexpr int car_telemetry_count = 478; // (id, out) ip: Number of records [car handle; out count] (other vehicles)
constexpr int car_telemetry_save = 479; // (id, file) ip: Writes the recording to a file [car handle; path] (other vehicles)
constexpr int kart_new = 480; // (out, world, 10 files, expected, tyre_flag, callback) pipppppppppppii: Makes a fully simulated kart (0x172a50, loader 0x171f00) [out handle; world; kart .cfg; rules .cfg or 0 (minimummass, tyre types); bodywork .cfg; chassis .cfg; engine .cfg; tyres .cfg; driver .cfg; front bumper .cfg; side pods .cfg; rear bumper .cfg; id the kart must have or 0; flag +0x37b70 as in 424; 1 = 10 ms callback] (other vehicles)
constexpr int kart_delete = 481; // (id) i: Removes a kart [kart handle] (other vehicles)
constexpr int kart_place = 482; // (id, x, y, z, heading) iffff: Puts the kart on the track, zeroes its inputs, clutch 1 (0x17e870) [kart handle; three place values and a heading (order from the bike message 603)] (other vehicles)
constexpr int kart_reset = 483; // (id) iffff: Ready to drive: temperatures, fuel, tyres (0x17f7b0) [kart handle] (other vehicles)
constexpr int kart_hold = 484; // (id, on) ii: Pins the kart where it stands [kart handle; 0/1] (other vehicles)
constexpr int kart_take_off_track = 485; // (id) i: Switches bodies and shapes off (0x1724e0) [kart handle] (other vehicles)
constexpr int kart_setup_load = 486; // (id, out, file) ipp: Reads a setup file (0x17fe80); the standard setup when it fails [kart handle; out 0x2c4 bytes; path] (other vehicles)
constexpr int kart_setup_save = 487; // (id, setup, file) ipp: Writes a setup file (0x1802c0) [kart handle; setup block; path] (other vehicles)
constexpr int kart_setup_set = 488; // (id, setup) ip: Applies a setup and picks the least worn fitting tyre set [kart handle; setup block] (other vehicles)
constexpr int kart_setup_change = 489; // (id, setup) ip: Applies a setup and refreshes fuel and tyres at once (0x180ab0) [kart handle; setup block] (other vehicles)
constexpr int kart_setup_get = 490; // (id, out) ip: Reads the setup in use (0x17fc20) [kart handle; out 0x2c4 bytes] (other vehicles)
constexpr int kart_info = 491; // (id, setup, out) ipp: Ranges, names and steps of the setup values (0x180f90) [kart handle; setup block; out block] (other vehicles)
constexpr int kart_condition_get = 492; // (id, out, set) ipi: Fuel or battery charge, heat and wear of a tyre set (0x181d80) [kart handle; out floats; tyre set from 1, 0 = the fitted one] (other vehicles)
constexpr int kart_tyres_renew = 493; // (id, set) ii: Clears heat and wear of a tyre set; refused when the tyre flag is set [kart handle; tyre set from 1] (other vehicles)
constexpr int kart_tyre_wear_set = 494; // (id, set, values) iip: Sets the wear values of a tyre set [kart handle; tyre set from 1; 3 floats per tyre] (other vehicles)
constexpr int kart_steer = 495; // (id, value) if: Steering (+0x24dd4) [kart handle; -1..1] (other vehicles)
constexpr int kart_throttle = 496; // (id, value) if: Gas (+0x24dd8) [kart handle; 0..1] (other vehicles)
constexpr int kart_brake = 497; // (id, value) if: Brake pedal (+0x24ddc) [kart handle; 0..1] (other vehicles)
constexpr int kart_hand_brake = 498; // (id, value) if: Second brake (+0x24de0); with braking system 1 the driver takes a hand to the lever: the front brakes by hand [kart handle; 0..1] (other vehicles)
constexpr int kart_clutch = 499; // (id, value) if: Clutch (+0x24de4) [kart handle; 0..1] (other vehicles)
constexpr int kart_gear_up = 500; // (id) i: One gear up [kart handle] (other vehicles)
constexpr int kart_gear_down = 501; // (id) i: One gear down [kart handle] (other vehicles)
constexpr int kart_gear_set = 502; // (id, gear) ii: Wants a gear directly [kart handle; gear number] (other vehicles)
constexpr int kart_brake_balance = 503; // (id, value) if: Brake balance while driving (+0x23a2c) [kart handle; 0..1] (other vehicles)
constexpr int kart_radiator_set = 504; // (id, value) if: Radiator cover, kept inside engine/RadiatorRange (+0x23d9c) [kart handle; value of the setup range] (other vehicles)
constexpr int kart_wing_move = 505; // (id, direction) if: Moves the movable wing (Wing/Movable, MoveVelocity) [kart handle; speed factor, sign = direction] (other vehicles)
constexpr int kart_push = 506; // (id, on, direction) iif: Somebody pushes the standing kart: force on the rear frame, only when slow and without gas (0x17b4a0) [kart handle; 0/1; forward or back, near 0 = straighten along the way it stands] (other vehicles)
constexpr int kart_push_start = 507; // (id, on) ii: Pushes the kart forward to start its engine, ends above a speed; works only while +0x23de0 is set, probably the stalled engine [kart handle; 0/1] (other vehicles)
constexpr int kart_starter = 508; // (id, value) ii: Electric starter, when the engine file has one (0x174100) [kart handle; 1 start, -1 switch the engine off, 0 released] (other vehicles)
constexpr int kart_tuck = 509; // (id, on) ii: Driver ducks for speed; meanwhile steering is limited and brake lever, clutch, gears and choke are blocked [kart handle; 0/1] (other vehicles)
constexpr int kart_choke_airbox = 510; // (id, on) ii: Driver covers the air intake with a hand: richer and cooler mixture; needs airchoking in the kart file [kart handle; 0/1] (other vehicles)
constexpr int kart_cover_radiator = 511; // (id, on) ii: Driver covers the radiator with a hand; needs a radiator range [kart handle; 0/1] (other vehicles)
constexpr int kart_driver_gesture = 512; // (id, part, gesture, value) iiif: Starts or ends a movement of the driver, same shape as 602 (0x1853c0, played by 0x17a120) [kart handle; part 0 arms, 2 head; gesture number, 0 ends; amount] (other vehicles)
constexpr int kart_state_get = 513; // (id, out, reader) ipi: Everything needed to draw and hear the kart (0x182bb0) [kart handle; out 0x1654 bytes; reader 0-2, each gets one-time events once] (other vehicles)
constexpr int kart_average_new = 514; // (id, slot, what, samples) iiii: Average of a value over the last steps, result at +0x37f48 + 0x30*slot (0x185560, 0x17dba0) [kart handle; slot 0-4; 0 direction, 2 speed, 3 acceleration; number of steps] (other vehicles)
constexpr int kart_file_parts = 515; // (kart, bodywork, out x7) ppppppppp: Reads which chassis, engine, tyres, driver and bodywork parts two files want [kart .cfg or 0; bodywork .cfg or 0; out texts chassis, engine, tyres, driver, front bumper, side pods, rear bumper] (other vehicles)
constexpr int kart_auto_gears = 520; // (id, on) ii: Automatic gear changes (+0x37bb4, 0x1731a0) [kart handle; 0/1] (other vehicles)
constexpr int kart_abs = 521; // (id, on) ii: Helps against locked wheels above a speed (+0x37bb8) [kart handle; 0/1] (other vehicles)
constexpr int kart_traction_control = 522; // (id, on) ii: Helps against spinning wheels (+0x37bcc) [kart handle; 0/1] (other vehicles)
constexpr int kart_unused_aid = 523; // (id, on) ii: Stored at +0x37bd0 and never read: no effect [kart handle; 0/1] (other vehicles)
constexpr int kart_auto_clutch = 524; // (id, on) ii: Automatic clutch between AutoClutch/MinRPM and MaxRPM (+0x37b84) [kart handle; 0/1] (other vehicles)
constexpr int kart_shift_help = 525; // (id, on) ii: Lifts gas and works the clutch at gear changes (+0x37b90, 0x173290) [kart handle; 0/1] (other vehicles)
constexpr int kart_auto_idle = 526; // (id, on) ii: Gives a little gas at low rpm so the engine lives (+0x37b74, AutoIdle/*) [kart handle; 0/1] (other vehicles)
constexpr int kart_fresh_tyres = 527; // (id, on) ii: Tyres lose their wear at every reset (+0x37bd4) [kart handle; 0/1] (other vehicles)
constexpr int kart_data_new = 528; // (out, 10 files) ppppppppppp: Loads a kart without a world, for a garage (0x184c80) [out data handle; kart .cfg; rules .cfg or 0 (minimummass, tyre types); bodywork .cfg; chassis .cfg; engine .cfg; tyres .cfg; driver .cfg; front bumper .cfg; side pods .cfg; rear bumper .cfg] (other vehicles)
constexpr int kart_data_setup_default = 529; // (id, out) ip: Standard setup of loaded kart data [data handle; out setup block] (other vehicles)
constexpr int kart_data_geometry = 530; // (id, out, out2, setup) ippp: Parts and wheels for a given setup, to draw the standing kart (0x185150) [data handle; two out blocks; setup block] (other vehicles)
constexpr int kart_data_info = 531; // (id, out) ip: Like 491 for loaded data with its own setup [data handle; out block] (other vehicles)
constexpr int kart_data_delete = 532; // (id) i: Frees loaded kart data [data handle] (other vehicles)
constexpr int remote_kart_new = 533; // (out, world, 10 files, expected) pippppppppppp: Makes a kart that follows given states (0x185c70) [out handle; world; kart .cfg; rules .cfg or 0 (minimummass, tyre types); bodywork .cfg; chassis .cfg; engine .cfg; tyres .cfg; driver .cfg; front bumper .cfg; side pods .cfg; rear bumper .cfg; id or 0] (other vehicles)
constexpr int remote_kart_set_state = 534; // (id, state) ip: New place, speeds and wheels of a remote kart; first int 0 hides it (0x187290) [remote kart handle; state: int shown, matrix 16f at +4, speed 3f at +0x44, 3f at +0x50, 3f at +0x5c, wheels after it] (other vehicles)
constexpr int remote_kart_get_state = 535; // (id, out) ip: Reads back the current state [remote kart handle; out in the same layout] (other vehicles)
constexpr int remote_kart_delete = 536; // (id) i: Removes a remote kart [remote kart handle] (other vehicles)
constexpr int remote_kart_setup_set = 537; // (id, setup) ip: Applies a setup to a remote kart [remote kart handle; setup block] (other vehicles)
constexpr int remote_kart_setup_get = 538; // (id, out) ip: Reads the setup of a remote kart [remote kart handle; out setup block] (other vehicles)
constexpr int kart_part_free = 540; // (id) i: Frees what 539 loaded [part handle] (other vehicles)
constexpr int kart_rules_load = 541; // (out, file) pp: Loads the rules of a class: least mass, tyre types and number of sets (0x1880b0) [out handle; path] (other vehicles)
constexpr int kart_rules_free = 542; // (id) i: Frees them [handle] (other vehicles)
constexpr int kart_bodywork_free = 544; // (id) i: Frees what 543 loaded [handle] (other vehicles)
constexpr int kart_chassis_load = 545; // (out, file) pp: Loads a chassis file with its geom file (0x188370) [out handle; path] (other vehicles)
constexpr int kart_chassis_free = 546; // (id) i: Frees it [handle] (other vehicles)
constexpr int kart_engine_load = 547; // (out, file) pp: Loads an engine file with its curves (0x189150) [out handle; path] (other vehicles)
constexpr int kart_engine_free = 548; // (id) i: Frees it [handle] (other vehicles)
constexpr int kart_tyres_load = 549; // (out, file) pp: Loads a tyre file with all its tyres (0x189c50) [out handle; path] (other vehicles)
constexpr int kart_tyres_free = 550; // (id) i: Frees it [handle] (other vehicles)
constexpr int kart_driver_load = 551; // (out, file) pp: Loads a driver: id, mass, inertiabox (0x189f10) [out handle; path] (other vehicles)
constexpr int kart_driver_free = 552; // (id) i: Frees it [handle] (other vehicles)
constexpr int kart_bumper_load = 553; // (out, file, place) ppi: Loads a bumper or side pods with its geom and detachable parts (0x18a010) [out handle; path; 0 front, 1 sides, 2 rear] (other vehicles)
constexpr int kart_bumper_free = 554; // (id) i: Frees it [handle] (other vehicles)
constexpr int kart_part_names = 555; // (kart, bodywork, out x7) iippppppp: Like 515 from loaded parts [kart part; bodywork part; seven out texts] (other vehicles)
constexpr int kart_part_setup_load = 556; // (kart, engine, out, file) iipp: Reads a setup file for loaded parts [kart part; engine part; out setup block; path] (other vehicles)
constexpr int kart_data_new_from_parts = 557; // (out, 10 parts) piiiiiiiiii: 528 from loaded parts (0x18c140) [out data handle; ten part handles in the order of 480] (other vehicles)
constexpr int remote_kart_new_from_parts = 558; // (out, world, 10 parts, expected) piiiiiiiiiiip: 533 from loaded parts (0x18c2d0) [out handle; world; ten part handles; id or 0] (other vehicles)
constexpr int kart_telemetry_start = 563; // (id) i: Starts recording: 50,000 records of 0x1034 bytes, 207 MB of memory [kart handle] (other vehicles)
constexpr int kart_telemetry_read = 564; // (id, out, index) ipi: Reads one record [kart handle; out 0x1034 bytes; index, below 0 = latest] (other vehicles)
constexpr int kart_telemetry_count = 565; // (id, out) ip: Number of records [kart handle; out count] (other vehicles)
constexpr int kart_telemetry_save = 566; // (id, file) : Writes the recording to a file; the handler was not in the list, name taken from the place after 565 as with cars [kart handle; path] (other vehicles)
constexpr int bike_new = 567; // (out, session, cfg, rules, tyres, id, rider, keep_tyres, soft, callback) pipppppiii: Loads a bike with all its physics parts and puts it, switched off, into a session; several bikes can exist side by side [out handle; session 1-3; path of the bike cfg (bikes\x\x.cfg); the cfg of the race series, or 0 for none; path of the tyres (tyres\x\x.cfg); wanted bike id or 0; rider cfg path; 1 keeps tyre state so it is not renewed at spawn (+0x23250); 1 allows soft ground (+0x268); 1 calls the telemetry callback for this bike (+0x48)] (bike)
constexpr int bike_set_number = 568; // (bike, n) ii: Stores a free number in the bike (+0x10) that marks it in the collision list; never sent by the game [bike handle; number] (bike)
constexpr int bike_free = 569; // (bike) i: Destroys a bike and its bodies; never sent by the game (it frees the whole session instead) [bike handle] (bike)
constexpr int bike_take_off = 570; // (bike) i: Switches the bike off: bodies and shapes disabled, it leaves the track but stays loaded [bike handle] (bike)
constexpr int setup_load = 571; // (bike, out, file) ipp: Fills a setup from a setup file, or with the default setup when the name is empty [bike handle; out setup, 0x2cc bytes, layout in bike.md; file path or ""] (bike)
constexpr int setup_save = 572; // (bike, setup, file) ipp: Writes a setup file (magic 0x459353c8, version 0x116, bike id, setup version, values) [bike handle; setup; file path] (bike)
constexpr int setup_fits = 573; // (bike, file) ip: Tells if a setup file belongs to this bike and setup version [bike handle; file path; answer 0 = fits, 1 = no] (bike)
constexpr int setup_apply = 574; // (bike, setup) ip: Stores all setup choices in the bike; most take effect at the next spawn (603-605) [bike handle; setup] (bike)
constexpr int setup_get = 575; // (bike, out) ip: Reads the setup choices now stored in the bike [bike handle; out setup] (bike)
constexpr int setup_apply_live = 576; // (bike, setup) ip: Applies a setup without a spawn: rake, offsets, springs, preload, oil, ride height, dampers, pivot, length. Never sent by the game. Does nothing when only dampers, gears, brakes or electronics differ, and does not recalculate gear ratios, final ratio or brake pressure [bike handle; setup] (bike)
constexpr int bike_info = 577; // (bike, setup, out) ipp: All ranges and choices of the bike for the garage screen: steps, springs, gears, sprockets, tyre names, sets, brakes, maps, rpm limits, rider type [bike handle; setup or 0 for the tyre choice; out, about 0x4e84 bytes, layout in 0x19a850] (bike)
constexpr int bike_status = 578; // (bike, out, front_set, rear_set) ipii: Engine and water temperature, thermostat, fuel, tyre surface temperature, wear, pressure, mud, ECU choices, dirt on the bike [bike handle; out 0x88 bytes; tyre set to report per wheel, 0 = in use, else number + 1] (bike)
constexpr int tyres_new = 579; // (bike, front_set, rear_set) iii: Makes the wear and dirt of a tyre set new; refused when the bike was made with keep_tyres [bike handle; set + 1 per wheel, 0 = leave] (bike)
constexpr int tyres_set_wear = 580; // (bike, front_set, front_wear, rear_set, rear_wear) iipip: Writes the wear of the three tread zones of a tyre set, used to bring a tyre back [bike handle; set + 1; pointer to 3 values; set + 1; pointer to 3 values] (bike)
constexpr int bike_clean = 581; // (bike) i: Removes the mud from the bike (+0x24a28) [bike handle] (bike)
constexpr int input_lean = 582; // (bike, v) if: Steer or lean input for the next step [bike handle; -1..1] (bike)
constexpr int input_throttle = 583; // (bike, v) if: Throttle input [bike handle; 0..1] (bike)
constexpr int input_front_brake = 584; // (bike, v) if: Front brake input [bike handle; 0..1] (bike)
constexpr int input_clutch = 585; // (bike, v) if: Clutch input [bike handle; 0..1, 1 = pulled] (bike)
constexpr int input_shift_up = 586; // (bike) i: Asks for one gear up [bike handle] (bike)
constexpr int input_shift_down = 587; // (bike) i: Asks for one gear down [bike handle] (bike)
constexpr int input_shifter = 588; // (bike, dir) ii: Shift pedal that is held, for the preload shifter [bike handle; -1, 0 or 1] (bike)
constexpr int input_neutral_lock = 589; // (bike, on) ii: Neutral lock lever of road gearboxes; never sent by the game [bike handle; 0 or 1] (bike)
constexpr int input_rear_brake = 590; // (bike, v) if: Rear brake input [bike handle; 0..1] (bike)
constexpr int input_rider_side = 591; // (bike, v) if: Rider leans left or right [bike handle; -1..1] (bike)
constexpr int input_rider_forward = 592; // (bike, v) if: Rider leans forward or back [bike handle; -1..1] (bike)
constexpr int input_foot_out = 593; // (bike) i: Puts a foot out (dab); send every frame while held [bike handle] (bike)
constexpr int input_stand = 594; // (bike, on) ii: Rider stands (1) or sits (0); stored at +0x2bc [bike handle; 0 or 1] (bike)
constexpr int input_low_speed = 595; // (bike, on, v) iif: Walks the bike forward or back with the feet [bike handle; on; speed and direction -1..1] (bike)
constexpr int pit_limiter = 596; // (bike, kmh) if: Switches the pit speed limiter on or off if the bike has one and is slow enough; never sent by the game [bike handle; limit in km/h] (bike)
constexpr int launch_control = 597; // (bike) i: Switches launch control on or off if the bike has one; never sent by the game [bike handle] (bike)
constexpr int engine_map = 598; // (bike, n) ii: Selects an engine map at once, also while riding; never sent by the game [bike handle; map number from 0] (bike)
constexpr int ecu_next_page = 599; // (bike) i: Next page of the ECU: map, traction control, engine braking, anti wheelie; needs a bike with an ECU; never sent by the game [bike handle] (bike)
constexpr int ecu_change = 600; // (bike, step) ii: Raises or lowers the value on the ECU page; never sent by the game [bike handle; -1 or 1] (bike)
constexpr int input_starter = 601; // (bike, on) ii: Starter button or kick starter [bike handle; 0 or 1] (bike)
constexpr int rider_gesture = 602; // (bike, kind, which, v) iiif: Makes the rider celebrate, complain, raise an arm, do a trick or turn the head; send every frame [bike handle; kind 0 gesture, 1 raised arm, 2 head; which: gesture 0 stops, 1 look back, 2 complaint, 3 celebration, 4 frustration, 5 tear-off, 6-15 tricks, 16 wheelie, 17 leg dangle (not the id in the pose), arm 0/1, head 1 or 2 for the side, 0 straight; head turn 0..1] (bike)
constexpr int bike_place = 603; // (bike, x, z, heading, y) iffff: Puts the bike on the ground with speed zero and a fresh state but keeps fuel, tyres and temperatures; the game uses it for every reset [bike handle; x; z; heading in degrees; height to look down from] (bike)
constexpr int bike_spawn = 604; // (bike, x, z, heading, y) iffff: Full start: fuel, temperatures, damage, engine and ECU renewed, then 603 [bike handle; x; z; heading in degrees; height to look down from. The frame's body (+0x440) ends up 0.92 m behind x, z (measured with one bike)] (bike)
constexpr int bike_spawn_held = 605; // (bike, x, z, heading, y, static) iffffi: As 604, but springs hold the bike upright with the engine off: the garage uses it to measure sag [bike handle; x; z; heading in degrees; height; 0 with rider, 1 without rider] (bike)
constexpr int bike_state = 606; // (bike, out, reader) ipi: Complete live state for views, sound and plugins: 0x760 bytes with every part matrix, wheels, suspension, engine, rider, geometry and even suspension frequency and damping ratio [bike handle; out; reader 0-2 has its own averages and shift events, -1 none] (bike)
constexpr int bike_average = 607; // (bike, slot, kind, ms) iiii: Keeps a running average of a vector in the bike, delivered in 606 [bike handle; slot 0-4; kind 0 heading, 1 ground normal, 2 velocity, 3 g-forces; length in ms] (bike)
constexpr int cfg_ids = 608; // (file, out_tyres, out_rider) ppp: Reads tyres/id and rider/id from a bike cfg [file path; out text or 0; out text or 0] (bike)
constexpr int set_air_steer_reverse = 613; // (bike, on) ii: Steering direction in the air (option sim/air_steer_reverse) [bike handle; 1 = inverted] (bike)
constexpr int set_auto_shift = 614; // (bike, on) ii: Automatic gear changes (aids/autoshift) [bike handle; 0 or 1] (bike)
constexpr int set_brake_help = 615; // (bike, on) ii: Brake help (aids/brakehelp) [bike handle; 0 or 1] (bike)
constexpr int set_traction_help = 616; // (bike, on) ii: Traction help (aids/tractionhelp) [bike handle; 0 or 1] (bike)
constexpr int set_wheelie_help = 617; // (bike, on) ii: Wheelie help with the WheelingHelp settings; still works in the step but the game never sends it [bike handle; 0 or 1] (bike)
constexpr int set_lean_curve = 618; // (bike, on) ii: Uses another response curve for the fore and aft lean input (+0x244c8); never sent by the game [bike handle; 0 or 1] (bike)
constexpr int set_auto_lean = 619; // (bike, bits) ii: Rider leans by itself (aids/autoriderlrlean, autoriderfblean, sim/air_riderlrlean) [bike handle; 1 sideways, 2 fore and aft, 4 the lean stick also moves the rider in the air] (bike)
constexpr int set_auto_foot = 620; // (bike, on) ii: Foot out by itself (aids/autoriderdab) [bike handle; 0 or 1] (bike)
constexpr int set_auto_sit = 621; // (bike, on) ii: Sits down by itself in corners (aids/autoridersit) [bike handle; 0 or 1] (bike)
constexpr int set_lean_help = 622; // (bike, bits, smooth) iif: Lean help (aids/leanhelp, leanhelp_scale) [bike handle; 1 smooth lean, 2 direct lean; smoothing] (bike)
constexpr int set_stability_help = 623; // (bike, on, strength) iif: Stability help (aids/stabilityhelp, stabilityhelp_scale): adds balance torque [bike handle; 0 or 1; strength 0..1] (bike)
constexpr int set_auto_clutch = 624; // (bike, on) ii: Automatic clutch (aids/autoclutch) [bike handle; 0 or 1] (bike)
constexpr int set_shift_help = 625; // (bike, on) ii: Cuts and blips the throttle while shifting (aids/shifthelp) [bike handle; 0 or 1] (bike)
constexpr int set_fresh_tyres = 626; // (bike, on) ii: New tyres at every spawn (aids/autotyreschange) [bike handle; 0 or 1] (bike)
constexpr int set_direct_steer = 627; // (bike, mode) ii: Direct steering without the balance model (hardcore/directsteer) [bike handle; 0 off, 1 torque, 2 angle, 3 angle forced] (bike)
constexpr int input_steer_torque = 628; // (bike, nm) if: Torque on the bars in direct steer mode 1 [bike handle; torque] (bike)
constexpr int input_steer_angle = 629; // (bike, deg) if: Wanted bar angle in direct steer modes 2 and 3 [bike handle; angle in degrees] (bike)
constexpr int bikedesc_new = 630; // (out, cfg, rules, tyres) pppp: Loads a bike description without physics (for menus and other riders) [out handle; same paths as 567] (bike)
constexpr int bikedesc_setup = 631; // (desc, out) ip: Default setup of a description [description; out setup] (bike)
constexpr int bikedesc_springs = 632; // (desc, setup, out_front, out_rear) ippp: Suspension travel of a described bike for a setup [description; setup; out front fraction; out rear fraction] (bike)
constexpr int bikedesc_pose = 633; // (desc, setup, pose, out) ippp: Matrices of all parts of a described bike for a setup and pose, without physics [description; setup; pose (matrix, steer, fork, wheel angles, shock); out matrices] (bike)
constexpr int bikedesc_info = 634; // (desc, out) ip: Info block of a description, as 577 [description; out] (bike)
constexpr int bikedesc_free = 635; // (desc) i: Frees a description [description] (bike)
constexpr int ride_corner_speed = 636; // (bike, out, radius, bank) ipff: Speed the bike can hold in a corner, from its own grip and downforce; part of a computer rider the game does not use [bike handle; out m/s; radius in m; banking in degrees] (bike)
constexpr int ride_pedals_for = 637; // (bike, out, speed, accel) ipff: Throttle (0..1) or brake (-1..0) needed for a wanted acceleration at a speed; unused computer rider part [bike handle; out -1..1; speed m/s; wanted acceleration] (bike)
constexpr int ride_brake_speed = 638; // (bike, out, speed, distance) ipff: Highest speed now to be at a given speed after a distance; unused computer rider part [bike handle; out m/s; speed at the end; distance in m] (bike)
constexpr int fork_force = 639; // (bike, travel, out_total, out_spring) ifpp: Fork force at a travel, for the suspension graph [bike handle; travel in m; out total; out spring] (bike)
constexpr int fork_damping = 640; // (bike, speed, out) ifp: Fork damper force at a speed, for the damper graph [bike handle; speed in m/s; out force] (bike)
constexpr int shock_damping = 641; // (bike, speed, out) ifp: Shock damper force at a speed [bike handle; speed in m/s; out force] (bike)
constexpr int steer_damping = 642; // (bike, speed, out) ifp: Steering damper torque at a turning speed; never sent by the game [bike handle; degrees per second; out torque] (bike)
constexpr int ghost_new = 643; // (out, session, cfg, rules, tyres, rider, id) pippppp: Makes a bike without own physics that is pulled along by springs to the pose it is given; used for the other riders and for replays [out handle; session (1 ride, 2 replay); paths as 567; rider cfg; wanted bike id or 0] (bike)
constexpr int ghost_set = 644; // (ghost, state) ip: Gives a ghost its next pose [ghost handle; state: +0 shown, +4 spawn counter, +8 matrix, +0x48 velocity, +0x54 acceleration, +0x60 turning speed, +0x6c fork and +0x70 shock (`fork_travel[2]`, `shock_travel[2]` of `rider_pose`; 0 = pushed in all the way, and the bike then sinks), +0x74 and +0x78 wheel angles, +0x84 steer (`steer`), +0x88 rider fallen (`fallen`)] (bike)
constexpr int ghost_get = 645; // (ghost, out) ip: Reads the smoothed pose, wheel contacts and surfaces of a ghost [ghost handle; out about 0xec bytes] (bike)
constexpr int ghost_free = 646; // (ghost) i: Removes a ghost [ghost handle] (bike)
constexpr int ghost_setup = 647; // (ghost, setup) ip: Setup of a ghost (geometry, springs, tyres) [ghost handle; setup] (bike)
constexpr int ghost_get_setup = 648; // (ghost, out) ip: Reads the setup of a ghost [ghost handle; out setup] (bike)
constexpr int ghost_no_contact = 650; // (ghost, on) ii: Switches the collisions of one ghost off or on [ghost handle; 1 = nothing touches it] (bike)
constexpr int bikecfg_free = 652; // (cfg) i: Frees a loaded bike cfg [cfg handle] (bike)
constexpr int tyrelist_load = 653; // (out, file) pp: Loads the tyre list of a cfg: id, refname, name, number of sets for each wheel, tyre setting [out handle; file path] (bike)
constexpr int tyrelist_free = 654; // (list) i: Frees a tyre list [list handle] (bike)
constexpr int tyredata_load = 655; // (out, file) pp: Loads the complete tyre data (up to 10 per wheel, 0x1330 bytes each) [out handle; file path] (bike)
constexpr int tyredata_free = 656; // (data) i: Frees tyre data [data handle] (bike)
constexpr int ridercfg_load = 657; // (out, file) pp: Loads the rider weight from a rider cfg [out handle; file path] (bike)
constexpr int ridercfg_free = 658; // (rider) i: Frees a loaded rider cfg [rider handle] (bike)
constexpr int bikecfg_ids = 659; // (cfg, out_tyres, out_rider) ipp: As 608, from a loaded bike cfg [cfg handle; out text or 0; out text or 0] (bike)
constexpr int bikedesc_from = 660; // (out, cfg, rules, tyres) piii: As 630, from loaded cfgs instead of files [out handle; cfg handle; handle of the series; handle of the tyres] (bike)
constexpr int ghost_from = 661; // (out, session, cfg, rules, tyres, rider, id) piiiiip: As 643, from loaded cfgs instead of files [out handle; session; cfg handle; handle of the series; handle of the tyres; rider handle; wanted bike id or 0] (bike)
constexpr int recorder_start = 665; // + (bike) i: Outside 567-664: starts the built-in physics recorder of a bike, 50000 steps (100 s), takes 233 MB; never sent by the game [bike handle] (sound)
constexpr int recorder_get = 666; // + (bike, out, n) ipi: Outside 567-664: one recorded step, 0x1234 bytes [bike handle; out; step from 0 (oldest) on] (sound)
constexpr int recorder_count = 667; // + (bike, out) ip: Outside 567-664: number of recorded steps [bike handle; out] (sound)
constexpr int recorder_save = 668; // + (bike, file) ip: Outside 567-664: writes the recording to a file: count, then 0x1234 bytes per step [bike handle; file path] (sound)
constexpr int sound_master_volume = 669; // + f: Sets the volume of everything [volume 0..1 (float)] (sound)
constexpr int sound_open = 670; // + iii: Opens the sound device [driver index; max sounds; EFX on (mxbikes.ini [sound])] (sound)
constexpr int sound_play = 671; // + i: Starts a source [source id] (sound)
constexpr int sound_volume = 672; // + if: Sets a source's volume [source id; volume (float)] (sound)
constexpr int sound_loop = 673; // + ii: Loops a source or not [source id; on] (sound)
constexpr int sound_min_distance = 674; // + if: Sets the distance where a source starts to get quieter [source id; metres (float)] (sound)
constexpr int sound_rolloff = 675; // + if: Sets how fast a source gets quieter with distance [source id; factor (float)] (sound)
constexpr int sound_set_buffer = 676; // + ii: Gives a source its sample and stops the source [source id; buffer id] (sound)
constexpr int sound_pitch = 677; // + if: Sets a source's pitch [source id; factor, 1 = as recorded (float)] (sound)
constexpr int sound_position = 678; // + ifff: Sets a source's place in the world [source id; x; y; z (floats)] (sound)
constexpr int sound_velocity = 679; // + ifff: Sets a source's speed, for doppler [source id; x; y; z (floats)] (sound)
constexpr int sound_is_playing = 680; // + i: Tells whether a source plays [source id; the result is the return value] (sound)
constexpr int sound_stop = 681; // + i: Stops a source [source id] (sound)
constexpr int sound_sources_new = 682; // + ip: Makes sources [count; out: ids] (sound)
constexpr int sound_sources_delete = 683; // + ip: Deletes sources [count; ids] (sound)
constexpr int sound_buffers_new = 684; // + ip: Makes empty buffers [count; out: ids] (sound)
constexpr int sound_buffers_delete = 685; // + ip: Deletes buffers [count; ids] (sound)
constexpr int sound_buffer_load = 686; // + pii: Loads a .wav file (PCM) into a buffer [file path; buffer id; flags (bit 1 = no position, bit 2 = play at once on the quietest channel, no reverb)] (sound)
constexpr int sound_wav_load = 687; // + pp: Loads a .wav file into memory only [file path; out: wav id] (sound)
constexpr int sound_wav_free = 688; // + i: Frees a loaded wav [wav id] (sound)
constexpr int sound_buffer_from_wav = 689; // + iii: Fills a buffer from a loaded wav [wav id; buffer id; flags as in 686] (sound)
constexpr int listener_position = 690; // + fff: Places the ear [x; y; z (floats)] (sound)
constexpr int listener_orientation = 691; // + ffffff: Turns the ear [forward x, y, z; up x, y, z (floats)] (sound)
constexpr int listener_velocity = 692; // + fff: Sets the ear's speed, for doppler [x; y; z (floats)] (sound)
constexpr int soundset_load = 693; // + ppp: Loads a .ssc set: a list of looped sounds with places [out: set id; .ssc path; folder for names that start with *] (sound)
constexpr int soundset_free = 694; // + i: Frees a set [set id] (sound)
constexpr int soundset_play = 695; // + i: Starts every source of a set [set id] (sound)
constexpr int soundset_stop = 696; // + i: Stops every source of a set [set id] (sound)
constexpr int reverb_load = 697; // + p: Loads a .env file: reverb environments and the boxes where they count [file path] (sound)
constexpr int reverb_unload = 698; // + : Removes the reverb environments and boxes [none] (sound)
constexpr int video_open = 699; // + pp: Opens an Ogg file with Theora picture and/or Vorbis sound [out: video id; file path] (video)
constexpr int video_play = 700; // + i: Plays it [video id] (video)
constexpr int video_pause = 701; // + i: Pauses it. Not used by the game [video id] (video)
constexpr int video_volume = 702; // + if: Volume of its sound [video id; volume (float)] (video)
constexpr int video_is_playing = 703; // + i: Tells whether it still plays [video id; the result is the return value] (video)
constexpr int video_close = 704; // + i: Closes it [video id] (video)
constexpr int dli_load = 705; // p: Loads every .dli input plugin of a folder [folder ("plugins")] (controllers)
constexpr int input_freeze = 706; // i: Stops the game's controls: only temporary controls and controls made with the last flag still update. Mouse steering and head tracking stop too [on] (controllers)
constexpr int calibration_finish = 707; // : Takes the axes' present place as centre and ends the calibration steps [none] (controllers)
constexpr int device_name = 708; // ip: Name of a DirectInput device [device index; out: text] (controllers)
constexpr int device_axis_count = 709; // ip: Number of axes of a DirectInput device [device index; out int] (controllers)
constexpr int device_axis_name = 710; // iip: Name of an axis [device index; axis; out: text] (controllers)
constexpr int device_axis_raw = 711; // iip: Raw value of an axis [device index; axis; out int] (controllers)
constexpr int calibration_range = 712; // iipp: Lowest and highest value of an axis so far [device index; axis; out min; out max] (controllers)
constexpr int calibration_start = 713; // : Sets lowest and highest of every axis to the present value [none] (controllers)
constexpr int calibration_step = 714; // : Widens the ranges with the present values. Sent every frame while calibrating [none] (controllers)
constexpr int calibration_begin_edit = 715; // : Lets the axes use a copy of the ranges that may be edited [none] (controllers)
constexpr int calibration_cancel = 716; // : Goes back to the saved ranges [none] (controllers)
constexpr int calibration_apply = 717; // : Makes the edited ranges the saved ones [none] (controllers)
constexpr int device_count = 718; // p: Number of DirectInput devices [out int] (controllers)
constexpr int calibration_save = 719; // p: Writes the ranges to a file [file path (profiles\X\calib.txt)] (controllers)
constexpr int calibration_load = 720; // p: Reads the ranges from a file [file path] (controllers)
constexpr int key_pressed = 721; // (scancode) i: Tells whether a key went down this frame [DirectInput scancode; the result is the return value] (controllers)
constexpr int key_down = 722; // (scancode) i: Tells whether a key is held [DirectInput scancode; the result is the return value] (controllers)
constexpr int mouse_steering = 723; // ppp: Reads the mouse as a stick [out x; out y (floats); out int[3] buttons, or null] (controllers)
constexpr int mouse_sensitivity = 724; // i: Sets the mouse stick's speed [percent (int, default 80)] (controllers)
constexpr int mouse_deadzone = 725; // f: Sets the mouse stick's dead zone [0..1 (float)] (controllers)
constexpr int mouse_linearity = 726; // f: Sets the mouse stick's curve [float] (controllers)
constexpr int mouse_smooth = 727; // f: Sets the mouse stick's smoothing [float] (controllers)
constexpr int mouse_steering_stop = 728; // i: Stops (1) or restarts (0) the mouse stick [1 = stopped] (controllers)
constexpr int mouse_centre = 729; // : Puts the mouse stick back in the middle [none] (controllers)
constexpr int mouse_movement = 730; // pp: Mouse movement of this frame [out dx; out dy] (controllers)
constexpr int pointer_idle = 731; // p: Tells whether the pointer was still [out int] (controllers)
constexpr int input_idle_time = 732; // p: Milliseconds without any input [out int] (controllers)
constexpr int freetrack_pose = 733; // pp: Head pose from Freetrack, as the program gives it [out float[3] angles; out float[3] position] (controllers)
constexpr int kinect_pose = 734; // pp: Three angles from kinect.dll, turned from degrees into radians [out float[3] angles; out float[3], always zero] (controllers)
constexpr int trackir_pose = 735; // pp: Head pose from TrackIR (NPClient64.dll), as fractions of a half turn in radians [out float[3] angles; out float[3] position] (controllers)
constexpr int vr_head_pose = 736; // pp: Head pose from the VR headset; returns 1 without one [out float[3] angles; out float[3] position (metres is a guess)] (input mapping)
constexpr int vr_recentre_737 = 737; // : Makes the present head pose the middle [none] (input mapping)
constexpr int vr_freeze_pose = 738; // i: Keeps the last VR head pose while on [on] (input mapping)
constexpr int control_new = 739; // ppii: Makes a named control [out: control id; name; kind (1 one way, 2 two ways, 3 once per press, 4 while held); 1 = also works while input is frozen] (input mapping)
constexpr int control_new_temp = 740; // p: Makes a control without a name, for editing [out: control id] (input mapping)
constexpr int control_delete = 741; // i: Deletes a control [control id] (input mapping)
constexpr int control_value = 742; // (control, out) ip: Value after dead zone, smoothing, curve and gain [control id; out float] (input mapping)
constexpr int control_value_linear = 743; // ip: Value before smoothing, curve and gain [control id; out float] (input mapping)
constexpr int forcefeedback_create = 744; // ii: Makes the constant force effect on the control's device [control id; 1 = two axes] (input mapping)
constexpr int forcefeedback_destroy = 745; // i: Removes the effect [control id] (input mapping)
constexpr int forcefeedback_start = 746; // i: Starts the effect [control id] (input mapping)
constexpr int forcefeedback_stop = 747; // i: Stops the effect [control id] (input mapping)
constexpr int forcefeedback_set = 748; // ip: Sets the wanted force. The game sends it every frame while riding [control id; float[2]] (input mapping)
constexpr int control_has_forcefeedback = 749; // iip: Tells whether the control's device can do force feedback [control id; 0 (meaning unknown); out int] (input mapping)
constexpr int control_listen_start = 750; // i: Remembers the state of all devices, to wait for a new binding [control id] (input mapping)
constexpr int control_listen_poll = 751; // ip: Looks for a moved axis or pressed button and binds it. Returns 0 = bound, 1 = nothing yet, 2 = first of two keys bound [control id; byte[256] by scancode: not 0 = ignore this key] (input mapping)
constexpr int control_binding_get = 752; // ip: Reads a binding, with readable device and input names [control id; out: 0xb8 bytes, layout in the .md] (input mapping)
constexpr int control_binding_set = 753; // ip: Writes a binding [control id; same 0xb8 bytes] (input mapping)
constexpr int control_same_input = 754; // ii: Compares the bindings of two controls; returns 0 when they share an input [control id; control id] (input mapping)
constexpr int controls_load = 755; // p: Reads all bindings from a file [file path (profiles\X\controls.txt)] (input mapping)
constexpr int controls_save = 756; // p: Writes all bindings to a file [file path] (input mapping)
constexpr int control_copy = 757; // ii: Copies binding and settings [to: control id; from: control id] (input mapping)
constexpr int control_clear = 758; // i: Removes the binding [control id] (input mapping)
constexpr int forcefeedback_settings_set = 759; // iifff: Sets a control's force settings [control id; on; max force; dead zone; linearity (floats)] (input mapping)
constexpr int forcefeedback_settings_get = 760; // ipppp: Reads them [control id; out on; out max force; out dead zone; out linearity] (input mapping)
constexpr int rumble_mode = 761; // ii: Rumble on or off for a control's device [control id; 0 = on, 1 = off, 2 = off and forget] (input mapping)
constexpr int rumble_play = 762; // iffff: Runs the two rumble motors [control id; strength first motor; seconds; strength second motor; seconds (0 seconds = until changed)] (input mapping)
constexpr int control_linearity_set = 763; // if: Sets the curve: value to the power 1 + linearity [control id; linearity (float)] (input mapping)
constexpr int control_linearity_get = 764; // ip: Reads it [control id; out float] (input mapping)
constexpr int control_deadzone_set = 765; // if: Sets the dead zone [control id; 0..1 (float)] (input mapping)
constexpr int control_deadzone_get = 766; // ip: Reads it [control id; out float] (input mapping)
constexpr int control_gain_set = 767; // if: Sets the gain: value times 2 to the power gain [control id; gain (float)] (input mapping)
constexpr int control_gain_get = 768; // ip: Reads it [control id; out float] (input mapping)
constexpr int control_smoothing_set = 769; // iiff: Sets how fast the value may rise and fall [control id; on; change per second pressing; change per second releasing (floats)] (input mapping)
constexpr int control_smoothing_get = 770; // ippp: Reads it [control id; out on; out press; out release] (input mapping)
constexpr int control_raw = 771; // ip: Reads the bound input without dead zone or curve. Not used by the game [control id; out float] (input mapping)
constexpr int control_wheel_lights = 772; // ifff: Sends three numbers to the device by DirectInput Escape, at most once per core.ini ledsupdateperiod. Not used by the game. That they are rpm lights (rpm, first light, red) is a guess [control id; float; float; float] (input mapping)
constexpr int trainer_new = 907; // (out, bytes, kinds, limits, fields) pippi: Makes an empty trainer (ghost) recording; 10 slots, handle = slot+1 [out handle; room in bytes (the game uses 1,000,000); field kinds, limits and count, the same lists as message 917] (file reading)
constexpr int trainer_delete = 908; // (trainer) i: Frees a trainer [trainer] (file reading)
constexpr int trainer_get = 909; // (trainer, out, time) ipf: Gives the packed state at a moment, blended between the two nearest samples [trainer; out state; time in s] (file reading)
constexpr int trainer_add = 910; // (trainer, data, time) ipf: Adds one sample at the end [trainer; packed state data; time in s] (file reading)
constexpr int trainer_clear = 911; // (trainer) i: Throws the samples away and keeps the object [trainer] (file reading)
constexpr int trainer_load = 912; // (trainer, file, name, version, header, header_size) ippipi: Loads a .trn file with its header [trainer; path; name and version that must match; header out; header size (0x57c)] (file reading)
constexpr int trainer_info = 913; // (file, name, version, header, header_size) ppipi: Reads only the header of a .trn file, for lists [path; name; version; header out; header size] (file reading)
constexpr int trainer_save = 914; // (trainer, file, name, version, header, header_size) ippipi: Saves a trainer as a .trn file [trainer; path; name; version; header; header size] (file reading)
constexpr int replay_new = 915; // + (out, name, version) ppi: Makes a replay object (10 slots; handle = slot+1) [out handle; name up to 9 characters, checked on load; version number] (replay)
constexpr int replay_add_items = 916; // + (replay, id, type, size, count) iiiii: Declares a data chunk of plain items in a replay [replay; chunk id chosen by the caller; type 0 list or 1 indexed items stored only when changed; bytes per item; most items] (replay)
constexpr int replay_add_packed = 917; // + (replay, id, kinds, limits, fields, count) iippii: Declares a chunk of quantised, bit-packed records (used for the bikes) [replay; chunk id; field kinds; field limits; number of fields; most records] (replay)
constexpr int replay_add_grid = 918; // + (replay, id, w, h, cell, tile_w, tile_h, count) iiiiiiii: Declares a chunk holding a grid image, stored as changed tiles, zlib-compressed [replay; chunk id; cells wide; cells high; bytes per cell; tile width; tile height; number of grids] (replay)
constexpr int replay_allocate = 919; // + (replay, bytes, loading) ii: Reserves the ring buffer the steps are recorded into [replay; bytes; 1 when a file is about to be loaded] (replay)
constexpr int replay_delete = 920; // + (replay) i: Frees a replay object [replay] (replay)
constexpr int replay_write_list = 921; // + (replay, id, count, data) iiip: Sets a list chunk for the step being recorded [replay; chunk id; items; data] (replay)
constexpr int replay_read_list = 922; // + (replay, id, count_out, data_out) iipp: Reads a list chunk at the play position [replay; chunk id; count out; data out] (replay)
constexpr int replay_write_item = 923; // + (replay, id, index, data) iiip: Sets one item of an indexed chunk for the step being recorded [replay; chunk id; item; data] (replay)
constexpr int replay_read_item = 924; // + (replay, id, index, out) iiip: Reads one item at the play position [replay; chunk id; item; data out] (replay)
constexpr int replay_changed_count = 925; // + (replay, id, out) iip: How many items of an indexed chunk changed in the step just played [replay; chunk id; count out] (replay)
constexpr int replay_changed_item = 926; // + (replay, id, n, index_out, data_out) iiipp: Gives the n-th changed item of the step just played [replay; chunk id; n; item index out; data out] (replay)
constexpr int replay_write_grid = 927; // + (replay, id, index, data, dirty) iiipp: Sets a grid (terrain state) for the step being recorded [replay; chunk id; grid; cells; one flag per tile that changed] (replay)
constexpr int replay_read_grid = 928; // + (replay, id, index, data_out, dirty_out) iiipp: Gives the grid and its changed tiles at the play position [replay; chunk id; grid; pointer to cells out; pointer to tile flags out] (replay)
constexpr int replay_write_packed = 929; // + (replay, id, index, flag, data) iiiip: Sets one packed record (one bike) for the step being recorded [replay; chunk id; record; one byte stored with it; data] (replay)
constexpr int replay_read_packed = 930; // + (replay, id, index, present_out, data_out) iiipp: Reads one packed record (one bike) at the play position [replay; chunk id; record; present out; data out] (replay)
constexpr int replay_packed_times = 931; // + (replay, id, index, used_out, times_out) iiipp: When a packed record (one rider) first and last appears [replay; chunk id; record; used out; first and last time in ms out] (replay)
constexpr int replay_marker_add = 932; // + (replay, id_out, kind, a, b, c) ipiiii: Puts a marker on the timeline at the recording position [replay; marker id out; kind (1 session start, 2 lap, 3 straight rhythm heat, 4 contact); three free numbers] (replay)
constexpr int replay_marker_close = 933; // + (replay, id, v0, v1, v2, v3) iiiiii: Ends a marker and stores its results (lap time, splits) [replay; marker id; four values] (replay)
constexpr int replay_marker_get = 934; // + (replay, id, time_out, v0, v1, v2, v3) iippppp: Reads a marker: its time and four values [replay; marker id; time in ms out; four values out] (replay)
constexpr int replay_marker_count = 935; // + (replay, out, kind, a, b, c) ipiiii: Counts the markers that match [replay; count out; kind; three numbers to match] (replay)
constexpr int replay_marker_find = 936; // + (replay, id_out, n, kind, a, b, c) ipiiiii: Finds the n-th marker that matches [replay; marker id out; n; kind; three numbers to match] (replay)
constexpr int replay_range = 937; // + (replay, start_out, end_out) ipp: Start and end time of what is kept [replay; start in ms out; end in ms out] (replay)
constexpr int replay_commit = 938; // + (replay) i: Stores everything written since the last call as one step of 30 ms [replay] (replay)
constexpr int replay_seek = 939; // + (replay, time, 0) iip: Moves the play position to a time; reads then answer for that moment [replay; time in ms; the game always passes 0] (replay)
constexpr int replay_load = 940; // + (out, file, name, version, header, header_size) pppipi: Loads a .rpy file into a new replay object [handle out; path; expected name; expected version; header out; header bytes] (replay)
constexpr int replay_save = 941; // + (replay, file, from, to, header, header_size) ipiipi: Writes a .rpy file, whole or only a part [replay; path; from ms and to ms (-1 = whole); header; header bytes] (replay)
constexpr int replay_info = 942; // + (file, name, version, header, header_size, length_out, date_out) ppipipp: Reads only the header of a .rpy file [path; expected name; expected version; header out; header bytes; length in ms out; date out] (replay)
}
