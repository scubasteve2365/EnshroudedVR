#pragma once
// Fork (scubasteve2365) 2026-11-16: the mod menu's Snapshot (headset feedback: "a button that saves the current eye picture, so I can
// show you things"). On a press, both eyes of one frame at full size, taken where the mod finishes each eye's picture:
// momotori's afterCopy for an eye the game drew and afterWarp for the eye the Alternate eye rebuild made (layer/native_xr.hpp),
// so Native and Alternate eye are both what the headset got. Nothing is copied or read back unless the button was pressed:
// record() returns at once while not armed. Written as native-xr/eyesnap-eye-0.ppm / -1.ppm in the start's log folder,
// then fork_snapshot.hpp makes the PNG, the JPEG and the settings text from them.
#include <evr/stereo_transfer.hpp>
#include <evr/vulkan.hpp>

#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
#include <thread>
#include <vector>

#include "fork_startup_log.hpp"

namespace evr::fork::eyesnap {

inline std::atomic<int> armed{0};            // 1: take the next drawn eye and then the other eye
inline std::atomic<bool> wantUi{false};      // 2026-11-16: also momotori's UI picture (the HUD is its own quad layer, not in the eyes)
inline std::atomic<uint64_t> uiDone{0};
inline std::atomic<uint64_t> done{0};        // pairs written
inline std::atomic<bool> writing{false};
struct Eye {
    VkBuffer buffer{};
    VkDeviceMemory memory{};
    uint32_t w = 0, h = 0;
    VkFormat format = VK_FORMAT_UNDEFINED;
    bool rebuilt = false;
};
inline Eye eyes[2];
inline int mask = 0;

inline void freeEyes(evr::Vulkan& v) {
    for (auto& e : eyes) {
        if (e.buffer) v.vkDestroyBuffer(v.device, e.buffer, nullptr);
        if (e.memory) v.vkFreeMemory(v.device, e.memory, nullptr);
        e = Eye{};
    }
}

inline void writeLater(evr::Vulkan* v, std::string dir) {
    writing = true;
    std::thread([v, dir] {
        std::this_thread::sleep_for(std::chrono::milliseconds(500));   // the frame's GPU work is long done
        for (int e = 0; e < 2; ++e) {
            const Eye& eye = eyes[e];
            const VkDeviceSize bytes = VkDeviceSize(eye.w) * eye.h * 4;
            void* mapped = nullptr;
            if (!eye.memory || v->vkMapMemory(v->device, eye.memory, 0, bytes, 0, &mapped) != VK_SUCCESS) continue;
            const bool bgr = eye.format == VK_FORMAT_B8G8R8A8_UNORM || eye.format == VK_FORMAT_B8G8R8A8_SRGB;
            std::ofstream out(dir + "/eyesnap-eye-" + std::to_string(e) + ".ppm", std::ios::binary);
            out << "P6\n" << eye.w << ' ' << eye.h << "\n255\n";
            std::string row(size_t(eye.w) * 3, '\0');
            const auto* p = static_cast<const unsigned char*>(mapped);
            for (uint32_t y = 0; y < eye.h; ++y) {
                const auto* r = p + size_t(y) * eye.w * 4;
                for (uint32_t x = 0; x < eye.w; ++x) {
                    row[x * 3] = char(r[x * 4 + (bgr ? 2 : 0)]);
                    row[x * 3 + 1] = char(r[x * 4 + 1]);
                    row[x * 3 + 2] = char(r[x * 4 + (bgr ? 0 : 2)]);
                }
                out.write(row.data(), std::streamsize(row.size()));
            }
            v->vkUnmapMemory(v->device, eye.memory);
        }
        startup::line(std::string("eye snapshot written (") + (eyes[0].rebuilt || eyes[1].rebuilt ? "Rebuilt Stereo, one eye rebuilt" : "both eyes drawn") + "), " +
                      std::to_string(eyes[0].w) + " x " + std::to_string(eyes[0].h));
        // 2026-11-30: which eye this frame rebuilt, for the snapshot's .txt (fork_snapshot.hpp)
        std::ofstream(dir + "/eyesnap-rebuilt.txt") << (eyes[0].rebuilt ? "left" : eyes[1].rebuilt ? "right" : "none");
        freeEyes(*v);   // the buffers are not kept (about 40 MB an eye)
        mask = 0;
        ++done;
        writing = false;
    }).detach();
}

// From afterCopy (rebuilt false) and afterWarp (rebuilt true), with the eye's finished picture in dst.layout.
inline void record(VkCommandBuffer cmd, uint32_t eye, const TransferImage& dst, bool rebuilt, evr::Vulkan& v, const std::string& output) noexcept {
    if (!armed.load(std::memory_order_relaxed) || eye > 1 || writing.load()) return;
    try {
        // start with a drawn eye, so the pair is one frame's (the eye left out is rebuilt after the drawn one is copied)
        if (mask == 0 && rebuilt) return;
        if (mask & (1 << eye)) return;
        Eye& e = eyes[eye];
        e.w = dst.width; e.h = dst.height; e.format = dst.format; e.rebuilt = rebuilt;
        const VkDeviceSize bytes = VkDeviceSize(e.w) * e.h * 4;
        VkBufferCreateInfo b{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        b.size = bytes;
        b.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        vkCheck(v.vkCreateBuffer(v.device, &b, nullptr, &e.buffer), "eye snapshot buffer");
        VkMemoryRequirements req{};
        v.vkGetBufferMemoryRequirements(v.device, e.buffer, &req);
        e.memory = v.allocate(req, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, VK_MEMORY_PROPERTY_HOST_CACHED_BIT);
        vkCheck(v.vkBindBufferMemory(v.device, e.buffer, e.memory, 0), "eye snapshot memory");
        auto barrier = [&](VkImageLayout from, VkImageLayout to, VkAccessFlags src, VkAccessFlags dstAccess) {
            VkImageMemoryBarrier m{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
            m.oldLayout = from; m.newLayout = to; m.srcAccessMask = src; m.dstAccessMask = dstAccess;
            m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            m.image = dst.image; m.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
            v.vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, nullptr, 0, nullptr, 1, &m);
        };
        const VkImageLayout layout = dst.layout == VK_IMAGE_LAYOUT_UNDEFINED ? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL : dst.layout;
        barrier(layout, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_ACCESS_MEMORY_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT);
        VkBufferImageCopy region{};
        region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        region.imageExtent = {e.w, e.h, 1};
        v.vkCmdCopyImageToBuffer(cmd, dst.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, e.buffer, 1, &region);
        barrier(VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, layout, VK_ACCESS_TRANSFER_READ_BIT, VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT);
        mask |= 1 << eye;
        if (mask == 3) {
            armed = 0;
            writeLater(&v, output + "/native-xr");
        }
    } catch (const std::exception& ex) {
        startup::line(std::string("eye snapshot failed: ") + ex.what());
        armed = 0;
        mask = 0;
    }
}

// The UI picture (layer/native_xr.hpp, from momotori's UI target's mapped copy, as his bug report reads it): RGBA, premultiplied,
// written as native-xr/eyesnap-ui.rgba with a one-line header "EVRUI <w> <h>".
inline void writeUi(const std::string& dir, uint32_t w, uint32_t h, const std::vector<uint8_t>& rgba) {
    std::ofstream out(dir + "/eyesnap-ui.rgba", std::ios::binary);
    out << "EVRUI " << w << ' ' << h << '\n';
    out.write(reinterpret_cast<const char*>(rgba.data()), std::streamsize(rgba.size()));
    ++uiDone;
}

}  // namespace evr::fork::eyesnap

// The mod menu (fork_snapshot.hpp) asks for a pair and waits for evrForkEyeSnapDone to move on.
extern "C" __declspec(dllexport) void evrForkEyeSnap() noexcept { ::evr::fork::eyesnap::wantUi = true; ::evr::fork::eyesnap::armed = 1; }
extern "C" __declspec(dllexport) uint64_t evrForkEyeSnapUiDone() noexcept { return ::evr::fork::eyesnap::uiDone.load(); }
extern "C" __declspec(dllexport) uint64_t evrForkEyeSnapDone() noexcept { return ::evr::fork::eyesnap::done.load(); }
