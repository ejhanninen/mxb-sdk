#include "looks.h"
#include "game.h"
#include "session.h"
#include <algorithm>
#include <iterator>

namespace mxb::looks {
namespace {
bool g_unlocked = false, g_open = false, g_menu = false;

constexpr std::string_view CLOSED_MODULES[] = {"bike", "other vehicles", "track physics", "input mapping", "controllers", "system", "random", "file reading", "ini files", "cfg files", "xml files", "html reports", "profiles and archives",
                                               "network session", "servers and accounts", "plugin loader", "display setup"};
struct Range { uint32_t from, to; };
// The program is laid out part by part. Between these lie the physics (0x165cf0 to 0x1f1000), the controls, the files, the network, and the game's own half, where all of it meets.
constexpr Range FUNCTIONS[] = {{0x128f80, 0x129570}, {0x12baa0, 0x130730}, {0x130e00, 0x1326a0}, {0x1b2bb0, 0x1b3ef0}, {0x1f8ef0, 0x2588e0}, {0x287610, 0x28aca0}}; // particles, replay, rain on glass, sound, menus and scene and drawing, sound
constexpr Range PAGES[] = {{0xec030, 0xecc20}, {0x118840, 0x11acc0}};
constexpr Range FIELDS[] = {{0x57cb70, 0x57cc60}, {0x57cc60, 0x57cc60 + 10 * 0x750}, {0x581700, 0x581700 + 100 * 0x3c}, {0x3df798, 0x3df7a0}, {0x4c9190, 0x4c9200}, {0x4ca268, 0x4ca2b0}}; // light and fog, views, lights, cameras
constexpr uint32_t LOOKS = 0x274, LOOKS_END = 0xa04; // in a rider's slot: the models, for both views
}

void refresh() {
    g_unlocked = session::supported() && session::lock_state() == Lock::offline;
    g_open = g_unlocked || (session::supported() && session::on());
    g_menu = !g_open && session::menu();
}
bool unlocked() { return g_unlocked; }
bool open() { return g_open; }
bool menu() { return g_menu; }

bool module(std::string_view name) { return !name.empty() && std::find(std::begin(CLOSED_MODULES), std::end(CLOSED_MODULES), name) == std::end(CLOSED_MODULES); }
bool function(uint32_t a) { return std::any_of(std::begin(FUNCTIONS), std::end(FUNCTIONS), [&](const Range& r) { return a >= r.from && a < r.to; }); }
bool page(uint32_t a) { return std::any_of(std::begin(PAGES), std::end(PAGES), [&](const Range& r) { return a >= r.from && a < r.to; }); }
bool field(const uint8_t* p, size_t size) {
    const auto* image = session::image();
    if (!p || p < image || p - image > 0x7fffffff || size > 0x10000) return false;
    const auto from = static_cast<uint32_t>(p - image), to = from + static_cast<uint32_t>(size);
    if (std::any_of(std::begin(FIELDS), std::end(FIELDS), [&](const Range& r) { return from >= r.from && to <= r.to; })) return true;
    const auto* b = session::build();
    if (!b || from < b->riders || from >= b->riders + b->rider_count * b->rider_stride) return false;
    const uint32_t in = (from - b->riders) % b->rider_stride;
    return in >= LOOKS && in + size <= LOOKS_END;
}
}
