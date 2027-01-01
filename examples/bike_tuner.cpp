// Bike tuner: a window with sliders for the bike and its physics, and for how long its swingarm is. It opens with the SDK's own window, Ctrl+F8.
// Offline only: online the SDK gives no way in there, and it puts everything back when a session ends.
//
// Every slider is one line in the list below: what it says, from where to where it goes, and which numbers of the game it changes. Add your own there;
// include/mxb/game.h has all there is.
#include <mxb/game.h>
#include <imgui_here.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <span>
#include <unordered_map>

// --- Changing a number of the game -----------------------------------------------------------------------------------------------------------------
// mx::patch writes it and keeps what was there. The game works some of them out anew while you ride, for another setup for example: then that is the
// one to go by from now on.
struct Kept { double stock, now; };
static std::unordered_map<void*, Kept> kept;
static float by = 1; // what the slider says whose turn it is
template <class T> static void scale(T& number) {
    if (by == 1) { mx::unpatch(&number, sizeof number); kept.erase(&number); return; }
    Kept& k = kept.try_emplace(&number, Kept{static_cast<double>(number), static_cast<double>(number)}).first->second;
    if (number != static_cast<T>(k.now)) k.stock = static_cast<double>(number);
    k.now = k.stock * by;
    if (const T to = static_cast<T>(k.now); number != to) mx::patch(&number, to);
}
template <class T, int N> static void scale(T (&list)[N]) { for (T& one : list) scale(one); }
static void grip(int wheel) { for (int c = 0; game::bike_tyre_compound(wheel, c); ++c) for (int s = 0; auto* on = game::bike_tyre_surface(wheel, c, s); ++s) scale(on->grip); } // for each kind of ground

// --- The sliders -------------------------------------------------------------------------------------------------------------------------------------
struct Slider { const char *group, *name; float low, high; void (*change)(game::Bike*); float percent = 100; bool used = false; };
static Slider left[] = {
    {"Engine and clutch", "Power", 10, 500, [](game::Bike*) { for (int m = 0; game::bike_map(m); ++m) for (int p = 0; auto* at = game::bike_map_torque(m, p); ++p) scale(at->torque); }},
    {"Engine and clutch", "Engine braking", 0, 300, [](game::Bike*) { for (int m = 0; game::bike_map(m); ++m) for (int p = 0; auto* at = game::bike_map_braking(m, p); ++p) scale(at->torque); }},
    {"Engine and clutch", "Gearing", 50, 200, [](game::Bike* b) { scale(b->gearbox_final_ratio); }}, // more: faster, with less pull
    {"Engine and clutch", "Clutch power", 10, 500, [](game::Bike*) { scale(game::bike_settings()->Engine_Clutch_MaxTorque); }}, // how much it holds before it slips
    {"Engine and clutch", "Clutch softness", 20, 400, [](game::Bike*) { scale(game::bike_settings()->Engine_Clutch_Mapping); }}, // more: it bites later when you let the lever go
    {"Tyres", "Front grip", 10, 300, [](game::Bike*) { grip(0); }},
    {"Tyres", "Rear grip", 10, 300, [](game::Bike*) { grip(1); }},
    {"Brakes", "Front brake", 0, 300, [](game::Bike*) { scale(game::bike_wheel(0)->brake_max_pressure); }},
    {"Brakes", "Rear brake", 0, 300, [](game::Bike*) { scale(game::bike_wheel(1)->brake_max_pressure); }},
}, right[] = {
    {"Suspension", "Fork spring", 30, 300, [](game::Bike* b) { if (b->fork_kind != 3) scale(b->fork_spring); }},
    {"Suspension", "Fork damping", 0, 300, [](game::Bike* b) { if (b->fork_kind != 3) { scale(b->fork_bump); scale(b->fork_rebound); } }},
    {"Suspension", "Shock spring", 30, 300, [](game::Bike* b) { if (b->shock_kind != 5) scale(b->shock_spring); }},
    {"Suspension", "Shock damping", 0, 300, [](game::Bike* b) { if (b->shock_kind != 5) { scale(b->shock_bump); scale(b->shock_rebound); } }},
    {"Weight and air", "Bike weight", 30, 300, [](game::Bike*) { auto* s = game::bike_settings(); scale(s->Chassis_Mass); scale(s->Chassis_Inertia_0); scale(s->Chassis_Inertia_1); scale(s->Chassis_Inertia_2); }},
    {"Weight and air", "Air drag", 0, 300, [](game::Bike*) { auto* s = game::bike_settings(); scale(s->Aero_Cx); scale(s->Aero_MinCdA); scale(s->Aero_MaxCdA); }}, // a bike has one or the other
    {"World", "Gravity", 10, 200, [](game::Bike*) { for (int w = 0; w < 3; ++w) if (auto* world = game::world_solver(w)) scale(world->gravity[1]); }},
};
static bool no_fall = false;

// --- The swingarm ----------------------------------------------------------------------------------------------------------------------------------
// The bike is seven bodies with joints between them. Where the rear axle sits on the swingarm is a point in the bike's drawing, and the game goes by it
// when it puts the bike down. So that point moves back, and right away the wheel and the hinge that holds it as well.
static float longer = 0, now = 0;    // centimetres: what the slider says, and what it is
static float stock[2][3], along[3];  // the axle as drawn, at the shortest and the longest setting; and which way the swingarm points
static float drawn = 1;              // metres, how long it is without the slider
static int model = 0;                // what you see of it

