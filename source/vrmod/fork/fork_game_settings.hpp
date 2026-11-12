#pragma once
// Fork (scubasteve2365), baseline item R4: VSync and frame limits off on the first VR start, without trusting that the
// game's settings file exists.
//
//   - momotori's loader (loader/loader.cpp applyRenderSettings, include/evr/auto_start.hpp applyVr) already turns VSync
//     and HDR off and puts them back at the next start without VR, but only when the file is there. On a PC where the game
//     has never written it, the first VR start changed nothing.
//   - seedGameSettingsIfMissing writes the game's own defaults (gameDefaults, the file the game itself wrote on RigB, build
//     26430625, 2026-11-07) so the normal path then finds every field. Never overwrites a file.
//   - frameLimitOff sets graphics.fpsCap to 0 and records the old value in the same record, so a start without VR restores
//     it (restoreFrameLimit). auto_start.hpp's field() and flag() read quoted values and true/false only, not numbers.
#include <evr/auto_start.hpp>
#include <windows.h>
#include <cctype>
#include <string>
#include <vector>

namespace evr::fork {

inline constexpr const char* gameDefaults = R"json({
	"version": 13,
	"graphics": {
		"windowMode": "Fullscreen",
		"windowPosition": {
			"x": 0,
			"y": 0
		},
		"windowSize": {
			"x": 0,
			"y": 0
		},
		"forceWindowClientSizeResolution": {
			"x": 0,
			"y": 0
		},
		"forceFullscreenResolution": {
			"x": 0,
			"y": 0
		},
		"renderScale": "1",
		"automaticRenderScale": true,
		"vsync": true,
		"tripleBuffering": true,
		"hdrSettings": {
			"enableHdr": true
		},
		"nvidiaReflex": "On",
		"nvidiaReflexDefaultOff": "Off",
		"amdAntiLag": "DriverDefault",
		"fpsCap": 0,
		"render": {
			"preset": "High",
			"antiAliasing": "Dlss",
			"fsr2": "Balance",
			"fsr3": "Quality",
			"dlss": "Quality",
			"xess": "Quality",
			"shadows": "High",
			"contactShadows": "Enabled",
			"dynamicGi": "High",
			"reflections": "High",
			"water": "High",
			"fog": "High",
			"ssao": "High",
			"distantObjects": "High",
			"decoObjects": "High",
			"detailScattering": "High",
			"voxelMeshQuality": "High",
			"tessellation": "High",
			"pointLightShadows": "High",
			"textureAnisotropy": "High",
			"models": "Quality"
		},
		"renderPreferences": {
			"sharpness": "0",
			"bloomStrength": "0",
			"brightness": "0"
		},
		"useDefaultRenderSettings": true
	},
	"sound": {
		"muteInBackground": true,
		"voiceChat": {
			"activationMode": "MuteMic",
			"microphoneVolume": "1"
		}
	}
}
)json";

// An unquoted whole number ("fpsCap": 60), found only where it stands exactly once.
inline bool number(const std::string& text, const std::string& name, size_t& begin, size_t& end) {
    const std::string key = "\"" + name + "\"";
    size_t found = 0;
    for (size_t at = text.find(key); at != std::string::npos; at = text.find(key, at + 1)) {
        size_t i = at + key.size();
        while (i < text.size() && (text[i] == ' ' || text[i] == '\t')) ++i;
        if (i >= text.size() || text[i] != ':') continue;
        ++i;
        while (i < text.size() && (text[i] == ' ' || text[i] == '\t' || text[i] == '\r' || text[i] == '\n')) ++i;
        size_t j = i;
        while (j < text.size() && std::isdigit(static_cast<unsigned char>(text[j]))) ++j;
        if (j == i) continue;
        ++found;
        begin = i;
        end = j;
    }
    return found == 1;
}

// Frame limit off for a VR start. A limit an earlier VR start already took off keeps its original in the record.
inline void frameLimitOff(std::string& out, const autostart::RenderRecord* earlier, autostart::RenderRecord& record) {
    size_t b = 0, e = 0;
    if (!number(out, "fpsCap", b, e)) return;
    const auto now = out.substr(b, e - b);
    auto was = now;
    if (earlier)
        for (const auto& c : earlier->changes)
            if (c.name == "fpsCap" && c.applied == now) was = c.original;
    if (now == "0" && was == "0") return;
    record.changes.push_back({"fpsCap", was, "0"});
    out = out.substr(0, b) + "0" + out.substr(e);
}

