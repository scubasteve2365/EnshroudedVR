#pragma once
// Fork (scubasteve2365), baseline item C2: PlayStation pads for the mod's own controls.
// Ported from RiftApartVR mod/src/dualsense.inc (Copyright (c) 2026 scubasteve2365, MIT), with the DS4 layout added.
//
// Enshrouded reads a DS4 or DualSense itself (the exe carries the DirectInput product IDs 05c4054c and 0ce6054c, DualSense
// touch gestures, adaptive triggers and the pad speaker), so gameplay needs nothing from the mod. But the mod's own controls
// read XInput: the mod menu (both sticks 0.5 s) and momotori's VR panel in the start menu (LT view reset, R3 pitch lock,
// RT view, L3 bug report). A PlayStation pad read by the game over HID never shows up there. With Steam Input on, the pad
// is an XInput pad anyway and this reader only adds the same presses again.
//
// Reading: the mod opens the pad's HID device itself (shared, read only) on its own thread; Windows gives every open handle
// a copy of each input report, so this takes nothing from the game. Report layouts (public, as in Linux hid-playstation):
//   DualSense USB 0x01 (64 bytes) and Bluetooth 0x31: LX at 1 (USB) or 2 (BT), LY +1, RX +2, RY +3, L2 +4, R2 +5,
//     hat and face +7, shoulders and sticks +8, PS +9.
//   DualSense Bluetooth 0x01 before full mode (10 bytes), DS4 USB 0x01 (64 bytes), DS4 Bluetooth 0x11: the short layout,
//     LX at 1 (3 for DS4 0x11), LY +1, RX +2, RY +3, hat and face +4, shoulders and sticks +5, PS +6, L2 +7, R2 +8.
// Blocking while the mod menu is open: the game's own reads of the pad (CreateFileW on a Sony pad path, then ReadFile,
// and GetOverlappedResult for overlapped reads) get a neutral report: sticks centred, buttons and triggers released.
#include <windows.h>
#include <setupapi.h>
#include <hidsdi.h>
#include <MinHook.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <vector>
#pragma comment(lib, "setupapi.lib")
#pragma comment(lib, "hid.lib")

namespace evr::fork::ds {

using LogFn = void (*)(const char*);
inline std::atomic<LogFn> log{nullptr};
inline void say(const char* fmt, ...) {
    const LogFn f = log.load();
    if (!f) return;
    char line[512];
    va_list a;
    va_start(a, fmt);
    vsnprintf(line, sizeof line, fmt, a);
    va_end(a);
    f(line);
}

struct State {
    uint16_t buttons = 0;  // XInput bits
    uint8_t lt = 0, rt = 0;
    int16_t lx = 0, ly = 0;
};
inline std::atomic<uint64_t> packed{0};
inline std::atomic<ULONGLONG> at{0};
inline std::atomic<bool> connected{false}, blockGame{false}, isDs4{false};
inline std::atomic<uint32_t> gameReads{0}, gamePending{0}, gameBlanked{0}, gameHandles{0};

inline uint64_t pack(uint16_t b, uint8_t lt, uint8_t rt, int8_t lx, int8_t ly) {
    return uint64_t(b) | uint64_t(lt) << 16 | uint64_t(rt) << 24 | uint64_t(uint8_t(lx)) << 32 | uint64_t(uint8_t(ly)) << 40;
}
inline bool read(State& out) {
    const ULONGLONG t = at.load();
    if (!connected.load() || !t || GetTickCount64() - t > 500) return false;
    const uint64_t p = packed.load();
    out.buttons = uint16_t(p & 0xffff);
    out.lt = uint8_t(p >> 16);
    out.rt = uint8_t(p >> 24);
    out.lx = int16_t(int8_t(p >> 32) * 256);
    out.ly = int16_t(int8_t(p >> 40) * 256);
    return true;
}

// Where the fields sit in report r of n bytes. False for reports we do not know.
struct Layout {
    int off = 0;
    bool shortForm = false;
};
inline bool layout(const uint8_t* r, DWORD n, bool ds4, Layout& l) {
    if (ds4) {
        if (r[0] == 0x01 && n >= 10) l = {1, true};
        else if (r[0] == 0x11 && n >= 12) l = {3, true};
        else return false;
        return true;
    }
    if (r[0] == 0x01 && n >= 64 && n < 78) l = {1, false};   // USB; 78 bytes is Bluetooth's simple report, padded
    else if (r[0] == 0x31 && n >= 64) l = {2, false};
    else if (r[0] == 0x01 && n >= 10) l = {1, true};
    else return false;
    return true;
}

inline bool decode(const uint8_t* r, DWORD n, bool ds4, State& s) {
    Layout l;
    if (!layout(r, n, ds4, l)) return false;
    const int o = l.off;
    const uint8_t b0 = l.shortForm ? r[o + 4] : r[o + 7], b1 = l.shortForm ? r[o + 5] : r[o + 8];
    s.lt = l.shortForm ? r[o + 7] : r[o + 4];
    s.rt = l.shortForm ? r[o + 8] : r[o + 5];
    s.lx = int16_t(int8_t(r[o] - 128) * 256);
    s.ly = int16_t(int8_t(127 - r[o + 1]) * 256);  // up is positive, as XInput
    uint16_t b = 0;
    switch (b0 & 0x0f) {
    case 0: b |= 1; break;
    case 1: b |= 1 | 8; break;
    case 2: b |= 8; break;
    case 3: b |= 2 | 8; break;
    case 4: b |= 2; break;
    case 5: b |= 2 | 4; break;
    case 6: b |= 4; break;
    case 7: b |= 1 | 4; break;
    default: break;
    }
    if (b0 & 0x10) b |= 0x4000;  // Square = X
    if (b0 & 0x20) b |= 0x1000;  // Cross = A
    if (b0 & 0x40) b |= 0x2000;  // Circle = B
    if (b0 & 0x80) b |= 0x8000;  // Triangle = Y
    if (b1 & 0x01) b |= 0x100;   // L1
    if (b1 & 0x02) b |= 0x200;   // R1
    if (b1 & 0x10) b |= 0x20;    // Create / Share = Back
    if (b1 & 0x20) b |= 0x10;    // Options = Start
    if (b1 & 0x40) b |= 0x40;    // L3
    if (b1 & 0x80) b |= 0x80;    // R3
    s.buttons = b;
    return true;
}

// A neutral report in place: sticks centred, hat released, buttons and triggers zero. Motion, touch and battery left alone.
inline void blank(uint8_t* r, DWORD n, bool ds4) {
    Layout l;
    if (!layout(r, n, ds4, l)) return;
    const int o = l.off;
    r[o] = r[o + 1] = r[o + 2] = r[o + 3] = 0x80;
    if (l.shortForm) {
        r[o + 4] = 0x08;
        r[o + 5] = 0;
        r[o + 6] &= 0xfc;
        r[o + 7] = r[o + 8] = 0;
    } else {
        r[o + 4] = r[o + 5] = 0;
        r[o + 7] = 0x08;
        r[o + 8] = 0;
        r[o + 9] &= 0xf8;
    }
    ++gameBlanked;
}

// USB paths read vid_054c&pid_0ce6, Bluetooth ones vid&0002054c_pid&0ce6.
// 0 not a Sony pad, 1 DualSense (0ce6) or DualSense Edge (0df2), 2 DS4 (05c4, 09cc)
inline int padKind(const wchar_t* p) {
    if (!p) return 0;
    std::wstring s(p);
    for (auto& c : s) c = wchar_t(towlower(c));
    const auto has = [&](const wchar_t* t) { return s.find(t) != std::wstring::npos; };
    if (!has(L"vid_054c") && !has(L"vid&0002054c")) return 0;
    if (has(L"pid_0ce6") || has(L"pid_0df2") || has(L"pid&0ce6") || has(L"pid&0df2")) return 1;
    if (has(L"pid_05c4") || has(L"pid_09cc") || has(L"pid&05c4") || has(L"pid&09cc")) return 2;
    return 0;
}

// ---- the game's reads ----
using CreateFileWFn = HANDLE(WINAPI*)(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
using ReadFileFn = BOOL(WINAPI*)(HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED);
using GetOverlappedResultFn = BOOL(WINAPI*)(HANDLE, LPOVERLAPPED, LPDWORD, BOOL);
inline CreateFileWFn origCreateFileW = nullptr;
inline ReadFileFn origReadFile = nullptr;
inline GetOverlappedResultFn origGetOverlapped = nullptr;
inline std::mutex lock;
inline std::map<HANDLE, bool> handles;  // the game's pad handles, true for a DS4
inline std::map<LPOVERLAPPED, std::pair<uint8_t*, bool>> pending;

inline HANDLE WINAPI hookCreateFileW(LPCWSTR path, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES sa, DWORD disp, DWORD flags, HANDLE tmpl) {
    const HANDLE h = origCreateFileW(path, access, share, sa, disp, flags, tmpl);
    const int kind = h != INVALID_HANDLE_VALUE ? padKind(path) : 0;
    if (kind) {
        {
            std::lock_guard<std::mutex> l(lock);
            handles[h] = kind == 2;
        }
        ++gameHandles;
        say("PlayStation pad: the game opened %ls, access %#lx share %#lx flags %#lx", path, access, share, flags);
    }
    return h;
}
inline int gameHandle(HANDLE h) {  // 0 no, 1 DualSense, 2 DS4
    if (!gameHandles.load()) return 0;
    std::lock_guard<std::mutex> l(lock);
    const auto it = handles.find(h);
    return it == handles.end() ? 0 : it->second ? 2 : 1;
}
inline BOOL WINAPI hookReadFile(HANDLE h, LPVOID buf, DWORD n, LPDWORD got, LPOVERLAPPED ov) {
    const BOOL ok = origReadFile(h, buf, n, got, ov);
    if (!buf) return ok;
    const int kind = gameHandle(h);
    if (!kind) return ok;
    const DWORD error = GetLastError();
    ++gameReads;
    if (ok) {
        const DWORD m = got ? *got : n;
        if (blockGame.load() && m) blank(static_cast<uint8_t*>(buf), m, kind == 2);
    } else if (ov && error == ERROR_IO_PENDING) {
        ++gamePending;
        std::lock_guard<std::mutex> l(lock);
        pending[ov] = {static_cast<uint8_t*>(buf), kind == 2};
    }
    SetLastError(error);
    return ok;
}
inline BOOL WINAPI hookGetOverlapped(HANDLE h, LPOVERLAPPED ov, LPDWORD got, BOOL wait) {
    const BOOL ok = origGetOverlapped(h, ov, got, wait);
    if (ok && ov && gameHandles.load()) {
        const DWORD error = GetLastError();
        std::pair<uint8_t*, bool> buf{nullptr, false};
        {
            std::lock_guard<std::mutex> l(lock);
            const auto it = pending.find(ov);
            if (it != pending.end()) {
                buf = it->second;
                pending.erase(it);
            }
        }
        if (buf.first && blockGame.load() && got && *got) blank(buf.first, *got, buf.second);
        SetLastError(error);
    }
    return ok;
}

// ---- the mod's own read ----
inline std::wstring find(int& kind) {
    GUID hid;
    HidD_GetHidGuid(&hid);
    HDEVINFO set = SetupDiGetClassDevsW(&hid, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    if (set == INVALID_HANDLE_VALUE) return L"";
    std::wstring found;
    SP_DEVICE_INTERFACE_DATA d{sizeof(d)};
    for (DWORD i = 0; found.empty() && SetupDiEnumDeviceInterfaces(set, nullptr, &hid, i, &d); ++i) {
        DWORD need = 0;
        SetupDiGetDeviceInterfaceDetailW(set, &d, nullptr, 0, &need, nullptr);
        std::vector<uint8_t> mem(need + 8);
        auto* det = reinterpret_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_W*>(mem.data());
        det->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);
        if (SetupDiGetDeviceInterfaceDetailW(set, &d, det, need, nullptr, nullptr) && (kind = padKind(det->DevicePath)) != 0) found = det->DevicePath;
    }
    SetupDiDestroyDeviceInfoList(set);
    return found;
}

inline DWORD WINAPI thread(void*) {
    bool toldNone = false;
    for (;;) {
        int kind = 0;
        const std::wstring path = find(kind);
        if (path.empty()) {
            connected = false;
            if (!toldNone) say("PlayStation pad: none found (checked every 2 s)");
            toldNone = true;
            Sleep(2000);
            continue;
        }
        toldNone = false;
        const CreateFileWFn create = origCreateFileW ? origCreateFileW : &CreateFileW;
        const ReadFileFn readFile = origReadFile ? origReadFile : &ReadFile;
        HANDLE h = create(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
        if (h == INVALID_HANDLE_VALUE) {
            static int told = 0;
            if (told++ < 3) say("PlayStation pad: found %ls but could not open it (%lu)", path.c_str(), GetLastError());
            Sleep(3000);
            continue;
        }
        HIDP_CAPS caps{};
        PHIDP_PREPARSED_DATA pp = nullptr;
        if (HidD_GetPreparsedData(h, &pp)) {
            HidP_GetCaps(pp, &caps);
            HidD_FreePreparsedData(pp);
        }
        const bool ds4 = kind == 2;
        isDs4 = ds4;
        say("PlayStation pad: the mod reads %ls (%s), input report %u bytes", path.c_str(), ds4 ? "DS4" : "DualSense", caps.InputReportByteLength);
        connected = true;
        std::vector<uint8_t> r(std::max<USHORT>(caps.InputReportByteLength, 128));
        uint16_t lastButtons = 0xffff;
        int changes = 0, unknown = 0;
        uint8_t lastId = 0;
        DWORD lastLen = 0;
        for (;;) {
            DWORD n = 0;
            if (!readFile(h, r.data(), DWORD(r.size()), &n, nullptr)) {
                say("PlayStation pad: read ended (%lu)", GetLastError());
                break;
            }
            if (r[0] != lastId || n != lastLen) {
                lastId = r[0];
                lastLen = n;
                say("PlayStation pad: report id %#x, %lu bytes", r[0], n);
            }
            State s;
            if (!decode(r.data(), n, ds4, s)) {
                if (unknown++ < 5) say("PlayStation pad: unknown report id %#x, %lu bytes", r[0], n);
                continue;
            }
            packed = pack(s.buttons, s.lt, s.rt, int8_t(s.lx / 256), int8_t(s.ly / 256));
            at = GetTickCount64();
            if (s.buttons != lastButtons && changes < 200) {
                ++changes;
                say("PlayStation pad: buttons %#06x L2 %u R2 %u left stick %d %d", s.buttons, s.lt, s.rt, s.lx / 256, s.ly / 256);
                lastButtons = s.buttons;
            }
        }
        connected = false;
        CloseHandle(h);
        Sleep(1000);
    }
}

// MinHook must be initialised by the caller. Off: [Environment] EVR_FORK_PLAYSTATION=0.
inline void install() {
    char v[8]{};
    if (GetEnvironmentVariableA("EVR_FORK_PLAYSTATION", v, sizeof v) == 1 && v[0] == '0') {
        say("PlayStation pad: off (EVR_FORK_PLAYSTATION=0)");
        return;
    }
    HMODULE k = GetModuleHandleW(L"kernelbase.dll");
    if (!k) k = GetModuleHandleW(L"kernel32.dll");
    void* c = reinterpret_cast<void*>(GetProcAddress(k, "CreateFileW"));
    void* r = reinterpret_cast<void*>(GetProcAddress(k, "ReadFile"));
    void* g = reinterpret_cast<void*>(GetProcAddress(k, "GetOverlappedResult"));
    const MH_STATUS a = c ? MH_CreateHook(c, reinterpret_cast<void*>(&hookCreateFileW), reinterpret_cast<void**>(&origCreateFileW)) : MH_ERROR_FUNCTION_NOT_FOUND;
    const MH_STATUS b = r ? MH_CreateHook(r, reinterpret_cast<void*>(&hookReadFile), reinterpret_cast<void**>(&origReadFile)) : MH_ERROR_FUNCTION_NOT_FOUND;
    const MH_STATUS d = g ? MH_CreateHook(g, reinterpret_cast<void*>(&hookGetOverlapped), reinterpret_cast<void**>(&origGetOverlapped)) : MH_ERROR_FUNCTION_NOT_FOUND;
    if (a == MH_OK) MH_EnableHook(c);
    if (b == MH_OK) MH_EnableHook(r);
    if (d == MH_OK) MH_EnableHook(g);
    say("PlayStation pad hooks: CreateFileW %s, ReadFile %s, GetOverlappedResult %s", MH_StatusToString(a), MH_StatusToString(b), MH_StatusToString(d));
    CreateThread(nullptr, 0, thread, nullptr, 0, nullptr);
}

}  // namespace evr::fork::ds
