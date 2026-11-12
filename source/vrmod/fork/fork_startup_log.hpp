#pragma once
// Fork (scubasteve2365): a plain-text log of a VR start's first five minutes, EnshroudedVR\logs\startup.log (the last start's
// in startup.old.log), so that RigA's watcher (which sends .log, not .jsonl) can bring back what a start reached. From the
// RigA black screen of 2026-11-11: the loader log stopped at "waiting for a world" and fpsVR saw no session, but the session
// states and frames were only in openxr.jsonl. Every 5 s: the OpenXR session state, frames ended, the game's own presents,
// and an OpenXR call that has been running for 2 s or more (its name and how long). Each session state change at once.
#include <windows.h>
#include <share.h>

#include <atomic>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <string>
#include <thread>

namespace evr::fork::startup {

inline std::atomic<int> sessionState{0};
inline std::atomic<uint64_t> xrFrames{0}, presents{0};
inline std::atomic<const char*> callName{nullptr};
inline std::atomic<int64_t> callSince{0};
inline std::FILE* file = nullptr;

inline int64_t nowMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
inline void line(const std::string& text) {
    if (!file) return;
    std::time_t t = std::time(nullptr);
    std::tm local{};
    localtime_s(&local, &t);
    char stamp[16];
    std::strftime(stamp, sizeof stamp, "%H:%M:%S", &local);
    std::fprintf(file, "%s  %s\n", stamp, text.c_str());
    std::fflush(file);
}
inline const char* stateName(int s) {
    static const char* names[] = {"unknown", "idle", "ready", "synchronized", "visible", "focused", "stopping", "loss pending", "exiting"};
    return s >= 0 && s <= 8 ? names[s] : "?";
}
inline void noteState(int s) {
    sessionState = s;
    line(std::string("session state ") + std::to_string(s) + " (" + stateName(s) + "), frames ended " + std::to_string(xrFrames.load()) +
         ", game presents " + std::to_string(presents.load()));
}
inline void note(const char* what) { line(what); }
inline void callBegin(const char* what) { callSince = nowMs(); callName = what; }
inline void callEnd() { callName = nullptr; }

// The game's own windows on the desktop that are dialogs (class #32770: a message box and the like), with their text: a
// start held by a box on the desktop shows nothing in the headset.
inline std::string dialogs() {
    struct Found { std::string text; };
    Found found;
    EnumWindows([](HWND w, LPARAM p) -> BOOL {
        DWORD pid = 0;
        GetWindowThreadProcessId(w, &pid);
        if (pid != GetCurrentProcessId() || !IsWindowVisible(w)) return TRUE;
        char cls[64]{}, title[256]{};
        GetClassNameA(w, cls, sizeof cls);
        if (std::string(cls) != "#32770") return TRUE;
        GetWindowTextA(w, title, sizeof title);
        auto& f = *reinterpret_cast<Found*>(p);
        f.text += std::string(" [dialog \"") + title + "\":";
        EnumChildWindows(w, [](HWND c, LPARAM q) -> BOOL {
            char k[32]{}, t[512]{};
            GetClassNameA(c, k, sizeof k);
            GetWindowTextA(c, t, sizeof t);
            if (t[0]) *reinterpret_cast<std::string*>(q) += std::string(" \"") + t + "\"";
            return TRUE;
        }, reinterpret_cast<LPARAM>(&f.text));
        f.text += "]";
        return TRUE;
    }, reinterpret_cast<LPARAM>(&found));
    return found.text;
}

inline void begin() {
    static std::atomic<bool> once{false};
    if (once.exchange(true)) return;
    wchar_t exe[MAX_PATH * 2]{};
    const DWORD n = GetModuleFileNameW(nullptr, exe, DWORD(std::size(exe)));
    if (!n || n >= std::size(exe)) return;
    std::wstring dir(exe);
    dir = dir.substr(0, dir.find_last_of(L"\\/")) + L"\\EnshroudedVR\\logs\\";
    MoveFileExW((dir + L"startup.log").c_str(), (dir + L"startup.old.log").c_str(), MOVEFILE_REPLACE_EXISTING);
    file = _wfsopen((dir + L"startup.log").c_str(), L"w", _SH_DENYNO);
    if (!file) return;
    line("VR start (fork startup log): the first 5 minutes, every 5 s");
    std::thread([] {
        const int64_t start = nowMs();
        while (nowMs() - start < 300000) {
            std::this_thread::sleep_for(std::chrono::seconds(5));
            std::string text = "t+" + std::to_string((nowMs() - start) / 1000) + " s: session " + stateName(sessionState.load()) + ", frames ended " +
                               std::to_string(xrFrames.load()) + ", game presents " + std::to_string(presents.load());
            const std::string boxes = dialogs();
            if (!boxes.empty()) text += ", on the desktop:" + boxes;
            if (const char* c = callName.load()) {
                const int64_t ms = nowMs() - callSince.load();
                if (ms >= 2000) text += std::string(", in OpenXR call ") + c + " for " + std::to_string(ms) + " ms";
            }
            line(text);
        }
        line("startup log ends (5 minutes)");
    }).detach();
}

}  // namespace evr::fork::startup
