#pragma once
#include <cstdint>

// What the SDK itself knows about the inside of a game build. Everything else is in map/, for mods.
// See docs/game-internals.md for how each address was found and checked.
namespace mxb::game {
struct Build {
    const char* version;
    uint32_t timestamp, image_size; // PE header; must both match exactly

    // Is it online?
    uint32_t transport;    // int: 0 none, 1 in-process loopback, 2 UDP to a server
    uint32_t session_mode; // int: 0 local time trial, 2 online race, 3 online testing
    uint32_t dedicated;    // int: non-zero when running as a server

    uint32_t riders, rider_stride, rider_count; // of the riders in the event
    uint32_t dispatcher, dispatch_code; // pointer to the engine's message function, and its stock value
    uint32_t views, screen;             // View[10]; pointer to pointer to Screen
    uint32_t page_groups, page_group;   // int: how many groups of pages are open; the first of them begins with its number, 1 = the menus
};

// The 3D side. Matrices are row major, with the position in the last column.
namespace view {
inline constexpr uint32_t stride = 0x750, count = 10;
inline constexpr uint32_t used = 0x0, id = 0x4, special = 0x8;  // int; special is not shown on screen
inline constexpr uint32_t width = 0x14, height = 0x18, left = 0x1c, bottom = 0x24; // float: part of the window, from 0 to 1
inline constexpr uint32_t camera = 0x30;                        // pointer
inline constexpr uint32_t camera_fov = 0x4, camera_matrix = 0x60; // float; float[16]
inline constexpr uint32_t screen_aspect = 0x20;                 // float
inline constexpr uint32_t screen_width = 0x18, screen_height = 0x1c; // int, pixels
inline constexpr uint32_t near_z = 0x68, far_z = 0x70;          // float
}

inline constexpr int render_message = 66; // the one that draws a frame

const Build* detect(uint32_t timestamp, uint32_t image_size); // nullptr for an unknown build

enum class Online { no, yes, unknown };
Online online_state(const uint8_t* image, const Build&);
}