// A start without VR: the limit goes back unless the player changed it since. auto_start's restore() skips this field.
inline std::string restoreFrameLimit(std::string text, const autostart::RenderRecord& record, std::vector<std::string>* restored = nullptr) {
    for (const auto& c : record.changes) {
        size_t b = 0, e = 0;
        if (c.name != "fpsCap" || c.applied == c.original || !number(text, c.name, b, e) || text.substr(b, e - b) != c.applied) continue;
        text = text.substr(0, b) + c.original + text.substr(e);
        if (restored) restored->push_back(c.name);
    }
    return text;
}

// Lab test switch, [Fork] GameVsync=1 (STANDARDS.md "Build 1 baseline", game speed with the game's own defaults): the VR start
// leaves the game's VSync as the player set it. Not for players.
inline void keepGameVsync(std::string& out, autostart::RenderRecord& record) {
    for (auto it = record.changes.begin(); it != record.changes.end(); ++it) {
        if (it->name != "vsync") continue;
        size_t b = 0, e = 0;
        if (autostart::flag(out, "vsync", b, e) && out.substr(b, e - b) == it->applied) out = out.substr(0, b) + it->original + out.substr(e);
        record.changes.erase(it);
        return;
    }
}

// The game has never written its settings on this PC: write its own defaults. Returns true and a line for the log if it
// did something (written, or failed).
// The Saved Games folder (FOLDERID_SavedGames {4C5C32FF-BB9D-43B0-B5B4-2D72E54EAAA4}) through shell32 at run time:
// shlobj.h would bring rpcndr.h's `small` macro into momotori's files that include this.
inline std::wstring savedGamesFolder() {
    static const GUID savedGames{0x4c5c32ff, 0xbb9d, 0x43b0, {0xb5, 0xb4, 0x2d, 0x72, 0xe5, 0x4e, 0xaa, 0xa4}};
    using KnownFolder = HRESULT(WINAPI*)(const GUID&, DWORD, HANDLE, PWSTR*);
    using TaskFree = void(WINAPI*)(void*);
    const auto shell = LoadLibraryW(L"shell32.dll");
    const auto ole = LoadLibraryW(L"ole32.dll");
    const auto get = shell ? reinterpret_cast<KnownFolder>(GetProcAddress(shell, "SHGetKnownFolderPath")) : nullptr;
    const auto release = ole ? reinterpret_cast<TaskFree>(GetProcAddress(ole, "CoTaskMemFree")) : nullptr;
    PWSTR saved = nullptr;
    std::wstring folder;
    if (get && get(savedGames, 0, nullptr, &saved) == S_OK && saved) folder = saved;
    if (saved && release) release(saved);
    return folder;
}
inline std::wstring gameSettingsPath() {
    const auto folder = savedGamesFolder();
    return folder.empty() ? folder : folder + L"\\keen games\\Enshrouded\\local_settings.json";
}

inline bool seedGameSettingsIfMissing(std::string& note) {
    std::wstring folder = savedGamesFolder();
    if (folder.empty()) return false;
    folder += L"\\keen games";
    CreateDirectoryW(folder.c_str(), nullptr);
    folder += L"\\Enshrouded";
    CreateDirectoryW(folder.c_str(), nullptr);
    const auto path = folder + L"\\local_settings.json";
    if (GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES) return false;
    const HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        note = "first run: the game's settings file could not be created (error " + std::to_string(GetLastError()) + ")";
        return true;
    }
    const std::string text = gameDefaults;
    DWORD written = 0;
    const bool ok = WriteFile(file, text.data(), DWORD(text.size()), &written, nullptr) && written == text.size();
    CloseHandle(file);
    note = ok ? "first run: the game's settings file was not there; wrote the game's defaults, so VSync and frame limits can go off"
              : "first run: the game's settings file could not be written";
    return true;
}

}  // namespace evr::fork
