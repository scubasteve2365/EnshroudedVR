#pragma once
// Fork (scubasteve2365): game speed log (STANDARDS.md "Build 1 baseline", TECHNIQUES.md "Stability, reverse engineering and logging"). Every 5 seconds while VR runs in a world:
// game seconds per real second, ticks per second, tick length, XR frames per second and the headset rate, plus a
// plain-words warning when a settled window is more than 5 percent off.
//
// The game's clock (RE_NOTES.md 2026-11-10, build 26430625, verified live): fixed 60 Hz ticks; three u32 tick counters
// (ticks, ticks - 1, a third) followed by an int64 game time in ns = ticks x 16 666 667. It moves per launch, so a
// background thread finds it once by that layout in the game's own private read/write memory (read only, through
// ReadProcessMemory on this process so an unmapped page is just skipped), keeps every copy whose ticks and nanoseconds
// advance together, and takes their median each window. Searched again if the copies stop agreeing.
// Written to the start's jsonl ("game_speed", "game_speed_warning") and to EnshroudedVR\logs\game_speed.log (plain text,
// one file per start, so RigA's watcher can fetch it).
//   [Environment] EVR_FORK_GAME_SPEED=0   off
#include <windows.h>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <share.h>
#include <vector>

namespace evr::fork {

struct SpeedWindow {
    double realSeconds = 0, gameSeconds = 0, ticks = 0, xrFrames = 0;
    double headsetPeriodSeconds = 0;   // the shortest step between two frames' predicted display times: one display period
    bool paused = false;               // no game ticks at all in the window
    bool partlyPaused = false;         // the ticks stood still for more than half a second somewhere in the window
    double speed() const { return realSeconds > 0 ? gameSeconds / realSeconds : 0; }
    double ticksPerSecond() const { return realSeconds > 0 ? ticks / realSeconds : 0; }
    double framesPerSecond() const { return realSeconds > 0 ? xrFrames / realSeconds : 0; }
    double headsetHz() const { return headsetPeriodSeconds > 0 ? 1.0 / headsetPeriodSeconds : 0; }
};

// Pure: the text of one window and whether it warns. A paused game (no ticks) never warns, nor a window that a pause
// started or ended in (the ticks stood still for a moment), nor the first window after the clock was (re)found.
inline std::string speedLine(const SpeedWindow& w, bool settled, bool& warn) {
    char b[400];
    warn = false;
    if (w.paused) {
        std::snprintf(b, sizeof b, "game speed: paused (no game ticks in %.1f s); %.1f XR frames/s, headset %.1f Hz",
                      w.realSeconds, w.framesPerSecond(), w.headsetHz());
        return b;
    }
    if (w.partlyPaused) {
        std::snprintf(b, sizeof b, "game speed: partly paused (the game stopped or started in this %.1f s); %.2f ticks/s; %.1f XR frames/s, headset %.1f Hz",
                      w.realSeconds, w.ticksPerSecond(), w.framesPerSecond(), w.headsetHz());
        return b;
    }
    std::snprintf(b, sizeof b,
                  "game speed %.3f game s per real s; %.2f ticks/s, tick 16.667 ms; %.1f XR frames/s, headset %.1f Hz; over %.1f s",
                  w.speed(), w.ticksPerSecond(), w.framesPerSecond(), w.headsetHz(), w.realSeconds);
    std::string s = b;
    if (settled && std::fabs(w.speed() - 1.0) > 0.05) {
        warn = true;
        std::snprintf(b, sizeof b, " -- WARNING: the game runs %.0f percent %s than real time",
                      std::fabs(w.speed() - 1.0) * 100.0, w.speed() > 1.0 ? "faster" : "slower");
        s += b;
    }
    return s;
}

// The layout test on one 8-aligned position: u32 ticks at -12, u32 at -8 equal to it or one less, int64 ns at 0.
inline bool clockLayout(const uint8_t* p) {
    uint32_t t0, t1;
    int64_t ns;
    std::memcpy(&t0, p - 12, 4);
    std::memcpy(&t1, p - 8, 4);
    std::memcpy(&ns, p, 8);
    if (t0 <= 600 || !(t1 == t0 || t1 + 1 == t0) || ns <= 0) return false;
    return std::fabs(double(ns) / (1e9 / 60.0) - double(t0)) < 2.0;
}

class GameSpeedLog {
public:
    using Event = std::function<void(const std::string& name, const std::string& json)>;

