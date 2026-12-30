// Fork 0.1.73, lab only: one part of the game's deferred lighting switched off for both eyes, to tell which part
// differs between the eyes when the light differs in Rebuilt Stereo. The lighting pass's constants (set 2, binding 24)
// start with its light factors: sun +0, lamps (point lights) +4, bounce light (gi) +8, emissive +0xc. With the
// environment variable EVR_FORK_LIGHT_PARTS=1 the game's uniform-only buffers get TRANSFER_DST when they are created
// (layer/diagnostic_layer.cpp), and layer/gi_reproject.hpp writes 0 over the chosen factors just before each eye's
// lighting dispatch. Without the variable nothing changes. Lab request light_parts=N: bit 0 sun, 1 lamps, 2 bounce,
// 3 emissive; 0 = all parts on.
#pragma once
#include <atomic>
#include <cstdlib>
#include <cstring>
namespace evr::fork::lightParts {
inline std::atomic<int> off{0};
inline bool armed() noexcept {
    static const bool yes = [] { const char* v = std::getenv("EVR_FORK_LIGHT_PARTS"); return v && !std::strcmp(v, "1"); }();
    return yes;
}
}
