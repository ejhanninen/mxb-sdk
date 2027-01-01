// The threads of the game, for MinHook, which stops them while it changes code. Windows' own list (Toolhelp) has every thread of the whole
// computer and takes about 50 ms to make: a hitch for every hook. This one asks for ours only. CMakeLists.txt gives MinHook these names.
#include <windows.h>
#include <tlhelp32.h>
#include <vector>

static std::vector<DWORD> g_threads; // MinHook holds its lock from open to close
static size_t g_next = 0;

extern "C" HANDLE WINAPI mxb_threads_open(DWORD flags, DWORD process) {
    using NextThread = LONG(NTAPI*)(HANDLE process, HANDLE after, ACCESS_MASK, ULONG attributes, ULONG flags, HANDLE* next);
    static const auto next = reinterpret_cast<NextThread>(GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtGetNextThread"));
    g_threads.clear();
    g_next = 0;
    HANDLE thread = nullptr, found = nullptr;
    if (next) while (next(GetCurrentProcess(), thread, THREAD_QUERY_LIMITED_INFORMATION, 0, 0, &found) >= 0) {
        if (thread) CloseHandle(thread);
        thread = found;
        g_threads.push_back(GetThreadId(thread));
    }
    if (thread) CloseHandle(thread);
    if (g_threads.empty()) { // the slow way
        const HANDLE all = CreateToolhelp32Snapshot(flags, process);
        THREADENTRY32 t{sizeof t};
        if (all != INVALID_HANDLE_VALUE) {
            for (BOOL more = Thread32First(all, &t); more; more = Thread32Next(all, &t)) if (t.th32OwnerProcessID == GetCurrentProcessId()) g_threads.push_back(t.th32ThreadID);
            CloseHandle(all);
        }
    }
    const HANDLE h = g_threads.empty() ? nullptr : CreateEventW(nullptr, FALSE, FALSE, nullptr); // only something to close
    return h ? h : INVALID_HANDLE_VALUE;
}
extern "C" BOOL WINAPI mxb_threads_next(HANDLE, THREADENTRY32* t) {
    if (g_next >= g_threads.size()) { SetLastError(ERROR_NO_MORE_FILES); return FALSE; }
    t->th32OwnerProcessID = GetCurrentProcessId();
    t->th32ThreadID = g_threads[g_next++];
    return TRUE;
}
extern "C" BOOL WINAPI mxb_threads_first(HANDLE h, THREADENTRY32* t) { g_next = 0; return mxb_threads_next(h, t); }
