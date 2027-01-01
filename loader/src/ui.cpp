#include "ui.h"
#include "cost.h"
#include "files.h"
#include "gl.h"
#include "lock.h"
#include "log.h"
#include "memory.h"
#include "mods.h"
#include "paths.h"
#include "session.h"
#include "state.h"
#include "render.h"
#include <windows.h>
#include <algorithm>
#include <cfloat>
#include <string>
#include <utility>
#include <vector>
#include "imgui.h"
#include "imgui_internal.h"
#include "imgui_impl_opengl2.h"
#include "imgui_impl_win32.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

namespace mxb::ui {
namespace {
using SwapFn = BOOL(WINAPI*)(HDC);
SwapFn g_swap = nullptr;
HWND g_window = nullptr;
WNDPROC g_wndproc = nullptr;
HGLRC g_context = nullptr;
bool g_open = false, g_key_was_down = false;
int g_key = VK_F8, g_screen = -1;
std::string g_ini;
ImGuiErrorRecoveryState g_state; // a mod that crashes, or forgets to end what it began, can leave things open: they are closed after its turn

// Tells mods about a key or the mouse. True: the game shall not get it.
bool tell(UINT msg, WPARAM wp, LPARAM lp, HWND w) {
    if (!mods::wants(MX_INPUT)) return false;
    int swallow = 0;
    MxInput i{-1, static_cast<int>(wp), 0, static_cast<float>(static_cast<short>(LOWORD(lp))), static_cast<float>(static_cast<short>(HIWORD(lp))), 0, &swallow};
    const auto button = [&](int kind, int key) { i.kind = kind; i.key = key; };
    switch (msg) {
    case WM_KEYDOWN: case WM_SYSKEYDOWN: i.kind = MX_KEY_DOWN; i.again = lp >> 30 & 1; break;
    case WM_KEYUP: case WM_SYSKEYUP: i.kind = MX_KEY_UP; break;
    case WM_CHAR: i.kind = MX_LETTER; i.again = lp >> 30 & 1; break;
    case WM_MOUSEMOVE: button(MX_MOUSE_MOVE, 0); break;
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: button(MX_MOUSE_DOWN, 1); break;
    case WM_LBUTTONUP: button(MX_MOUSE_UP, 1); break;
    case WM_RBUTTONDOWN: case WM_RBUTTONDBLCLK: button(MX_MOUSE_DOWN, 2); break;
    case WM_RBUTTONUP: button(MX_MOUSE_UP, 2); break;
    case WM_MBUTTONDOWN: case WM_MBUTTONDBLCLK: button(MX_MOUSE_DOWN, 3); break;
    case WM_MBUTTONUP: button(MX_MOUSE_UP, 3); break;
    case WM_XBUTTONDOWN: case WM_XBUTTONDBLCLK: button(MX_MOUSE_DOWN, 3 + HIWORD(wp)); break;
    case WM_XBUTTONUP: button(MX_MOUSE_UP, 3 + HIWORD(wp)); break;
    case WM_MOUSEWHEEL: button(MX_MOUSE_WHEEL, 0); i.wheel = static_cast<float>(static_cast<short>(HIWORD(wp))) / WHEEL_DELTA; break;
    default: return false;
    }
    if (i.kind <= MX_LETTER || i.kind == MX_MOUSE_WHEEL) { // these have no place of their own, or count from the corner of the desktop
        POINT p;
        GetCursorPos(&p);
        ScreenToClient(w, &p);
        i.x = static_cast<float>(p.x);
        i.y = static_cast<float>(p.y);
    }
    mods::emit(MX_INPUT, &i, sizeof i);
    return swallow != 0;
}

LRESULT CALLBACK window_proc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    if (g_open) {
        ImGui_ImplWin32_WndProcHandler(w, msg, wp, lp);
        const bool mouse = msg >= WM_MOUSEFIRST && msg <= WM_MOUSELAST;
        const bool keys = msg == WM_KEYDOWN || msg == WM_CHAR || msg == WM_SYSKEYDOWN; // let key-up through, or keys stick
        const auto& io = ImGui::GetIO();
        if (!(mouse ? io.WantCaptureMouse : io.WantTextInput) && tell(msg, wp, lp, w)) return 0;
        if (mouse || keys) return 0; // the menu is in front: do not click the game behind it
    } else if (tell(msg, wp, lp, w)) return 0;
    return IsWindowUnicode(w) ? CallWindowProcW(g_wndproc, w, msg, wp, lp) : CallWindowProcA(g_wndproc, w, msg, wp, lp);
}

void start(HDC dc) {
    g_window = WindowFromDC(dc);
    g_context = wglGetCurrentContext();

    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    g_ini = (paths::root() / L"config" / L"menu.ini").string();
    io.IniFilename = g_ini.c_str();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NoMouseCursorChange;
    io.ConfigWindowsMoveFromTitleBarOnly = true; // a drag that misses a slider moves nothing
    io.ConfigErrorRecoveryEnableAssert = io.ConfigErrorRecoveryEnableTooltip = io.ConfigErrorRecoveryEnableDebugLog = false; // see g_state
    ImGui::StyleColorsDark();
    auto& style = ImGui::GetStyle();
    style.WindowRounding = 6;
    style.FrameRounding = 4;
    RECT r;
    GetClientRect(g_window, &r);
    const float scale = (std::max)(1.0f, static_cast<float>(r.bottom) / 1080.0f);
    style.ScaleAllSizes(scale);
    style.FontScaleMain = scale;

    ImGui_ImplWin32_InitForOpenGL(g_window);
    ImGui_ImplOpenGL2_Init();
    const auto set = IsWindowUnicode(g_window) ? SetWindowLongPtrW : SetWindowLongPtrA;
    g_wndproc = reinterpret_cast<WNDPROC>(set(g_window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(window_proc)));
    LOG_INFO("menu ready");
}

void stop() {
    if (!g_window) return;
    const auto get = IsWindowUnicode(g_window) ? GetWindowLongPtrW : GetWindowLongPtrA;
    const auto set = IsWindowUnicode(g_window) ? SetWindowLongPtrW : SetWindowLongPtrA;
    if (IsWindow(g_window) && get(g_window, GWLP_WNDPROC) == reinterpret_cast<LONG_PTR>(window_proc))
        set(g_window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(g_wndproc));
    ImGui_ImplOpenGL2_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    g_window = nullptr;
}

void menu() {
    ImGui::SetNextWindowSizeConstraints({0, 0}, {FLT_MAX, ImGui::GetIO().DisplaySize.y - 80});
    static float width = 0;
    if (width <= 0) width = 460 * ImGui::GetStyle().FontScaleMain;
    ImGui::SetNextWindowSize({width, 0}); // always as high as its content
    ImGui::SetNextWindowPos({40, 40}, ImGuiCond_FirstUseEver);
    if (ImGui::Begin("MXB SDK " MXBSDK_VERSION, &g_open)) {
        width = ImGui::GetWindowWidth(); // the player may drag it wider
        const Lock state = session::lock_state();
        const ImVec4 colour = state == Lock::offline ? ImVec4(0.4f, 0.9f, 0.5f, 1) : state == Lock::online ? ImVec4(1, 0.45f, 0.4f, 1) : ImVec4(1, 0.8f, 0.4f, 1);
        ImGui::TextColored(colour, "%s", session::supported() ? lock::describe(state) : "This game version is not supported yet: gameplay mods are off");
        mods::emit_ui();
        if (ImGui::CollapsingHeader("Mods and log")) {
            for (const auto& m : mods::list()) {
                ImGui::BulletText("%s %s", m.name.c_str(), m.version.c_str());
                if (m.ms >= 0.01f) { ImGui::SameLine(); ImGui::TextDisabled("%.2f ms a frame, at most %.1f", m.ms, m.worst); }
                if (!m.loaded) ImGui::TextColored({1, 0.45f, 0.4f, 1}, "%s", m.error.c_str());
            }
            ImGui::BeginChild("log", {0, 160 * ImGui::GetStyle().FontScaleMain}, ImGuiChildFlags_Borders, ImGuiWindowFlags_HorizontalScrollbar);
            for (const auto& line : log::recent()) ImGui::TextUnformatted(line.c_str());
            if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY()) ImGui::SetScrollHereY(1);
            ImGui::EndChild();
        }
    }
    ImGui::End();
}

