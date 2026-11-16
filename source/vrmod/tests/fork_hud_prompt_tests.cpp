// Fork (scubasteve2365) 2026-11-16: fork/fork_hud_prompt.hpp, from the HUD cells of the lab snapshot
// C:\VRLab\evidence\EnshroudedVR\2026-11-16\prompt4 (o_cut: "Commune with the Flame", cells 80..104 of rows 42 and 43).
#include "../fork/fork_hud_prompt.hpp"

#include <cstdio>
#include <vector>

static int failed = 0;
#define ck(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); ++failed; } } while (0)

int main() {
    const unsigned w = 120, h = 67;
    const evr::HudLayout l;
    auto make = [&] { return std::vector<uint8_t>(size_t(w) * h * 4, 0); };
    auto put = [&](std::vector<uint8_t>& c, unsigned y, unsigned x0, const std::vector<int>& a) {
        for (size_t i = 0; i < a.size(); ++i) c[(size_t(y) * w + x0 + i) * 4 + 3] = uint8_t(a[i]);
    };
    {   // the prompt across the band's end: kept to its end (cell 100, x 1600) and one cell more
        auto c = make();
        put(c, 42, 80, {61, 255, 137, 40, 46, 60, 55, 45, 47, 57, 37, 57, 66, 47, 59, 43, 48, 69, 49, 53, 8, 0, 0});
        put(c, 43, 80, {34, 173, 85, 20, 19, 20, 22, 20, 19, 24, 9, 18, 21, 16, 19, 19, 9, 30, 18, 23, 2, 0, 0});
        const auto r = evr::fork::hudprompt::reachPastBand(c.data(), w, h, l);
        std::printf("prompt: %d %d %d %d\n", r.x0, r.y0, r.x1, r.y1);
        ck(r.x0 == 1480 && r.x1 >= 1604 && r.x1 <= 1650 && r.y0 <= 42 * 1080 / 67 && r.y1 >= 44 * 1080 / 67);
    }
    {   // a prompt that ends inside the band: nothing more
        auto c = make();
        put(c, 39, 80, {61, 59, 59, 74, 45, 57, 62, 56, 60, 50, 36, 0, 0, 0});
        const auto r = evr::fork::hudprompt::reachPastBand(c.data(), w, h, l);
        ck(r.x1 <= r.x0);
    }
    {   // a pinned recipe starting right of the band's end (cell 93, x 1488) and nothing at the end of the band: fades
        auto c = make();
        put(c, 30, 93, {50, 60, 60, 60, 60, 60, 60});
        const auto r = evr::fork::hudprompt::reachPastBand(c.data(), w, h, l);
        ck(r.x1 <= r.x0);
    }
    {   // above the band (the quest box, y < 280): not this fix's business
        auto c = make();
        put(c, 8, 85, {60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60});
        const auto r = evr::fork::hudprompt::reachPastBand(c.data(), w, h, l);
        ck(r.x1 <= r.x0);
    }
    {   // two prompts far apart: the first group of rows only
        auto c = make();
        put(c, 20, 88, {50, 50, 50, 50, 50, 50, 50, 50});
        put(c, 50, 88, {50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50});
        const auto r = evr::fork::hudprompt::reachPastBand(c.data(), w, h, l);
        ck(r.x1 > r.x0 && r.y1 < 25 * 1080 / 67);
    }
    std::printf(failed ? "fork_hud_prompt_tests: %d FAILED\n" : "fork_hud_prompt_tests: all passed\n", failed);
    return failed ? 1 : 0;
}
