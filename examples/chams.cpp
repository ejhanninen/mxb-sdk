// Chams: your own rider in a colour of your choice, and in another one wherever something is in front of you: a hill, another rider, your bike.
// The bike stays as it is. Only you see it, so it works online too. The settings are in the SDK's window, Ctrl+F8.
//
// How it goes: 1. a small shader has the materials, 2. each piece of your rider is drawn once more into a picture of its own, and when the scene is
// finished, that picture is laid over it where you are hidden, 3. two hooks start all this for your rider and for nobody else.
#include <mxb/game.h>
#include <gl.h>
#include <imgui_here.h>
#include <settings.h>
#include <algorithm>
#include <cstdint>
#include <unordered_map>
#include <vector>

enum { VISIBLE, OCCLUDED };
struct Look { const char* name; const wchar_t* saved; bool on; int material; float colour[3]; };
static Look looks[] = {{"Visible", L"visible", true, 1, {0.1f, 0.9f, 0.35f}}, {"Occluded", L"occluded", true, 0, {1, 0.2f, 0.25f}}};

// --- 1. The materials --------------------------------------------------------------------------------------------------------------------------------
// To make your own, give it a name here and one more "else if" in the shader.
static const char* const MATERIALS[] = {"Flat", "Shaded", "Glow", "Metal", "Glass"};
static const char* const VERTEX = R"(#version 110
varying vec3 normal, eye;
void main() {
    vec4 place = gl_ModelViewMatrix * gl_Vertex;
    normal = gl_NormalMatrix * gl_Normal; eye = -place.xyz;
    gl_TexCoord[0] = gl_TextureMatrix[0] * gl_MultiTexCoord0;
    gl_Position = gl_ProjectionMatrix * place;
}
)", *const FRAGMENT = R"(#version 110
varying vec3 normal, eye;
uniform int material;
uniform vec3 colour;
uniform float holes, turn;
uniform sampler2D games; // the game's own picture, only for where it has holes
void main() {
    if (holes > 0.5 && texture2D(games, gl_TexCoord[0].xy).a < 0.5) discard;
    vec3 n = normalize(normal), e = normalize(eye), light = normalize(vec3(0.35, 0.8, 0.5)), bounce = reflect(-e, n), all = colour;
    float edge = 1.0 - clamp(dot(n, e), 0.0, 1.0); // 0 where you look straight at it, 1 at its edges
    if (material == 1) all = colour * (0.35 + 0.65 * max(dot(n, light), 0.0)) + vec3(0.2) * pow(max(dot(bounce, light), 0.0), 20.0);
    else if (material == 2) all = colour * (0.08 + 1.5 * pow(edge, 1.6)) + vec3(0.5) * pow(edge, 6.0);
    else if (material == 3) { // a sky, a horizon and a floor that are not there
        float sky = mix(0.5, 0.12, smoothstep(-0.7, -0.03, bounce.y)) + smoothstep(-0.02, 0.3, bounce.y) - 0.35 * smoothstep(0.35, 1.0, bounce.y);
        all = colour * sky + vec3(0.8) * pow(max(dot(bounce, light), 0.0), 40.0);
    } else if (material == 4) { // leaves out dots, others in every picture, so that the eye makes it even
        vec2 d = mod(floor(gl_FragCoord.xy), 4.0), a = mod(d, 2.0), b = floor(d / 2.0);
        if (0.25 + 0.75 * edge * edge < fract((4.0 * mod(2.0 * a.x + 3.0 * a.y, 4.0) + mod(2.0 * b.x + 3.0 * b.y, 4.0) + 0.5) / 16.0 + turn)) discard;
        all = colour * (0.6 + 0.8 * edge);
    }
    gl_FragColor = vec4(all, 1.0);
}
)";
static GLuint shader = 0;
static GLint at_material, at_colour, at_holes, at_turn;
static float turn = 0; // moves on with every picture

