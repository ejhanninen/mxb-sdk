#include "memory.h"
#include <windows.h>
#include <cstring>
#include <vector>

namespace mxb::mem {
Image main_image() {
    Image out;
    out.base = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(out.base + reinterpret_cast<IMAGE_DOS_HEADER*>(out.base)->e_lfanew);
    out.timestamp = nt->FileHeader.TimeDateStamp;
    out.size = nt->OptionalHeader.SizeOfImage;
    auto* section = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++section)
        if (!strncmp(reinterpret_cast<char*>(section->Name), ".text", 8))
            out.text = {out.base + section->VirtualAddress, section->Misc.VirtualSize};
    return out;
}

// "48 8B 05 ?? ?? ?? ?? 85 C0": -1 where any byte will do. Empty if it makes no sense.
static std::vector<int> parse(std::string_view pattern) {
    std::vector<int> out;
    const auto digit = [](char c) { return c >= '0' && c <= '9' ? c - '0' : (c | 32) >= 'a' && (c | 32) <= 'f' ? (c | 32) - 'a' + 10 : -1; };
    for (size_t i = 0; i < pattern.size();) {
        if (pattern[i] == ' ') { ++i; continue; }
        if (pattern[i] == '?') {
            out.push_back(-1);
            i += i + 1 < pattern.size() && pattern[i + 1] == '?' ? 2 : 1;
            continue;
        }
        if (i + 1 >= pattern.size() || digit(pattern[i]) < 0 || digit(pattern[i + 1]) < 0) return {};
        out.push_back(digit(pattern[i]) << 4 | digit(pattern[i + 1]));
        i += 2;
    }
    return out;
}
std::vector<size_t> find(std::span<const uint8_t> where, std::string_view pattern) {
    std::vector<size_t> found;
    const auto bytes = parse(pattern);
    if (bytes.empty() || bytes[0] < 0 || where.size() < bytes.size()) return found;
    const uint8_t *p = where.data(), *const last = where.data() + where.size() - bytes.size();
    while (p <= last && (p = static_cast<const uint8_t*>(memchr(p, bytes[0], static_cast<size_t>(last - p) + 1))) != nullptr) {
        size_t i = 1;
        while (i < bytes.size() && (bytes[i] < 0 || bytes[i] == p[i])) ++i;
        if (i == bytes.size()) found.push_back(static_cast<size_t>(p - where.data()));
        ++p;
    }
    return found;
}

// Mods cause thousands of these per frame, so they are plain copies that survive a bad address. Asking
// Windows to do the copy costs a hundred times as much. No C++ objects here: SEH and destructors do not mix.
static bool copy(void* to, const void* from, size_t size) {
    __try { memcpy(to, from, size); return true; }
    __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION || GetExceptionCode() == EXCEPTION_IN_PAGE_ERROR || GetExceptionCode() == EXCEPTION_GUARD_PAGE
                  ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) { return false; }
}
bool read(const void* address, void* out, size_t size) { return address && copy(out, address, size); }

bool read_anywhere(const void* address, void* out, size_t size) {
    SIZE_T done = 0;
    return address && ReadProcessMemory(GetCurrentProcess(), address, out, size, &done) && done == size;
}

static bool in_the_game(const void* address) { // its program file in memory: code lives there too
    static const Image game = main_image();
    const auto* p = static_cast<const uint8_t*>(address);
    return p >= game.base && p < game.base + game.size;
}
bool write(void* address, const void* data, size_t size) {
    if (!address) return false;
    if (!in_the_game(address)) return copy(address, data, size); // read-only pages refuse by themselves
    // Data only: this refuses to touch code or read-only pages, even where the game may write itself.
    MEMORY_BASIC_INFORMATION info;
    if (!VirtualQuery(address, &info, sizeof info) || info.State != MEM_COMMIT) return false;
    if (!(info.Protect & (PAGE_READWRITE | PAGE_WRITECOPY))) return false;
    if (static_cast<uint8_t*>(address) + size > static_cast<uint8_t*>(info.BaseAddress) + info.RegionSize) return false;
    return copy(address, data, size);
}

void* hook_import(uint8_t* image, const char* dll, const char* function, void* replacement) {
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(image + reinterpret_cast<IMAGE_DOS_HEADER*>(image)->e_lfanew);
    const auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dir.VirtualAddress) return nullptr;
    for (auto* d = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(image + dir.VirtualAddress); d->Name; ++d) {
        if (_stricmp(reinterpret_cast<char*>(image + d->Name), dll) || !d->OriginalFirstThunk) continue;
        auto* name = reinterpret_cast<IMAGE_THUNK_DATA64*>(image + d->OriginalFirstThunk);
        auto* slot = reinterpret_cast<IMAGE_THUNK_DATA64*>(image + d->FirstThunk);
        for (; name->u1.AddressOfData; ++name, ++slot) {
            if (IMAGE_SNAP_BY_ORDINAL64(name->u1.Ordinal)) continue;
            auto* import = reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(image + name->u1.AddressOfData);
            if (strcmp(import->Name, function)) continue;
            DWORD old;
            if (!VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &old)) return nullptr;
            void* previous = InterlockedExchangePointer(reinterpret_cast<void**>(&slot->u1.Function), replacement);
            VirtualProtect(slot, sizeof(void*), old, &old);
            return previous;
        }
    }
    return nullptr;
}
}
