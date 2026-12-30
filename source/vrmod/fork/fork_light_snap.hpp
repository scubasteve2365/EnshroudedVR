// Fork (scubasteve2365) 0.1.62: the Snapshot also reads back the game's small GPU lists that the light fault in Rebuilt
// Stereo may sit in: every live buffer of the sizes below (the Views' light lists of 1024 records of 52 bytes, and the
// candidates for the small-light shadow tables), once in a frame that drew the left eye and once in a frame that drew
// the right eye. Included by layer/diagnostic_layer.cpp inside its namespace, before native_xr.hpp (it uses that file's
// bufferAudits and mutex). The copies go into the command buffer that carries the eye's finished picture, so they
// read what that eye's frame left. Nothing is copied unless a Snapshot armed it. Written as
// native-xr/lightsnap-eye-<e>.bin: "EVRLS1\n", then per buffer: handle u64, size u32, usage u32, bytes.
// The game's buffers of these sizes get TRANSFER_SRC when they are created (wantsSource), nothing else changes for them.
namespace forkLightSnap {
inline std::atomic<int> armed{0};   // bit 0: a left eye frame is wanted, bit 1: a right eye frame
inline std::atomic<uint64_t> done{0};
inline bool wantsSource(VkDeviceSize size) noexcept {
    switch (size) { case 53248: case 3072: case 4608: case 1536: case 1024: case 8192: case 4096: case 12288: return true; default: return false; }
}
inline void record(VkCommandBuffer cmd, uint32_t eye, evr::Vulkan& v, const std::string& output) noexcept {
    const int want = armed.load(std::memory_order_relaxed);
    if (!want || eye > 1 || !(want & (1 << eye))) return;
    VkBuffer staging{};
    VkDeviceMemory memory{};
    try {
        struct Item { VkBuffer buffer; VkDeviceSize size; VkBufferUsageFlags usage; };
        std::vector<Item> items;
        VkDeviceSize total = 0;
        {
            std::lock_guard<std::mutex> lock(mutex);
            for (const auto& [device, buffers] : bufferAudits)
                for (const auto& [buffer, audit] : buffers)
                    if (wantsSource(audit.size) && (audit.usage & VK_BUFFER_USAGE_TRANSFER_SRC_BIT) && audit.memory && items.size() < 400 && total + audit.size <= (24u << 20)) {
                        items.push_back({buffer, audit.size, audit.usage});
                        total += audit.size;
                    }
        }
        armed.fetch_and(~(1 << eye));
        if (items.empty()) { ::evr::fork::startup::line("light snapshot: no buffer of the wanted sizes"); return; }
        VkBufferCreateInfo b{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        b.size = total;
        b.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        vkCheck(v.vkCreateBuffer(v.device, &b, nullptr, &staging), "light snapshot buffer");
        VkMemoryRequirements req{};
        v.vkGetBufferMemoryRequirements(v.device, staging, &req);
        memory = v.allocate(req, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, VK_MEMORY_PROPERTY_HOST_CACHED_BIT);
        vkCheck(v.vkBindBufferMemory(v.device, staging, memory, 0), "light snapshot memory");
        const auto copyBuffer = deviceFn<PFN_vkCmdCopyBuffer>(cmd, "vkCmdCopyBuffer");
        VkDeviceSize at = 0;
        for (const auto& i : items) {
            VkBufferCopy region{0, at, i.size};
            copyBuffer(cmd, i.buffer, staging, 1, &region);
            at += i.size;
        }
        evr::Vulkan* vk = &v;
        std::thread([vk, staging, memory, items, total, eye, output] {
            std::this_thread::sleep_for(std::chrono::milliseconds(700));   // the frame's GPU work is long done
            void* mapped = nullptr;
            if (vk->vkMapMemory(vk->device, memory, 0, total, 0, &mapped) == VK_SUCCESS) {
                std::ofstream out(output + "/native-xr/lightsnap-eye-" + std::to_string(eye) + ".bin", std::ios::binary);
                out << "EVRLS1\n";
                const auto* p = static_cast<const char*>(mapped);
                for (const auto& i : items) {
                    const uint64_t h = uint64_t(reinterpret_cast<uintptr_t>(i.buffer));
                    const uint32_t s = uint32_t(i.size), u = uint32_t(i.usage);
                    out.write(reinterpret_cast<const char*>(&h), 8);
                    out.write(reinterpret_cast<const char*>(&s), 4);
                    out.write(reinterpret_cast<const char*>(&u), 4);
                    out.write(p, std::streamsize(i.size));
                    p += i.size;
                }
                vk->vkUnmapMemory(vk->device, memory);
            }
            vk->vkDestroyBuffer(vk->device, staging, nullptr);
            vk->vkFreeMemory(vk->device, memory, nullptr);
            ::evr::fork::startup::line("light snapshot written for eye " + std::to_string(eye) + ": " + std::to_string(items.size()) + " buffers, " + std::to_string(total) + " bytes");
            ++done;
        }).detach();
    } catch (const std::exception& ex) {
        armed = 0;
        if (staging) v.vkDestroyBuffer(v.device, staging, nullptr);
        if (memory) v.vkFreeMemory(v.device, memory, nullptr);
        ::evr::fork::startup::line(std::string("light snapshot failed: ") + ex.what());
    }
}
}  // namespace forkLightSnap