static void put_on(const Look& look, bool holes) {
    gl::UseProgram(shader);
    gl::Uniform1i(at_material, look.material);
    gl::Uniform3f(at_colour, look.colour[0], look.colour[1], look.colour[2]);
    gl::Uniform1f(at_holes, holes ? 1.0f : 0.0f);
    gl::Uniform1f(at_turn, turn);
}

// --- 2. Where you are hidden -------------------------------------------------------------------------------------------------------------------------
constexpr GLenum FRAMEBUFFER = 0x8D40, UNIT = 0x84C0, DEPTH24 = 0x81A6;
static const char* const WHOLE = "#version 110\nvarying vec2 at;\nvoid main() { at = gl_Vertex.xy * 0.5 + 0.5; gl_Position = vec4(gl_Vertex.xy, 0.0, 1.0); }";
static const char* const LAY = R"(#version 110
varying vec2 at;
uniform sampler2D mine, mine_far, scene_far;
uniform vec2 lens;
float metres(float depth) { return lens.y / (depth * 2.0 - 1.0 + lens.x); }
void main() {
    float me = texture2D(mine_far, at).r;
    if (me >= 1.0 || metres(texture2D(scene_far, at).r) > metres(me) * 0.996 - 0.05) discard; // not there, or nothing in front of it
    gl_FragColor = texture2D(mine, at);
}
)";
static GLuint lay = 0, canvas = 0, mine = 0, mine_far = 0, scene_far = 0; // my picture, how far away everything in it is, and the same of the scene
static GLint at_lens;
static int width = 0, height = 0;
static bool complete = false, usable = false, any = false; // my picture can be drawn on; and now as well; and there is something in it
static const void *view = nullptr, *newest = nullptr;
static std::vector<const void*> drawn; // the pieces that are in the picture
static GLint games_canvas = 0;         // what the game draws on

static void empty_picture(GLuint& t, GLint kind, GLenum from, GLenum type) {
    if (!t) glGenTextures(1, &t);
    glBindTexture(GL_TEXTURE_2D, t);
    for (const GLenum what : {GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER}) glTexParameteri(GL_TEXTURE_2D, what, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, kind, width, height, 0, from, type, nullptr);
}
static void new_view(const void* from) { // the mirrors are drawn before the big picture, so the last one counts: begin anew every time
    view = from;
    drawn.clear();
    const auto* picture = game::picture();
    usable = picture && picture->width >= 16 && picture->height >= 16; // not while the window is minimised
    if (!usable) return;
    static std::unordered_map<const void*, std::pair<GLint, ULONGLONG>> known; // asking the driver makes it finish everything first: only once a second
    if (known.size() > 16) known.clear();
    auto& [target, until] = known[from];
    if (GetTickCount64() >= until || picture->width != width) { glGetIntegerv(0x8CA6, &target); until = GetTickCount64() + 1000; }
    games_canvas = target;
    glPushAttrib(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_SCISSOR_BIT | GL_TEXTURE_BIT);
    if (picture->width != width || picture->height != height) {
        width = picture->width; height = picture->height;
        empty_picture(mine, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE);
        empty_picture(mine_far, DEPTH24, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT);
        empty_picture(scene_far, DEPTH24, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT);
        if (!canvas) gl::GenFramebuffers(1, &canvas);
        gl::BindFramebuffer(FRAMEBUFFER, canvas);
        gl::FramebufferTexture2D(FRAMEBUFFER, 0x8CE0, GL_TEXTURE_2D, mine, 0);
        gl::FramebufferTexture2D(FRAMEBUFFER, 0x8D00, GL_TEXTURE_2D, mine_far, 0);
        complete = gl::CheckFramebufferStatus(FRAMEBUFFER) == 0x8CD5;
        if (!complete) mx::log("the graphics driver has no room for the occluded chams");
    }
    gl::BindFramebuffer(FRAMEBUFFER, canvas);
    glDisable(GL_SCISSOR_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthMask(GL_TRUE);
    glClearDepth(1);
    glClear(GL_DEPTH_BUFFER_BIT);
    gl::BindFramebuffer(FRAMEBUFFER, games_canvas);
    glPopAttrib();
    usable = complete;
}
static bool first_time(const void* piece, const void* from) {
    if (piece == newest) return false; // the same one again, for another layer
    newest = piece;
    if (from != view || std::find(drawn.begin(), drawn.end(), piece) != drawn.end()) new_view(from);
    drawn.push_back(piece);
    return usable;
}
static void draw_again(MxCall& c, const game::GlState* state) { // right after the game: everything is still set up for it
    const auto draw = mx::function<void(const void*, int, int, int, int)>(fn::mesh_draw);
    if (!draw || state->depth_test_off) return;
    gl::BindFramebuffer(FRAMEBUFFER, canvas);
    put_on(looks[OCCLUDED], state->alpha_test);
    if (state->blend) glDisable(GL_BLEND);
    if (state->depth_write_off) glDepthMask(GL_TRUE);
    draw(mx::arg<const void*>(c, 0), mx::arg<int>(c, 1), mx::arg<int>(c, 2), mx::arg<int>(c, 3), mx::arg<int>(c, 4));
    if (state->blend) glEnable(GL_BLEND);
    if (state->depth_write_off) glDepthMask(GL_FALSE);
    gl::BindFramebuffer(FRAMEBUFFER, games_canvas);
    any = true;
}
static void lay_over(const MxRender& r) { // the scene is finished. The SDK puts all of OpenGL back after this
    if (!any || !usable) return;
    for (const auto& [unit, picture] : {std::pair{2, scene_far}, {1, mine_far}, {0, mine}}) {
        gl::ActiveTexture(UNIT + unit);
        glBindTexture(GL_TEXTURE_2D, picture);
        if (unit == 2) glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, r.viewport[0], r.viewport[1], (std::min)(width, r.viewport[2]), (std::min)(height, r.viewport[3]));
    }
    for (const GLenum off : {GL_DEPTH_TEST, GL_CULL_FACE, GL_ALPHA_TEST, GL_STENCIL_TEST, GL_SCISSOR_TEST, GL_BLEND, GL_FOG}) glDisable(off);
    glDepthMask(GL_FALSE);
    gl::UseProgram(lay);
    gl::Uniform2f(at_lens, r.projection[10], r.projection[14]);
    glBegin(GL_TRIANGLES); glVertex2f(-1, -1); glVertex2f(3, -1); glVertex2f(-1, 3); glEnd();
}

