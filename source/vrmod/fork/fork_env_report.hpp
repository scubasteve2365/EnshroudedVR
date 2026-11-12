#pragma once
// Fork (scubasteve2365): two things for a start that hangs on a PC we cannot sit at (RigA, 2026-11-12: 0.1.1 stopped at
// the game's 31st present, before xrCreateSession, and RigA's watcher brings back .log files only, not the .jsonl logs):
//
//   - layers(): every implicit OpenXR API layer and implicit Vulkan layer registered on the PC (HKLM and HKCU), with
//     on or off, so add-ons that load into the game (overlays, toolkits, capture tools) are on record.
//   - previousStart(): the newest earlier start's folder in EnshroudedVR\logs (loader.log, the await files, OpenXR's
//     openxr.jsonl and the end of vulkan.jsonl) copied into one text file, logs\previous_start.log, at the next start.
//     A hung start's details then reach us with the next start's logs.
#include <windows.h>
#pragma comment(lib, "advapi32.lib")

#include <algorithm>
#include <functional>
#include <string>
#include <vector>

namespace evr::fork::envreport {

inline std::string narrowText(const std::wstring& w) {
    if (w.empty()) return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), int(w.size()), nullptr, 0, nullptr, nullptr);
    std::string s(size_t(n > 0 ? n : 0), '\0');
    if (n > 0) WideCharToMultiByte(CP_UTF8, 0, w.c_str(), int(w.size()), s.data(), n, nullptr, nullptr);
    return s;
}

// Values of a Khronos implicit layer key: the value name is the manifest's path, its DWORD data 0 = on.
inline void layerKey(HKEY root, const wchar_t* rootName, const wchar_t* key, const std::function<void(const std::string&)>& say) {
    HKEY k{};
    if (RegOpenKeyExW(root, key, 0, KEY_READ | KEY_WOW64_64KEY, &k) != ERROR_SUCCESS) {
        say(narrowText(std::wstring(L"layers ") + rootName + L"\\" + key + L": none"));
        return;
    }
    int count = 0;
    for (DWORD i = 0;; ++i) {
        wchar_t name[1024]{};
        DWORD nameLen = DWORD(std::size(name)), type = 0, data = 0, dataLen = sizeof data;
        const LSTATUS r = RegEnumValueW(k, i, name, &nameLen, nullptr, &type, reinterpret_cast<BYTE*>(&data), &dataLen);
        if (r == ERROR_NO_MORE_ITEMS) break;
        if (r != ERROR_SUCCESS && r != ERROR_MORE_DATA) break;
        ++count;
        const bool on = type == REG_DWORD && data == 0;
        const bool there = GetFileAttributesW(name) != INVALID_FILE_ATTRIBUTES;
        say(narrowText(std::wstring(L"layers ") + rootName + L"\\" + key + L": " + (on ? L"on  " : L"off ") + name + (there ? L"" : L" (file missing)")));
    }
    if (!count) say(narrowText(std::wstring(L"layers ") + rootName + L"\\" + key + L": none"));
    RegCloseKey(k);
}

inline void layers(const std::function<void(const std::string&)>& say) {
    for (const wchar_t* key : {L"SOFTWARE\\Khronos\\OpenXR\\1\\ApiLayers\\Implicit", L"SOFTWARE\\Khronos\\Vulkan\\ImplicitLayers"}) {
        layerKey(HKEY_LOCAL_MACHINE, L"HKLM", key, say);
        layerKey(HKEY_CURRENT_USER, L"HKCU", key, say);
    }
}

inline bool readAll(const std::wstring& path, std::string& out, size_t tail) {
    const HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size{};
    GetFileSizeEx(f, &size);
    LONGLONG from = 0;
    if (tail && size.QuadPart > LONGLONG(tail)) from = size.QuadPart - LONGLONG(tail);
    LARGE_INTEGER at{};
    at.QuadPart = from;
    SetFilePointerEx(f, at, nullptr, FILE_BEGIN);
    out.assign(size_t(size.QuadPart - from), '\0');
    DWORD got = 0;
    const bool ok = out.empty() || ReadFile(f, out.data(), DWORD(out.size()), &got, nullptr);
    out.resize(got);
    CloseHandle(f);
    if (from) out = "(first " + std::to_string(from) + " bytes left out)\n" + out;
    return ok;
}

// logs: the mod's logs folder (no separator at the end). Call before this start's own folder is made.
inline void previousStart(const std::wstring& logs, const std::function<void(const std::string&)>& say) {
    std::vector<std::wstring> folders;
    WIN32_FIND_DATAW d{};
    const HANDLE h = FindFirstFileW((logs + L"\\20*").c_str(), &d);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if ((d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && wcslen(d.cFileName) == 15 && d.cFileName[8] == L'-') folders.push_back(d.cFileName);
    } while (FindNextFileW(h, &d));
    FindClose(h);
    if (folders.empty()) return;
    std::sort(folders.begin(), folders.end());
    const std::wstring dir = logs + L"\\" + folders.back();
    std::string text = "Previous start's folder: logs\\" + narrowText(folders.back()) + " (copied at the next start by the fork, fork/fork_env_report.hpp)\n";
    const struct { const wchar_t* file; size_t tail; } parts[] = {
        {L"loader.log", 0}, {L"world-1-await\\await-world.txt", 0}, {L"world-1-await\\world-found.txt", 0},
        {L"world-1-await\\view-resource-probe.jsonl", 65536}, {L"native-xr\\openxr.jsonl", 262144}, {L"vulkan.jsonl", 524288}};
    for (const auto& p : parts) {
        std::string body;
        text += "\n===== " + narrowText(p.file) + " =====\n";
        text += readAll(dir + L"\\" + p.file, body, p.tail) ? body : std::string("(not there)\n");
    }
    const std::wstring out = logs + L"\\previous_start.log";
    const HANDLE f = CreateFileW(out.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) { say("previous start: logs\\previous_start.log could not be written"); return; }
    DWORD written = 0;
    WriteFile(f, text.data(), DWORD(text.size()), &written, nullptr);
    CloseHandle(f);
    say("previous start: logs\\" + narrowText(folders.back()) + " copied into logs\\previous_start.log (" + std::to_string(written) + " bytes)");
}

}  // namespace evr::fork::envreport
