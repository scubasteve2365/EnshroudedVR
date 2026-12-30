#pragma once
// Fork (scubasteve2365): the alternate eye mode 3 switches, read from the environment, for both DLLs (the hooks and the
// layer). fork/fork_alt_eye.hpp has the layer's part.
//   EVR_EYE_WARP=3                 mode 3 ([Picture] EyeWarp=3 with AlternateEyes=1)
//   EVR_FORK_SAME_MOMENT=N         the same-moment check every N native frames
// Both need the things' own motion kept with each eye's picture: the layer sets momotori's eyeMotion::keepObjectMotion, and
// for the check the hooks run his motion fix on native frames too (right eye, for the motion only; DLSS keeps the game's own).
#include <cstdlib>
#include <cstring>

namespace evr::fork::alt {

inline unsigned envNumber(const char* name, unsigned def) {
    const char* v = std::getenv(name);
    return v ? unsigned(std::strtoul(v, nullptr, 10)) : def;
}
inline bool mode3() {
    static const bool on = [] { const char* w = std::getenv("EVR_EYE_WARP"); return w && !std::strcmp(w, "3"); }();
    return on;
}
inline unsigned sameMomentEvery() { static const unsigned n = envNumber("EVR_FORK_SAME_MOMENT", 0); return n; }
// The hooks: run the motion fix on native frames for the right eye (the check's frames need its things' motion kept).
inline bool nativeObjectMotion() { return sameMomentEvery() != 0; }

}  // namespace evr::fork::alt