void warning() { // numbers of the bike that a mod changed while the game read its files stay until the session ends
    ImGui::SetNextWindowPos({ImGui::GetIO().DisplaySize.x * 0.5f, 6}, 0, {0.5f, 0});
    ImGui::SetNextWindowBgAlpha(0.45f);
    ImGui::Begin("##warning", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing);
    ImGui::TextColored({1, 0.35f, 0.3f, 1}, "Changed settings are still loaded: leave this session");
    ImGui::End();
}

void render() {
    const gl::Guard guard(true);
    ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());
}

void frame(HDC dc) {
    if (!g_window) start(dc);
    if (WindowFromDC(dc) != g_window) return;
    if (wglGetCurrentContext() != g_context) { // e.g. a resolution change made a new context
        ImGui_ImplOpenGL2_Shutdown();
        ImGui_ImplOpenGL2_Init();
        g_context = wglGetCurrentContext();
    }
    RECT area;
    if (GetClientRect(g_window, &area)) render::set_window(static_cast<float>(area.right), static_cast<float>(area.bottom));
    mods::tick();
    state::sync(); // also while paused, so the lock never depends on telemetry
    mods::emit(MX_FRAME);

    const bool alone = g_key != VK_F8 || GetAsyncKeyState(VK_CONTROL) & 0x8000; // plain F8 is for mods, this window is for people who make them
    const bool down = GetForegroundWindow() == g_window && alone && (GetAsyncKeyState(g_key) & 0x8000);
    if (down && !g_key_was_down) g_open = !g_open;
    g_key_was_down = down;
    const bool warn = files::physics_changed() && session::lock_state() != Lock::offline, drawing = mods::wants(MX_DRAW);
    const int screen = std::exchange(g_screen, -1);
    if (!g_open && !warn && !drawing) return;

    ImGui::GetIO().MouseDrawCursor = g_open;
    ImGui_ImplOpenGL2_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
    if (drawing) {
        const ImVec2 size = ImGui::GetIO().DisplaySize;
        const MxDraw info{screen, size.x, size.y};
        ImGui::ErrorRecoveryStoreState(&g_state);
        mods::emit(MX_DRAW, &info, sizeof info);
        ImGui::ErrorRecoveryTryToRecoverState(&g_state);
    }
    if (warn) warning();
    if (g_open) { menu(); mods::emit_windows(); }
    ImGui::Render();
    render();
}

