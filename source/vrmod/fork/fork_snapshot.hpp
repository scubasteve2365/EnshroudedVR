#pragma once
// Fork (scubasteve2365): snapshot tools in the mod menu's Developer tab.
// Built on momotori's eye history (include/evr/eye_history.hpp):
// it keeps both eyes at half size every 0.5 s for the last 10 s, and evrSaveEyeHistory() writes them as
// native-xr/frame-<n>-eye-<e>.ppm in the start's log folder. Here, after the menu has closed:
//   - Snapshot: one pair, about 1.5 s after closing.
//   - Snapshot series: 5 pairs 1 s apart, from 3 s after closing (saved 8 s after closing, pairs 7, 6, 5, 4 and 3 s in).
// Each pair becomes one JPEG, left eye | right eye, in EnshroudedVR\snaps\ and is listed in snaps\index.txt. The .ppm files of the save are deleted afterwards (about 11 MB each).
#include "fork_eye_watch_state.hpp"
#include <windows.h>
#include <wincodec.h>
#include <psapi.h>
#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "ole32.lib")
#ifdef small
#undef small   // rpcndr.h (through wincodec.h) defines small as char; the menu fonts use the name
#endif

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <fstream>
#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include "fork_version.hpp"

namespace evr::fork::snapshot {

inline std::atomic<bool> busy{false};

inline std::wstring modFolder() {
    wchar_t exe[MAX_PATH * 2]{};
    GetModuleFileNameW(nullptr, exe, DWORD(std::size(exe)));
    std::wstring d(exe);
    return d.substr(0, d.find_last_of(L"\\/")) + L"\\EnshroudedVR";
}
inline std::wstring newestStartFolder() {
    const std::wstring logs = modFolder() + L"\\logs";
    std::vector<std::wstring> f;
    WIN32_FIND_DATAW d{};
    const HANDLE h = FindFirstFileW((logs + L"\\20*").c_str(), &d);
    if (h == INVALID_HANDLE_VALUE) return {};
    do if (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) f.push_back(d.cFileName); while (FindNextFileW(h, &d));
    FindClose(h);
    if (f.empty()) return {};
    std::sort(f.begin(), f.end());
    return logs + L"\\" + f.back() + L"\\native-xr";
}
inline bool readPpm(const std::wstring& path, uint32_t& w, uint32_t& h, std::vector<uint8_t>& rgb) {
    std::ifstream in(path, std::ios::binary);
    std::string magic;
    int max = 0;
    if (!(in >> magic >> w >> h >> max) || magic != "P6" || max != 255 || !w || !h || w > 16384 || h > 16384) return false;
    in.get();
    rgb.resize(size_t(w) * h * 3);
    return bool(in.read(reinterpret_cast<char*>(rgb.data()), std::streamsize(rgb.size())));
}
// Left | right side by side, as a JPEG (WIC, quality 0.9; `quality` 0.95 for the Snapshot) or, png true, a PNG (lossless).
inline bool writePair(const std::wstring& path, uint32_t w, uint32_t h, const std::vector<uint8_t>& l, const std::vector<uint8_t>& r, bool png = false, float quality = 0.9f) {
    const uint32_t W = w * 2;
    std::vector<uint8_t> bgr(size_t(W) * h * 3);
    for (uint32_t y = 0; y < h; ++y)
        for (uint32_t x = 0; x < W; ++x) {
            const auto& src = x < w ? l : r;
            const size_t s = (size_t(y) * w + (x % w)) * 3, d = (size_t(y) * W + x) * 3;
            bgr[d] = src[s + 2]; bgr[d + 1] = src[s + 1]; bgr[d + 2] = src[s];
        }
    IWICImagingFactory* factory = nullptr;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory)))) return false;
    bool ok = false;
    IWICStream* stream = nullptr;
    IWICBitmapEncoder* encoder = nullptr;
    IWICBitmapFrameEncode* frame = nullptr;
    IPropertyBag2* bag = nullptr;
    if (SUCCEEDED(factory->CreateStream(&stream)) && SUCCEEDED(stream->InitializeFromFilename(path.c_str(), GENERIC_WRITE)) &&
        SUCCEEDED(factory->CreateEncoder(png ? GUID_ContainerFormatPng : GUID_ContainerFormatJpeg, nullptr, &encoder)) && SUCCEEDED(encoder->Initialize(stream, WICBitmapEncoderNoCache)) &&
        SUCCEEDED(encoder->CreateNewFrame(&frame, &bag))) {
        if (!png) {
            PROPBAG2 option{};
            option.pstrName = const_cast<LPOLESTR>(L"ImageQuality");
            VARIANT value{};
            value.vt = VT_R4;
            value.fltVal = quality;
            bag->Write(1, &option, &value);
        }
        WICPixelFormatGUID format = GUID_WICPixelFormat24bppBGR;
        ok = SUCCEEDED(frame->Initialize(bag)) && SUCCEEDED(frame->SetSize(W, h)) && SUCCEEDED(frame->SetPixelFormat(&format)) &&
             format == GUID_WICPixelFormat24bppBGR && SUCCEEDED(frame->WritePixels(h, W * 3, UINT(bgr.size()), bgr.data())) &&
             SUCCEEDED(frame->Commit()) && SUCCEEDED(encoder->Commit());
    }
    if (bag) bag->Release();
    if (frame) frame->Release();
    if (encoder) encoder->Release();
    if (stream) stream->Release();
    factory->Release();
    return ok;
}

