#pragma once
// Fork (scubasteve2365): alternate eye mode 3 and the same-moment check (headset feedback 2026-11-11: mode 3 first).
//   Mode 3 ([Picture] EyeWarp=3, EVR_EYE_WARP=3): the eye left out is made from its own last picture, moved by depth and
//   carried on by its things' own motion, the other eye's picture of this frame only in the holes (EyeWarp::drawMode3,
//   fork/fork_eye_warp_mode3.inl).
//   The motion: game ticks since the eye's own picture was kept (the frames' predicted display times, 60 ticks a second),
//   times EVR_FORK_MODE3_MOTION_GAIN (default 1).
//   Same-moment check (EVR_FORK_SAME_MOMENT=N, with both eyes drawn every frame, AlternateEyes=0, and the warp made by
//   [Environment] EVR_EYE_WARP=2): every N frames the right eye is not kept that frame, so its kept picture is the last
//   frame's while the left eye's is this frame's (as in alternation); the right eye is then made with modes 1, 2 and 3 and
//   each compared with the real right eye of the same frame. Logged as fork_mode_check; EVR_FORK_SAME_MOMENT_CAPTURE=M
//   writes the first M checks' pictures (native-xr/same-<frame>-mode<m>.ppm and same-<frame>-real.ppm).
#include <evr/eye_warp.hpp>
#include "fork_alt_env.hpp"
#include <algorithm>

#include <array>
#include <atomic>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <string>

