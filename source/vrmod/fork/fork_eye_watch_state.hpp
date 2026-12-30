// Fork (scubasteve2365) 0.1.62: what the eye watch (fork_eye_watch.hpp) shares with the mod menu and the Snapshot.
#pragma once
#include <atomic>
#include <deque>
#include <mutex>
#include <string>

namespace evr::fork::eyeWatch {
inline std::atomic<bool> enabled{true};       // Developer tab > Eye watch
inline std::atomic<bool> forceDiffer{false};   // lab request eye_watch_force=1: every check counts as differing (tests the alarm)
inline std::atomic<bool> tableRecord{false};   // lab request light_trace=1: fork_light_trace.hpp runs (0.1.63: off unless asked, the tables turned out to be scratch that fills and empties every few frames)
inline std::atomic<bool> logAll{false};        // lab request eye_watch_log=1: every check goes to the log
inline std::atomic<int> fastAlarm{0};         // lab request eye_watch_fast=1: one strong check raises the alarm, and again after 20 s (0.1.70)
inline std::atomic<unsigned> alarms{0};       // raised by the watch; the menu takes each as one Snapshot
inline std::atomic<bool> heal{true};          // Eye watch "Snapshot and both eyes": draw both eyes for a moment when the eyes differ
// 0.1.80 lab: the first both-eyes moment comes this long after the alarm (environment variable EVR_FORK_HEAL_FIRST_MS, default 20000).
inline unsigned healFirstMs() noexcept { static const unsigned v = [] { const char* s = std::getenv("EVR_FORK_HEAL_FIRST_MS"); const int n = s ? std::atoi(s) : 20000; return unsigned(n < 0 ? 0 : n > 60000 ? 60000 : n); }(); return v; }
inline std::atomic<unsigned> heals{0};        // raised by the watch; the menu answers each with both eyes for 30 frames
// 0.1.69: the hooks library's after-loading record (fork_after_loading.hpp), set by the mod menu once it is found:
// its window (0 none, 1 loading, else 2 + ms since the loading ended) and a line into its file
inline std::atomic<uint64_t (*)()> loadingState{nullptr};
inline std::atomic<void (*)(const char*)> loadingNote{nullptr};
// the hooks library is a copy that goes with the world: a pointer into it is used only while a library still sits at that address
inline bool alive(const void* fn) {
    HMODULE h = nullptr;
    return fn && GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, static_cast<LPCWSTR>(fn), &h) && h;
}
inline std::mutex historyMutex;
inline std::deque<std::string> history;       // the last checks, newest last (about two minutes)
inline void remember(std::string line) {
    std::lock_guard<std::mutex> lock(historyMutex);
    history.push_back(std::move(line));
    while (history.size() > 240) history.pop_front();
}
inline std::string historyText() {
    std::lock_guard<std::mutex> lock(historyMutex);
    std::string out;
    for (const auto& l : history) out += l + "\n";
    return out;
}
}  // namespace evr::fork::eyeWatch