    // headsetPeriod: the runtime's own display period in ns (the shortest predictedDisplayPeriod it has given), 0 if unknown.
    void update(uint64_t frame, int64_t xrTime, int64_t headsetPeriod, const Event& event) {
        if (headsetPeriod > 0) headsetPeriod_ = headsetPeriod;
        if (!enabled_) return;
        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        if (!freq_) {
            LARGE_INTEGER f;
            QueryPerformanceFrequency(&f);
            freq_ = double(f.QuadPart);
            char v[8]{};
            if (GetEnvironmentVariableA("EVR_FORK_GAME_SPEED", v, sizeof v) == 1 && v[0] == '0') {
                enabled_ = false;
                return;
            }
            openFile();
            std::thread([this] { search(); }).detach();
        }
        if (!found_.load()) return;
        Sample s;
        if (!read(s)) {
            found_ = false;
            say(event, "game_speed_lost", "\"note\":\"clock copies stopped agreeing, searching again\"", "game speed: clock lost, searching again");
            std::thread([this] { search(); }).detach();
            haveStart_ = false;
            return;
        }
        // Per frame: when the ticks last moved (a stall over half a second marks the window), and the display period.
        if (s.ticks != lastTicks_) {
            lastTicks_ = s.ticks;
            lastMoveQpc_ = now.QuadPart;
        } else if (lastMoveQpc_ && double(now.QuadPart - lastMoveQpc_) / freq_ > 0.5) {
            stalled_ = true;
        }
        if (lastXr_ && frame == lastFrame_ + 1 && xrTime > lastXr_) {
            const int64_t step = xrTime - lastXr_;
            if (!minStep_ || step < minStep_) minStep_ = step;
        }
        lastXr_ = xrTime;
        lastFrame_ = frame;
        if (!haveStart_) {
            start_ = s;
            startQpc_ = now.QuadPart;
            startFrame_ = frame;
            stalled_ = false;
            minStep_ = 0;
            haveStart_ = true;
            return;
        }
        const double real = double(now.QuadPart - startQpc_) / freq_;
        if (real < 5.0) return;
        SpeedWindow w;
        w.realSeconds = real;
        w.ticks = double(s.ticks - start_.ticks);
        w.gameSeconds = double(s.ns - start_.ns) / 1e9;
        w.xrFrames = double(frame - startFrame_);
        w.headsetPeriodSeconds = double(headsetPeriod_ > 0 ? headsetPeriod_ : minStep_) / 1e9;
        w.paused = w.ticks == 0;
        w.partlyPaused = !w.paused && stalled_;
        bool warn = false;
        const auto text = speedLine(w, windows_++ > 0, warn);
        char j[300];
        std::snprintf(j, sizeof j,
                      "\"game_s_per_real_s\":%.4f,\"ticks_per_s\":%.3f,\"tick_ms\":16.667,\"xr_frames_per_s\":%.2f,\"headset_hz\":%.2f,\"seconds\":%.2f,\"paused\":%s,\"partly_paused\":%s,\"time_scale\":null",
                      w.speed(), w.ticksPerSecond(), w.framesPerSecond(), w.headsetHz(), real, w.paused ? "true" : "false", w.partlyPaused ? "true" : "false");
        say(event, warn ? "game_speed_warning" : "game_speed", j, text);
        watchSettings(event);
        start_ = s;
        startQpc_ = now.QuadPart;
        startFrame_ = frame;
        stalled_ = false;
        minStep_ = 0;
    }

private:
    struct Sample {
        int64_t ticks = 0, ns = 0;
    };

