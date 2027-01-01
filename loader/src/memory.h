#pragma once
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

// Low-level access to the running game image. Nothing here knows about bikes.
namespace mxb::mem {
struct Image {
    uint8_t* base = nullptr;
    uint32_t timestamp = 0;
    uint32_t size = 0;
    std::span<uint8_t> text;
};
Image main_image();

// Where bytes like "48 8B 05 ?? ?? ?? ?? 85 C0" are. The first one must be given.
std::vector<size_t> find(std::span<const uint8_t> where, std::string_view pattern);

// Fault-safe copies: return false instead of crashing on a bad address.
bool read(const void* address, void* out, size_t size);
bool write(void* address, const void* data, size_t size);
// The same for an address a mod made up. Slower, and safe even on memory that watches for being touched.
bool read_anywhere(const void* address, void* out, size_t size);
template <class T> bool read(const void* address, T& out) { return read(address, &out, sizeof(T)); }

// Swaps one entry of the game's import table and returns the previous target.
void* hook_import(uint8_t* image, const char* dll, const char* function, void* replacement);
}
