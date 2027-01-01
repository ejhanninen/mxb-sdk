#include "game.h"
#include "memory.h"

namespace mxb::game {
static constexpr Build builds[] = {{
    .version = "beta21g", .timestamp = 1795803066, .image_size = 0x10fd000,
    .transport = 0x598650, .session_mode = 0xe62948, .dedicated = 0xf39edc,
    .riders = 0xf4ee20, .rider_stride = 0x5b24, .rider_count = 50,
    .dispatcher = 0x566c48, .dispatch_code = 0x120c40, .views = 0x57cc60, .screen = 0x584540, .page_groups = 0x4cf9a8, .page_group = 0xe55ca0,
}};

const Build* detect(uint32_t timestamp, uint32_t image_size) {
    for (const auto& b : builds)
        if (b.timestamp == timestamp && b.image_size == image_size) return &b;
    return nullptr;
}

Online online_state(const uint8_t* image, const Build& b) {
    int transport, mode, dedicated;
    if (!mem::read(image + b.transport, transport) || !mem::read(image + b.session_mode, mode) ||
        !mem::read(image + b.dedicated, dedicated))
        return Online::unknown;
    if (transport == 2 || mode == 2 || mode == 3 || dedicated != 0) return Online::yes;
    // Only the exact local combination counts as offline. Mode 1 and anything
    // unexpected stay unknown, which keeps the lock closed.
    return transport == 1 && mode == 0 ? Online::no : Online::unknown;
}
}
