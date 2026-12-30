#pragma once
// Fork (scubasteve2365) 0.1.62, lab only: a moving head for a headset that stands still (a test driver). The eye poses
// that xrLocateViews returns are turned and shifted about the point between the eyes, as a smooth function of the
// display time, so every place that locates the views for the same time gets the same pose. Off (0) unless the lab
// request head_sway=N (degrees of yaw swing, 1 .. 45) or EVR_FORK_HEAD_SWAY=N set it. No menu row.
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <openxr/openxr.h>

namespace evr::fork::headSway {
inline std::atomic<int> degrees{[] { const char* v = std::getenv("EVR_FORK_HEAD_SWAY"); const int n = v ? std::atoi(v) : 0; return n < 0 ? 0 : n > 45 ? 45 : n; }()};

inline XrQuaternionf mul(const XrQuaternionf& a, const XrQuaternionf& b) noexcept {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
inline XrVector3f turn(const XrQuaternionf& q, const XrVector3f& v) noexcept {
    const XrQuaternionf p{v.x, v.y, v.z, 0.f}, c{-q.x, -q.y, -q.z, q.w};
    const XrQuaternionf r = mul(mul(q, p), c);
    return {r.x, r.y, r.z};
}
inline void apply(XrView* views, XrTime time) noexcept {
    const int n = degrees.load(std::memory_order_relaxed);
    if (n <= 0 || !views) return;
    const double t = double(time) * 1e-9, two = 6.283185307179586, rad = 0.017453292519943295;
    const double yaw = n * rad * (std::sin(two * 0.23 * t) + 0.25 * std::sin(two * 0.9 * t));
    const double pitch = n * rad * 0.33 * std::sin(two * 0.31 * t + 1.0);
    const XrQuaternionf qy{0.f, float(std::sin(yaw / 2)), 0.f, float(std::cos(yaw / 2))};
    const XrQuaternionf qp{float(std::sin(pitch / 2)), 0.f, 0.f, float(std::cos(pitch / 2))};
    const XrQuaternionf q = mul(qy, qp);
    const XrVector3f shift{float(0.004 * n * std::sin(two * 0.17 * t + 2.0)), float(0.002 * n * std::sin(two * 0.41 * t)), 0.f};
    const XrVector3f mid{(views[0].pose.position.x + views[1].pose.position.x) / 2, (views[0].pose.position.y + views[1].pose.position.y) / 2,
                         (views[0].pose.position.z + views[1].pose.position.z) / 2};
    for (int e = 0; e < 2; ++e) {
        auto& p = views[e].pose;
        const XrVector3f d = turn(q, {p.position.x - mid.x, p.position.y - mid.y, p.position.z - mid.z});
        p.position = {mid.x + d.x + shift.x, mid.y + d.y + shift.y, mid.z + d.z + shift.z};
        p.orientation = mul(q, p.orientation);
    }
}
}  // namespace evr::fork::headSway
