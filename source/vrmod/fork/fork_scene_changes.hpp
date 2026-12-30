// Fork (scubasteve2365) 0.1.83 lab: which View is handed the scene's changes, frame by frame. Only with the environment
// variable EVR_FORK_SCENE_CHANGES=1 (off: one branch per eye render, nothing else). The game's View render empties the
// View's own change list (View+0xef8 = count) and fills it from the scene's list of that frame, then steps the View's
// ray tracing scene object (View+0xed8) with it. After each eye's render this reads the count the View was given and
// writes a line to <logs>\scene_changes.log when it is not 0, and a totals line every 2000 eye renders:
//   frame eye(0 left, 1 right) mask(1 left alone, 2 right alone, 3 both) lent(1: the right eye drew with the left eye's
//   scene object) count
// Included by hooks/view_resource_probe.cpp after fork_after_loading.hpp (it uses that file's log folder and read<>).
#pragma once
namespace forkSceneChanges {
inline bool armed() noexcept {
    static const bool yes = [] { const char* v = std::getenv("EVR_FORK_SCENE_CHANGES"); return v && !std::strcmp(v, "1"); }();
    return yes;
}
inline std::mutex mutex;
inline std::string pending;
inline uint64_t renders[2]{}, nonZero[2]{}, sum[2]{}, lentNonZero = 0, lentSum = 0, lines = 0;
inline void after(uintptr_t view, int eye, unsigned mask, uint64_t frame, bool lent) noexcept {
    if (!armed() || !view || eye < 0 || eye > 1) return;
    try {
        const uint64_t count = read<uint64_t>(view + 0xef8);
        std::lock_guard<std::mutex> lock(mutex);
        ++renders[eye];
        if (count) {
            ++nonZero[eye]; sum[eye] += count;
            if (lent) { ++lentNonZero; lentSum += count; }
            if (lines < 200000) { ++lines; pending += std::to_string(frame) + " " + std::to_string(eye) + " " + std::to_string(mask) + " " + (lent ? "1 " : "0 ") + std::to_string(count) + "\n"; }
        }
        const bool totals = (renders[0] + renders[1]) % 2000 == 0;
        if (totals)
            pending += "totals renders " + std::to_string(renders[0]) + " " + std::to_string(renders[1]) + " with_changes " + std::to_string(nonZero[0]) + " " + std::to_string(nonZero[1]) +
                       " changes " + std::to_string(sum[0]) + " " + std::to_string(sum[1]) + " of_them_into_the_lent_object " + std::to_string(lentNonZero) + " " + std::to_string(lentSum) + "\n";
        if (totals || pending.size() > 4096) {
            std::wstring path;
            { std::lock_guard<std::mutex> other(forkAfterLoading::mutex); path = forkAfterLoading::path; }
            const auto cut = path.find_last_of(L"\/");
            if (!path.empty() && cut != std::wstring::npos) {
                std::ofstream out(path.substr(0, cut + 1) + L"scene_changes.log", std::ios::binary | std::ios::app);
                out << pending; pending.clear();
            } else if (pending.size() > (1u << 20)) pending.clear();
        }
    } catch (...) {}
}
}  // namespace forkSceneChanges
