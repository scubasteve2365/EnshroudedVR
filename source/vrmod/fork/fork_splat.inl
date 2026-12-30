// Fork (scubasteve2365) 2026-11-15: the eye left out rebuilt by a forward splat (shaders/fork_splat.comp; Rift Apart VR's
// "Depth Based" way, ideas only). Included inside class EyeWarp (include/evr/eye_warp.hpp), beside fork_eye_warp_mode3.inl.
// Three compute stages into the mod's own RGBA8 image, then one copy into the headset's image. Used by draw() in place of
// the grid / guide when forkSplat is set (native_xr: EVR_FORK_SPLAT=1 always, EVR_FORK_SPLAT_CYCLE=1 15 s on, 15 s off).
public:
bool forkSplat = false;
private:
VkDescriptorSetLayout splatSetLayout{};
VkPipelineLayout splatLayout{};
VkPipeline splatPipes[3]{};
VkDescriptorPool splatPool{};
static constexpr uint32_t splatSetCount = 8;   // one per command slot and eye left out (slotCount 4 x 2)
VkDescriptorSet splatSets[splatSetCount]{};
VkImage splatZ{}, splatIdx{}, splatOut{}, splatZOwn{}, splatIdxOwn{}, splatLandOwn{};
VkDeviceMemory splatZMem{}, splatIdxMem{}, splatOutMem{}, splatZOwnMem{}, splatIdxOwnMem{}, splatLandOwnMem{};
VkImageView splatZView{}, splatIdxView{}, splatOutView{}, splatZOwnView{}, splatIdxOwnView{}, splatLandOwnView{};
uint32_t splatW = 0, splatH = 0;
bool splatFresh = true;

