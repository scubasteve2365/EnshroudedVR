#pragma once
// Fork (scubasteve2365): "VR DID NOT START" (STANDARDS.md "Build 1 baseline", TECHNIQUES.md "OpenXR start failures",
// LESSONS_LEARNED.md "VR fails and the player sees nothing"). A flat game must never be silent: when the mod's VR start
// fails, it says so on the monitor (a message box on top of the game, from its own thread so the game never waits on it),
// in startup.log, and in the mod menu's "VR" row (when the menu can still be seen). Once per process.
#include <windows.h>

#include <atomic>
#include <mutex>
#include <string>
#include <thread>

#include "fork_startup_log.hpp"

namespace evr::fork::vrfailed {

inline std::mutex lock;
inline std::string text;                 // the error, for the menu row
inline std::atomic<bool> shown{false};

// A plain step for the player, from the error text.
inline std::string stepFor(const std::string& error) {
    if (error.find("-51") != std::string::npos || error.find("RUNTIME_UNAVAILABLE") != std::string::npos)
        return "Start your headset and SteamVR (or Virtual Desktop) before the game, and make it the active OpenXR runtime "
               "(SteamVR: Settings > OpenXR > Set SteamVR as OpenXR Runtime).";
    if (error.find("-32") != std::string::npos || error.find("FILE_ACCESS") != std::string::npos)
        return "An OpenXR add-on would not load. The mod tried again without add-ons. Turn off OpenXR add-ons (OpenXR Toolkit, "
               "ReShade and the like) or update them, then restart the game.";
    if (error.find("FORM_FACTOR") != std::string::npos || error.find("-34") != std::string::npos || error.find("xrGetSystem") != std::string::npos)
        return "The headset was not found. Switch it on, wait until SteamVR (or Virtual Desktop) shows it, then restart the game.";
    return "Restart SteamVR (or Virtual Desktop) and then the game. If it happens again, send the files in "
           "EnshroudedVR\\logs (startup.log, loader.log).";
}

inline std::string current() {
    std::lock_guard<std::mutex> l(lock);
    return text;
}

// error: what failed, as the mod knows it (an OpenXR call and its XrResult, or the reason).
inline void report(const std::string& error) {
    if (shown.exchange(true)) return;
    const std::string step = stepFor(error);
    {
        std::lock_guard<std::mutex> l(lock);
        text = error;
    }
    startup::line("VR DID NOT START: " + error + ". What to do: " + step);
    std::thread([error, step] {
        const std::string body = "VR DID NOT START\n\n" + error + "\n\nWhat to do: " + step +
                                 "\n\nThe game goes on without VR. Logs: the game's folder, EnshroudedVR\\logs.";
        MessageBoxA(nullptr, body.c_str(), "Enshrouded VR", MB_OK | MB_ICONWARNING | MB_TOPMOST | MB_SETFOREGROUND);
    }).detach();
}

}  // namespace evr::fork::vrfailed
