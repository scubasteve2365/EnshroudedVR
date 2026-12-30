#pragma once
// Fork (scubasteve2365) 2026-11-16: the HUD auto-hide no longer cuts a button prompt in half.
//
// headset feedback, headset: "Press Y to harvest" was cut off at the end. Lab, Flame Altar, 0.1.33 (evidence
// test capture 2026-11-16\prompt4): the HUD picture holds the whole prompt ("Commune with the Flame",
// x 1304..1604 of 1920), but in the headset only "Commune wit" shows, cut at x 1480. momotori's auto-hide
// (include/evr/hud_fade.hpp) keeps two fixed areas always shown, the middle column and a band that ends at x 1480 so the
// pinned recipes in the top right can fade; everything else fades with the HUD. A prompt whose thing stands right of the
// view's middle starts inside the band and runs past its end, so its end faded away.
//
// The fix: from the small copy of the HUD the auto-hide already makes (cells of about 16 pixels), a run of filled cells
// that is inside the band at its right end (the cell before x 1480 holds something) and goes on to the right is a prompt
// carried past the band: that run, row by row, is kept shown too. The pinned recipes start right of x 1480 (that is why the
// band ends there), so they do not join a run and still fade. One frame late, like the rest of the auto-hide.
#include <evr/hud_fade.hpp>

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstdint>

namespace evr::fork::hudprompt {

// cells: RGBA8, w x h, the HUD's small copy (alpha is the cover). Returns the area to keep in the 1920 x 1080 layout, or
// an empty one (x1 <= x0). minAlpha: a cell this covered or more is filled (text over 16 x 16 pixels is about 20 to 70).
inline UiRect reachPastBand(const uint8_t* cells, unsigned w, unsigned h, const HudLayout& layout, int minAlpha = 6) {
    UiRect out{};
    if (!cells || w < 4 || h < 4) return out;
    const UiRect& band = layout.pinsWide;
    const int edge = int(int64_t(band.x1) * w / 1920);        // the cell that holds the band's right end
    if (edge < 1 || edge >= int(w)) return out;
    bool any = false;
    for (unsigned y = 0; y < h; ++y) {
        const int py = int((y * 2 + 1) * 1080 / (h * 2));
        if (py < band.y0 || py >= band.y1) continue;
        const uint8_t* row = cells + size_t(y) * w * 4;
        auto filled = [&](int x) { return x >= 0 && x < int(w) && row[x * 4 + 3] >= minAlpha; };
        if (!filled(edge - 1)) continue;                       // nothing in the band at its end on this row
        int end = edge - 1, gap = 0;
        for (int x = edge; x < int(w); ++x) {
            if (filled(x)) { end = x; gap = 0; }
            else if (++gap > 1) break;                         // one thin cell (a space, a thin letter) does not end the run
        }
        if (end < edge) continue;                              // the run stops inside the band
        const int x1 = std::min(1920, int(int64_t(end + 2) * 1920 / w));   // one cell more for the run's last letters
        const int y0 = int(int64_t(y) * 1080 / h), y1 = int(int64_t(y + 1) * 1080 / h);
        if (!any) out = {band.x1, y0, x1, y1};
        else if (y0 > out.y1 + 20) break;                      // one prompt: the first group of touching rows only
        else { out.y1 = std::max(out.y1, y1); out.x1 = std::max(out.x1, x1); }
        any = true;
    }
    if (any) { out.y0 = std::max(0, out.y0 - 10); out.y1 = std::min(1080, out.y1 + 10); }   // a faint row above or below (accents, descenders)
    return out;
}

// headset feedback 2026-11-16: "can we make the HUD autofade turn off?" The mod menu's HUD tab row "Auto-fade HUD" ([Fork] HudAutoFade,
// Off by default) switches momotori's fade (layer/native_xr.hpp) live: 0 the HUD always fully shown, 1 his fade (and the
// prompt fix above). It needs his [Picture] UiAutoHide=1 (the default) at the start, which only lets the game's hooks report
// the screen; whether anything fades is this flag. Off until the menu says otherwise.
inline std::atomic<int> fadeOn{0};

}  // namespace evr::fork::hudprompt

extern "C" __declspec(dllexport) void evrForkSetHudFade(int on) noexcept { ::evr::fork::hudprompt::fadeOn = on ? 1 : 0; }

// EVR_FORK_HUD_PROMPT=0 in the game's environment ([Environment] in the mod ini): momotori's fixed areas only (for an A/B).
inline bool forkHudPromptOn() {
    static const bool on = [] { char v[4]{}; return !(GetEnvironmentVariableA("EVR_FORK_HUD_PROMPT", v, sizeof v) == 1 && v[0] == '0'); }();
    return on;
}
