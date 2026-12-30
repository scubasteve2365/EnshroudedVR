#pragma once
// Fork (scubasteve2365) 2026-11-14: frames by the eyes the game drew in them (openxr_client.hpp's stereo_frame eyeMask:
// 1 left, 2 right, 3 both), printed every 10 s in logs\gpu_timing.log (fork_submit_timing.hpp): the headset PC's Alternate eye was as
// slow as both eyes drawn; this says whether the game still drew both there.
#include <atomic>
#include <cstdint>
namespace evr::fork::eyecount {
inline std::atomic<uint64_t> frames[4]{};
inline void note(uint32_t mask) noexcept { frames[mask & 3u].fetch_add(1, std::memory_order_relaxed); }
}