// --- 3. On your rider, and on nobody else -----------------------------------------------------------------------------------------------------------
// All drawing of the game goes through two functions: one for a piece of a model, and inside it one for each of its layers. A filter says which calls a
// hook wants. The others, thousands a frame, go straight on and cost nothing.
static uint64_t models[12];
static MxFilter pieces{0, 0, 0, models}; // the first argument points to a piece, and a piece begins with its model
static MxFilter layers{0};               // all of them while one of my pieces is drawn, else none
static int layer = 0;
static bool again = false;               // this piece goes into the picture for what is hidden
static GLuint before = 0;

static bool prepare() { // the first time there is a picture to draw
    char why[500] = "your graphics driver cannot do it";
    if (gl::load()) shader = gl::program(VERTEX, FRAGMENT, why, sizeof why);
    if (shader) lay = gl::program(WHOLE, LAY, why, sizeof why);
    if (!lay) { mx::log("no chams: %s", why); return false; }
    at_material = gl::GetUniformLocation(shader, "material"); at_colour = gl::GetUniformLocation(shader, "colour"); at_holes = gl::GetUniformLocation(shader, "holes");
    at_turn = gl::GetUniformLocation(shader, "turn"); at_lens = gl::GetUniformLocation(lay, "lens");
    GLint now = 0;
    glGetIntegerv(0x8B8D, &now);
    gl::UseProgram(lay);
    gl::Uniform1i(gl::GetUniformLocation(lay, "mine_far"), 1); gl::Uniform1i(gl::GetUniformLocation(lay, "scene_far"), 2);
    gl::UseProgram(now);
    return true;
}
static void frame() { // the models can be others every time: a new session, another helmet
    static const bool ready = prepare();
    pieces.count = 0;
    any = false;
    view = newest = nullptr;
    turn = turn > 0.38f ? turn - 0.381966f : turn + 0.618034f;
    if (!ready || !mx::looks() || (!looks[VISIBLE].on && !looks[OCCLUDED].on)) return;
    for (int set = 0; set < 2; ++set) // as seen from outside, and through the rider's eyes
        if (const auto* l = game::rider_looks(game::me(), set))
            for (const int id : {l->rider, l->protection, l->boots[0], l->boots[1], l->helmet, l->neck_brace}) // l->chassis, l->fork and so on are the bike
                if (const void* model = id ? game::object(id) : nullptr) models[pieces.count++] = reinterpret_cast<uint64_t>(model);
}
static void piece_begins(MxCall& c) {
    layer = 0;
    again = looks[OCCLUDED].on && first_time(mx::arg<const void*>(c, 0), mx::arg<const void*>(c, 2));
    layers.count = -1;
}
static void layer_begins(MxCall& c) {
    if (layer++) { c.handled = looks[VISIBLE].on; return; } // shine and dirt on top: left out
    const auto* state = game::gl_state(); // what the game last told OpenGL
    if (!state) return;
    before = state->program;
    if (looks[VISIBLE].on) put_on(looks[VISIBLE], state->alpha_test);
}
static void layer_ends(MxCall& c) {
    const auto* state = game::gl_state();
    if (layer != 1 || !state) return;
    layers.count = 0; // what is drawn now is mine, and not for these hooks
    if (again) draw_again(c, state);
    layers.count = -1;
    gl::UseProgram(before);
}

