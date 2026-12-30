#pragma once
// Fork (scubasteve2365): a plain-text log of a VR start's first five minutes, EnshroudedVR\logs\startup.log (the last start's
// in startup.old.log), so that the log collector (which sends .log, not .jsonl) can bring back what a start reached. From the
// the headset PC black screen of 2026-11-11: the loader log stopped at "waiting for a world" and fpsVR saw no session, but the session
// states and frames were only in openxr.jsonl. Every 5 s: the OpenXR session state, frames ended, the game's own presents,
// and an OpenXR call that has been running for 2 s or more (its name and how long). Each session state change at once.
#include <windows.h>
#include <share.h>
#include <tlhelp32.h>
#include <psapi.h>
#pragma comment(lib, "psapi.lib")
#pragma comment(lib, "version.lib")

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <thread>
#include <algorithm>
#include <vector>

namespace evr::fork::startup {

inline std::atomic<int> sessionState{0};
inline std::atomic<uint64_t> xrFrames{0}, presents{0};
inline std::atomic<DWORD> presentThread{0};   // the thread of the game's last present
inline std::atomic<void*> watchLock{nullptr};   // momotori's layer-wide std::mutex (layer/diagnostic_layer.cpp), for the hang dump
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
// EVR_FORK_TEST_STALL=N (lab test of the hang stacks): the game's Nth present waits 25 s.
// The eye images as made (openxr_client.hpp at each swapchain): what the runtime asks for and what the mod uses, for the
// Performance tab's readout and the log (headset feedback 2026-11-12: "I lowered the Pimax resolution by 30%, did it change?").
inline std::atomic<uint32_t> eyeAskW{0}, eyeAskH{0}, eyeW{0}, eyeH{0};
inline std::atomic<float> eyeScale{0};
inline void noteEye(uint32_t eye, uint32_t askW, uint32_t askH, uint32_t w, uint32_t h, float scale) {
    eyeAskW = askW; eyeAskH = askH; eyeW = w; eyeH = h; eyeScale = scale;
    if (eye == 0)
        line("eye size: " + std::to_string(w) + " x " + std::to_string(h) + " per eye (the headset software asks for " + std::to_string(askW) + " x " +
             std::to_string(askH) + ", Resolution " + std::to_string(int(scale * 100 + 0.5f)) + "%)");
}
inline void onPresent() {
    const uint64_t n = ++presents;
    presentThread = GetCurrentThreadId();
    static const uint64_t stallAt = [] { const char* v = std::getenv("EVR_FORK_TEST_STALL"); return v ? std::strtoull(v, nullptr, 10) : 0ull; }();
    if (stallAt && n == stallAt) Sleep(25000);
}

// ---- Hang stacks (2026-11-12, the headset PC: 0.1.1 stopped at the game's 31st present with no OpenXR call running and no dialog).
// When the game's presents stand still, each thread is suspended in turn (one at a time, resumed at once), its stack is
// walked with the x64 unwind data into a fixed array, and only after the resume the addresses are named as module+offset.
// The game is already hung when this runs; it runs at most twice per start.
inline int walkStack(HANDLE thread, DWORD64* out, int max) {
    CONTEXT c{};
    c.ContextFlags = CONTEXT_FULL;
    if (!GetThreadContext(thread, &c)) return 0;
    int n = 0;
    __try {
        while (n < max && c.Rip) {
            out[n++] = c.Rip;
            DWORD64 base = 0;
            const PRUNTIME_FUNCTION f = RtlLookupFunctionEntry(c.Rip, &base, nullptr);
            if (!f) {                       // a leaf: the return address is on top of the stack
                c.Rip = *reinterpret_cast<const DWORD64*>(c.Rsp);
                c.Rsp += 8;
                continue;
            }
            void* handler = nullptr;
            DWORD64 frame = 0;
            RtlVirtualUnwind(UNW_FLAG_NHANDLER, base, c.Rip, f, &c, &handler, &frame, nullptr);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    return n;
}
inline std::string nameAddress(DWORD64 a) {
    HMODULE m{};
    char path[MAX_PATH]{};
    if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCSTR>(a), &m) ||
        !GetModuleFileNameA(m, path, sizeof path)) {
        char raw[32];
        std::snprintf(raw, sizeof raw, "0x%llx", static_cast<unsigned long long>(a));
        return raw;
    }
    std::string name(path);
    name = name.substr(name.find_last_of("\\/") + 1);
    char off[32];
    std::snprintf(off, sizeof off, "+0x%llx", static_cast<unsigned long long>(a - reinterpret_cast<DWORD64>(m)));
    return name + off;
}
inline std::string threadName(HANDLE thread) {
    using Get = HRESULT(WINAPI*)(HANDLE, PWSTR*);
    static const auto get = reinterpret_cast<Get>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "GetThreadDescription"));
    PWSTR w = nullptr;
    if (!get || FAILED(get(thread, &w)) || !w) return {};
    char s[128]{};
    WideCharToMultiByte(CP_UTF8, 0, w, -1, s, sizeof s - 1, nullptr, nullptr);
    LocalFree(w);
    return s;
}
// Memory and disk at this moment, one line (2026-11-12, headset feedback: the headset PC's C drive was low on space; a pagefile that cannot
// grow could hold the start). Log only. RAM free and total, commit charge and limit (RAM plus pagefile), the pagefile's
// size as the limit minus RAM, and free space on C: and on the game's drive.
inline std::string memoryText() {
    char out[512];
    MEMORYSTATUSEX m{};
    m.dwLength = sizeof m;
    PERFORMANCE_INFORMATION p{};
    p.cb = sizeof p;
    const double gb = 1024.0 * 1024.0 * 1024.0;
    const bool haveM = GlobalMemoryStatusEx(&m) != 0, haveP = GetPerformanceInfo(&p, sizeof p) != 0;
    const double page = double(p.PageSize);
    const double commit = haveP ? double(p.CommitTotal) * page / gb : 0, limit = haveP ? double(p.CommitLimit) * page / gb : 0;
    const double ramTotal = haveM ? double(m.ullTotalPhys) / gb : 0, ramFree = haveM ? double(m.ullAvailPhys) / gb : 0;
    auto freeOn = [&](const wchar_t* root) {
        ULARGE_INTEGER freeBytes{}, total{}, totalFree{};
        return GetDiskFreeSpaceExW(root, &freeBytes, &total, &totalFree) ? double(freeBytes.QuadPart) / gb : -1.0;
    };
    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    wchar_t gameRoot[4] = {exe[0] ? exe[0] : L'C', L':', L'\\', 0};
    std::snprintf(out, sizeof out,
                  "memory: RAM free %.1f of %.1f GB, commit %.1f of %.1f GB (pagefile about %.1f GB), disk free C: %.1f GB, %lc: %.1f GB",
                  ramFree, ramTotal, commit, limit, limit - ramTotal, freeOn(L"C:\\"), gameRoot[0], freeOn(gameRoot));
    return out;
}

