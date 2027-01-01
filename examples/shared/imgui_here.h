// Dear ImGui in a mod: the SDK's own, so link the same version (target_link_libraries(my_mod PRIVATE imgui)).
// Call imgui_here() first inside MX_MENU, MX_WINDOWS and MX_DRAW. An example file: copy it into your mod and change it.
#pragma once
#include <mxb/mxb.h>
#include <imgui.h>
#include <windows.h>
#include <cstring>
IMGUI_API void ImTextInitClassifiers(); // from imgui_internal.h

inline bool imgui_here() {
    MxImgui g{sizeof(MxImgui)};
    if (mx::core->imgui(&g) != MX_OK || strcmp(g.version, IMGUI_VERSION)) return false;
    ImGui::SetAllocatorFunctions(g.allocate, g.release, g.user);
    ImGui::SetCurrentContext(static_cast<ImGuiContext*>(g.context));
    static const bool words = (ImTextInitClassifiers(), true); // this copy makes no context, and would break lines inside words
    return words;
}
inline ImFont* clear_font() { // Windows' own, easier to read than ImGui's. After imgui_here()
    static ImFont* font = nullptr;
    if (font) return font;
    char path[MAX_PATH] = "";
    GetWindowsDirectoryA(path, MAX_PATH - 30);
    strcat_s(path, "\\Fonts\\segoeui.ttf");
    if (GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES) font = ImGui::GetIO().Fonts->AddFontFromFileTTF(path);
    return font ? font : font = ImGui::GetFont();
}
