// Speedometer: how fast you are, at the bottom of the screen. The one to start from: it has everything a small mod needs.
// Its settings are in the SDK's window, Ctrl+F8.
#include <mxb/game.h>
#include <imgui_here.h>
#include <cstdio>

static bool shown = true, miles = false;
static float size = 64;

static void text(float right, float y, float height, const char* what) { // white with a dark edge, so that it can be read on sand and in the shade
    auto* draw = ImGui::GetForegroundDrawList();
    ImFont* font = clear_font();
    const float x = right - font->CalcTextSizeA(height, 10000, 0, what).x, edge = height / 24;
    draw->AddText(font, height, {x + edge, y + edge}, IM_COL32(0, 0, 0, 180), what);
    draw->AddText(font, height, {x, y}, IM_COL32_WHITE, what);
}

MX_MOD("speedometer", "Speedometer", "1.0", "mxb-sdk") { // a short name for the SDK, one to read, the version, and who made it
    mx::on(MX_DRAW, [](const MxDraw& screen) { // once a frame, over the finished picture
        const auto* bike = game::rider_pose(); // your own. Everything in game.h is NULL while there is nothing
        if (!shown || !bike || !bike->valid || !imgui_here()) return;
        char number[16];
        snprintf(number, sizeof number, "%.0f", bike->speed * (miles ? 2.23694f : 3.6f)); // the game counts in metres a second
        const float right = screen.width / 2 + size, y = screen.height - size * 1.6f;
        text(right, y, size, number);
        text(right + size * 0.8f, y + size * 0.55f, size * 0.35f, miles ? "mph" : "km/h");
    });
    mx::on(MX_MENU, [] { // your part of the SDK's window
        if (!imgui_here()) return;
        ImGui::Checkbox("Show it", &shown);
        ImGui::SameLine(); ImGui::Checkbox("Miles", &miles);
        ImGui::SliderFloat("Size", &size, 24, 160, "%.0f");
    });
    return true; // false: not today
}
