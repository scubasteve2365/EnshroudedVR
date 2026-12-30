#pragma once
// Fork (scubasteve2365) 1.0.0: is DLSS running in the eyes? Rebuilt Stereo takes its depth from DLSS's own calls
// (hooks/dlss_eval_observer.hpp noteDepth). With FSR 3, FXAA or no anti-aliasing in the eyes there are no such calls, and the
// eye left out showed its last kept picture for good, even one of the world before (seen with Rebuilt Stereo on, FSR3 chosen
// in the game, back to the main menu and the world loaded again). So: no DLSS calls = both eyes are drawn, as in Native, and
// the menu's Render Mode row is greyed out with the reason. It comes back by itself with the first DLSS call.
// Pure: tested in fork_menu_tests.cpp.
#include <atomic>
#include <cstdint>

namespace evr::fork::dlssState {
constexpr int kMissed = 8;        // frames without a DLSS call for an eye until both eyes are drawn
constexpr int kTellMenu = 200;    // and until the menu says so (a loading screen or a short stop is no reason)

struct Watch {
    uint64_t last = 0;
    int missed = kMissed;         // a new world starts with both eyes until its first DLSS call
    bool told = false;            // what the menu says stays through a loading, until a DLSS call comes
    // Once a frame with the number of DLSS calls so far. True: DLSS runs, one eye may be left out.
    bool frame(uint64_t calls) {
        if (calls != last) { last = calls; missed = 0; told = false; }
        else if (missed < kTellMenu && ++missed == kTellMenu) told = true;
        return missed < kMissed;
    }
    void newWorld() { missed = kMissed; }
    bool tellMenu() const { return told; }
};

inline std::atomic<bool> menuBlocked{false};   // written by the layer's frame, read by the menu
inline constexpr const char* kReason =
    "Rebuilt Stereo needs DLSS and the game isn't using it, so both eyes are drawn. Set Anti-Aliasing to DLSS in the game's Display "
    "settings, then load your world again.";
}  // namespace evr::fork::dlssState
