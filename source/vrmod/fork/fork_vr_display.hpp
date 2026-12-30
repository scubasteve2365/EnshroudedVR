#pragma once
// Fork (scubasteve2365) 2026-12-27: what a VR start
// sets in the game's settings file besides VSync, HDR and the frame cap.
//   - The game in a window with a title bar, 1920 x 1080 inside, centred; smaller at 16:9 where the monitor can't fit it.
//   - Bloom off (the slider's lowest value), and SSAO off when the game's preset is Custom (with a named preset the game
//     ignores the single values). Reflections have no Off in this game.
// Recorded and put back at the next start without VR, like VSync. A value the player changed in the game since the last VR start
// is the player's: it is left alone until a start without VR has cleared the record. [Fork] VrWindow=0 and VrEffectsOff=0
// leave the two groups alone.
// The record (include/evr/auto_start.hpp) holds single words, so an { "x": 1920, "y": 1080 } is written there as 1920x1080 and a
// minus as m. windowSize is the outer size: the game writes that back itself, and any other value would look like the player's own
// change at the next start (seen on the test PC 2026-12-26: 1920x1080 written, 1946x1151 read back). momotori's restore() does not know the pairs; restoreDisplay puts them back.
#include <evr/auto_start.hpp>
#include <evr/recommended_graphics.hpp>
#include <windows.h>
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