inline void dumpStacks(const char* why) {
    line(memoryText());
    line(std::string("HANG STACKS (") + why + "), the game's present thread first; module+offset, innermost first");
    std::vector<DWORD> ids;
    const HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snap == INVALID_HANDLE_VALUE) { line("  no thread list"); return; }
    THREADENTRY32 te{sizeof te};
    for (BOOL ok = Thread32First(snap, &te); ok; ok = Thread32Next(snap, &te))
        if (te.th32OwnerProcessID == GetCurrentProcessId() && te.th32ThreadID != GetCurrentThreadId()) ids.push_back(te.th32ThreadID);
    CloseHandle(snap);
    const DWORD present = presentThread.load();
    // the headset PC 2026-11-12 (0.1.4): every waiting thread stood in _Mtx_lock on the layer's mutex and no thread on record held
    // it. The C++ runtime (14.40 and later) keeps the owner's thread id at +0x48 and the lock count at +0x4c.
    DWORD owner = 0;
    if (void* m = watchLock.load()) {
        const auto* p = static_cast<const unsigned char*>(m);
        DWORD type = 0, count = 0;
        std::memcpy(&type, p, 4); std::memcpy(&owner, p + 0x48, 4); std::memcpy(&count, p + 0x4c, 4);
        unsigned long long srw = 0;
        std::memcpy(&srw, p + 0x10, 8);
        const bool listed = std::find(ids.begin(), ids.end(), owner) != ids.end() || owner == GetCurrentThreadId();
        char t[200];
        std::snprintf(t, sizeof t, "layer lock: owner thread %lu (%s), count %lu, type %lu, lock word 0x%llx",
                      owner, owner == 0xffffffffUL || owner == 0 ? "none" : listed ? "alive, in the list below" : "NOT ALIVE: it ended while holding the lock",
                      count, type, srw);
        line(t);
    }
    std::stable_partition(ids.begin(), ids.end(), [&](DWORD id) { return id == present || id == owner; });
    for (const DWORD id : ids) {
        const HANDLE t = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_LIMITED_INFORMATION, FALSE, id);
        if (!t) continue;
        DWORD64 frames[48]{};
        const int max = id == present || id == owner ? 48 : 20;
        int n = 0;
        if (SuspendThread(t) != DWORD(-1)) {
            n = walkStack(t, frames, max);
            ResumeThread(t);
        }
        std::string text = "  thread " + std::to_string(id);
        const std::string name = threadName(t);
        if (!name.empty()) text += " \"" + name + "\"";
        if (id == present) text += " (present thread)";
        if (id == owner) text += " (holds the layer lock)";
        text += ":";
        for (int i = 0; i < n; ++i) text += " " + nameAddress(frames[i]);
        line(text);
        CloseHandle(t);
    }
    line("HANG STACKS end");
}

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
    line(memoryText());
    // The C++ runtime the layer and hooks use (a very old one can break std::mutex in builds from Visual Studio 17.10 on).
    for (const wchar_t* dll : {L"msvcp140.dll", L"vcruntime140.dll", L"vcruntime140_1.dll"}) {
        HMODULE m = GetModuleHandleW(dll);
        wchar_t path[MAX_PATH]{};
        if (!m || !GetModuleFileNameW(m, path, MAX_PATH)) continue;
        DWORD ignored = 0;
        const DWORD size = GetFileVersionInfoSizeW(path, &ignored);
        std::vector<unsigned char> info(size ? size : 1);
        VS_FIXEDFILEINFO* v = nullptr;
        UINT len = 0;
        std::string version = "?";
        if (size && GetFileVersionInfoW(path, 0, size, info.data()) && VerQueryValueW(info.data(), L"\\", reinterpret_cast<void**>(&v), &len) && v)
            version = std::to_string(HIWORD(v->dwFileVersionMS)) + "." + std::to_string(LOWORD(v->dwFileVersionMS)) + "." +
                      std::to_string(HIWORD(v->dwFileVersionLS)) + "." + std::to_string(LOWORD(v->dwFileVersionLS));
        char p8[MAX_PATH * 2]{};
        WideCharToMultiByte(CP_UTF8, 0, path, -1, p8, sizeof p8 - 1, nullptr, nullptr);
        line(std::string("C++ runtime: ") + p8 + " " + version);
    }
    std::thread([dir] {
        const int64_t start = nowMs();
        uint64_t lastPresents = 0, lastXr = 0, rateP = 0, rateX = 0;
        int64_t lastChange = start, dumpedAt = 0, lastTick = start;
        int dumps = 0;
        bool status = false;
        std::string lastBoxes;
        FILETIME c0{}, e0{}, k0{}, u0{};
        GetProcessTimes(GetCurrentProcess(), &c0, &e0, &k0, &u0);
        auto cpuOf = [](const FILETIME& k, const FILETIME& u) { return (ULARGE_INTEGER{{k.dwLowDateTime, k.dwHighDateTime}}.QuadPart + ULARGE_INTEGER{{u.dwLowDateTime, u.dwHighDateTime}}.QuadPart) / 10000.0; };
        double cpuWas = cpuOf(k0, u0);
        SYSTEM_INFO si{};
        GetSystemInfo(&si);
        for (;;) {
            std::this_thread::sleep_for(std::chrono::seconds(5));
            // After 5 minutes the same lines go on every 5 s for the whole session in status.log
            // (cheap status lines with memory, for support).
            if (!status && nowMs() - start >= 300000) {
                line("startup log ends (5 minutes); status lines go on every 5 s in status.log");
                std::FILE* s = _wfsopen((dir + L"status.log").c_str(), L"w", _SH_DENYNO);
                if (s) file = s;   // the old file stays open: another thread may be writing a line
                status = true;
            }
            const int64_t now = nowMs();
            const double secs = std::max<int64_t>(1, now - lastTick) / 1000.0;
            const uint64_t pNow = presents.load(), xNow = xrFrames.load();
            FILETIME c{}, e{}, k{}, u{};
            GetProcessTimes(GetCurrentProcess(), &c, &e, &k, &u);
            const double cpuNow = cpuOf(k, u);
            const double cpu = (cpuNow - cpuWas) / (secs * 1000.0 * std::max<DWORD>(1, si.dwNumberOfProcessors)) * 100.0;
            cpuWas = cpuNow;
            rateP = uint64_t((pNow - rateP) / secs); rateX = uint64_t((xNow - rateX) / secs);
            char rates[160];
            std::snprintf(rates, sizeof rates, ", game %llu fps, headset frames %llu fps, CPU %.0f%%", (unsigned long long)rateP, (unsigned long long)rateX, cpu);
            rateP = pNow; rateX = xNow; lastTick = now;
            std::string text = "t+" + std::to_string((now - start) / 1000) + " s: session " + stateName(sessionState.load()) + ", frames ended " +
                               std::to_string(xNow) + ", game presents " + std::to_string(pNow) + rates;
            const std::string boxes = dialogs();
            if (boxes != lastBoxes) { text += boxes.empty() ? ", the desktop dialog is gone" : ", on the desktop:" + boxes; lastBoxes = boxes; }   // only when it changes
            if (const char* cn = callName.load()) {
                const int64_t ms = nowMs() - callSince.load();
                if (ms >= 2000) text += std::string(", in OpenXR call ") + cn + " for " + std::to_string(ms) + " ms";
            }
            line(text);
            if (status || (now - start) / 1000 % 30 < 5) line("  " + memoryText());
            // Hang stacks: presents stood still 15 s after they began, or none at all 60 s in; twice at most, 30 s apart.
            const uint64_t p = pNow;
            if (p != lastPresents) { lastPresents = p; lastChange = nowMs(); }
            const int64_t still = nowMs() - lastChange;
            if (std::getenv("EVR_FORK_HANG_STACKS") && std::string(std::getenv("EVR_FORK_HANG_STACKS")) == "0") continue;
            if (dumps < 2 && (!dumps || nowMs() - dumpedAt >= 30000) && ((p && still >= 15000) || (!p && still >= 60000))) {
                ++dumps;
                dumpedAt = nowMs();
                dumpStacks(p ? "the game's presents stopped 15 s ago" : "no present in 60 s");
            }
        }
    }).detach();
}

}  // namespace evr::fork::startup
