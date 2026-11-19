#pragma once
// Fork (scubasteve2365) 2026-11-18, Steve: a reticle. The plain game shows none for melee (RigB, flat, mod off, Rusty Sword, idle
// and with LT: evidence 2026-11-18\reticle); momotori's aim mark shows only with motion controllers. This one: a small dot straight
// ahead of the left eye at the distance of what is under the middle of the view (the kept left-eye depth's centre, read one
// frame late, fork_splat.inl forkCopyCentre), drawn into both eyes with momotori's dot (layer/native_xr.hpp, beside the aim mark),
// so it sits on the surface and does not double. Only during play (the HUD of play reported by the hooks in the last second).
// The mod menu's "Reticle": Off / First person only (default) / Always ([Fork] Reticle 0 / 1 / 2, live).
#include <atomic>

namespace evr::fork::reticle {
inline std::atomic<int> mode{1};          // 0 off, 1 first person only, 2 always
inline std::atomic<int> firstPerson{0};   // the hooks: the pad's first person (pad style 1)
inline bool wanted() { const int m = mode.load(); return m == 2 || (m == 1 && firstPerson.load() == 1); }
}  // namespace evr::fork::reticle