namespace evr::fork {

struct Pair { int x = 0, y = 0; };
inline std::string pairWord(Pair p) {
    const auto one = [](int v) { return v < 0 ? "m" + std::to_string(-v) : std::to_string(v); };
    return one(p.x) + "x" + one(p.y);
}
inline bool pairFrom(const std::string& s, Pair& p) {
    const auto at = s.find('x');
    if (at == std::string::npos) return false;
    const auto one = [](std::string t, int& v) {
        const bool minus = !t.empty() && t[0] == 'm';
        if (minus) t.erase(0, 1);
        if (t.empty() || t.size() > 6 || t.find_first_not_of("0123456789") != std::string::npos) return false;
        v = std::atoi(t.c_str()) * (minus ? -1 : 1);
        return true;
    };
    return one(s.substr(0, at), p.x) && one(s.substr(at + 1), p.y);
}

// "name": { "x": <whole number>, "y": <whole number> }, only where it stands exactly once. xb..xe and yb..ye: the two numbers.
struct PairAt { size_t xb = 0, xe = 0, yb = 0, ye = 0; Pair value; };
inline bool findPair(const std::string& t, const std::string& name, PairAt& out) {
    const std::string key = "\"" + name + "\"";
    size_t found = 0;
    const auto space = [&](size_t& i) { while (i < t.size() && std::isspace(static_cast<unsigned char>(t[i]))) ++i; };
    const auto take = [&](size_t& i, char c) { space(i); if (i >= t.size() || t[i] != c) return false; ++i; return true; };
    const auto axis = [&](size_t& i, const char* k, size_t& b, size_t& e, int& v) {
        space(i);
        if (t.compare(i, 3, k) != 0) return false;
        i += 3;
        if (!take(i, ':')) return false;
        space(i);
        b = i;
        if (i < t.size() && t[i] == '-') ++i;
        const size_t digits = i;
        while (i < t.size() && std::isdigit(static_cast<unsigned char>(t[i]))) ++i;
        e = i;
        if (e == digits || e - digits > 6) return false;
        v = std::atoi(t.substr(b, e - b).c_str());
        return true;
    };
    for (size_t at = t.find(key); at != std::string::npos; at = t.find(key, at + 1)) {
        size_t i = at + key.size();
        PairAt p;
        if (take(i, ':') && take(i, '{') && axis(i, "\"x\"", p.xb, p.xe, p.value.x) && take(i, ',') && axis(i, "\"y\"", p.yb, p.ye, p.value.y) && take(i, '}')) {
            ++found;
            out = p;
        }
    }
    return found == 1;
}

// One setting read and written by its recorded word, a quoted value or a pair.
inline bool displayGet(const std::string& t, const std::string& name, std::string& word) {
    size_t b = 0, e = 0;
    if (autostart::field(t, name, b, e)) { word = t.substr(b, e - b); return autostart::word(word); }
    PairAt p;
    if (!findPair(t, name, p)) return false;
    word = pairWord(p.value);
    return true;
}
inline bool displayPut(std::string& t, const std::string& name, const std::string& word) {
    size_t b = 0, e = 0;
    if (autostart::field(t, name, b, e)) { t = t.substr(0, b) + word + t.substr(e); return true; }
    PairAt p;
    Pair v;
    if (!findPair(t, name, p) || !pairFrom(word, v)) return false;
    t = t.substr(0, p.xb) + std::to_string(v.x) + t.substr(p.xe, p.yb - p.xe) + std::to_string(v.y) + t.substr(p.ye);
    return true;
}

// The picture area (client) that fits a monitor's work area with the window's frame around it: 1920 x 1080, or the largest 16:9.
struct WindowPlan { Pair client, position, outer; };   // outer: the client with its frame, what the game keeps in windowSize
inline WindowPlan planWindow(int left, int top, int workW, int workH, int frameW, int frameH) {
    WindowPlan p;
    p.client = {1920, 1080};
    if (p.client.x + frameW > workW || p.client.y + frameH > workH) {
        const int n = (std::max)(40, (std::min)((workW - frameW) / 32, (workH - frameH) / 18));   // steps of 32 x 18: exactly 16:9, even sizes
        p.client = {n * 32, n * 18};
    }
    p.outer = {p.client.x + frameW, p.client.y + frameH};
    p.position = {left + (std::max)(0, (workW - p.client.x - frameW) / 2), top + (std::max)(0, (workH - p.client.y - frameH) / 2)};
    return p;
}
// The primary monitor in real pixels, also when Windows scales the desktop.
inline WindowPlan planWindowHere() {
    using SetAware = HANDLE(WINAPI*)(HANDLE);
    using AdjustFor = BOOL(WINAPI*)(LPRECT, DWORD, BOOL, DWORD, UINT);
    using MonitorDpi = UINT(WINAPI*)();
    const auto user = GetModuleHandleW(L"user32.dll");
    const auto find = [&](const char* n) { return user ? reinterpret_cast<void*>(GetProcAddress(user, n)) : nullptr; };
    const auto aware = reinterpret_cast<SetAware>(find("SetThreadDpiAwarenessContext"));
    const auto adjust = reinterpret_cast<AdjustFor>(find("AdjustWindowRectExForDpi"));
    const auto dpi = reinterpret_cast<MonitorDpi>(find("GetDpiForSystem"));
    const HANDLE before = aware ? aware(reinterpret_cast<HANDLE>(intptr_t(-4))) : nullptr;   // per monitor, version 2
    MONITORINFO m{};
    m.cbSize = sizeof m;
    RECT frame{0, 0, 0, 0};
    const bool ok = GetMonitorInfoW(MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY), &m);
    if (!(adjust && dpi && adjust(&frame, WS_OVERLAPPEDWINDOW, FALSE, 0, dpi()))) AdjustWindowRectEx(&frame, WS_OVERLAPPEDWINDOW, FALSE, 0);
    if (aware && before) aware(before);
    if (!ok) return planWindow(0, 0, 1920, 1080, frame.right - frame.left, frame.bottom - frame.top);
    return planWindow(m.rcWork.left, m.rcWork.top, m.rcWork.right - m.rcWork.left, m.rcWork.bottom - m.rcWork.top, frame.right - frame.left, frame.bottom - frame.top);
}

// original: the settings file as the start found it; out: the text after applyVr (which first puts an earlier record's words back).
inline void displayForVr(const std::string& original, std::string& out, const autostart::RenderRecord* earlier, autostart::RenderRecord& record,
                         const WindowPlan& plan, bool window, bool effects) {
    std::vector<std::pair<std::string, std::string>> want;
    if (window) {
        want = {{"windowMode", "Windowed"}, {"windowSize", pairWord(plan.outer)}, {"forceWindowClientSizeResolution", pairWord(plan.client)},
                {"windowPosition", pairWord(plan.position)}};
    }
    if (effects) {
        want.push_back({"bloomStrength", "bf800000"});   // -1 as the file writes numbers, the slider's lowest value
        std::string preset;   // of out: lampShadowsForVr, run before this, may have made the lowest preset Custom
        if (displayGet(out, "preset", preset) && preset == "Custom") want.push_back({"ssao", "Disabled"});
    }
    std::string presetWas;
    const bool named = displayGet(original, "preset", presetWas) && presetWas != "Custom";
    for (const auto& [name, value] : want) {
        std::string now;
        if (!displayGet(original, name, now)) continue;
        const autostart::Change* was = nullptr;
        if (earlier) for (const auto& c : earlier->changes) if (c.name == name) was = &c;
        if (named && name == "ssao") was = nullptr;   // a preset picked since the earlier start wrote its own value: that is the one to put back
        if (was && now != was->applied) {   // changed in the game since: the player's; the record stays, so later starts know
            displayPut(out, name, now);
            record.changes.push_back(*was);
            continue;
        }
        if (displayPut(out, name, value)) record.changes.push_back({name, was ? was->original : now, value});
    }
}

