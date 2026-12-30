// Fork (scubasteve2365) 0.1.62: the eye watch. Twice a second it compares the two eye pictures of one frame as the headset
// gets them, and in Rebuilt Stereo, when they differ for 6 seconds or more (light in one eye only), it asks the mod menu for
// one Snapshot by itself: the fault is then caught with its black box and light lists without the player doing anything.
// The measure: the picture in 6 x 6 cells, mean brightness of each cell, right minus left, and per cell the smallest
// such difference over sideways shifts (so near things, which sit elsewhere in each eye, count little), summed over the
// four middle columns. Saved faulty pairs score 26 to 96, clean pairs under 9, a flame right at the camera up to 13; a check
// differs over 20. A camera beside a door post or a wall scores high too, for as long as it stays there, so the alarm needs
// 12 differing checks among the last 16 (6 to 8 seconds) and some of its Snapshots will show only that.
// Cost: 48 pixel rows of each eye copied to a small buffer twice a second (about half a megabyte an eye) and summed
// half a second later; nothing else, and nothing at all with Developer tab > Eye watch Off.
// Called from the layer where the Snapshot is (native_xr.hpp afterCopy with a drawn eye, afterWarp with a rebuilt eye).
#pragma once
#include "fork_eye_watch_state.hpp"

namespace evr::fork::eyeWatch {

constexpr uint32_t kRows = 48, kGrid = 6;
struct Eye {
    VkBuffer buffer{};
    VkDeviceMemory memory{};
    const unsigned char* mapped = nullptr;
    uint32_t w = 0, h = 0;
    bool rebuilt = false;
};
inline Eye eyes[2];
inline int mask = 0;
inline bool pairReady = false, alarmOn = false, failed = false;
inline uint64_t lastStart = 0, readyAt = 0, lastAlarm = 0, alarmSince = 0, lastSummary = 0, lastHeal = 0;
inline unsigned healsThisAlarm = 0;
inline int suspectRun = 0, cleanRun = 0;
inline unsigned alarmCount = 0, checks = 0, suspects = 0;
inline float worst = 0;

inline void ensure(Eye& e, evr::Vulkan& v, uint32_t w, uint32_t h) {
    if (e.buffer && e.w == w && e.h == h) return;
    if (e.memory && e.mapped) v.vkUnmapMemory(v.device, e.memory);
    if (e.buffer) v.vkDestroyBuffer(v.device, e.buffer, nullptr);
    if (e.memory) v.vkFreeMemory(v.device, e.memory, nullptr);
    e = Eye{};
    VkBufferCreateInfo b{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    b.size = VkDeviceSize(w) * kRows * 4;
    b.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    vkCheck(v.vkCreateBuffer(v.device, &b, nullptr, &e.buffer), "eye watch buffer");
    VkMemoryRequirements req{};
    v.vkGetBufferMemoryRequirements(v.device, e.buffer, &req);
    e.memory = v.allocate(req, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, VK_MEMORY_PROPERTY_HOST_CACHED_BIT);
    vkCheck(v.vkBindBufferMemory(v.device, e.buffer, e.memory, 0), "eye watch memory");
    void* p = nullptr;
    vkCheck(v.vkMapMemory(v.device, e.memory, 0, b.size, 0, &p), "eye watch map");
    e.mapped = static_cast<const unsigned char*>(p);
    e.w = w; e.h = h;
}

// The pair copied half a second ago: score it, keep the line, raise or clear the alarm.
inline void evaluate(uint64_t now) {
    const Eye& l = eyes[0]; const Eye& r = eyes[1];
    if (!l.mapped || !r.mapped || l.w != r.w || l.h != r.h || !l.w) return;
    // every 4th pixel of the 48 rows as brightness, summed along each row, so a cell's mean at any sideways shift is cheap
    const uint32_t n = l.w / 4;
    static std::vector<double> prefix[2];
    for (int e = 0; e < 2; ++e) {
        prefix[e].assign(size_t(kRows) * (n + 1), 0.0);
        for (uint32_t row = 0; row < kRows; ++row) {
            const auto* p = eyes[e].mapped + size_t(row) * l.w * 4;
            double* out = prefix[e].data() + size_t(row) * (n + 1);
            double run = 0;
            for (uint32_t x = 0; x < n; ++x) { run += (p[x * 16] + 2 * p[x * 16 + 1] + p[x * 16 + 2]) * 0.25; out[x + 1] = run; }
        }
    }
    auto cell = [&](int e, uint32_t gy, int x0, int x1) {
        double s = 0;
        const uint32_t r0 = gy * kRows / kGrid, r1 = (gy + 1) * kRows / kGrid;
        for (uint32_t row = r0; row < r1; ++row) { const double* q = prefix[e].data() + size_t(row) * (n + 1); s += q[x1] - q[x0]; }
        return s / (double(r1 - r0) * (x1 - x0));
    };
    // Per cell the smallest difference over sideways shifts of the right eye's window (up to a tenth of the width): a near
    // thing sits at another place in each eye and lines up at some shift, light that is in one eye only does not.
    const int smax = int(n / 10), step = int(n / 100) > 0 ? int(n / 100) : 1;
    float maxCell = 0, total = 0, inner = 0; int over8 = 0, over5 = 0, at = 0; double meanL = 0, meanR = 0;
    for (uint32_t y = 0; y < kGrid; ++y)
        for (uint32_t x = 0; x < kGrid; ++x) {
            const int x0 = int(x * n / kGrid), x1 = int((x + 1) * n / kGrid);
            const double a = cell(0, y, x0, x1), b = cell(1, y, x0, x1);
            meanL += a / (kGrid * kGrid); meanR += b / (kGrid * kGrid);
            double best = b - a;
            for (int s = -smax; s <= smax; s += step) {
                if (x0 + s < 0 || x1 + s > int(n)) continue;
                const double d = cell(1, y, x0 + s, x1 + s) - a;
                if ((d < 0 ? -d : d) < (best < 0 ? -best : best)) best = d;
            }
            const float m = float(best < 0 ? -best : best);
            total += m;
            if (x > 0 && x + 1 < kGrid) inner += m;   // the side columns see things the other eye does not (the view's edge)
            if (m > maxCell) { maxCell = m; at = int(y * 10 + x); }
            if (m > 8) ++over8;
            if (m > 5) ++over5;
        }
    const bool rebuilt = l.rebuilt || r.rebuilt;
    const bool suspect = inner > 20 || forceDiffer.load();   // tuned on saved Snapshots (light_mismatch_tools/watch_sim.py)
    ++checks;
    static unsigned recent = 0;   // the last 16 checks (8 s), one bit each
    recent = ((recent << 1) | (suspect ? 1u : 0u)) & 0xffffu;
    suspectRun = 0; for (unsigned b = recent; b; b >>= 1) suspectRun += int(b & 1u);
    if (suspect) { ++suspects; cleanRun = 0; } else ++cleanRun;
    if (maxCell > worst) worst = maxCell;
    char text[240];
    std::time_t t = std::time(nullptr); std::tm local{}; localtime_s(&local, &t);
    std::snprintf(text, sizeof text, "%02d:%02d:%02d max cell %.1f at row %d col %d, cells over 5: %d, over 8: %d, sum %.0f, inner sum %.0f, mean left %.1f right %.1f, %s%s",
                  local.tm_hour, local.tm_min, local.tm_sec, maxCell, at / 10, at % 10, over5, over8, total, inner, meanL, meanR,
                  rebuilt ? (l.rebuilt ? "left eye rebuilt" : "right eye rebuilt") : "both eyes drawn", suspect ? ", DIFFER" : "");
    remember(text);
    if (logAll.load() || suspect) startup::line(std::string("eye watch: ") + text);
    // 0.1.63: a strong difference (inner sum over 60) raises the alarm after 4 checks in a row (2 s): the 7 and 8 s faults of
    // 2026-12-27 (Snapshots I and K) were over before the 6 s alarm's Snapshot was taken.
    static int strongRun = 0;
    strongRun = (rebuilt && inner > 60) ? strongRun + 1 : 0;
    if (rebuilt && suspect && (suspectRun >= 12 || strongRun >= (fastAlarm.load() ? 1 : 4)) && !alarmOn) {   // 12 of the last 16: a camera beside a wall or a door post passes sooner
        alarmOn = true; alarmSince = now;
        const bool take = fastAlarm.load() ? (!lastAlarm || now - lastAlarm > 20000) : alarmCount < 12 && (!lastAlarm || now - lastAlarm > 120000);   // 0.1.63: 2 minutes and 12 (5 and 6 before)
        startup::line(std::string(strongRun >= 4 ? "eye watch: THE EYES DIFFER strongly for 2 seconds (Rebuilt Stereo). " : "eye watch: THE EYES DIFFER for 6 seconds or more (Rebuilt Stereo). ") + (take ? "Taking a Snapshot." : "No Snapshot (one was taken in the last 2 minutes, or 12 this start)."));
        if (take) { ++alarmCount; lastAlarm = now; ++alarms; }
        healsThisAlarm = 0; lastHeal = now;   // 0.1.63: the first both-eyes moment 20 s after the alarm (4 s before): most faults ended by themselves in 6 to 18 s, and the record should see that undisturbed   // the first both-eyes moment 4 s after the alarm, when the Snapshot has its frames
    } else if (alarmOn && cleanRun >= 6) {
        alarmOn = false;
        startup::line("eye watch: the eyes match again, after " + std::to_string((now - alarmSince) / 1000) + " s");
    }
    // While the eyes differ: both eyes drawn for 30 frames, as a Native and back switch does (that has cleared the light
    // fault every time). At most three times an alarm, 20 s apart; the log says whether the eyes matched again after it.
    if (alarmOn && heal.load() && healsThisAlarm < 3 && now - lastHeal >= (healsThisAlarm ? 20000u : healFirstMs())) {   // 0.1.80 lab: healFirstMs
        ++healsThisAlarm; lastHeal = now; ++heals;
        startup::line("eye watch: asking for both eyes for 30 frames (" + std::to_string(healsThisAlarm) + " of 3), the eyes have differed for " + std::to_string((now - alarmSince) / 1000) + " s");
    }
    if (now - lastSummary > 60000) {
        if (lastSummary) startup::line("eye watch: " + std::to_string(checks) + " checks this start, " + std::to_string(suspects) + " differing, worst cell " + std::to_string(int(worst + 0.5f)) +
                                       (alarmOn ? ", the eyes differ now" : ""));
        lastSummary = now;
    }
}

// 0.1.69: each eye's mean brightness (every 4th pixel of the 48 rows) and of its left, middle and right third, as a line
// of the after-loading record: "eyes <ms> L mean l m r R mean l m r rebuilt <0 none, 1 left, 2 right>"
inline uint64_t lastFull = 0;
inline void means(uint64_t now) {
    const auto note = loadingNote.load(std::memory_order_relaxed);
    const Eye& l = eyes[0]; const Eye& r = eyes[1];
    if (!alive(reinterpret_cast<const void*>(note)) || !l.mapped || !r.mapped || l.w != r.w || l.h != r.h || !l.w) return;
    const uint32_t n = l.w / 4;
    double m[2][3]{};
    for (int e = 0; e < 2; ++e)
        for (uint32_t row = 0; row < kRows; ++row) {
            const auto* p = eyes[e].mapped + size_t(row) * l.w * 4;
            for (uint32_t x = 0; x < n; ++x) m[e][x * 3 / n] += (p[x * 16] + 2 * p[x * 16 + 1] + p[x * 16 + 2]) * 0.25;
        }
    const double third = double(kRows) * (n / 3.0);
    char text[200];
    std::snprintf(text, sizeof text, "eyes %llu L %.1f %.1f %.1f %.1f R %.1f %.1f %.1f %.1f rebuilt %d", static_cast<unsigned long long>(now),
                  (m[0][0] + m[0][1] + m[0][2]) / (3 * third), m[0][0] / third, m[0][1] / third, m[0][2] / third,
                  (m[1][0] + m[1][1] + m[1][2]) / (3 * third), m[1][0] / third, m[1][1] / third, m[1][2] / third, l.rebuilt ? 1 : r.rebuilt ? 2 : 0);
    note(text);
}

// From afterCopy (rebuilt false) and afterWarp (rebuilt true), with the eye's finished picture in dst.layout.
inline void record(VkCommandBuffer cmd, uint32_t eye, const TransferImage& dst, bool rebuilt, evr::Vulkan& v) noexcept {
    if (failed || eye > 1 || !enabled.load(std::memory_order_relaxed)) return;
    try {
        const uint64_t now = GetTickCount64();
        if (mask == 0) {
            // 0.1.69: while the game loads and for 20 s after it, a pair every frame and each eye's mean brightness into the
            // after-loading record (a pair is read one frame after its copy was recorded, so a line may lag a frame)
            const auto stateFn = loadingState.load(std::memory_order_relaxed);
            const uint64_t st = alive(reinterpret_cast<const void*>(stateFn)) ? stateFn() : 0;
            const bool fast = st == 1 || (st >= 2 && st < 20002);
            if (rebuilt) return;   // start with a drawn eye, so the pair is one frame's
            if (fast && pairReady) means(now);
            if (now - lastStart < 500 && !fast) return;
            if (pairReady) { if (now - lastFull >= 500) { evaluate(now); lastFull = now; } pairReady = false; }
            lastStart = now;
        } else if (mask & (1 << eye)) {   // the other eye of that frame never came: start again later
            mask = 0;
            return;
        }
        Eye& e = eyes[eye];
        ensure(e, v, dst.width, dst.height);
        e.rebuilt = rebuilt;
        auto barrier = [&](VkImageLayout from, VkImageLayout to, VkAccessFlags src, VkAccessFlags dstAccess) {
            VkImageMemoryBarrier m{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
            m.oldLayout = from; m.newLayout = to; m.srcAccessMask = src; m.dstAccessMask = dstAccess;
            m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            m.image = dst.image; m.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
            v.vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, nullptr, 0, nullptr, 1, &m);
        };
        const VkImageLayout layout = dst.layout == VK_IMAGE_LAYOUT_UNDEFINED ? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL : dst.layout;
        barrier(layout, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_ACCESS_MEMORY_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT);
        VkBufferImageCopy regions[kRows]{};
        for (uint32_t i = 0; i < kRows; ++i) {
            regions[i].bufferOffset = VkDeviceSize(i) * e.w * 4;
            regions[i].imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
            regions[i].imageOffset = {0, int32_t((2 * i + 1) * e.h / (2 * kRows)), 0};
            regions[i].imageExtent = {e.w, 1, 1};
        }
        v.vkCmdCopyImageToBuffer(cmd, dst.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, e.buffer, kRows, regions);
        barrier(VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, layout, VK_ACCESS_TRANSFER_READ_BIT, VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT);
        mask |= 1 << eye;
        if (mask == 3) { mask = 0; pairReady = true; readyAt = now; }
    } catch (const std::exception& ex) {
        failed = true;
        startup::line(std::string("eye watch failed and is off for this start: ") + ex.what());
    }
}

}  // namespace evr::fork::eyeWatch
