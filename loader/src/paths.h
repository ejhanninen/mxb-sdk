#pragma once
#include <filesystem>

namespace mxb::paths {
// plugins\mxbsdk\ next to the loader. Everything the SDK writes stays in here.
const std::filesystem::path& root();
void init(void* loader_module);
}