// 0.1.60: the game's Point light shadows on its lowest step is raised one step at every VR start (fork_menu.hpp
// lampShadowsLowest says why), recorded and put back like the rest. Any other value is the player's own and stays. The
// game's lowest quality preset holds the same step: it becomes Custom, as the game itself does when that one row is raised (every other
// value is already in the file). Custom is not put back: the values are the preset's again, and the player's later changes survive. [Fork] RaisePointLightShadows=0 leaves it alone.
inline bool lampShadowsForVr(const std::string& original, std::string& out, const autostart::RenderRecord* earlier, autostart::RenderRecord& record) {
    const char* const name = "pointLightShadows";
    std::string now, preset;
    if (!displayGet(original, name, now)) return false;
    const autostart::Change* was = nullptr;
    if (earlier) for (const auto& c : earlier->changes) if (c.name == name) was = &c;
    if (!displayGet(original, "preset", preset)) preset.clear();
    const bool ours = was && now == was->applied && preset == "Custom";
    if (!ours && !(now == "Lowest" && (preset == "Custom" || preset == "Lowest"))) {
        if (was) displayPut(out, name, now);
        return false;
    }
    if (!displayPut(out, name, "Low")) return false;
    displayPut(out, "preset", "Custom");
    record.changes.push_back({name, ours ? was->original : now, "Low"});
    return true;
}

// The game's graphics settings of the menu's "Load standard VR settings" (headset feedback 2026-12-29: all of them as in his clean sessions, DLSS at
// its fastest). Left alone: window and monitor, brightness, anything outside graphics (invert Y is in another file). A card without DLSS
// gets the same step of FSR 3 (applyGame). A field that is not in the file exactly once is named in missing.
inline std::string standardGameSettings(const std::string& text, recommend::Applied& applied) {
    recommend::Recommendation r;
    r.dlss = "UltraPerformance";
    r.render = {{"preset", "Custom"}, {"antiAliasing", "Dlss"}, {"shadows", "Low"}, {"contactShadows", "Disabled"}, {"dynamicGi", "Balance"},
                {"reflections", "Performance"}, {"water", "Performance"}, {"fog", "Low"}, {"ssao", "Disabled"}, {"distantObjects", "Low"},
                {"decoObjects", "Disabled"}, {"detailScattering", "Low"}, {"voxelMeshQuality", "Low"}, {"tessellation", "Disabled"},
                {"pointLightShadows", "Low"}, {"textureAnisotropy", "Ultra"}, {"models", "Balance"}, {"renderScale", "1"},
                {"nvidiaReflex", "Off"}, {"sharpness", "0"}};
    auto out = recommend::applyGame(text, r, applied);
    for (const auto& [name, value] : {std::pair<const char*, const char*>{"automaticRenderScale", "true"}, {"tripleBuffering", "false"}, {"useDefaultRenderSettings", "false"}}) {
        size_t b = 0, e = 0;
        if (!recommend::flag(out, name, b, e)) { applied.missing.push_back(name); continue; }
        const auto now = out.substr(b, e - b);
        if (now == value) continue;
        applied.changed.push_back(std::string(name) + " " + now + "->" + value);
        out = out.substr(0, b) + value + out.substr(e);
    }
    return out;
}

// A start without VR: the pairs go back unless changed since. The quoted words are momotori's restore()'s.
inline std::string restoreDisplay(std::string text, const autostart::RenderRecord& record, std::vector<std::string>* restored = nullptr) {
    for (const auto& c : record.changes) {
        Pair check;
        std::string now;
        if (!pairFrom(c.original, check) || c.applied == c.original || !displayGet(text, c.name, now) || now != c.applied) continue;
        if (displayPut(text, c.name, c.original) && restored) restored->push_back(c.name);
    }
    return text;
}

}  // namespace evr::fork
