// Fork (scubasteve2365) 0.1.66: the Snapshot also reads back the small-light ("lamp") shadow pictures of each View,
// once in a frame that drew the left eye and once in a frame that drew the right eye. The question it answers: when one
// eye loses a lamp's light, is that eye's lamp shadow result empty or old? Included by layer/diagnostic_layer.cpp inside
// its namespace, after fork_light_snap.hpp (it uses that file's pattern, image_state.hpp's imageCreation and mutex).
// What the pictures are (lab notes, 2026-12-27, found by survey on the test PC): the game traces the lamp shadows by
// compute. Per View there is a result picture as large as the View's image and a store of 512 x 512, both R32_UINT
// storage pictures. They get TRANSFER_SRC when they are created; nothing else changes for them. Nothing is copied
// unless a Snapshot armed it. Written as native-xr/atlassnap-eye-<e>.bin: "EVRAS3\n", then per picture: handle u64,
// width u32, height u32, usage u32, layout u32, hash u32 and non-zero bytes u64 of the whole picture, step u32,
// small width u32, small height u32, then every step-th texel of every step-th row, 4 bytes each.
namespace forkAtlasSnap {
inline std::atomic<int> armed{0};   // bit 0: a left eye frame is wanted, bit 1: a right eye frame
inline std::atomic<uint64_t> done{0};
inline std::mutex layoutMutex;
inline std::unordered_map<VkImage, VkImageLayout> layouts;   // the last layout the game's barriers gave each candidate
inline std::atomic<unsigned> said{0};
inline bool candidate(const VkImageCreateInfo& c) noexcept {
    if (c.imageType != VK_IMAGE_TYPE_2D || c.extent.depth != 1 || c.mipLevels != 1 || c.arrayLayers != 1 || c.samples != VK_SAMPLE_COUNT_1_BIT ||
        c.format != VK_FORMAT_R32_UINT || c.extent.width < 256 || c.extent.height < 256 ||
        VkDeviceSize(c.extent.width) * c.extent.height * 4 > (96u << 20)) return false;
    const VkImageUsageFlags asked = c.usage & ~VkImageUsageFlags(VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
    if (asked == (VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT)) return true;   // a View's result
    return c.extent.width == 512 && c.extent.height == 512 &&
           asked == (VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT);   // a View's store
}
inline bool create(const VkImageCreateInfo& in, VkImageCreateInfo& out) noexcept {
    if (!candidate(in)) return false;
    if (said.fetch_add(1) < 16)
        try { ::evr::fork::startup::line("lamp shadow picture found: " + std::to_string(in.extent.width) + " x " + std::to_string(in.extent.height) +
            ", format " + std::to_string(int(in.format)) + ", usage " + std::to_string(in.usage)); } catch (...) {}
    if (in.usage & VK_IMAGE_USAGE_TRANSFER_SRC_BIT) return false;
    out = in; out.usage |= VK_IMAGE_USAGE_TRANSFER_SRC_BIT; return true;
}
inline void created(const VkImageCreateInfo* info, VkImage image) noexcept {
    if (!info || !candidate(*info)) return;
    try { std::lock_guard<std::mutex> lock(layoutMutex); layouts[image] = VK_IMAGE_LAYOUT_UNDEFINED; } catch (...) {}
}
inline void destroyed(VkImage image) noexcept {
    try { std::lock_guard<std::mutex> lock(layoutMutex); layouts.erase(image); } catch (...) {}
}
inline void barrier(VkImage image, VkImageLayout newLayout) noexcept {
    try { std::lock_guard<std::mutex> lock(layoutMutex); const auto i = layouts.find(image); if (i != layouts.end()) i->second = newLayout; } catch (...) {}
}
inline void record(VkCommandBuffer cmd, uint32_t eye, evr::Vulkan& v, const std::string& output) noexcept {
    const int want = armed.load(std::memory_order_relaxed);
    if (!want || eye > 1 || !(want & (1 << eye))) return;
    VkBuffer staging{};
    VkDeviceMemory memory{};
    try {
        struct Item { VkImage image; VkFormat format; uint32_t width, height, layers, usage; VkImageLayout layout; VkDeviceSize at, size; };
        std::vector<Item> items;
        VkDeviceSize total = 0;
        {
            std::unordered_map<VkImage, VkImageLayout> known;
            { std::lock_guard<std::mutex> lock(layoutMutex); known = layouts; }
            std::lock_guard<std::mutex> lock(mutex);
            for (const auto& [device, images] : imageCreation)
                for (const auto& [image, c] : images) {
                    const auto k = known.find(image);
                    if (k == known.end() || k->second == VK_IMAGE_LAYOUT_UNDEFINED || !candidate(c) || !(c.usage & VK_IMAGE_USAGE_TRANSFER_SRC_BIT)) continue;
                    const VkDeviceSize size = VkDeviceSize(c.extent.width) * c.extent.height * 4;
                    if (items.size() >= 16 || total + size > (320u << 20)) continue;
                    items.push_back({image, c.format, c.extent.width, c.extent.height, c.arrayLayers, uint32_t(c.usage), k->second, total, size});
                    total += size;
                }
        }
        armed.fetch_and(~(1 << eye));
        if (items.empty()) { ::evr::fork::startup::line("lamp shadow snapshot: no picture to read"); return; }
        VkBufferCreateInfo b{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        b.size = total;
        b.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        vkCheck(v.vkCreateBuffer(v.device, &b, nullptr, &staging), "lamp shadow snapshot buffer");
        VkMemoryRequirements req{};
        v.vkGetBufferMemoryRequirements(v.device, staging, &req);
        memory = v.allocate(req, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, VK_MEMORY_PROPERTY_HOST_CACHED_BIT);
        vkCheck(v.vkBindBufferMemory(v.device, staging, memory, 0), "lamp shadow snapshot memory");
        const auto pipelineBarrier = deviceFn<PFN_vkCmdPipelineBarrier>(cmd, "vkCmdPipelineBarrier");
        const auto copyImage = deviceFn<PFN_vkCmdCopyImageToBuffer>(cmd, "vkCmdCopyImageToBuffer");
        for (const auto& i : items) {
            VkImageMemoryBarrier to{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
            to.srcAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
            to.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
            to.oldLayout = i.layout; to.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
            to.srcQueueFamilyIndex = to.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            to.image = i.image;
            to.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, i.layers};
            pipelineBarrier(cmd, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &to);
            VkBufferImageCopy region{};
            region.bufferOffset = i.at;
            region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, i.layers};
            region.imageExtent = {i.width, i.height, 1};
            copyImage(cmd, i.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, staging, 1, &region);
            VkImageMemoryBarrier back = to;
            back.srcAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
            back.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
            back.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL; back.newLayout = i.layout;
            pipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, nullptr, 0, nullptr, 1, &back);
        }
        evr::Vulkan* vk = &v;
        std::thread([vk, staging, memory, items, total, eye, output] {
            std::this_thread::sleep_for(std::chrono::milliseconds(700));   // the frame's GPU work is long done
            void* mapped = nullptr;
            try {
                if (vk->vkMapMemory(vk->device, memory, 0, total, 0, &mapped) == VK_SUCCESS) {
                    std::ofstream out(output + "/native-xr/atlassnap-eye-" + std::to_string(eye) + ".bin", std::ios::binary);
                    out << "EVRAS3" << char(10);
                    const auto put32 = [&out](uint32_t x) { out.write(reinterpret_cast<const char*>(&x), 4); };
                    for (const auto& i : items) {
                        const auto* p = static_cast<const uint8_t*>(mapped) + i.at;
                        uint32_t hash = 2166136261u; uint64_t nonzero = 0;
                        for (VkDeviceSize k = 0; k < i.size; ++k) { hash = (hash ^ p[k]) * 16777619u; if (p[k]) ++nonzero; }
                        const uint64_t h = uint64_t(reinterpret_cast<uintptr_t>(i.image));
                        out.write(reinterpret_cast<const char*>(&h), 8);
                        put32(i.width); put32(i.height); put32(i.usage); put32(uint32_t(i.layout)); put32(hash);
                        out.write(reinterpret_cast<const char*>(&nonzero), 8);
                        const uint32_t step = (i.width + 639) / 640, sw = i.width / step, sh = i.height / step;
                        put32(step); put32(sw); put32(sh);
                        for (uint32_t y = 0; y < sh; ++y)
                            for (uint32_t x = 0; x < sw; ++x)
                                out.write(reinterpret_cast<const char*>(p + (size_t(y) * step * i.width + size_t(x) * step) * 4), 4);
                    }
                    vk->vkUnmapMemory(vk->device, memory);
                }
            } catch (...) {}
            vk->vkDestroyBuffer(vk->device, staging, nullptr);
            vk->vkFreeMemory(vk->device, memory, nullptr);
            ::evr::fork::startup::line("lamp shadow snapshot written for eye " + std::to_string(eye) + ": " + std::to_string(items.size()) + " pictures");
            ++done;
        }).detach();
    } catch (const std::exception& ex) {
        armed = 0;
        if (staging) v.vkDestroyBuffer(v.device, staging, nullptr);
        if (memory) v.vkFreeMemory(v.device, memory, nullptr);
        ::evr::fork::startup::line(std::string("lamp shadow snapshot failed: ") + ex.what());
    }
}
}  // namespace forkAtlasSnap
void forkAtlasBarrier(VkImage image, VkImageLayout newLayout) noexcept { forkAtlasSnap::barrier(image, newLayout); }
