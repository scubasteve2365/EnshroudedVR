#pragma once
// Fork (scubasteve2365) 2026-11-13: RigA's 0.1.12 / 0.1.13 starts never found a world (EVR_AwaitWorld logged only
// await_world_enabled: the render hook never saw a View that onlineFlat::worldLike accepts). What the render call is
// handed while the mod waits, as plain text the RigA watcher sends (EnshroudedVR\logs\await_world.log, lab.json riga logs):
// every 5 s the render calls, the last View, and which of worldLike's tests it failed. Included in
// hooks/view_resource_probe.cpp after onlineFlat::worldLike (FORK_NOTES.md). Reads only, changes nothing.
#include <windows.h>
#include <atomic>
#include <cstdlib>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

namespace evr::fork::awaitdiag {
// 0.1.15: a world View without the detail-scattering owner (wrapper flag 0x40) counts as a world; EVR_FORK_WORLD_WITHOUT_DETAIL=0 off
// lab only: EVR_FORK_TEST_NO_DETAIL_BIT=1 treats every View as if its wrapper had no detail owner (RigB's worlds all have one)
inline bool testNoDetailBit() { static const bool v = [] { const char* e = std::getenv("EVR_FORK_TEST_NO_DETAIL_BIT"); return e && e[0] == '1' && !e[1]; }(); return v; }
inline uint32_t wrapperFlags(uint32_t f) { return testNoDetailBit() ? (f & ~0x40u) : f; }
inline bool worldWithoutDetail() { static const bool v = [] { const char* e = std::getenv("EVR_FORK_WORLD_WITHOUT_DETAIL"); return !(e && e[0] == '0' && !e[1]); }(); return v; }
inline std::atomic<uint64_t> calls{0}, worldLikeCalls{0}, worldBitCalls{0};
inline std::atomic<uintptr_t> lastView{0};
inline std::atomic<uint32_t> lastFeatures{0}, lastWrapperFlags{0}, lastUnknown{0};
inline std::atomic<int> lastSceneLinks{-1}, lastReadable{0};
inline std::string path;

// in the render hook, for every View the render call is handed (the caller reads it with momotori's safe read<>)
inline void seen(uintptr_t view, bool readable, uint32_t features, uint32_t unknown, uint32_t wrapperFlags, int sceneLinks) noexcept {
    calls.fetch_add(1, std::memory_order_relaxed);
    // keep the last View with the world bit on its wrapper (a world's), else the last one at all
    if (wrapperFlags & 0x40u) worldBitCalls.fetch_add(1, std::memory_order_relaxed);
    else if (worldBitCalls.load(std::memory_order_relaxed)) return;
    lastView.store(view, std::memory_order_relaxed);
    lastReadable.store(readable ? 1 : 0, std::memory_order_relaxed);
    lastFeatures.store(features, std::memory_order_relaxed);
    lastUnknown.store(unknown, std::memory_order_relaxed);
    lastWrapperFlags.store(wrapperFlags, std::memory_order_relaxed);
    lastSceneLinks.store(sceneLinks, std::memory_order_relaxed);
}
inline void accepted() noexcept { worldLikeCalls.fetch_add(1, std::memory_order_relaxed); }

inline void line(const std::string& text) {
    if (path.empty()) return;
    std::ofstream f(path, std::ios::app);
    SYSTEMTIME t{}; GetLocalTime(&t);
    char stamp[16]; std::snprintf(stamp, sizeof stamp, "%02u:%02u:%02u  ", t.wHour, t.wMinute, t.wSecond);
    f << stamp << text << '\n';
}
// once when the wait begins: the log goes to <logs>\await_world.log (the start folder's parent)
inline void begin(const std::filesystem::path& awaitFolder) {
    path = (awaitFolder.parent_path().parent_path() / "await_world.log").string();
    std::ofstream(path, std::ios::trunc) << "";
    line("waiting for a world (fork await diagnostics, every 5 s)");
}
// from the wait loop, every 5 s
inline void report() {
    char text[320];
    const uint32_t wf = lastWrapperFlags.load(), un = lastUnknown.load();
    std::snprintf(text, sizeof text,
        "render calls %llu, with the world bit %llu, world-like %llu; last view 0x%llx: readable %d, wrapper flags 0x%x (world bit 0x40 %s), features 0x%x, unknown features 0x%x, scene links back %d",
        (unsigned long long)calls.load(), (unsigned long long)worldBitCalls.load(), (unsigned long long)worldLikeCalls.load(), (unsigned long long)lastView.load(), lastReadable.load(),
        wf, (wf & 0x40u) ? "yes" : "no", lastFeatures.load(), un, lastSceneLinks.load());
    line(text);
}
}
