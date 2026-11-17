#pragma once
// Fork (scubasteve2365), lab tool for the alternate eye (Rift Apart guide, docs/Alternate_Eye_Depth_Rebuild_Guide_RiftApart.md):
// what the headset is given for the right eye, frame after frame, drawn or rebuilt. The same-moment check scores a rebuild
// on native frames; flicker (Steve, 0.1.6: "massive") is a change from one frame to the next in real alternation, so it
// has to be measured there.
// A file <start's log folder>/native-xr/fork-seq.request holding N (2..48) arms it: the next N right-eye pictures (a drawn
// eye from momotori's afterCopy, a rebuilt one from his afterWarp) are copied, a centre crop of up to 1400 x 1400, into
// host memory in the same command buffer (no waits), and a second later written as native-xr/seq-<k>-<drawn|rebuilt>.ppm.
// Off unless asked; nothing is allocated before.
#include <evr/stereo_transfer.hpp>
#include <evr/vulkan.hpp>

#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <thread>
#include <vector>

#include "fork_startup_log.hpp"

namespace evr::fork::seq {

struct State {
    std::vector<VkBuffer> buffers;
    std::vector<VkDeviceMemory> memory;
    std::vector<int> rebuilt;
    uint32_t x0 = 0, y0 = 0, w = 0, h = 0;
    VkFormat format = VK_FORMAT_UNDEFINED;
    int count = 0, next = -1;
    uint32_t eye = 1;   // 2026-11-16: "N E" in the request picks the eye (0 left, 1 right, the default)
    uint64_t calls = 0;
};
inline State state;
inline std::atomic<bool> writing{false};

inline void arm(evr::Vulkan& v, const TransferImage& dst, const std::string& output) {
    std::error_code ec;
    const auto request = std::filesystem::path(output) / "native-xr" / "fork-seq.request";
    if (writing.load() || state.next >= 0 || !std::filesystem::exists(request, ec)) return;
    int n = 16;
    int e = 1;
    { std::ifstream in(request); in >> n; if (!(in >> e)) e = 1; }
    state.eye = e == 0 ? 0u : 1u;
    std::filesystem::remove(request, ec);
    if (n < 2 || n > 48) n = 16;
    state.w = std::min<uint32_t>(dst.width, 1400);
    state.h = std::min<uint32_t>(dst.height, 1400);
    state.x0 = (dst.width - state.w) / 2;
    state.y0 = (dst.height - state.h) / 2;
    state.format = dst.format;
    const VkDeviceSize bytes = VkDeviceSize(state.w) * state.h * 4;
    for (int i = int(state.buffers.size()); i < n; ++i) {
        VkBufferCreateInfo b{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        b.size = bytes;
        b.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        VkBuffer buffer{};
        vkCheck(v.vkCreateBuffer(v.device, &b, nullptr, &buffer), "seq capture buffer");
        VkMemoryRequirements req{};
        v.vkGetBufferMemoryRequirements(v.device, buffer, &req);
        VkDeviceMemory m = v.allocate(req, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, VK_MEMORY_PROPERTY_HOST_CACHED_BIT);
        vkCheck(v.vkBindBufferMemory(v.device, buffer, m, 0), "seq capture memory");
        state.buffers.push_back(buffer);
        state.memory.push_back(m);
    }
    state.rebuilt.assign(size_t(n), 0);
    state.count = n;
    state.next = 0;
    startup::line("seq capture armed: the next " + std::to_string(n) + (state.eye ? " right" : " left") + "-eye pictures, centre crop " + std::to_string(state.w) + " x " + std::to_string(state.h));
}

inline void writeLater(evr::Vulkan* v, std::string dir) {
    writing = true;
    std::thread([v, dir] {
        std::this_thread::sleep_for(std::chrono::milliseconds(1500));   // the frames' GPU work is long done (lab tool)
        const VkDeviceSize bytes = VkDeviceSize(state.w) * state.h * 4;
        const bool bgr = state.format == VK_FORMAT_B8G8R8A8_UNORM || state.format == VK_FORMAT_B8G8R8A8_SRGB;
        std::vector<char> row(size_t(state.w) * 3);
        for (int k = 0; k < state.count; ++k) {
            void* mapped = nullptr;
            if (v->vkMapMemory(v->device, state.memory[size_t(k)], 0, bytes, 0, &mapped) != VK_SUCCESS) continue;
            char name[64];
            std::snprintf(name, sizeof name, "seq-%02d-%s.ppm", k, state.rebuilt[size_t(k)] ? "rebuilt" : "drawn");
            std::ofstream out(dir + "/" + name, std::ios::binary);
            out << "P6\n" << state.w << ' ' << state.h << "\n255\n";
            const auto* p = static_cast<const unsigned char*>(mapped);
            for (uint32_t y = 0; y < state.h; ++y) {
                const auto* r = p + size_t(y) * state.w * 4;
                for (uint32_t x = 0; x < state.w; ++x) {
                    row[x * 3] = char(r[x * 4 + (bgr ? 2 : 0)]);
                    row[x * 3 + 1] = char(r[x * 4 + 1]);
                    row[x * 3 + 2] = char(r[x * 4 + (bgr ? 0 : 2)]);
                }
                out.write(row.data(), std::streamsize(row.size()));
            }
            v->vkUnmapMemory(v->device, state.memory[size_t(k)]);
        }
        startup::line("seq capture written: " + std::to_string(state.count) + (state.eye ? " right" : " left") + "-eye pictures in " + dir);
        state.next = -1;
        writing = false;
    }).detach();
}

// From momotori's afterCopy (rebuilt=false) and afterWarp (rebuilt=true), first thing, with the image in dst.layout.
inline void record(VkCommandBuffer cmd, uint32_t eye, const TransferImage& dst, bool rebuilt, evr::Vulkan& v, const std::string& output) noexcept {
    if (eye > 1) return;
    try {
        if (state.next < 0) {
            if (eye == 1 && ++state.calls % 30 == 0) arm(v, dst, output);
            return;
        }
        if (eye != state.eye) return;
        if (state.next >= state.count || writing.load()) return;
        auto barrier = [&](VkImageLayout from, VkImageLayout to, VkAccessFlags src, VkAccessFlags dstAccess) {
            VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
            b.oldLayout = from; b.newLayout = to; b.srcAccessMask = src; b.dstAccessMask = dstAccess;
            b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            b.image = dst.image; b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
            v.vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, nullptr, 0, nullptr, 1, &b);
        };
        const VkImageLayout layout = dst.layout == VK_IMAGE_LAYOUT_UNDEFINED ? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL : dst.layout;
        barrier(layout, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_ACCESS_MEMORY_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT);
        VkBufferImageCopy region{};
        region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        region.imageOffset = {int32_t(state.x0), int32_t(state.y0), 0};
        region.imageExtent = {state.w, state.h, 1};
        v.vkCmdCopyImageToBuffer(cmd, dst.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, state.buffers[size_t(state.next)], 1, &region);
        barrier(VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, layout, VK_ACCESS_TRANSFER_READ_BIT, VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT);
        state.rebuilt[size_t(state.next)] = rebuilt ? 1 : 0;
        if (++state.next == state.count) writeLater(&v, output + "/native-xr");
    } catch (const std::exception& e) {
        startup::line(std::string("seq capture failed: ") + e.what());
        state.next = -1;
    }
}

}  // namespace evr::fork::seq