static bool splatSampled(uint32_t i) { return i < 3 || i == 6 || i == 10; }   // the rest are storage images
void destroySplatImages() {
    for (auto* vw : {&splatZView, &splatIdxView, &splatOutView, &splatZOwnView, &splatIdxOwnView, &splatLandOwnView}) { if (*vw) v.vkDestroyImageView(v.device, *vw, nullptr); *vw = VK_NULL_HANDLE; }
    for (auto* im : {&splatZ, &splatIdx, &splatOut, &splatZOwn, &splatIdxOwn, &splatLandOwn}) { if (*im) v.vkDestroyImage(v.device, *im, nullptr); *im = VK_NULL_HANDLE; }
    for (auto* m : {&splatZMem, &splatIdxMem, &splatOutMem, &splatZOwnMem, &splatIdxOwnMem, &splatLandOwnMem}) { if (*m) v.vkFreeMemory(v.device, *m, nullptr); *m = VK_NULL_HANDLE; }
    splatW = splatH = 0;
}
void destroySplat() {
    destroySplatImages();
    for (auto& p : splatPipes) { if (p) v.vkDestroyPipeline(v.device, p, nullptr); p = VK_NULL_HANDLE; }
    if (splatLayout) v.vkDestroyPipelineLayout(v.device, splatLayout, nullptr);
    if (splatPool) vkDestroyDescriptorPool(v.device, splatPool, nullptr);
    if (splatSetLayout) vkDestroyDescriptorSetLayout(v.device, splatSetLayout, nullptr);
    splatLayout = VK_NULL_HANDLE; splatPool = VK_NULL_HANDLE; splatSetLayout = VK_NULL_HANDLE;
}
void makeSplatPipelines() {
    if (splatPipes[0]) return;
    if (!vkCreateComputePipelines || !vkCmdDispatch) throw std::runtime_error("fork splat: no compute functions");
    std::array<VkDescriptorSetLayoutBinding, 11> b{};
    for (uint32_t i = 0; i < 11; ++i) {
        b[i].binding = i; b[i].descriptorCount = 1; b[i].stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
        b[i].descriptorType = splatSampled(i) ? VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER : VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
    }
    VkDescriptorSetLayoutCreateInfo sl{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO}; sl.bindingCount = 11; sl.pBindings = b.data();
    vkCheck(vkCreateDescriptorSetLayout(v.device, &sl, nullptr, &splatSetLayout), "fork splat set layout");
    VkPushConstantRange range{VK_SHADER_STAGE_COMPUTE_BIT, 0, 128};
    VkPipelineLayoutCreateInfo pl{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO}; pl.setLayoutCount = 1; pl.pSetLayouts = &splatSetLayout;
    pl.pushConstantRangeCount = 1; pl.pPushConstantRanges = &range;
    vkCheck(v.vkCreatePipelineLayout(v.device, &pl, nullptr, &splatLayout), "fork splat pipeline layout");
    std::array<VkDescriptorPoolSize, 2> ps{{{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 5 * splatSetCount}, {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 6 * splatSetCount}}};
    VkDescriptorPoolCreateInfo dp{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO}; dp.maxSets = splatSetCount; dp.poolSizeCount = 2; dp.pPoolSizes = ps.data();
    vkCheck(vkCreateDescriptorPool(v.device, &dp, nullptr, &splatPool), "fork splat pool");
    std::array<VkDescriptorSetLayout, splatSetCount> layouts; layouts.fill(splatSetLayout);
    VkDescriptorSetAllocateInfo ai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO}; ai.descriptorPool = splatPool; ai.descriptorSetCount = splatSetCount; ai.pSetLayouts = layouts.data();
    vkCheck(vkAllocateDescriptorSets(v.device, &ai, splatSets), "fork splat sets");
    VkShaderModule module{};
    VkShaderModuleCreateInfo sm{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO}; sm.pCode = forkSplatCompute; sm.codeSize = sizeof(forkSplatCompute);
    vkCheck(v.vkCreateShaderModule(v.device, &sm, nullptr, &module), "fork splat shader");
    try {
        for (int s = 0; s < 3; ++s) {
            const int32_t stageValue = s;
            const VkSpecializationMapEntry entry{0, 0, sizeof(int32_t)};
            const VkSpecializationInfo spec{1, &entry, sizeof(int32_t), &stageValue};
            VkComputePipelineCreateInfo ci{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
            ci.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}; ci.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT; ci.stage.module = module;
            ci.stage.pName = "main"; ci.stage.pSpecializationInfo = &spec; ci.layout = splatLayout;
            vkCheck(vkCreateComputePipelines(v.device, VK_NULL_HANDLE, 1, &ci, nullptr, &splatPipes[s]), "fork splat pipeline");
        }
    } catch (...) { v.vkDestroyShaderModule(v.device, module, nullptr); throw; }
    v.vkDestroyShaderModule(v.device, module, nullptr);
}
void makeSplatImages(uint32_t w, uint32_t h) {
    if (splatW == w && splatH == h && splatZ) return;
    if (splatZ) { waitAll(); destroySplatImages(); }
    makeImage(splatZ, splatZMem, w, h, VK_FORMAT_R32_UINT, VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, "fork splat z");
    makeImage(splatIdx, splatIdxMem, w, h, VK_FORMAT_R32_UINT, VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, "fork splat index");
    if (!splatOut) {
        makeImage(splatOut, splatOutMem, width, height, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, "fork splat out");
    }
    makeImage(splatZOwn, splatZOwnMem, w, h, VK_FORMAT_R32_UINT, VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, "fork splat z own");
    makeImage(splatIdxOwn, splatIdxOwnMem, w, h, VK_FORMAT_R32_UINT, VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, "fork splat index own");
    makeImage(splatLandOwn, splatLandOwnMem, w, h, VK_FORMAT_R32G32_SFLOAT, VK_IMAGE_USAGE_STORAGE_BIT, "fork splat landing own");
    splatZOwnView = view(splatZOwn, VK_FORMAT_R32_UINT, VK_IMAGE_ASPECT_COLOR_BIT);
    splatIdxOwnView = view(splatIdxOwn, VK_FORMAT_R32_UINT, VK_IMAGE_ASPECT_COLOR_BIT);
    splatLandOwnView = view(splatLandOwn, VK_FORMAT_R32G32_SFLOAT, VK_IMAGE_ASPECT_COLOR_BIT);
    splatZView = view(splatZ, VK_FORMAT_R32_UINT, VK_IMAGE_ASPECT_COLOR_BIT);
    splatIdxView = view(splatIdx, VK_FORMAT_R32_UINT, VK_IMAGE_ASPECT_COLOR_BIT);
    splatOutView = view(splatOut, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_ASPECT_COLOR_BIT);
    splatW = w; splatH = h; splatFresh = true;
}
// true when it recorded the eye left out (else the caller draws it as before)
// keptAt: where the own picture is in now's tracking space (the hooks' stale pose: a step or a turn by the stick moved the world
// under the tracking space), as the guide's own pass uses it; null: the pose it was drawn at
// steps: the guide's steps 7 / 8 / 9 as flags 16 / 32 / 64 (the same-moment check's modes 6 to 8; EVR_FORK_SPLAT_STEPS for the real rebuild)
bool recordSplat(VkCommandBuffer c, uint32_t eye, const TransferImage& runtime, const XrView& now, const XrPosef* keptAt = nullptr, int steps = -1) {
    const uint32_t other = 1 - eye;
    const Kept& src = kept[other];
    const Kept& own = kept[eye];
    if (!src.valid || !own.valid || !src.depthView || !src.colourView || !own.colourView || !src.depthWidth) return false;
    makeSplatPipelines();
    makeSplatImages(src.depthWidth, src.depthHeight);
    const uint32_t setIndex = uint32_t(current % slotCount) * 2 + eye;
    VkDescriptorSet set = splatSets[setIndex];
    // the own picture's splat only when its depth matches the drawn eye's in size (else it stays empty: holes from the own picture)
    // 0.1.67 lab: the drawn eye alone (steps bit 32768, or forkDrawnOnly while one eye is never drawn): no own splat, the last
    // resorts read the drawn eye, the gap fill always on
    const bool drawnOnly = steps >= 0 ? (steps & 32768) != 0 : forkDrawnOnly.load(std::memory_order_relaxed) != 0;
    const bool ownSplat = !drawnOnly && own.depthView && own.depthWidth == src.depthWidth && own.depthHeight == src.depthHeight;
    const bool ownMotion = ownSplat && own.motionView && own.motionWritten && own.motionValid;
    VkDescriptorImageInfo infos[11]{
        {depthSampler, src.depthView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL},
        {colourSampler, src.colourView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL},
        {colourSampler, drawnOnly ? src.colourView : own.colourView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL},
        {VK_NULL_HANDLE, splatZView, VK_IMAGE_LAYOUT_GENERAL},
        {VK_NULL_HANDLE, splatIdxView, VK_IMAGE_LAYOUT_GENERAL},
        {VK_NULL_HANDLE, splatOutView, VK_IMAGE_LAYOUT_GENERAL},
        {depthSampler, ownSplat ? own.depthView : src.depthView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL},
        {VK_NULL_HANDLE, splatZOwnView, VK_IMAGE_LAYOUT_GENERAL},
        {VK_NULL_HANDLE, splatIdxOwnView, VK_IMAGE_LAYOUT_GENERAL},
        {VK_NULL_HANDLE, splatLandOwnView, VK_IMAGE_LAYOUT_GENERAL},
        {depthSampler, ownMotion ? own.motionView : src.depthView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}};
    VkWriteDescriptorSet writes[11]{};
    for (uint32_t i = 0; i < 11; ++i) {
        writes[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; writes[i].dstSet = set; writes[i].dstBinding = i; writes[i].descriptorCount = 1;
        writes[i].descriptorType = splatSampled(i) ? VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER : VK_DESCRIPTOR_TYPE_STORAGE_IMAGE; writes[i].pImageInfo = &infos[i];
    }
    vkUpdateDescriptorSets(v.device, 11, writes, 0, nullptr);
    const VkImageLayout from = splatFresh ? VK_IMAGE_LAYOUT_UNDEFINED : VK_IMAGE_LAYOUT_GENERAL;
    for (VkImage im : {splatZ, splatIdx, splatZOwn, splatIdxOwn, splatLandOwn})
        barrier(c, im, VK_IMAGE_ASPECT_COLOR_BIT, from, VK_IMAGE_LAYOUT_GENERAL, VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT, VK_ACCESS_TRANSFER_WRITE_BIT,
                VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
    barrier(c, splatOut, VK_IMAGE_ASPECT_COLOR_BIT, splatFresh ? VK_IMAGE_LAYOUT_UNDEFINED : VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_GENERAL,
            VK_ACCESS_TRANSFER_READ_BIT, VK_ACCESS_SHADER_WRITE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT);
    splatFresh = false;
    const VkImageSubresourceRange range{VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    VkClearColorValue farKey{}; farKey.uint32[0] = 0xffffffffu; VkClearColorValue zero{};
    vkCmdClearColorImage(c, splatZ, VK_IMAGE_LAYOUT_GENERAL, &farKey, 1, &range);
    vkCmdClearColorImage(c, splatIdx, VK_IMAGE_LAYOUT_GENERAL, &zero, 1, &range);
    vkCmdClearColorImage(c, splatZOwn, VK_IMAGE_LAYOUT_GENERAL, &farKey, 1, &range);
    vkCmdClearColorImage(c, splatIdxOwn, VK_IMAGE_LAYOUT_GENERAL, &zero, 1, &range);
    VkMemoryBarrier mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER}; mb.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT; mb.dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
    v.vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 1, &mb, 0, nullptr, 0, nullptr);
    // the push constants: a kept eye's view to this eye's, as the grid's (constants()); flags 1 sRGB, 2 BGRA, 4 the own picture, 8 own motion
    static const int envSteps = [] { char w[8]{}; return GetEnvironmentVariableA("EVR_FORK_SPLAT_STEPS", w, sizeof w) ? std::atoi(w) & 32752 : 144; }();   // 144 since 0.1.40: + guide step 7 (free)   // default 128 since 0.1.38 (Catmull-Rom reads)
    const int extra = forkSplatExtra.load(std::memory_order_relaxed), extraBits = 1024 | 2048 | 4096 | 8192 | 16384;   // fork 2026-12-14: the menu's Rebuilt gaps
    const int stepFlags = (drawnOnly ? 1024 : 0) | (steps >= 0 ? (steps & 32752) : ((envSteps & ~extraBits) | (extra >= 0 ? extra & extraBits : envSteps & extraBits)));   // 128: Catmull-Rom colour reads (2026-11-16)
    const float ownFrames = src.frame > own.frame ? float(std::min<uint64_t>(src.frame - own.frame, 4)) : 1.f;   // frames since the own picture
    const int fmt = (format == VK_FORMAT_R8G8B8A8_SRGB || format == VK_FORMAT_B8G8R8A8_SRGB ? 1 : 0) + (format == VK_FORMAT_B8G8R8A8_UNORM || format == VK_FORMAT_B8G8R8A8_SRGB ? 2 : 0);
    auto pushFor = [&](const Kept& k, int flags) {
        const auto kc = constants(k, now, 1.f, &k == &own ? keptAt : nullptr);
        std::array<float, 32> p{};
        for (int i = 0; i < 24; ++i) p[i] = kc[i];
        p[24] = nearPlane; p[25] = farDistance; p[26] = float(flags | stepFlags); p[27] = ownFrames;
        p[28] = float(splatW); p[29] = float(splatH); p[30] = float(width); p[31] = float(height);
        v.vkCmdPushConstants(c, splatLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, 128, p.data());
    };
    vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_COMPUTE, splatLayout, 0, 1, &set, 0, nullptr);
    mb.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT; mb.dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
    for (int st = 0; st < 2; ++st) {
        v.vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_COMPUTE, splatPipes[st]);
        pushFor(src, fmt); vkCmdDispatch(c, (splatW + 7) / 8, (splatH + 7) / 8, 1);
        if (ownSplat) { pushFor(own, fmt | 4 | (ownMotion ? 8 : 0)); vkCmdDispatch(c, (splatW + 7) / 8, (splatH + 7) / 8, 1); }
        v.vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 1, &mb, 0, nullptr, 0, nullptr);
    }
    v.vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_COMPUTE, splatPipes[2]);
    pushFor(src, fmt | (ownMotion ? 8 : 0));
    vkCmdDispatch(c, (width + 7) / 8, (height + 7) / 8, 1);
    barrier(c, splatOut, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_ACCESS_SHADER_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT,
            VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
    barrier(c, runtime.image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, VK_ACCESS_TRANSFER_WRITE_BIT,
            VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
    VkImageCopy r{}; r.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; r.dstSubresource = r.srcSubresource; r.extent = {width, height, 1};
    v.vkCmdCopyImage(c, splatOut, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, runtime.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &r);
    // the edge tint and the lab capture, as after the grid's pass (recordEye)
    TransferImage dst = runtime; dst.layout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    if (!afterWarp || !afterWarp(c, eye, dst))
        barrier(c, runtime.image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_ACCESS_TRANSFER_WRITE_BIT,
                VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT);
    lastFromSelf = own.valid; lastFromOther = true; lastOtherFrame = src.frame;
    return true;
}
public:   // as before this file (fork_eye_warp_mode3.inl follows)
// fork 2026-11-18, the reticle (fork/fork_reticle.hpp): the kept eye's depth at its middle (3 x 3 texels) into a small host buffer;
// forkCentreMetres reads the last copy (one frame late) as the distance in tracked metres.
VkBuffer forkCentreBuf{};VkDeviceMemory forkCentreMem{};float* forkCentreMap=nullptr;
// 0.1.49: where the 3 x 3 is read (UV of the kept eye's picture; the middle by default). Third person: where the game camera's
// line shows in that eye (fork/fork_reticle.hpp), set by the layer for the next copy.
float forkCentreU=.5f,forkCentreV=.5f;
void forkCopyCentre(VkCommandBuffer c,uint32_t eye){
    if(eye>1)return;auto& k=kept[eye];if(!k.depth||!k.depthWritten||k.depthWidth<4||k.depthHeight<4)return;
    if(!forkCentreBuf){
        VkBufferCreateInfo b{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};b.size=64;b.usage=VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        vkCheck(v.vkCreateBuffer(v.device,&b,nullptr,&forkCentreBuf),"reticle buffer");VkMemoryRequirements req{};v.vkGetBufferMemoryRequirements(v.device,forkCentreBuf,&req);
        forkCentreMem=v.allocate(req,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);vkCheck(v.vkBindBufferMemory(v.device,forkCentreBuf,forkCentreMem,0),"reticle memory");
        void* m=nullptr;vkCheck(v.vkMapMemory(v.device,forkCentreMem,0,64,0,&m),"reticle map");forkCentreMap=static_cast<float*>(m);for(int i=0;i<9;++i)forkCentreMap[i]=0;
    }
    barrier(c,k.depth,VK_IMAGE_ASPECT_COLOR_BIT,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,VK_ACCESS_SHADER_READ_BIT|VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,VK_ACCESS_TRANSFER_READ_BIT,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT);
    VkBufferImageCopy r{};r.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};r.imageOffset={std::clamp(int32_t(forkCentreU*float(k.depthWidth))-1,0,int32_t(k.depthWidth)-3),std::clamp(int32_t(forkCentreV*float(k.depthHeight))-1,0,int32_t(k.depthHeight)-3),0};r.imageExtent={3,3,1};
    v.vkCmdCopyImageToBuffer(c,k.depth,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,forkCentreBuf,1,&r);
    barrier(c,k.depth,VK_IMAGE_ASPECT_COLOR_BIT,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,VK_ACCESS_TRANSFER_READ_BIT,VK_ACCESS_SHADER_READ_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT);
}
float forkCentreMetres()const{
    if(!forkCentreMap)return 0;float raw=0;for(int i=0;i<9;++i){const float d=forkCentreMap[i];if(std::isfinite(d)&&d>raw)raw=d;}   // the nearest (reversed depth)
    const float game=raw>1e-7f?nearPlane/raw:farDistance;const float m=std::min(game,farDistance)/forkWarpScale();
    return std::clamp(m,0.3f,200.f);
}
public:

