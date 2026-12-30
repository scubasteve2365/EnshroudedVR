// Fork (scubasteve2365) 0.1.80 lab: what the game's deferred lighting pass is really given, per eye. Only with the
// environment variable EVR_FORK_LIGHT_INPUTS=1 (off: nothing here runs and nothing changes for the game).
// With it: every descriptor write of the game is remembered (set, binding, type, buffer or image view), every game
// buffer gets TRANSFER_SRC when it is created, and after a Snapshot armed it the next few eye-sized lighting dispatches
// each write two files to <start>/native-xr: lightinputs-<n>.txt (one line per binding of every set bound at the
// dispatch: handles, offsets, sizes, and where its bytes are in the .bin) and lightinputs-<n>.bin (the buffers' bytes
// as they were right before the dispatch). The copies are put into the game's own command buffer in front of the
// dispatch, so they hold exactly what that eye's lighting read. Included by layer/diagnostic_layer.cpp inside its
// namespace, before render_trace.hpp and gi_reproject.hpp (it uses that file's deviceFn, bufferAudits and mutex).
namespace forkLightInputs {
inline bool armed() noexcept {
    static const bool yes = [] { const char* v = std::getenv("EVR_FORK_LIGHT_INPUTS"); return v && !std::strcmp(v, "1"); }();
    return yes;
}
struct Entry { VkDescriptorType type = VK_DESCRIPTOR_TYPE_MAX_ENUM; VkBuffer buffer{}; VkDeviceSize offset = 0, range = 0; VkImageView view{}; VkSampler sampler{}; uint32_t count = 1; VkImageLayout layout = VK_IMAGE_LAYOUT_UNDEFINED; };
struct Bound { uint32_t first = 0; std::vector<VkDescriptorSet> sets; std::vector<uint32_t> offsets; };
inline std::mutex inputsMutex;
inline std::unordered_map<VkDescriptorSet, std::map<uint32_t, Entry>> written;
inline std::atomic<int> want{0};
inline std::atomic<uint32_t> serial{0};
inline std::string outputDir;   // inputsMutex

inline void output(const std::string& dir) noexcept {
    if (!armed()) return;
    try { std::lock_guard<std::mutex> lock(inputsMutex); if (outputDir != dir) outputDir = dir; } catch (...) {}
}
inline std::atomic<int> armedCount{0};
inline void arm(int dispatches) noexcept { if (armed()) { armedCount = dispatches; want = dispatches; } }

// The lamp shadow atlas (the picture the lighting samples at set 1 binding 1): big sampled storage pictures get
// TRANSFER_SRC when they are made, and the first two dispatches after each arming (one per eye) copy the whole picture.
struct Picture { VkFormat format = VK_FORMAT_UNDEFINED; uint32_t width = 0, height = 0; VkImageUsageFlags usage = 0; };
inline std::unordered_map<VkImage, Picture> pictures;       // inputsMutex
inline std::unordered_map<VkImageView, VkImage> viewImages; // inputsMutex
inline bool pictureWanted(const VkImageCreateInfo& c) noexcept {
    const VkImageUsageFlags both = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT;
    return c.imageType == VK_IMAGE_TYPE_2D && c.extent.depth == 1 && c.mipLevels == 1 && c.arrayLayers == 1 && c.samples == VK_SAMPLE_COUNT_1_BIT &&
           (c.usage & both) == both && c.extent.width >= 1024 && c.extent.height >= 1024;
}
inline bool imageCreate(const VkImageCreateInfo& in, VkImageCreateInfo& out) noexcept {
    if (!armed() || !pictureWanted(in) || (in.usage & VK_IMAGE_USAGE_TRANSFER_SRC_BIT)) return false;
    out = in; out.usage |= VK_IMAGE_USAGE_TRANSFER_SRC_BIT; return true;
}
inline void imageCreated(const VkImageCreateInfo* c, VkImage image) noexcept {
    if (!armed() || !c || !pictureWanted(*c)) return;
    try { std::lock_guard<std::mutex> lock(inputsMutex); pictures[image] = {c->format, c->extent.width, c->extent.height, c->usage}; } catch (...) {}
}
inline void viewCreated(VkImageView view, VkImage image) noexcept {
    if (!armed()) return;
    try { std::lock_guard<std::mutex> lock(inputsMutex); if (pictures.count(image)) viewImages[view] = image; } catch (...) {}
}
inline uint32_t texelBytes(VkFormat f) noexcept {
    switch (f) {
    case VK_FORMAT_R16G16B16A16_SFLOAT: case VK_FORMAT_R16G16B16A16_UNORM: case VK_FORMAT_R32G32_SFLOAT: return 8;
    case VK_FORMAT_R32G32B32A32_SFLOAT: return 16;
    case VK_FORMAT_R16G16_SFLOAT: case VK_FORMAT_R16G16_UNORM: case VK_FORMAT_R32_SFLOAT: case VK_FORMAT_R8G8B8A8_UNORM: case VK_FORMAT_B10G11R11_UFLOAT_PACK32: return 4;
    default: return 0;
    }
}

// vkUpdateDescriptorSets, before the game's call
inline void writes(uint32_t count, const VkWriteDescriptorSet* w, uint32_t copies, const VkCopyDescriptorSet* c) noexcept {
    if (!armed()) return;
    try {
        std::lock_guard<std::mutex> lock(inputsMutex);
        for (uint32_t i = 0; i < count && w; i++) {
            const auto& x = w[i];
            for (uint32_t k = 0; k < x.descriptorCount && k < 1; k++) {   // the first element stands for an array
                Entry e; e.type = x.descriptorType; e.count = x.descriptorCount;
                switch (x.descriptorType) {
                case VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER: case VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC:
                case VK_DESCRIPTOR_TYPE_STORAGE_BUFFER: case VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC:
                    if (!x.pBufferInfo) continue;
                    e.buffer = x.pBufferInfo[k].buffer; e.offset = x.pBufferInfo[k].offset; e.range = x.pBufferInfo[k].range; break;
                case VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE: case VK_DESCRIPTOR_TYPE_STORAGE_IMAGE: case VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER:
                case VK_DESCRIPTOR_TYPE_SAMPLER: case VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT:
                    if (!x.pImageInfo) continue;
                    e.view = x.pImageInfo[k].imageView; e.sampler = x.pImageInfo[k].sampler; e.layout = x.pImageInfo[k].imageLayout; break;
                default: break;
                }
                if (x.dstArrayElement == 0) written[x.dstSet][x.dstBinding] = e;
            }
        }
        for (uint32_t i = 0; i < copies && c; i++) {
            const auto from = written.find(c[i].srcSet);
            if (from == written.end()) continue;
            for (uint32_t k = 0; k < c[i].descriptorCount; k++) {
                const auto e = from->second.find(c[i].srcBinding + k);
                if (e != from->second.end()) { const Entry copy = e->second; written[c[i].dstSet][c[i].dstBinding + k] = copy; }
            }
        }
    } catch (...) {}
}
inline bool isDynamic(VkDescriptorType t) noexcept { return t == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC || t == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC; }

// Right before an eye-sized lighting dispatch. bound: the game's descriptor set bind calls since its pipeline, in order.
inline void record(VkCommandBuffer c, VkDevice device, const VkPhysicalDeviceMemoryProperties& memory, const std::vector<Bound>& bound,
                   uint32_t width, uint32_t height, uint64_t dispatchNumber, void* deviceKey) noexcept {
    if (!armed() || want.load(std::memory_order_relaxed) <= 0) return;
    const int before = want.fetch_sub(1);
    if (before <= 0) { want = 0; return; }
    const bool withPicture = armedCount.load() - before < 2;
    VkBuffer staging{}; VkDeviceMemory mem{};
    try {
        struct Item { uint32_t set, binding; Entry e; VkDeviceSize at = 0, from = 0, bytes = 0, size = 0; uint32_t dynamic = 0; bool hasDynamic = false; };
        std::vector<Item> items; std::string dir; std::string rawOffsets;
        VkImage atlas{}; Picture atlasInfo; VkImageLayout atlasLayout = VK_IMAGE_LAYOUT_UNDEFINED; VkImageView atlasView{}; VkDeviceSize atlasAt = 0, atlasBytes = 0;
        {
            std::lock_guard<std::mutex> lock(inputsMutex);
            dir = outputDir;
            std::map<uint32_t, VkDescriptorSet> current;   // set number -> set, the latest bind call wins
            std::map<uint32_t, std::map<uint32_t, uint32_t>> dynamicOf;   // set number -> binding -> dynamic offset
            for (const auto& b : bound) {
                size_t next = 0;
                rawOffsets += "[" + std::to_string(b.first) + "+" + std::to_string(b.sets.size()) + ":";
                for (const auto o : b.offsets) rawOffsets += " " + std::to_string(o);
                rawOffsets += "]";
                for (uint32_t i = 0; i < b.sets.size(); i++) {
                    current[b.first + i] = b.sets[i]; dynamicOf[b.first + i].clear();
                    const auto s = written.find(b.sets[i]);
                    if (s == written.end()) continue;
                    for (const auto& [binding, e] : s->second)
                        if (isDynamic(e.type)) for (uint32_t k = 0; k < e.count; k++) { if (next < b.offsets.size() && k == 0) dynamicOf[b.first + i][binding] = b.offsets[next]; next++; }
                }
            }
            for (const auto& [number, set] : current) {
                const auto s = written.find(set);
                if (s == written.end()) { items.push_back({number, 0xffffffffu, {}}); continue; }
                for (const auto& [binding, e] : s->second) {
                    Item it{number, binding, e};
                    const auto d = dynamicOf[number].find(binding);
                    if (d != dynamicOf[number].end()) { it.dynamic = d->second; it.hasDynamic = true; }
                    items.push_back(it);
                    if (number == 1 && binding == 1 && e.view) {
                        atlasView = e.view; atlasLayout = e.layout;
                        const auto v = viewImages.find(e.view);
                        if (v != viewImages.end()) { const auto p = pictures.find(v->second); if (p != pictures.end()) { atlas = v->second; atlasInfo = p->second; } }
                    }
                }
            }
        }
        if (dir.empty()) { ::evr::fork::startup::line("light inputs: no output folder yet"); return; }
        VkDeviceSize total = 0;
        {
            std::lock_guard<std::mutex> lock(mutex);
            const auto audits = bufferAudits.find(deviceKey);
            for (auto& it : items) {
                if (!it.e.buffer || audits == bufferAudits.end()) continue;
                const auto a = audits->second.find(it.e.buffer);
                if (a == audits->second.end()) continue;
                it.size = a->second.size;
                if (!(a->second.usage & VK_BUFFER_USAGE_TRANSFER_SRC_BIT)) continue;
                it.from = it.e.offset + it.dynamic;
                if (it.from >= it.size) continue;
                VkDeviceSize n = it.e.range == VK_WHOLE_SIZE ? it.size - it.from : std::min<VkDeviceSize>(it.e.range, it.size - it.from);
                n = std::min<VkDeviceSize>(n, 4u << 20);
                if (total + n > (40u << 20)) continue;
                it.bytes = n; it.at = total; total += n;
            }
        }
        if (withPicture && atlas && texelBytes(atlasInfo.format) && atlasLayout != VK_IMAGE_LAYOUT_UNDEFINED) {
            const VkDeviceSize size = VkDeviceSize(atlasInfo.width) * atlasInfo.height * texelBytes(atlasInfo.format);
            if (size <= (160u << 20)) { atlasAt = total; atlasBytes = size; total += size; }
        }
        const uint32_t n = ++serial;
        if (total) {
            VkBufferCreateInfo b{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
            b.size = total; b.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
            vkCheck(deviceFn<PFN_vkCreateBuffer>(device, "vkCreateBuffer")(device, &b, nullptr, &staging), "light inputs buffer");
            VkMemoryRequirements req{};
            deviceFn<PFN_vkGetBufferMemoryRequirements>(device, "vkGetBufferMemoryRequirements")(device, staging, &req);
            uint32_t type = UINT32_MAX;
            const VkMemoryPropertyFlags flags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
            for (uint32_t i = 0; i < memory.memoryTypeCount; i++) if ((req.memoryTypeBits & (1u << i)) && (memory.memoryTypes[i].propertyFlags & flags) == flags) { type = i; break; }
            if (type == UINT32_MAX) throw std::runtime_error("light inputs: no host memory type");
            VkMemoryAllocateInfo a{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO}; a.allocationSize = req.size; a.memoryTypeIndex = type;
            vkCheck(deviceFn<PFN_vkAllocateMemory>(device, "vkAllocateMemory")(device, &a, nullptr, &mem), "light inputs memory");
            vkCheck(deviceFn<PFN_vkBindBufferMemory>(device, "vkBindBufferMemory")(device, staging, mem, 0), "light inputs bind");
            const auto copyBuffer = deviceFn<PFN_vkCmdCopyBuffer>(c, "vkCmdCopyBuffer");
            for (const auto& it : items) if (it.bytes) { VkBufferCopy region{it.from, it.at, it.bytes}; copyBuffer(c, it.e.buffer, staging, 1, &region); }
            if (atlasBytes) {
                const auto barrier = deviceFn<PFN_vkCmdPipelineBarrier>(c, "vkCmdPipelineBarrier");
                VkImageMemoryBarrier to{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
                to.srcAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT; to.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
                to.oldLayout = atlasLayout; to.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
                to.srcQueueFamilyIndex = to.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; to.image = atlas;
                to.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
                barrier(c, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &to);
                VkBufferImageCopy region{}; region.bufferOffset = atlasAt; region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
                region.imageExtent = {atlasInfo.width, atlasInfo.height, 1};
                deviceFn<PFN_vkCmdCopyImageToBuffer>(c, "vkCmdCopyImageToBuffer")(c, atlas, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, staging, 1, &region);
                VkImageMemoryBarrier back = to; back.srcAccessMask = VK_ACCESS_TRANSFER_READ_BIT; back.dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
                back.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL; back.newLayout = atlasLayout;
                barrier(c, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, nullptr, 0, nullptr, 1, &back);
            }
        }
        std::ostringstream text;
        text << "Enshrouded VR light inputs (fork_light_inputs.hpp): lighting dispatch " << dispatchNumber << ", picture " << width << "x" << height
             << ", command buffer 0x" << std::hex << reinterpret_cast<uintptr_t>(c) << std::dec << ", bind calls (first set + sets: dynamic offsets) " << rawOffsets << "\n"
             << "atlas view 0x" << std::hex << uint64_t(reinterpret_cast<uintptr_t>(atlasView)) << " image 0x" << uint64_t(reinterpret_cast<uintptr_t>(atlas)) << std::dec
             << " format " << int(atlasInfo.format) << " size " << atlasInfo.width << "x" << atlasInfo.height << " usage " << atlasInfo.usage << " layout " << int(atlasLayout)
             << " bin_at " << atlasAt << " bin_bytes " << atlasBytes << "\n"
             << "set binding type buffer offset range dynamic buffer_size image_view sampler count bin_at bin_bytes\n";
        for (const auto& it : items) {
            if (it.binding == 0xffffffffu) { text << it.set << " - set not seen being written\n"; continue; }
            text << it.set << " " << it.binding << " " << int(it.e.type) << " 0x" << std::hex << uint64_t(reinterpret_cast<uintptr_t>(it.e.buffer)) << std::dec << " " << it.e.offset << " "
                 << (it.e.range == VK_WHOLE_SIZE ? std::string("whole") : std::to_string(it.e.range)) << " " << (it.hasDynamic ? std::to_string(it.dynamic) : std::string("-")) << " " << it.size
                 << " 0x" << std::hex << uint64_t(reinterpret_cast<uintptr_t>(it.e.view)) << " 0x" << uint64_t(reinterpret_cast<uintptr_t>(it.e.sampler)) << std::dec << " " << it.e.count << " "
                 << it.at << " " << it.bytes << "\n";
        }
        const std::string base = dir + "/native-xr/lightinputs-" + std::to_string(n);
        const std::string textOut = text.str();
        std::thread([device, staging, mem, total, base, textOut, n] {
            std::this_thread::sleep_for(std::chrono::milliseconds(900));   // the frame's GPU work is long done
            try {
                { std::ofstream t(base + ".txt", std::ios::binary); t << textOut; }
                if (total) {
                    void* mapped = nullptr;
                    if (deviceFn<PFN_vkMapMemory>(device, "vkMapMemory")(device, mem, 0, total, 0, &mapped) == VK_SUCCESS) {
                        std::ofstream out(base + ".bin", std::ios::binary);
                        out.write(static_cast<const char*>(mapped), std::streamsize(total));
                        deviceFn<PFN_vkUnmapMemory>(device, "vkUnmapMemory")(device, mem);
                    }
                    deviceFn<PFN_vkDestroyBuffer>(device, "vkDestroyBuffer")(device, staging, nullptr);
                    deviceFn<PFN_vkFreeMemory>(device, "vkFreeMemory")(device, mem, nullptr);
                }
                ::evr::fork::startup::line("light inputs " + std::to_string(n) + " written: " + std::to_string(total) + " bytes");
            } catch (...) {}
        }).detach();
    } catch (const std::exception& ex) {
        want = 0;
        try {
            if (staging) deviceFn<PFN_vkDestroyBuffer>(device, "vkDestroyBuffer")(device, staging, nullptr);
            if (mem) deviceFn<PFN_vkFreeMemory>(device, "vkFreeMemory")(device, mem, nullptr);
            ::evr::fork::startup::line(std::string("light inputs failed: ") + ex.what());
        } catch (...) {}
    } catch (...) { want = 0; }
}
}  // namespace forkLightInputs
