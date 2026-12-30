#pragma once
#include <atomic>
#include <cmath>
#include <cstdlib>
namespace evr {
// fork (scubasteve2365) 2026-11-14: the game places each eye at its tracked position times the world scale (hooks
// cameraPosition, anchor.worldUnitsPerMeter = the menu's World scale), while the rebuild moved the picture by the tracked
// positions in metres: at any scale but 100 % the other eye's picture was shifted by the wrong separation (headset feedback: double
// eyes, ghosting and flicker far worse above 100 %). The layer's menu sets this with the hooks' scale. EVR_FORK_WARP_WORLD_SCALE=0: as before.
inline std::atomic<float> forkWarpWorldScale{1.f};
inline float forkWarpScale(){static const bool on=[]{const char* e=std::getenv("EVR_FORK_WARP_WORLD_SCALE");return !(e&&e[0]=='0'&&!e[1]);}();
    const float s=forkWarpWorldScale.load(std::memory_order_relaxed);return on&&std::isfinite(s)&&s>=0.25f&&s<=4.f?s:1.f;}
// fork 2026-12-14: extra flags of the real rebuild (shaders/fork_splat.comp 1024 gap fill, 2048 outline edges, 4096 sky nearest,
// 8192 lab tint of the fills), from the menu's "Rebuilt gaps" row (live); the lab check's modes set their own.
inline std::atomic<int> forkDrawnOnly{0};   // 0.1.67 lab (fixed_eye): 1 = the rebuild takes nothing from the eye's own last picture (it is never drawn)
inline std::atomic<int> forkSplatExtra{-1};   // -1: not set by the menu yet (EVR_FORK_SPLAT_STEPS or the default)
}