// The HUD picture (momotori's UI image, its own quad layer: not in the eyes) as a PNG with its transparency (png) or a JPEG over
// black (the UI's colours are premultiplied, so over black they are as they are). rgba: premultiplied sRGB bytes.
inline bool writeHud(const std::wstring& path, uint32_t w, uint32_t h, const std::vector<uint8_t>& rgba, bool png) {
    std::vector<uint8_t> px(size_t(w) * h * (png ? 4 : 3));
    for (size_t i = 0, n = size_t(w) * h; i < n; ++i) {
        const uint8_t r = rgba[i * 4], g = rgba[i * 4 + 1], b = rgba[i * 4 + 2], a = rgba[i * 4 + 3];
        if (png) {
            const auto un = [a](uint8_t c) { return uint8_t(a ? std::min(255, int(c) * 255 / int(a)) : 0); };
            px[i * 4] = un(b); px[i * 4 + 1] = un(g); px[i * 4 + 2] = un(r); px[i * 4 + 3] = a;
        } else { px[i * 3] = b; px[i * 3 + 1] = g; px[i * 3 + 2] = r; }
    }
    IWICImagingFactory* factory = nullptr;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory)))) return false;
    bool ok = false;
    IWICStream* stream = nullptr;
    IWICBitmapEncoder* encoder = nullptr;
    IWICBitmapFrameEncode* frame = nullptr;
    IPropertyBag2* bag = nullptr;
    if (SUCCEEDED(factory->CreateStream(&stream)) && SUCCEEDED(stream->InitializeFromFilename(path.c_str(), GENERIC_WRITE)) &&
        SUCCEEDED(factory->CreateEncoder(png ? GUID_ContainerFormatPng : GUID_ContainerFormatJpeg, nullptr, &encoder)) &&
        SUCCEEDED(encoder->Initialize(stream, WICBitmapEncoderNoCache)) && SUCCEEDED(encoder->CreateNewFrame(&frame, &bag))) {
        WICPixelFormatGUID format = png ? GUID_WICPixelFormat32bppBGRA : GUID_WICPixelFormat24bppBGR;
        const WICPixelFormatGUID wanted = format;
        const UINT stride = w * (png ? 4 : 3);
        ok = SUCCEEDED(frame->Initialize(bag)) && SUCCEEDED(frame->SetSize(w, h)) && SUCCEEDED(frame->SetPixelFormat(&format)) && format == wanted &&
             SUCCEEDED(frame->WritePixels(h, stride, UINT(px.size()), px.data())) && SUCCEEDED(frame->Commit()) && SUCCEEDED(encoder->Commit());
    }
    if (bag) bag->Release();
    if (frame) frame->Release();
    if (encoder) encoder->Release();
    if (stream) stream->Release();
    factory->Release();
    return ok;
}
inline bool readUi(const std::wstring& path, uint32_t& w, uint32_t& h, std::vector<uint8_t>& rgba) {
    std::ifstream in(path, std::ios::binary);
    std::string tag;
    if (!(in >> tag >> w >> h) || tag != "EVRUI" || !w || !h || w > 8192 || h > 8192) return false;
    in.get();
    rgba.resize(size_t(w) * h * 4);
    return bool(in.read(reinterpret_cast<char*>(rgba.data()), std::streamsize(rgba.size())));
}

// 0.1.61 black box 3: the light fault in Rebuilt Stereo (one small light's shadow wrong in one eye) comes and goes, and
// what led up to it was not in a Snapshot. After a Snapshot two more text files are written beside the pictures:
//   <snap>-events.txt   from the hooks' event file of the world being played (logs\<start>\world-N-vr\r
//                       view-resource-probe.jsonl): every line that names a failure, the game's own View frames, the
//                       effects' owner, the light and shadow lists, lends, jumps and the fork's own events, then the
//                       file's last 400 lines as they are
//   <snap>-menu.txt     the menu log so far (what was changed, and when)
// Files are opened for reading with full sharing, and only when the button was pressed.
inline bool readShared(const std::wstring& path, std::string& out, uint64_t most) {
    const HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size{};
    bool ok = GetFileSizeEx(f, &size) != 0;
    if (ok) {
        uint64_t take = uint64_t(size.QuadPart);
        if (take > most) {   // a very long session: the newest part only
            LARGE_INTEGER at{};
            at.QuadPart = LONGLONG(take - most);
            ok = SetFilePointerEx(f, at, nullptr, FILE_BEGIN) != 0;
            take = most;
        }
        out.resize(size_t(take));
        size_t got = 0;
        while (ok && got < out.size()) {
            DWORD n = 0;
            if (!ReadFile(f, out.data() + got, DWORD(std::min<size_t>(out.size() - got, 1u << 20)), &n, nullptr) || !n) break;
            got += n;
        }
        out.resize(got);
    }
    CloseHandle(f);
    return ok;
}
inline bool writeEvents(const std::wstring& nativeXr, const std::wstring& base) {
    if (nativeXr.empty()) return false;
    const std::wstring start = nativeXr.substr(0, nativeXr.find_last_of(L"\\/"));
    std::wstring best;
    FILETIME bestTime{};
    WIN32_FIND_DATAW d{};
    const HANDLE h = FindFirstFileW((start + L"\\world-*-vr").c_str(), &d);
    if (h == INVALID_HANDLE_VALUE) return false;
    do {
        if (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            const std::wstring f = start + L"\\" + d.cFileName + L"\\view-resource-probe.jsonl";
            WIN32_FILE_ATTRIBUTE_DATA a{};
            if (GetFileAttributesExW(f.c_str(), GetFileExInfoStandard, &a) && (best.empty() || CompareFileTime(&a.ftCreationTime, &bestTime) > 0)) {
                best = f;
                bestTime = a.ftCreationTime;
            }
        }
    } while (FindNextFileW(h, &d));
    FindClose(h);
    std::string all;
    if (best.empty() || !readShared(best, all, 96ull << 20)) return false;
    static const char* const keep[] = {"fail", "reject", "differ", "error", "exception", "\"event\":\"fork_", "refresh", "jump", "loading", "owner", "lent",
                                       "lend", "light", "shadow", "vfx", "desktop_", "streaming", "alternate", "stereo", "warmup", "session_"};
    static const char* const drop[] = {"fork_submit_timing", "cpu_frame_timing", "fork_gpu_timing"};
    std::vector<std::pair<size_t, size_t>> lines;   // start, length
    for (size_t p = 0; p < all.size();) {
        size_t e = all.find('\n', p);
        if (e == std::string::npos) e = all.size();
        lines.emplace_back(p, e - p);
        p = e + 1;
    }
    const size_t tail = lines.size() > 400 ? lines.size() - 400 : 0;
    std::string chosen;
    size_t kept = 0;
    for (size_t i = 0; i < tail; ++i) {
        const std::string_view l(all.data() + lines[i].first, lines[i].second);
        if (l.size() > 4000) continue;
        bool want = false, noise = false;
        for (const char* k : keep) if (l.find(k) != std::string_view::npos) { want = true; break; }
        for (const char* k : drop) if (l.find(k) != std::string_view::npos) { noise = true; break; }
        if (!want || noise) continue;
        chosen.append(l);
        chosen.push_back('\n');
        ++kept;
    }
    if (chosen.size() > (6u << 20)) {   // bounded: the first megabyte and the newest five
        const size_t cut = chosen.find('\n', chosen.size() - (5u << 20));
        chosen = chosen.substr(0, chosen.rfind('\n', 1u << 20) + 1) + "[... lines left out ...]\n" + chosen.substr(cut == std::string::npos ? chosen.size() : cut + 1);
    }
    std::ofstream out(base + L"-events.txt", std::ios::binary);
    if (!out) return false;
    const std::string name(best.begin() + long(start.size()) + 1, best.end());
    out << "Enshrouded VR " << evr::fork::kVersion << " black box 3: events of " << name << " (" << all.size() << " bytes read, " << lines.size() << " lines, " << kept
        << " chosen)\n[chosen lines, oldest first]\n" << chosen << "[the last " << (lines.size() - tail) << " lines as they are]\n";
    for (size_t i = tail; i < lines.size(); ++i) {
        out.write(all.data() + lines[i].first, std::streamsize(std::min<size_t>(lines[i].second, 4000)));
        out.put('\n');
    }
    return bool(out);
}
inline bool writeMenuLog(const std::wstring& base) {
    std::string all;
    if (!readShared(modFolder() + L"\\logs\\mod_menu.log", all, 4ull << 20) || all.empty()) return false;
    std::ofstream out(base + L"-menu.txt", std::ios::binary);
    out << all;
    return bool(out);
}