namespace evr::fork::alt {


inline float motionGain() {
    static const float g = [] { const char* v = std::getenv("EVR_FORK_MODE3_MOTION_GAIN"); const float f = v ? std::strtof(v, nullptr) : 1.f;
                                return f >= 0.f && f <= 4.f ? f : 1.f; }();
    return g;
}
// For momotori's eye_warp log line (layer/native_xr.hpp): the kept view's and this frame's orientation and field of view,
// and the follow pose (keptAt), so a log shows whether the warp of a still scene is the identity (2026-11-13, mode 3 bug).
inline std::string poseText(const XrView& kept, const XrView& now, const XrPosef* at) {
    std::ostringstream o; o.precision(6);
    const auto q = [&](const XrQuaternionf& r) { o << '[' << r.x << ',' << r.y << ',' << r.z << ',' << r.w << ']'; };
    const auto f = [&](const XrFovf& v) { o << '[' << v.angleLeft << ',' << v.angleRight << ',' << v.angleDown << ',' << v.angleUp << ']'; };
    o << ",\"fork_kept_orientation\":"; q(kept.pose.orientation);
    o << ",\"fork_orientation\":"; q(now.pose.orientation);
    o << ",\"fork_kept_fov\":"; f(kept.fov);
    o << ",\"fork_fov\":"; f(now.fov);
    if (at) { o << ",\"fork_kept_at\":[" << at->position.x << ',' << at->position.y << ',' << at->position.z << "],\"fork_kept_at_orientation\":"; q(at->orientation); }
    return o.str();
}
inline std::array<int64_t, 2> keptTime{0, 0};
inline unsigned checks = 0;

// Called where the eye's picture would be kept: true = do not keep it this frame (the check's frame, right eye).
inline bool skipKeep(uint32_t eye, uint64_t frame, int64_t time) {
    const unsigned n = sameMomentEvery();
    if (n && eye == 1 && frame % n == 0) return true;
    if (eye < 2) keptTime[eye] = time;
    return false;
}
// Game ticks to carry the eye's own picture's things on by, for a frame displayed at `now`.
inline float motionForFrames(uint64_t now, uint64_t kept) { return now > kept ? float(now - kept) * motionGain() : 0.f; }
inline float motionFor(uint32_t eye, int64_t now) {
    if (eye >= 2 || !keptTime[eye] || now <= keptTime[eye]) return 0.f;
    const float ticks = float(double(now - keptTime[eye]) / 16666667.0);
    return std::clamp(ticks * motionGain(), 0.f, 4.f);
}

// After the frame's eyes were copied and kept: the check, if this is its frame. Returns the log fields, empty if none.
template <class Snapshot>
std::string sameMomentCheck(EyeWarp* warp, const TransferImage& realRight, const Snapshot& snapshot, uint64_t frame, uint32_t eyes,
                            const std::string& output, const XrPosef* worldMotion, const XrPosef* prevMotion = nullptr) {
    const unsigned n = sameMomentEvery();
    if (!n || !warp || eyes != 3 || frame % n != 0) return {};
    if (!warp->keptThisFrame(0, frame) || warp->keptFrame(1) + 1 != frame) return {};
    static const unsigned captures = envNumber("EVR_FORK_SAME_MOMENT_CAPTURE", 0);
    // pictures while the world moves (walking, turning), where the modes differ: the crops of the character and the braziers
    static unsigned captured = 0;
    const bool moving = worldMotion && (std::abs(worldMotion->position.x) + std::abs(worldMotion->position.z) > 0.002f ||
                                        std::abs(worldMotion->orientation.y) > 0.0005f);
    const bool capture = captured < captures && moving;
    if (capture) ++captured;
    std::ostringstream o;
    o.precision(5);
    o << "\"frame\":" << frame << ",\"own_age_ticks\":" << motionFor(1, snapshot.predictedDisplayTime) / motionGain();
    // the own picture's place now: this frame's world motion applied to the pose it was drawn with (momotori's carried())
    XrPosef keptAt = warp->keptView(1).pose;
    if (worldMotion) keptAt = compose(*worldMotion, keptAt);
    const float frames = float(frame - warp->keptFrame(1));
    o << ",\"frames\":" << frames << ",\"world_moved\":" << (worldMotion ? "true" : "false");
    for (int mode = 1; mode <= 11; ++mode) {   // 5: the splat (0.1.31's Alternate eye rebuild); 6 to 8: + the guide's steps 7, 8, 9
        std::vector<uint8_t> made, real;
        const float motion = mode >= 3 ? frames * motionGain() : 0.f;   // mode 4: mode 3 with the nearer-wins pass
        const auto c = warp->checkMode(mode, 1, realRight, snapshot.views[1], motion, mode == 1, &keptAt, capture ? &made : nullptr, capture && mode == 1 ? &real : nullptr);
        o << ",\"mode" << mode << "\":{\"mean\":" << c.mean << ",\"off24\":" << c.offShare << ",\"bright\":" << c.bright << ",\"holes\":" << c.holes << '}';
        if (capture) {
            if (mode <= 11) warp->writePpm(output + "/native-xr/same-" + std::to_string(frame) + "-mode" + std::to_string(mode) + ".ppm", made);
            if (mode == 1) warp->writePpm(output + "/native-xr/same-" + std::to_string(frame) + "-real.ppm", real);
        }
    }
    // 2026-11-18, first person: mode 12 = mode 9 with the previous frame's world motion (a one-frame offset?), mode 13 = mode 9 with
    // no world motion at all (the kept pose as drawn)
    {
        XrPosef prevAt = warp->keptView(1).pose;
        if (prevMotion) prevAt = compose(*prevMotion, prevAt);
        XrPosef noneAt = warp->keptView(1).pose;
        const auto c12 = warp->checkMode(9, 1, realRight, snapshot.views[1], frames * motionGain(), false, &prevAt, nullptr, nullptr);
        const auto c13 = warp->checkMode(9, 1, realRight, snapshot.views[1], frames * motionGain(), false, &noneAt, nullptr, nullptr);
        o << ",\"mode12\":{\"mean\":" << c12.mean << ",\"off24\":" << c12.offShare << ",\"bright\":" << c12.bright << ",\"holes\":" << c12.holes << '}'
          << ",\"mode13\":{\"mean\":" << c13.mean << ",\"off24\":" << c13.offShare << ",\"bright\":" << c13.bright << ",\"holes\":" << c13.holes << '}'
          << ",\"prev_motion\":" << (prevMotion ? "true" : "false");
        // 2026-12-14: 14 = default + gap fill, 15 = default + outline edges (fork_eye_warp_mode3.inl steps)
        for (int m = 14; m <= 18; ++m) {   // 18: 0.1.67 lab, the drawn eye alone   // 2026-12-17: 16, 17 (fork_eye_warp_mode3.inl)
            std::vector<uint8_t> made;
            const auto c = warp->checkMode(m, 1, realRight, snapshot.views[1], frames * motionGain(), false, &keptAt, capture ? &made : nullptr, nullptr);
            o << ",\"mode" << m << "\":{\"mean\":" << c.mean << ",\"off24\":" << c.offShare << ",\"bright\":" << c.bright << ",\"holes\":" << c.holes << '}';
            if (capture) warp->writePpm(output + "/native-xr/same-" + std::to_string(frame) + "-mode" + std::to_string(m) + ".ppm", made);
        }
        if (worldMotion) o << ",\"motion_xyz\":[" << worldMotion->position.x << ',' << worldMotion->position.y << ',' << worldMotion->position.z << "],\"motion_qy\":" << worldMotion->orientation.y;
    }
    ++checks;
    return o.str();
}

}  // namespace evr::fork::alt
