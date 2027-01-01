#include "cost.h"
#include <windows.h>
#include <algorithm>
#include <utility>

namespace mxb::cost {
namespace {
Meter g_sdk;
Meter* g_now = nullptr;
LONGLONG g_since = 0;

Meter* change(Meter* to) {
    static const double tick = [] { LARGE_INTEGER f; QueryPerformanceFrequency(&f); return 1.0 / static_cast<double>(f.QuadPart); }();
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    if (g_now) g_now->running += static_cast<double>(now.QuadPart - g_since) * tick;
    g_since = now.QuadPart;
    return std::exchange(g_now, to);
}
}
Running::Running(Meter* m) : before_(change(m)) {}
Running::~Running() { change(before_); }
Meter& sdk() { return g_sdk; }
void frame_over(Meter& m, bool second_over) {
    const float ms = static_cast<float>(std::exchange(m.running, 0.0) * 1000);
    m.ms += (ms - m.ms) * 0.05f;
    m.peak = (std::max)(m.peak, ms);
    if (second_over) m.worst = std::exchange(m.peak, 0.0f);
}
}