// 2026-11-16 (headset feedback: "a snapshot button that saves the current eye picture, so I can show you things"): both eyes of one
// frame at full size, as the headset got them (fork_eye_snap.hpp, Native and Alternate eye alike), about half a second after
// the menu closes. snaps\snap-<time>.png (lossless, for the player), .jpg (what the log collector may send to the lab: it takes
// .jpg from the game folder, not .png) and .txt (the build, the mod's settings file and the game's graphics settings),
// listed in snaps\index.txt. Nothing runs on the GPU or reads back until the button is pressed.
inline void startEyeSnap(std::function<void(const std::string&)> say) {
    if (busy.exchange(true)) { say("snapshot: one is still being saved"); return; }
    std::thread([say] {
        CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        std::string result;
        try {
            std::this_thread::sleep_for(std::chrono::milliseconds(500));   // the menu's panel is gone
            HMODULE self = nullptr;
            GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&startEyeSnap), &self);
            using Ask = void (*)();
            using Done = uint64_t (*)();
            const auto ask = self ? reinterpret_cast<Ask>(GetProcAddress(self, "evrForkEyeSnap")) : nullptr;
            const auto done = self ? reinterpret_cast<Done>(GetProcAddress(self, "evrForkEyeSnapDone")) : nullptr;
            const auto uiDone = self ? reinterpret_cast<Done>(GetProcAddress(self, "evrForkEyeSnapUiDone")) : nullptr;
            if (!ask || !done) throw std::runtime_error("the eye snapshot is not in this build");
            const uint64_t before = done();
            const uint64_t uiBefore = uiDone ? uiDone() : 0;
            const auto askLights = self ? reinterpret_cast<Ask>(GetProcAddress(self, "evrForkLightSnap")) : nullptr;   // 0.1.62: fork_light_snap.hpp
            if (askLights) askLights();
            ask();
            for (int i = 0; i < 200 && done() == before; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(50));
            if (done() == before) throw std::runtime_error("no eye pictures in 10 s (no VR world running?)");
            const std::wstring dir = newestStartFolder();
            uint32_t w0 = 0, h0 = 0, w1 = 0, h1 = 0;
            std::vector<uint8_t> l, r;
            if (!readPpm(dir + L"\\eyesnap-eye-0.ppm", w0, h0, l) || !readPpm(dir + L"\\eyesnap-eye-1.ppm", w1, h1, r) || w0 != w1 || h0 != h1)
                throw std::runtime_error("the eye pictures could not be read");
            const std::wstring snaps = modFolder() + L"\\snaps";
            CreateDirectoryW(snaps.c_str(), nullptr);
            SYSTEMTIME t{};
            GetLocalTime(&t);
            wchar_t stamp[32];
            swprintf_s(stamp, L"%04d%02d%02d-%02d%02d%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
            const std::wstring base = snaps + L"\\snap-" + stamp;
            const bool png = writePair(base + L".png", w0, h0, l, r, true);
            const bool jpg = writePair(base + L".jpg", w0, h0, l, r, false, 0.95f);
            // the HUD: momotori's UI image (its own quad layer in the headset; the mod menu is not in it), when the frame had one
            bool hud = false;
            for (int i = 0; uiDone && i < 40 && uiDone() == uiBefore; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(50));
            if (uiDone && uiDone() != uiBefore) {
                uint32_t uw = 0, uh = 0;
                std::vector<uint8_t> ui;
                if (readUi(dir + L"\\eyesnap-ui.rgba", uw, uh, ui)) {
                    hud = writeHud(base + L"_ui.png", uw, uh, ui, true);
                    hud = writeHud(base + L"_ui.jpg", uw, uh, ui, false) && hud;
                }
                DeleteFileW((dir + L"\\eyesnap-ui.rgba").c_str());
            }
            {
                std::ofstream info(base + L".txt");
                char when[32];
                std::snprintf(when, sizeof when, "%04d-%02d-%02d %02d:%02d:%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
                info << "Enshrouded VR " << evr::fork::kVersion << " (" << evr::fork::kBase << "), snapshot " << when << "\n";
                info << "both eyes as the headset got them, left | right, " << w0 << " x " << h0 << " each\n";
                {   // 2026-11-17: the Stereo row's name (the ini key stays AlternateEyes)
                    std::ifstream ini(modFolder() + L"\\EnshroudedVR.ini");
                    std::string line, stereo = "Native";
                    while (std::getline(ini, line)) if (line.rfind("AlternateEyes=1", 0) == 0) stereo = "Rebuilt Stereo";
                    info << "Stereo: " << stereo << " (EnshroudedVR.ini AlternateEyes)\n";
                    std::string rebuilt;   // 2026-11-30: which eye this frame rebuilt (fork_eye_snap.hpp writes it)
                    std::ifstream(dir + L"\\eyesnap-rebuilt.txt") >> rebuilt;
                    info << "this frame: " << (rebuilt == "left" ? "right eye drawn, left eye rebuilt" : rebuilt == "right" ? "left eye drawn, right eye rebuilt" : "both eyes drawn") << "\n\n";
                }
                info << "[eye watch: the last checks, newest last (fork_eye_watch.hpp)]\n" << ::evr::fork::eyeWatch::historyText() << "\n";
                info << "[mod settings: EnshroudedVR\\EnshroudedVR.ini]\n";
                { std::ifstream ini(modFolder() + L"\\EnshroudedVR.ini"); info << ini.rdbuf() << "\n"; }
                wchar_t profile[MAX_PATH * 2]{};
                if (GetEnvironmentVariableW(L"USERPROFILE", profile, DWORD(std::size(profile)))) {
                    info << "\n[game graphics settings: local_settings.json]\n";
                    std::ifstream game(std::wstring(profile) + L"\\Saved Games\\keen games\\Enshrouded\\local_settings.json");
                    info << game.rdbuf() << "\n";
                }
            }
            std::string narrow(base.begin() + long(snaps.size()) + 1, base.end());
            {
                std::ofstream index(snaps + L"\\index.txt", std::ios::app);
                if (jpg) index << narrow << ".jpg\n";
                if (hud) index << narrow << "_ui.jpg\n";
                index << narrow << ".txt\n";
            }
            // 2026-12-24 black box (fork_blackbox.hpp, in the hooks): in Rebuilt Stereo the next left-eye frame and the next
            // right-eye frame are written beside the pictures as <name>-bb.txt and <name>-bb.dmp (file types the lab can fetch).
            bool blackBox = false;
            {
                HMODULE hooks = nullptr, mods[1024];
                DWORD bytes = 0;
                if (K32EnumProcessModules(GetCurrentProcess(), mods, sizeof mods, &bytes))
                    for (DWORD i = 0; i < bytes / sizeof(HMODULE) && i < 1024; ++i)
                        if (GetProcAddress(mods[i], "evrForkBlackBox")) hooks = mods[i];
                using Box = int (*)(const wchar_t*);
                using BoxDone = uint64_t (*)();
                const auto box = hooks ? reinterpret_cast<Box>(GetProcAddress(hooks, "evrForkBlackBox")) : nullptr;
                const auto boxDone = hooks ? reinterpret_cast<BoxDone>(GetProcAddress(hooks, "evrForkBlackBoxDone")) : nullptr;
                if (box && boxDone) {
                    const uint64_t was = boxDone();
                    if (box(base.c_str()))
                        for (int i = 0; i < 100 && boxDone() == was; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(50));
                    blackBox = boxDone() != was && GetFileAttributesW((base + L"-bb.txt").c_str()) != INVALID_FILE_ATTRIBUTES;
                }
                if (blackBox) { std::ofstream index(snaps + L"\\index.txt", std::ios::app); index << narrow << "-bb.txt\n" << narrow << "-bb.dmp\n" << narrow << "-frames.txt\n"; }
            }
            // 0.1.62: the light and shadow lists read back from the GPU (fork_light_snap.hpp), one file per eye frame
            bool lights = false;
            for (int e = 0; e < 2; ++e) {
                const std::wstring from = dir + L"\\lightsnap-eye-" + std::to_wstring(e) + L".bin", to = base + L"-lights" + std::to_wstring(e) + L".dmp";
                for (int i = 0; i < 40 && GetFileAttributesW(from.c_str()) == INVALID_FILE_ATTRIBUTES; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(50));
                if (MoveFileExW(from.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_COPY_ALLOWED)) {
                    lights = true;
                    std::ofstream index(snaps + L"\\index.txt", std::ios::app);
                    index << narrow << "-lights" << e << ".dmp\n";
                }
            }
            // 0.1.65: the lamp shadow pictures read back from the GPU (fork_atlas_snap.hpp), one file per eye frame
            for (int e = 0; e < 2; ++e) {
                const std::wstring from = dir + L"\\atlassnap-eye-" + std::to_wstring(e) + L".bin", to = base + L"-atlas" + std::to_wstring(e) + L".dmp";
                for (int i = 0; i < 60 && GetFileAttributesW(from.c_str()) == INVALID_FILE_ATTRIBUTES; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(50));
                if (MoveFileExW(from.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_COPY_ALLOWED)) {
                    std::ofstream index(snaps + L"\\index.txt", std::ios::app);
                    index << narrow << "-atlas" << e << ".dmp\n";
                }
            }
            // 0.1.63: the small-light tables frame by frame (fork_light_trace.hpp)
            {
                const std::wstring from = dir + L"\\lighttrace.txt", to = base + L"-tables.txt";
                for (int i = 0; i < 40 && GetFileAttributesW(from.c_str()) == INVALID_FILE_ATTRIBUTES; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(50));
                if (MoveFileExW(from.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_COPY_ALLOWED)) { std::ofstream index(snaps + L"\\index.txt", std::ios::app); index << narrow << "-tables.txt\n"; }
            }
            // 0.1.61 black box 3: what led up to the picture (the hooks' events of this world, the menu log)
            bool events = false, menuLog = false;
            try { events = writeEvents(dir, base); } catch (...) {}
            try { menuLog = writeMenuLog(base); } catch (...) {}
            if (events || menuLog) {
                std::ofstream index(snaps + L"\\index.txt", std::ios::app);
                if (events) index << narrow << "-events.txt\n";
                if (menuLog) index << narrow << "-menu.txt\n";
            }
            DeleteFileW((dir + L"\\eyesnap-eye-0.ppm").c_str());
            DeleteFileW((dir + L"\\eyesnap-eye-1.ppm").c_str());
            if (!png && !jpg) throw std::runtime_error("the pictures could not be written");
            result = "snapshot saved in EnshroudedVR\\snaps: " + narrow + (png ? ".png" : "") + (jpg ? ", .jpg" : "") + ", .txt" + (hud ? ", HUD _ui.png / .jpg" : ", no HUD this frame") + (blackBox ? ", black box -bb.txt / .dmp" : "") + (lights ? ", light lists -lights0/1.dmp" : "") + (events ? ", -events.txt" : "") + (menuLog ? ", -menu.txt" : "");
        } catch (const std::exception& e) {
            result = std::string("snapshot failed: ") + e.what();
        }
        say(result);
        CoUninitialize();
        busy = false;
    }).detach();
}

