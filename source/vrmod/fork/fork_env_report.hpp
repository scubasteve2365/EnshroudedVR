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
#include <dxgi1_6.h>
#ifdef small
#undef small   // rpcndr.h (through dxgi) defines small as char; the menu fonts use the name
#endif
#include <cstring>
#include <cctype>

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


// ---- 0.1.4 (Steve's go 2026-11-12, TECHNIQUES.md "OpenXR start failures"): the runtime and each add-on in detail ----

// A quoted string value after "key": in a JSON text (manifests are small and flat enough for this).
inline std::string jsonValue(const std::string& text, const char* key) {
    const auto k = text.find(std::string("\"") + key + "\"");
    if (k == std::string::npos) return {};
    const auto colon = text.find(':', k);
    const auto open = colon == std::string::npos ? colon : text.find('"', colon);
    if (open == std::string::npos) return {};
    std::string v;
    for (size_t i = open + 1; i < text.size() && text[i] != '"'; ++i) {
        if (text[i] == '\\' && i + 1 < text.size()) { v += text[++i] == '\\' ? '\\' : text[i]; continue; }
        v += text[i];
    }
    return v;
}
// 32, 64 or 0 (not a PE file or not there).
inline int dllBits(const std::wstring& path) {
    const HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return 0;
    unsigned char head[4096]{};
    DWORD got = 0;
    ReadFile(f, head, sizeof head, &got, nullptr);
    CloseHandle(f);
    if (got < 0x40 || head[0] != 'M' || head[1] != 'Z') return 0;
    const DWORD pe = *reinterpret_cast<const DWORD*>(head + 0x3c);
    if (pe + 6 > got || std::memcmp(head + pe, "PE\0\0", 4)) return 0;
    const WORD machine = *reinterpret_cast<const WORD*>(head + pe + 4);
    return machine == 0x8664 || machine == 0xAA64 ? 64 : machine == 0x14c ? 32 : 0;
}
inline std::wstring wideText(const std::string& s) {
    if (s.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), int(s.size()), nullptr, 0);
    std::wstring w(size_t(n > 0 ? n : 0), L'\0');
    if (n > 0) MultiByteToWideChar(CP_UTF8, 0, s.c_str(), int(s.size()), w.data(), n);
    return w;
}
// A library path from a manifest: absolute, or relative to the manifest's folder.
inline std::wstring libraryOf(const std::wstring& manifest, const std::string& library) {
    std::wstring lib = wideText(library);
    for (auto& c : lib) if (c == L'/') c = L'\\';
    if (lib.size() > 1 && (lib[1] == L':' || lib[0] == L'\\')) return lib;
    const auto slash = manifest.find_last_of(L"\\/");
    return (slash == std::wstring::npos ? std::wstring() : manifest.substr(0, slash + 1)) + lib;
}
struct Layer {
    std::string root, manifest, name, library, disableEnv;
    bool on = false, there = false;
    int bits = 0;
};
inline std::vector<Layer> layersOf(HKEY root, const char* rootName, const wchar_t* key) {
    std::vector<Layer> out;
    HKEY k{};
    if (RegOpenKeyExW(root, key, 0, KEY_READ | KEY_WOW64_64KEY, &k) != ERROR_SUCCESS) return out;
    for (DWORD i = 0;; ++i) {
        wchar_t name[1024]{};
        DWORD nameLen = DWORD(std::size(name)), type = 0, data = 0, dataLen = sizeof data;
        const LSTATUS r = RegEnumValueW(k, i, name, &nameLen, nullptr, &type, reinterpret_cast<BYTE*>(&data), &dataLen);
        if (r == ERROR_NO_MORE_ITEMS) break;
        if (r != ERROR_SUCCESS && r != ERROR_MORE_DATA) break;
        Layer l;
        l.root = rootName;
        l.manifest = narrowText(name);
        l.on = type == REG_DWORD && data == 0;
        std::string json;
        l.there = readAll(name, json, 0);
        if (l.there) {
            l.name = jsonValue(json, "name");
            l.library = jsonValue(json, "library_path");
            l.disableEnv = jsonValue(json, "disable_environment");
            if (!l.library.empty()) l.bits = dllBits(libraryOf(name, l.library));
        }
        out.push_back(l);
    }
    RegCloseKey(k);
    return out;
}
inline std::vector<Layer> xrLayers() {
    auto a = layersOf(HKEY_LOCAL_MACHINE, "HKLM", L"SOFTWARE\\Khronos\\OpenXR\\1\\ApiLayers\\Implicit");
    auto b = layersOf(HKEY_CURRENT_USER, "HKCU", L"SOFTWARE\\Khronos\\OpenXR\\1\\ApiLayers\\Implicit");
    a.insert(a.end(), b.begin(), b.end());
    return a;
}