BOOL WINAPI on_swap(HDC dc) {
    if (wglGetCurrentContext()) {
        { const cost::Running running(&cost::sdk()); frame(dc); }
        mods::frame_over();
    }
    return g_swap(dc);
}
}

bool install() {
    const auto ini = paths::root() / L"config" / L"sdk.ini";
    g_key = GetPrivateProfileIntW(L"sdk", L"menu_key", VK_F8, ini.c_str());
    g_open = GetPrivateProfileIntW(L"sdk", L"open_menu", 0, ini.c_str()) != 0;
    g_swap = reinterpret_cast<SwapFn>(mem::hook_import(mem::main_image().base, "GDI32.dll", "SwapBuffers", reinterpret_cast<void*>(on_swap)));
    if (!g_swap) LOG_ERROR("could not hook the frame swap: no menu");
    return g_swap != nullptr;
}

void uninstall() {
    if (g_swap) mem::hook_import(mem::main_image().base, "GDI32.dll", "SwapBuffers", reinterpret_cast<void*>(g_swap));
    g_swap = nullptr;
    stop();
}

MxResult raw(MxImgui* out) {
    if (!out || out->size < sizeof(MxImgui)) return MX_BAD_ARGUMENT;
    if (!ImGui::GetCurrentContext() || !ImGui::GetCurrentContext()->WithinFrameScope) return MX_NOT_READY;
    ImGuiMemAllocFunc allocate;
    ImGuiMemFreeFunc release;
    void* user;
    ImGui::GetAllocatorFunctions(&allocate, &release, &user);
    *out = {sizeof(MxImgui), IMGUI_VERSION, ImGui::GetCurrentContext(), user, allocate, release};
    return MX_OK;
}

void on_screen(int state) { g_screen = state; }

bool begin_section(const char* title, const char* id) {
    ImGui::ErrorRecoveryStoreState(&g_state);
    ImGui::PushID(id);
    return ImGui::CollapsingHeader(title, mods::list().size() > 4 ? 0 : ImGuiTreeNodeFlags_DefaultOpen); // a long list starts closed
}
void end_section() { ImGui::ErrorRecoveryTryToRecoverState(&g_state); }
void begin_windows(const char* id) { ImGui::ErrorRecoveryStoreState(&g_state); ImGui::PushID(id); }
void end_windows() { ImGui::ErrorRecoveryTryToRecoverState(&g_state); }
}