    void say(const Event& event, const char* name, const std::string& json, const std::string& text) {
        event(name, json);
        if (!file_) return;
        SYSTEMTIME t;
        GetLocalTime(&t);
        std::fprintf(file_, "%02d:%02d:%02d  %s\n", t.wHour, t.wMinute, t.wSecond, text.c_str());
        std::fflush(file_);
    }

    // VSync and frame cap as the game's settings file has them now; a change during VR is logged (the mod sets them off
    // before the game starts, so a change here came from the game's own menu).
    static std::string settingsValue(const std::string& text, const char* name) {
        const auto k = text.find(std::string("\"") + name + "\"");
        if (k == std::string::npos) return "";
        auto i = text.find(':', k);
        if (i == std::string::npos) return "";
        ++i;
        while (i < text.size() && (text[i] == ' ' || text[i] == '\t')) ++i;
        auto e = i;
        while (e < text.size() && text[e] != ',' && text[e] != '\r' && text[e] != '\n' && text[e] != '}') ++e;
        return text.substr(i, e - i);
    }
    void watchSettings(const Event& event) {
        if (settingsPath_.empty()) {
            // FOLDERID_SavedGames {4C5C32FF-BB9D-43B0-B5B4-2D72E54EAAA4}, through shell32 at run time: shlobj.h would bring
            // rpcndr.h's `small` macro into hooks/view_resource_probe.cpp.
            static const GUID savedGames{0x4c5c32ff, 0xbb9d, 0x43b0, {0xb5, 0xb4, 0x2d, 0x72, 0xe5, 0x4e, 0xaa, 0xa4}};
            using KnownFolder = HRESULT(WINAPI*)(const GUID&, DWORD, HANDLE, PWSTR*);
            using TaskFree = void(WINAPI*)(void*);
            const auto shell = LoadLibraryW(L"shell32.dll");
            const auto ole = LoadLibraryW(L"ole32.dll");
            const auto get = shell ? reinterpret_cast<KnownFolder>(GetProcAddress(shell, "SHGetKnownFolderPath")) : nullptr;
            const auto release = ole ? reinterpret_cast<TaskFree>(GetProcAddress(ole, "CoTaskMemFree")) : nullptr;
            PWSTR saved = nullptr;
            if (get && get(savedGames, 0, nullptr, &saved) == S_OK && saved)
                settingsPath_ = std::wstring(saved) + L"\\keen games\\Enshrouded\\local_settings.json";
            if (saved && release) release(saved);
        }
        std::ifstream f(settingsPath_, std::ios::binary);
        if (!f) return;
        std::stringstream ss;
        ss << f.rdbuf();
        const auto text = ss.str();
        const std::string vsync = settingsValue(text, "vsync"), cap = settingsValue(text, "fpsCap");
        if (haveSettings_ && (vsync != vsync_ || cap != cap_)) {
            char j[200];
            std::snprintf(j, sizeof j, "\"vsync\":\"%s->%s\",\"fps_cap\":\"%s->%s\"", vsync_.c_str(), vsync.c_str(), cap_.c_str(), cap.c_str());
            say(event, "game_settings_changed", j,
                "game setting changed during VR: vsync " + vsync_ + " -> " + vsync + ", frame cap " + cap_ + " -> " + cap +
                    (vsync == "true" || (cap != "0" && !cap.empty()) ? " (the mod keeps VSync off now: the game's new desktop swapchain gets a non-VSync present mode, vulkan.jsonl fork_present_mode; a frame cap is set back to 0 at the next start)" : ""));
        }
        vsync_ = vsync;
        cap_ = cap;
        haveSettings_ = true;
    }