static void menu() {
    if (!imgui_here()) return;
    for (Look& l : looks) {
        ImGui::PushID(l.name);
        ImGui::SeparatorText(l.name);
        bool changed = ImGui::Checkbox("On", &l.on);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 9);
        changed |= ImGui::Combo("Material", &l.material, MATERIALS, IM_ARRAYSIZE(MATERIALS));
        ImGui::ColorEdit3("Colour", l.colour);
        changed |= ImGui::IsItemDeactivatedAfterEdit(); // once it is let go
        if (changed) {
            const std::wstring name = l.saved;
            settings::set((name + L"_on").c_str(), l.on);
            settings::set((name + L"_material").c_str(), static_cast<float>(l.material));
            for (int i = 0; i < 3; ++i) settings::set((name + L"_" + L"rgb"[i]).c_str(), l.colour[i]);
        }
        ImGui::PopID();
    }
}

MX_MOD("chams", "Chams", "1.1", "mxb-sdk") {
    for (Look& l : looks) { // as they were the last time
        const std::wstring name = l.saved;
        l.on = settings::get((name + L"_on").c_str(), l.on) != 0;
        l.material = std::clamp(static_cast<int>(settings::get((name + L"_material").c_str(), static_cast<float>(l.material))), 0, IM_ARRAYSIZE(MATERIALS) - 1);
        for (int i = 0; i < 3; ++i) l.colour[i] = settings::get((name + L"_" + L"rgb"[i]).c_str(), l.colour[i]);
    }
    mx::on(MX_FRAME, [] { frame(); });
    mx::hook(fn::piece_draw, [](MxCall& c) { piece_begins(c); }, [] { layers.count = 0; }, &pieces);
    mx::hook(fn::mesh_draw, [](MxCall& c) { layer_begins(c); }, [](MxCall& c) { layer_ends(c); }, &layers);
    mx::on(MX_RENDER, [](const MxRender& r) { lay_over(r); });
    mx::on(MX_MENU, [] { menu(); });
    return true;
}
extern "C" __declspec(dllexport) void MX_CALL mx_stop() { // before the mod goes: what you made, you take away
    if (!wglGetCurrentContext()) return;
    for (const GLuint p : {shader, lay}) if (p) gl::DeleteProgram(p);
    if (canvas) gl::DeleteFramebuffers(1, &canvas);
    for (const GLuint t : {mine, mine_far, scene_far}) if (t) glDeleteTextures(1, &t);
}