// series: false = one pair, true = 5 pairs 1 s apart.
inline void start(bool series, std::function<void(const std::string&)> say) {
    if (busy.exchange(true)) { say("snapshot: one is still being saved"); return; }
    std::thread([series, say] {
        CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        std::string result;
        try {
            std::this_thread::sleep_for(std::chrono::milliseconds(series ? 8000 : 1500));
            HMODULE self = nullptr;
            GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&start), &self);
            using Ask = int (*)();
            using Saved = uint64_t (*)();
            const auto ask = self ? reinterpret_cast<Ask>(GetProcAddress(self, "evrSaveEyeHistory")) : nullptr;
            const auto saved = self ? reinterpret_cast<Saved>(GetProcAddress(self, "evrEyeHistorySaved")) : nullptr;
            if (!ask || !saved) throw std::runtime_error("the eye history is not in this build");
            const uint64_t before = saved();
            ask();
            for (int i = 0; i < 300 && saved() == before; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(100));
            if (saved() == before) throw std::runtime_error("the eye history was not saved in 30 s (no VR world running?)");
            const std::wstring dir = newestStartFolder();
            std::map<uint64_t, int> frames;   // frame -> eyes found
            WIN32_FIND_DATAW d{};
            const HANDLE h = FindFirstFileW((dir + L"\\frame-*-eye-*.ppm").c_str(), &d);
            if (h != INVALID_HANDLE_VALUE) {
                do { uint64_t n = 0; int e = 0; if (swscanf_s(d.cFileName, L"frame-%llu-eye-%d.ppm", &n, &e) == 2) frames[n] |= 1 << e; } while (FindNextFileW(h, &d));
                FindClose(h);
            }
            std::vector<uint64_t> pairs;
            for (auto it = frames.rbegin(); it != frames.rend(); ++it) if (it->second == 3) pairs.push_back(it->first);   // newest first
            std::vector<uint64_t> chosen;
            if (!series) { if (!pairs.empty()) chosen.push_back(pairs[0]); }
            else for (size_t k = 10; k >= 2 && k <= 10; k -= 2) if (k < pairs.size()) chosen.push_back(pairs[k]);   // 3, 4, 5, 6, 7 s after closing
            if (chosen.empty()) throw std::runtime_error("no picture of both eyes in the history");
            const std::wstring snaps = modFolder() + L"\\snaps";
            CreateDirectoryW(snaps.c_str(), nullptr);
            SYSTEMTIME t{};
            GetLocalTime(&t);
            wchar_t stamp[32];
            swprintf_s(stamp, L"%04d%02d%02d-%02d%02d%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
            std::string names;
            int k = 0;
            for (const uint64_t n : chosen) {
                uint32_t w0 = 0, h0 = 0, w1 = 0, h1 = 0;
                std::vector<uint8_t> l, r;
                const std::wstring base = dir + L"\\frame-" + std::to_wstring(n) + L"-eye-";
                if (!readPpm(base + L"0.ppm", w0, h0, l) || !readPpm(base + L"1.ppm", w1, h1, r) || w0 != w1 || h0 != h1) continue;
                const std::wstring name = std::wstring(L"snap-") + stamp + L"-" + std::to_wstring(++k) + L".jpg";
                if (!writePair(snaps + L"\\" + name, w0, h0, l, r)) continue;
                std::string narrow(name.begin(), name.end());
                std::ofstream(snaps + L"\\index.txt", std::ios::app) << narrow << "\n";
                names += (names.empty() ? "" : ", ") + narrow;
            }
            for (const auto& [n, eyes] : frames)
                for (int e = 0; e < 2; ++e) DeleteFileW((dir + L"\\frame-" + std::to_wstring(n) + L"-eye-" + std::to_wstring(e) + L".ppm").c_str());
            if (names.empty()) throw std::runtime_error("the pictures could not be written");
            result = std::string("snapshot") + (series ? " series" : "") + " saved in EnshroudedVR\\snaps: " + names;
        } catch (const std::exception& e) {
            result = std::string("snapshot failed: ") + e.what();
        }
        say(result);
        CoUninitialize();
        busy = false;
    }).detach();
}

}  // namespace evr::fork::snapshot