    void openFile() {
        wchar_t exe[MAX_PATH * 2]{};
        const DWORD n = GetModuleFileNameW(nullptr, exe, DWORD(std::size(exe)));
        if (!n || n >= std::size(exe)) return;
        std::wstring path(exe);
        path = path.substr(0, path.find_last_of(L"\\/")) + L"\\EnshroudedVR\\logs\\game_speed.log";
        file_ = _wfsopen(path.c_str(), L"w", _SH_DENYNO);   // others may read it while the game runs
    }

    // Reads every candidate; true when the ones that still agree give a sample (their median).
    bool read(Sample& out) {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<Sample> ok;
        for (auto& c : candidates_) {
            uint8_t b[20];
            SIZE_T got = 0;
            if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(c - 12), b, sizeof b, &got) || got != sizeof b) continue;
            if (!clockLayout(b + 12)) continue;
            uint32_t t;
            int64_t ns;
            std::memcpy(&t, b, 4);
            std::memcpy(&ns, b + 12, 8);
            ok.push_back({int64_t(t), ns});
        }
        if (ok.empty()) return false;
        std::sort(ok.begin(), ok.end(), [](const Sample& a, const Sample& b) { return a.ns < b.ns; });
        out = ok[ok.size() / 2];
        return true;
    }

    std::vector<uintptr_t> scan() {
        std::vector<uintptr_t> hits;
        std::vector<uint8_t> buf;
        MEMORY_BASIC_INFORMATION m{};
        for (uintptr_t a = 0x10000; VirtualQuery(reinterpret_cast<void*>(a), &m, sizeof m); a = uintptr_t(m.BaseAddress) + m.RegionSize) {
            if (m.State != MEM_COMMIT || m.Type != MEM_PRIVATE || !(m.Protect == PAGE_READWRITE || m.Protect == PAGE_EXECUTE_READWRITE)) continue;
            const uintptr_t base = uintptr_t(m.BaseAddress);
            for (size_t off = 0; off < m.RegionSize; off += (1u << 20)) {
                const size_t len = std::min<size_t>(1u << 20, m.RegionSize - off);
                buf.resize(len);
                SIZE_T got = 0;
                if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(base + off), buf.data(), len, &got) || got != len) continue;
                for (size_t i = 16; i + 8 <= len; i += 8)
                    if (clockLayout(buf.data() + i)) hits.push_back(base + off + i);
            }
        }
        return hits;
    }

    void search() {
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST);
        for (int attempt = 0; attempt < 60 && !found_.load(); ++attempt) {
            auto first = scan();
            Sleep(1000);
            // Keep the copies that moved, ticks and nanoseconds together.
            std::vector<uintptr_t> keep;
            for (auto c : first) {
                uint8_t b[20];
                SIZE_T got = 0;
                if (ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(c - 12), b, sizeof b, &got) && got == sizeof b && clockLayout(b + 12)) keep.push_back(c);
            }
            if (!keep.empty()) {
                std::lock_guard<std::mutex> lock(mutex_);
                candidates_ = keep;
                found_ = true;
                if (file_) {
                    std::fprintf(file_, "game speed: clock found (%zu copies), fixed 60 Hz game tick\n", keep.size());
                    std::fflush(file_);
                }
                return;
            }
            Sleep(9000);
        }
    }

    bool enabled_ = true;
    double freq_ = 0;
    std::atomic<bool> found_{false};
    std::mutex mutex_;
    std::vector<uintptr_t> candidates_;
    Sample start_;
    bool haveStart_ = false;
    int64_t startQpc_ = 0, lastXr_ = 0, minStep_ = 0, lastTicks_ = -1, lastMoveQpc_ = 0;
    uint64_t startFrame_ = 0, lastFrame_ = 0;
    bool stalled_ = false;
    int64_t headsetPeriod_ = 0;
    int windows_ = 0;
    FILE* file_ = nullptr;
    std::wstring settingsPath_;
    std::string vsync_, cap_;
    bool haveSettings_ = false;
};

}  // namespace evr::fork
