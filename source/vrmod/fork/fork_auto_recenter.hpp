#pragma once
// Fork (scubasteve2365), baseline item R5: one automatic recenter after the game has started.
// liveFrame in hooks/view_resource_probe.cpp only exists once a world is drawn in VR, so the splash and the menus are
// already behind us. Fires once per game start, after DelaySeconds of focused (XR session state 5) frames. Time spent
// unfocused does not count, so a dashboard left open delays it instead of wasting it.
//   [Environment] EVR_FORK_AUTO_RECENTER=0          off
//   [Environment] EVR_FORK_AUTO_RECENTER_S=<1..60>  the delay in seconds, default 5
#include <windows.h>
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <string>

namespace evr::fork {

// Set by the mod menu (layer) through the hooks' exports: [Fork] AutoRecenter and [Fork] WorldScale.
inline std::atomic<bool> autoRecenterAllowed{true};
inline std::atomic<double> worldScale{1.0};

class AutoRecenter {
public:
    explicit AutoRecenter(double delaySeconds = 5.0, bool enabled = true) : delay_(delaySeconds), enabled_(enabled) {}

    // Call once per world frame. True on the one frame the recenter is due.
    bool update(bool focused, double nowSeconds) {
        if (!enabled_ || fired_ || !autoRecenterAllowed.load()) return false;
        if (!focused) {
            haveLast_ = false;
            return false;
        }
        if (haveLast_) focusedSeconds_ += nowSeconds - last_;
        last_ = nowSeconds;
        haveLast_ = true;
        if (focusedSeconds_ < delay_) return false;
        fired_ = true;
        return true;
    }
    double focusedSeconds() const { return focusedSeconds_; }

private:
    double delay_, last_ = 0, focusedSeconds_ = 0;
    bool enabled_, fired_ = false, haveLast_ = false;
};

inline AutoRecenter autoRecenterFromEnvironment() {
    char text[16]{};
    bool enabled = true;
    if (GetEnvironmentVariableA("EVR_FORK_AUTO_RECENTER", text, sizeof text) == 1 && text[0] == '0') enabled = false;
    double delay = 5.0;
    if (GetEnvironmentVariableA("EVR_FORK_AUTO_RECENTER_S", text, sizeof text)) {
        const double v = std::atof(text);
        if (v >= 1.0 && v <= 60.0) delay = v;
    }
    return AutoRecenter(delay, enabled);
}

inline double secondsNow() { return double(GetTickCount64()) / 1000.0; }

}  // namespace evr::fork
