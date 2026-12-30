#pragma once
// Fork (scubasteve2365) 2026-11-18, headset feedback: a reticle. The plain game shows none for melee (the test PC, flat, mod off, Rusty Sword, idle
// and with LT: evidence 2026-11-18\reticle); momotori's aim mark shows only with motion controllers. This one: a small dot straight
// ahead of the left eye at the distance of what is under the middle of the view (the kept left-eye depth's centre, read one
// frame late, fork_splat.inl forkCopyCentre), drawn into both eyes with momotori's dot (layer/native_xr.hpp, beside the aim mark),
// so it sits on the surface and does not double. Only during play (the HUD of play reported by the hooks in the last second).
// The mod menu's "Reticle": Off / First person only / Always / First person + aiming (default since 0.1.49) ([Fork] Reticle 0 / 1 / 2 / 3, live).
// 0.1.49 (2026-12-14, headset feedback: "in 3rd person at least, the bow aiming does not align with the reticle"): in third person the game's
// own reticle is a dot in the middle of the HUD picture, and the fork's HUD stands fixed in the room 1.5 m ahead (the player's HUD:
// Fixed, 2 m wide, 1.5 m). The arrow flies along the game camera's line to what it hits, which in the headset is metres further
// than the HUD: each eye sees the dot beside the target (double), and with Decoupled pitch the HUD stays level while the camera
// pitches. So in third person the dot goes on the game camera's line (the pad plate's pose, hooks/pad_settings.hpp) at the
// distance of what the left eye's depth shows there, and the game's own dot is cut out of the HUD (the hole of momotori's aim mark).
// Always: the dot on that line all the time; First person + aiming: while the game shows its own ranged reticle (seen in the HUD
// picture's middle cells, the UI probe, one frame late).
#include <atomic>
#include <cstdlib>

namespace evr::fork::reticle {
inline std::atomic<int> mode{3};          // 0 off, 1 first person only, 2 always, 3 first person + aiming in third person (0.1.49)
inline std::atomic<int> firstPerson{0};   // the hooks: the pad's first person (pad style 1)
inline bool wanted() { const int m = mode.load(); return m == 2 || ((m == 1 || m == 3) && firstPerson.load() == 1); }
inline std::atomic<int> gameDot{0};           // the game's own ranged reticle seen in the HUD picture's middle (last probe)
inline std::atomic<int> gameDotAlpha{0};      // its strongest middle cell's alpha (0..255), for the log
// third person: the dot on the game camera's line (Always, or First person + aiming while the game shows its reticle)
inline bool thirdPersonWanted() { const int m = mode.load(); return m == 2 || m == 3; }
inline bool thirdPersonShown() { const int m = mode.load(); return m == 2 || (m == 3 && gameDot.load() != 0); }
inline int dotThreshold() { static const int t = [] { const char* e = std::getenv("EVR_FORK_RETICLE_ALPHA"); const int v = e ? std::atoi(e) : 6; return v > 0 && v < 256 ? v : 6; }(); return t; }
}  // namespace evr::fork::reticle
