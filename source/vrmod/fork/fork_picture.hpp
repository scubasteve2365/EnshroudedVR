#pragma once
// Fork (scubasteve2365), baseline item R2: flat panels on a quad layer or drawn into a projection layer, chosen by the
// OpenXR runtime (TECHNIQUES.md "Flat panels: quad or projection layer", Steve 2026-11-08): Picture = Auto (default), Steady (projection), Panel (quad).
// Auto: Virtual Desktop's runtime (VDXR, and runtimes built on it such as "VisionALVR (VDXR)") gets Steady, every other
// runtime, SteamVR included, gets Panel. Names are matched loosely: lower case, spaces, hyphens and underscores removed,
// then "virtualdesktop" or "vdxr" anywhere (as OriVR's XrRig.AutoPicksSteady).
// The runtime and headset names come from momotori's client (openxr_client.hpp, where it logs "runtime" and "xr_system").
#include <atomic>
#include <cctype>
#include <mutex>
#include <string>

namespace evr::fork::picture {

enum Setting { Auto = 0, Steady = 1, Panel = 2 };

inline std::mutex lock;
inline std::string runtimeName, headsetName;
inline std::atomic<bool> known{false};
inline std::atomic<int> setting{Auto};

inline std::string squash(const std::string& s) {
    std::string out;
    for (const char c : s)
        if (c != ' ' && c != '-' && c != '_') out += char(std::tolower(static_cast<unsigned char>(c)));
    return out;
}
inline bool autoPicksSteady(const std::string& runtime) {
    const std::string n = squash(runtime);
    return n.find("virtualdesktop") != std::string::npos || n.find("vdxr") != std::string::npos;
}
inline void noteRuntime(const char* runtime, const char* headset) {
    std::lock_guard<std::mutex> l(lock);
    runtimeName = runtime ? runtime : "";
    headsetName = headset ? headset : "";
    known = true;
}
inline std::string runtime() { std::lock_guard<std::mutex> l(lock); return runtimeName; }
inline std::string headset() { std::lock_guard<std::mutex> l(lock); return headsetName; }

// True when flat panels should be drawn into a projection layer.
inline bool steady() {
    const int s = setting.load();
    return s == Steady || (s == Auto && autoPicksSteady(runtime()));
}
inline const char* settingName(int s) { return s == Steady ? "Steady" : s == Panel ? "Panel" : "Auto"; }
// The log line and the menu's readout.
inline std::string describe() {
    const int s = setting.load();
    std::string out = std::string("Picture ") + settingName(s) + ": " + (steady() ? "Steady (projection layer)" : "Panel (quad layer)");
    if (s == Auto) out += known.load() ? ", picked for runtime \"" + runtime() + "\"" : ", runtime not known yet";
    if (known.load()) out += ", headset \"" + headset() + "\"";
    return out;
}

}  // namespace evr::fork::picture
