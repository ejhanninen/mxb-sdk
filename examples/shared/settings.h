// Numbers that a mod remembers: plugins\mxbsdk\data\<mod>\settings.ini. An example file: copy it into your mod and change it.
#pragma once
#include <windows.h>
#include <mxb/mxb.h>
#include <string>

namespace settings {
inline std::wstring file(const wchar_t* name) {
    char folder[600] = "";
    wchar_t wide[600] = L"";
    mx::core->folder(mx::self, folder, sizeof folder);
    MultiByteToWideChar(CP_UTF8, 0, folder, -1, wide, 600);
    return std::wstring(wide) + name;
}
inline float get(const wchar_t* key, float otherwise, const wchar_t* section = L"settings") {
    static const std::wstring now = file(L"\\settings.ini");
    wchar_t text[64];
    static const std::wstring older = [] { std::wstring f = file(L""); const auto at = f.find_last_of(L'\\'); return at == std::wstring::npos ? f : f.substr(0, at) + L"\\..\\config" + f.substr(at) + L".ini"; }(); // from the same mod, made with mxbsdk.hpp
    if (!GetPrivateProfileStringW(section, key, L"", text, 64, now.c_str()) && !GetPrivateProfileStringW(section, key, L"", text, 64, older.c_str())) return otherwise;
    return static_cast<float>(_wtof(text));
}
inline void set(const wchar_t* key, float v, const wchar_t* section = L"settings") {
    static const std::wstring now = file(L"\\settings.ini");
    WritePrivateProfileStringW(section, key, std::to_wstring(v).c_str(), now.c_str());
}
}