// The runtime the game will use (XR_RUNTIME_JSON if set, else the PC's active one) and whether it looks loadable; every
// implicit OpenXR add-on with its library, bitness and off switch; every implicit Vulkan layer.
inline void layers(const std::function<void(const std::string&)>& say) {
    wchar_t env[2048]{};
    std::wstring runtime;
    if (GetEnvironmentVariableW(L"XR_RUNTIME_JSON", env, DWORD(std::size(env)))) runtime = env;
    else {
        wchar_t v[2048]{};
        DWORD bytes = sizeof v - sizeof(wchar_t);
        if (RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Khronos\\OpenXR\\1", L"ActiveRuntime", RRF_RT_REG_SZ | RRF_SUBKEY_WOW6464KEY, nullptr, v, &bytes) == ERROR_SUCCESS) runtime = v;
    }
    if (runtime.empty()) say("OpenXR runtime: none set on this PC (no ActiveRuntime): VR cannot start");
    else {
        std::string json;
        const bool there = readAll(runtime, json, 0);
        const std::string lib = there ? jsonValue(json, "library_path") : std::string();
        const int bits = lib.empty() ? 0 : dllBits(libraryOf(runtime, lib));
        say("OpenXR runtime: " + narrowText(runtime) + (there ? "" : " (manifest MISSING)") + (there && lib.empty() ? " (no library_path)" : "") +
            (lib.empty() ? "" : ", library " + lib + (bits == 64 ? " (64-bit, matches the game)" : bits == 32 ? " (32-bit: does NOT match the 64-bit game)" : " (library MISSING or unreadable)")) +
            (there ? ", name " + jsonValue(json, "name") : ""));
    }
    const auto xr = xrLayers();
    if (xr.empty()) say("OpenXR add-ons (implicit API layers): none");
    for (const auto& l : xr)
        say("OpenXR add-on " + l.root + ": " + (l.on ? "on, " : "off, ") + (l.name.empty() ? "(no name)" : l.name) + ", manifest " + l.manifest +
            (l.there ? "" : " (MISSING)") + (l.library.empty() ? "" : ", library " + l.library + (l.bits == 64 ? " (64-bit)" : l.bits == 32 ? " (32-bit, does not match)" : " (missing)")) +
            (l.disableEnv.empty() ? ", no off switch" : ", off switch " + l.disableEnv));
    for (const wchar_t* key : {L"SOFTWARE\\Khronos\\Vulkan\\ImplicitLayers"}) {
        layerKey(HKEY_LOCAL_MACHINE, L"HKLM", key, say);
        layerKey(HKEY_CURRENT_USER, L"HKCU", key, say);
    }
}

// Windows HDR on each display (DXGI 1.6 colour space), for LESSONS_LEARNED.md "Game's HDR setting on".
inline void windowsHdr(const std::function<void(const std::string&)>& say) {
    using Create = HRESULT(WINAPI*)(REFIID, void**);
    const HMODULE dxgi = LoadLibraryW(L"dxgi.dll");
    const auto create = dxgi ? reinterpret_cast<Create>(GetProcAddress(dxgi, "CreateDXGIFactory1")) : nullptr;
    IDXGIFactory1* factory = nullptr;
    if (!create || FAILED(create(__uuidof(IDXGIFactory1), reinterpret_cast<void**>(&factory))) || !factory) { say("Windows HDR: not known (no DXGI)"); return; }
    std::string list;
    IDXGIAdapter1* adapter = nullptr;
    for (UINT a = 0; factory->EnumAdapters1(a, &adapter) == S_OK; ++a) {
        IDXGIOutput* output = nullptr;
        for (UINT o = 0; adapter->EnumOutputs(o, &output) == S_OK; ++o) {
            IDXGIOutput6* six = nullptr;
            if (SUCCEEDED(output->QueryInterface(__uuidof(IDXGIOutput6), reinterpret_cast<void**>(&six))) && six) {
                DXGI_OUTPUT_DESC1 d{};
                if (SUCCEEDED(six->GetDesc1(&d)))
                    list += (list.empty() ? "" : "; ") + narrowText(d.DeviceName) + " " +
                            (d.ColorSpace == DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020 ? "HDR on" : "HDR off") + " (" + std::to_string(d.BitsPerColor) + " bits)";
                six->Release();
            }
            output->Release();
        }
        adapter->Release();
    }
    factory->Release();
    say("Windows HDR: " + (list.empty() ? std::string("no display found") : list));
}

// Launch history for lab.py riga_history: the previous start's text logs kept as EnshroudedVR\vrlab_logs\<start>_<file>,
// listed in vrlab_logs\index.txt as "log <name>", the newest 20 starts. Call after previousStart() (it names the start).
inline void keepHistory(const std::wstring& logs, const std::function<void(const std::string&)>& say) {
    const auto mod = logs.substr(0, logs.find_last_of(L"\\/"));
    const std::wstring dir = mod + L"\\vrlab_logs";
    CreateDirectoryW(dir.c_str(), nullptr);
    std::string head;
    if (!readAll(logs + L"\\previous_start.log", head, 0)) return;
    const auto at = head.find("logs\\");
    if (at == std::string::npos) return;
    const std::string start = head.substr(at + 5, 15);
    std::string index;
    readAll(dir + L"\\index.txt", index, 0);
    if (index.find(start) != std::string::npos) return;   // kept already
    std::vector<std::string> names;
    for (const auto& [from, as] : std::vector<std::pair<std::wstring, std::string>>{{L"previous_start.log", "previous_start.log"}, {L"startup.log", "startup.log"},
                                                                                   {L"status.log", "status.log"}, {L"mod_menu.log", "mod_menu.log"}}) {
        const std::string name = start + "_" + as;
        if (CopyFileW((logs + L"\\" + from).c_str(), (dir + L"\\" + wideText(name)).c_str(), FALSE)) names.push_back(name);
    }
    for (const auto& n : names) index += "log " + n + "\n";
    // the newest 20 starts: drop the oldest lines (and their files)
    std::vector<std::string> lines;
    size_t p = 0;
    while (p < index.size()) { const auto e = index.find('\n', p); lines.push_back(index.substr(p, e - p)); p = e == std::string::npos ? index.size() : e + 1; }
    std::vector<std::string> starts;
    for (const auto& l : lines) if (l.size() > 19 && (starts.empty() || starts.back() != l.substr(4, 15))) starts.push_back(l.substr(4, 15));
    std::string kept;
    for (const auto& l : lines) {
        if (l.size() < 19) continue;
        const bool old = starts.size() > 20 && std::find(starts.begin(), starts.end() - 20, l.substr(4, 15)) != starts.end() - 20;
        if (old) DeleteFileW((dir + L"\\" + wideText(l.substr(4))).c_str());
        else kept += l + "\n";
    }
    const HANDLE f = CreateFileW((dir + L"\\index.txt").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return;
    DWORD w = 0;
    WriteFile(f, kept.data(), DWORD(kept.size()), &w, nullptr);
    CloseHandle(f);
    say("launch history: start " + start + " kept in EnshroudedVR\\vrlab_logs (" + std::to_string(names.size()) + " files)");
}


// Third-party capture and overlay Vulkan layers (OBS game capture, the Epic overlay and the like) switched off for the game
// while VR runs, with each layer's own off switch (its manifest's disable_environment), for this process only. RigA,
// 2026-11-12: 0.1.4 hung at the VR start with OBS's hook and the Epic overlay in the game's Vulkan chain, neither of which
// RigB has. [Fork] KeepVulkanOverlays=1 keeps them. `extra`: more name parts (lab tests, EVR_FORK_DISABLE_VK_LAYERS).
inline void quietOverlays(const std::function<void(const std::string&, const std::string&)>& setEnv,
                          const std::function<void(const std::string&)>& say, const std::string& extra) {
    std::vector<std::string> parts = {"obs", "eos_overlay", "eosoverlay", "discord", "overwolf", "rtss", "bandicam", "fraps", "mirillis", "xsplit"};
    for (size_t p = 0; p < extra.size();) {
        const auto e = extra.find(',', p);
        const auto part = extra.substr(p, e == std::string::npos ? std::string::npos : e - p);
        if (!part.empty()) parts.push_back(part);
        p = e == std::string::npos ? extra.size() : e + 1;
    }
    auto lower = [](std::string s) { for (auto& c : s) c = char(std::tolower(static_cast<unsigned char>(c))); return s; };
    for (const auto& [root, rootName] : std::vector<std::pair<HKEY, const char*>>{{HKEY_LOCAL_MACHINE, "HKLM"}, {HKEY_CURRENT_USER, "HKCU"}})
        for (const auto& l : layersOf(root, rootName, L"SOFTWARE\\Khronos\\Vulkan\\ImplicitLayers")) {
            const std::string id = lower(l.name + " " + l.manifest);
            bool match = false;
            for (const auto& part : parts) if (id.find(lower(part)) != std::string::npos) match = true;
            if (!match || !l.on) continue;
            if (l.disableEnv.empty()) { say("Vulkan add-on " + l.name + " (" + l.manifest + ") has no off switch; left on"); continue; }
            setEnv(l.disableEnv, "1");
            say("Vulkan add-on switched off for this game while VR runs: " + l.name + " (" + l.disableEnv + "=1). [Fork] KeepVulkanOverlays=1 keeps it");
        }
}

}  // namespace evr::fork::envreport
