#pragma once
// Fork (scubasteve2365) 0.1.70: fixed roles for the "one indirect light for both eyes" pass (layer/gi_reproject.hpp) when
// one eye is drawn a frame (Rebuilt Stereo).
//
// The pass pairs the deferred lighting dispatches by order: the first of a pair gives its indirect light (it is kept), the
// next one takes it. With both eyes drawn in a frame that is always left gives, right takes. With one eye drawn a frame the
// pairs form across two frames, by chance: whichever eye's frame comes first after a break (a frame that also draws the
// game's own view, a both eyes frame, a late present) is the giver, the other eye takes, and a pair that does not form
// leaves both eyes on their own light. The eyes' own indirect light can differ a lot for seconds (each View's probes
// converge on their own), so the picture's light jumped between "both from the left", "both from the right" and "each
// its own": the light that differs between the eyes in Rebuilt Stereo only.
//
// mode 2 (the fix): the left eye always gives, the right eye always takes the left eye's last kept light (at most 3 frames
// old), and the game's own view takes no part. The layer says which eyes each frame draws (native_xr.hpp, where the
// frame's eye mask is settled: the hooks ask for one eye while the mod still draws both through a loading).
// mode 1 (lab): the pass does nothing, each eye shows its own light. mode 0: as momotori wrote it.
// All state is used under the layer's giMutex; the frame and the mask are written when the frame begins.
#include <array>
#include <atomic>
#include <cstdint>

namespace evr::fork::giRoles {

inline std::atomic<uint64_t> frame{0};
inline std::atomic<uint32_t> mask{0};
inline std::atomic<int> mode{2}, trace{0};   // mode 2 is the default (0.1.70)

struct Kept { bool valid = false; uint32_t w = 0, h = 0; uint64_t frame = 0; };
struct State {
    uint64_t seenFrame = ~0ull, learnedFrame = ~0ull;
    uint32_t count = 0, eyeCount = 0, ownW = 0, ownH = 0;
    std::array<uint32_t, 8> seen{};
    Kept kept;
    uint64_t gives = 0, takes = 0, noGiver = 0, other = 0, miscount = 0;
};
inline State state;

enum class Role { Legacy, Give, Take, Skip };
struct Decision { Role role = Role::Legacy; uint64_t frame = 0; uint32_t mask = 0, nth = 0; const char* why = ""; };

// One deferred lighting dispatch of the size w x h: what it does.
inline Decision decide(uint32_t w, uint32_t h) {
    auto& s = state;
    Decision d;
    d.frame = frame.load();
    d.mask = mask.load();
    const int m = mode.load();
    if (d.frame != s.seenFrame) { s.seenFrame = d.frame; s.count = 0; s.eyeCount = 0; }
    d.nth = s.count++;
    // The game's own view (the desktop picture) is the smaller of two sizes that come in one frame. Everything else is
    // an eye, whatever its size (the game's automatic resolution scale changes it).
    bool learned = false;
    for (uint32_t i = 0; i < d.nth && i < 4; i++) {
        const uint32_t ow = s.seen[i * 2], oh = s.seen[i * 2 + 1];
        if (ow == w && oh == h) continue;
        const bool thisSmaller = uint64_t(w) * h < uint64_t(ow) * oh;
        const uint32_t sw = thisSmaller ? w : ow, sh = thisSmaller ? h : oh;
        if (s.ownW != sw || s.ownH != sh) { s.ownW = sw; s.ownH = sh; learned = true; }
    }
    if (d.nth < 4) { s.seen[d.nth * 2] = w; s.seen[d.nth * 2 + 1] = h; }
    if (m == 1) { d.role = Role::Skip; d.why = "off"; return d; }
    if (learned) s.learnedFrame = d.frame;   // the rest of this frame is left to momotori's pairing
    if (m != 2 || s.learnedFrame == d.frame || (d.mask != 1 && d.mask != 2 && d.mask != 3)) { s.kept.valid = false; return d; }
    if (w == s.ownW && h == s.ownH) { ++s.other; d.role = Role::Skip; d.why = "not an eye"; return d; }
    const uint32_t e = s.eyeCount++;
    if ((d.mask == 1 || d.mask == 3) && e == 0) { d.role = Role::Give; return d; }
    if ((d.mask == 2 && e == 0) || (d.mask == 3 && e == 1)) {
        if (s.kept.valid && s.kept.w == w && s.kept.h == h && d.frame - s.kept.frame <= 3) { d.role = Role::Take; return d; }
        ++s.noGiver; d.role = Role::Skip; d.why = "no left eye light kept"; return d;
    }
    ++s.miscount; d.role = Role::Skip; d.why = "more eye passes than eyes";
    return d;
}
inline void gave(uint32_t w, uint32_t h, uint64_t f) { state.kept = {true, w, h, f}; ++state.gives; }
inline void took() { ++state.takes; }

}  // namespace evr::fork::giRoles