static void swingarm(game::Bike* b) {
    const auto* looks = game::rider_looks(game::me(), 0);
    model = looks ? looks->swingarm : 0;
    if (now == longer || b->shock_kind == 5) return;
    if (now == 0) {
        memcpy(stock[0], b->swingarm_axle, sizeof stock[0]);
        memcpy(stock[1], b->swingarm_axle_longest, sizeof stock[1]);
        for (int i = 0; i < 3; ++i) along[i] = stock[0][i] + (stock[1][i] - stock[0][i]) * b->swingarm_setting - b->swingarm_pivot[i];
        drawn = std::hypot(along[0], along[1], along[2]);
        for (float& a : along) a /= drawn;
    }
    now = std::fabs(longer - now) <= 1 ? longer : now + (longer > now ? 1.0f : -1.0f); // a centimetre a frame: all at once would throw you off
    float axle[2][3], on_arm[3], place[4];
    for (int i = 0; i < 3; ++i) {
        for (int k = 0; k < 2; ++k) axle[k][i] = stock[k][i] + along[i] * now / 100;
        on_arm[i] = axle[0][i] + (axle[1][i] - axle[0][i]) * b->swingarm_setting - b->swingarm_middle[i]; // seen from the middle of its body
    }
    if (now == 0) { mx::unpatch(b->swingarm_axle, sizeof axle[0]); mx::unpatch(b->swingarm_axle_longest, sizeof axle[1]); }
    else { mx::patch(b->swingarm_axle, axle[0], sizeof axle[0]); mx::patch(b->swingarm_axle_longest, axle[1], sizeof axle[1]); }
    // The physics is the ODE library, https://ode.org/wiki. 3 is the body of the swingarm, 5 the one of the rear wheel
    mx::function<void(void*, float, float, float, float*)>(fn::dBodyGetRelPointPos)(game::bike_body(3), on_arm[0], on_arm[1], on_arm[2], place);
    mx::function<void(void*, float, float, float)>(fn::dBodySetPosition)(game::bike_body(5), place[0], place[1], place[2]);
    mx::function<void(void*, float, float, float)>(fn::dJointSetHingeAnchor)(b->joint_rear_axle, place[0], place[1], place[2]);
}
static void draw_swingarm(MxMessage& m) { // every frame the game tells its engine where each model is. This one gets stretched from its pivot on
    if (m.after || now == 0 || !model || static_cast<int>(m.args[0]) != model) return;
    const auto* b = game::bike();
    const auto* looks = game::rider_looks(game::me(), 0);
    if (!b || !looks) return;
    static float out[16]; // three rows of four: how it is turned, and in the fourth column where it is
    memcpy(out, reinterpret_cast<const void*>(m.args[1]), sizeof out);
    const float much = now / 100 / drawn;
    float from_pivot = 0;
    for (int i = 0; i < 3; ++i) from_pivot += along[i] * (looks->swingarm_offset[i] - b->swingarm_pivot[i]);
    for (float* row : {out, out + 4, out + 8}) {
        const float way = row[0] * along[0] + row[1] * along[1] + row[2] * along[2];
        for (int i = 0; i < 3; ++i) row[i] += much * way * along[i];
        row[3] += much * way * from_pivot;
    }
    m.args[1] = reinterpret_cast<uint64_t>(out);
}

// --- Every frame, and the window -------------------------------------------------------------------------------------------------------------------
static void frame() {
    auto* b = game::bike(); // NULL online and while you are not on a track
    if (!b) {
        if (!kept.empty() || now != 0) { mx::unpatch(); kept.clear(); now = 0; }
        return;
    }
    for (const auto side : {std::span<Slider>(left), std::span<Slider>(right)}) for (Slider& s : side) {
        const bool use = s.percent != 100;
        by = use ? s.percent / 100 : 1;
        if (use || s.used) s.change(b); // once more after it is back at 100, to put it back
        s.used = use;
    }
    swingarm(b);
}
static void column(std::span<Slider> sliders) {
    for (Slider& s : sliders) {
        if (&s == &sliders[0] || strcmp(s.group, (&s - 1)->group)) ImGui::SeparatorText(s.group);
        ImGui::SliderFloat(s.name, &s.percent, s.low, s.high, "%.0f %%");
    }
}
static void window() {
    if (!imgui_here()) return;
    ImGui::PushFont(clear_font(), 18);
    ImGui::SetNextWindowPos({540, 40}, ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Bike tuner", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        if (!game::bike()) ImGui::TextColored({1, 0.7f, 0.25f, 1}, "Works while you ride offline.");
        ImGui::PushItemWidth(ImGui::GetFontSize() * 13);
        if (ImGui::BeginTable("columns", 2, ImGuiTableFlags_SizingFixedFit)) {
            ImGui::TableNextColumn();
            column(left);
            ImGui::TableNextColumn();
            column(right);
            ImGui::SeparatorText("Swingarm");
            ImGui::SliderFloat("Longer", &longer, -15, 150, "%+.0f cm");
            ImGui::EndTable();
        }
        ImGui::PopItemWidth();
        ImGui::Separator();
        ImGui::Checkbox("Never fall off", &no_fall);
        ImGui::SameLine();
        if (ImGui::Button("Everything back to normal")) {
            for (Slider& s : left) s.percent = 100;
            for (Slider& s : right) s.percent = 100;
            longer = 0;
            no_fall = false;
        }
    }
    ImGui::End();
    ImGui::PopFont();
}

MX_MOD("bike-tuner", "Bike tuner", "1.0", "mxb-sdk") {
    mx::on(MX_FRAME, [] { frame(); });
    mx::on(MX_WINDOWS, [] { window(); });
    mx::hook(fn::rider_fall, [](MxCall& c) { if (no_fall) c.handled = 1; }); // the game's own "the rider comes off", which then never runs
    mx::engine_hook(msg::object_set_matrix, [](MxMessage& m) { draw_swingarm(m); });
    return true;
}
