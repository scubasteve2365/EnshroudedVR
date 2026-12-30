#pragma once
// Fork (scubasteve2365), Picture Steady (R2) for momotori's own UI: the HUD, the start-menu plate and the title plate.
// They are quads of his UI swapchain (openxr_client.hpp, UiQuadPlacement). In Steady they are drawn into each eye's image
// instead, like the mod menu:
//   1. noteUi (layer/native_xr.hpp, just before markUiRendered): his UI image of this frame, still acquired, is copied into
//      an image of ours (his swapchain has no sampled usage), and the placement is kept.
//   2. draw (his afterCopy, the next frame's eyes): each quad of that placement drawn on its plane in this eye's image,
//      with this eye's pose and field of view. One frame late, as his refresh thread's re-submits are.
//   3. The end-of-frame hook leaves his UI quads out while 2 works (fork_menu_layer.hpp).
// The pipeline is momotori's EyePanel (include/evr/eye_panel.hpp, Unlicense) with a part rectangle and premultiplied blend
// (shaders/fork_eye_ui.frag). An opaque placement (the flat screen mode) stays a quad.
#include <evr/aim_mark.hpp>
#include <evr/math.hpp>
#include <evr/openxr_client.hpp>
#include <evr/stereo_transfer.hpp>
#include <evr/vulkan.hpp>
#include <ui_transfer_vertex.h>
#include <fork_eye_ui_fragment.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <mutex>
#include <stdexcept>
#include <unordered_map>

namespace evr::fork::steady {

class SteadyHud {
public:
    // --- 1: the copy, on the game's thread with the queue lock held by the caller's frame (we take it ourselves) ---
    void noteUi(Vulkan& v, std::recursive_mutex& queueLock, VkImage ui, uint32_t width, uint32_t height, VkFormat format,
                const UiQuadPlacement& placement) {
        if (placement.opaque || !width || !height || !ui) { ready_ = false; return; }
        std::lock_guard<std::recursive_mutex> q(queueLock);
        if (!vk_) setup(v);
        if (width != width_ || height != height_ || format != format_) makeCopy(width, height, format);
        if (pending_) vkCheck(v.vkWaitForFences(v.device, 1, &fence_, VK_TRUE, 2000000000ull), "steady UI previous copy");
        v.vkResetFences(v.device, 1, &fence_);
        v.vkResetCommandBuffer(cmd_, 0);
        VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        vkCheck(v.vkBeginCommandBuffer(cmd_, &bi), "steady UI begin");
        barrier(cmd_, ui, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
                VK_ACCESS_TRANSFER_READ_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
        barrier(cmd_, copy_, copied_ ? VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL : VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                copied_ ? VK_ACCESS_SHADER_READ_BIT : 0, VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
        VkImageCopy region{};
        region.srcSubresource = region.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        region.extent = {width, height, 1};
        v.vkCmdCopyImage(cmd_, ui, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, copy_, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
        barrier(cmd_, ui, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_ACCESS_TRANSFER_READ_BIT,
                VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT);
        barrier(cmd_, copy_, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_ACCESS_TRANSFER_WRITE_BIT,
                VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT);
        vkCheck(v.vkEndCommandBuffer(cmd_), "steady UI end");
        VkSubmitInfo s{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        s.commandBufferCount = 1;
        s.pCommandBuffers = &cmd_;
        vkCheck(v.vkQueueSubmit(v.queue, 1, &s, fence_), "steady UI submit");
        pending_ = true;
        copied_ = true;
        std::lock_guard<std::mutex> l(lock_);
        placement_ = placement;
        ready_ = true;
        ++copies_;
    }
    void notReady() { ready_ = false; }
    bool ready() const { return ready_; }
    uint64_t copies() const { return copies_; }

    // --- 2: the draw into one eye, inside momotori's afterCopy (his command buffer, his fence) ---
    // Returns how many quads were drawn; `drawn` as in EyePanel::record.
    unsigned draw(VkCommandBuffer cmd, const TransferImage& dst, const std::array<XrView, 2>& views, size_t eye, VkFormat eyeFormat, bool& drawn) {
        const XrView& view = views[eye];
        if (!ready_ || !vk_) return 0;
        if (!pipeline_) makePipeline(eyeFormat);
        if (eyeFormat != eyeFormat_) throw std::runtime_error("steady UI: eye format changed");
        UiQuadPlacement p;
        {
            std::lock_guard<std::mutex> l(lock_);
            p = placement_;
        }
        // the head now: between the eyes, turned as their average (as momotori's aim code does)
        Pose head;
        {
            const auto& a = views[0].pose.orientation;
            const auto& b = views[1].pose.orientation;
            const float sgn = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w < 0 ? -1.f : 1.f;
            head.orientation = normalized(Quat{a.x + b.x * sgn, a.y + b.y * sgn, a.z + b.z * sgn, a.w + b.w * sgn});
            head.position = {(views[0].pose.position.x + views[1].pose.position.x) * .5f, (views[0].pose.position.y + views[1].pose.position.y) * .5f,
                             (views[0].pose.position.z + views[1].pose.position.z) * .5f};
        }
        auto& t = target(dst);
        unsigned n = 0;
        auto one = [&](const Pose& pose, float w, float h, float u0, float v0, float u1, float v1) {
            // the quad's plane: centre, right, up from its pose; the part's (0, 0) is its top left corner
            const auto& q = pose.orientation;
            const Vec3 right{1 - 2 * (q.y * q.y + q.z * q.z), 2 * (q.x * q.y + q.w * q.z), 2 * (q.x * q.z - q.w * q.y)};
            const Vec3 up{2 * (q.x * q.y - q.w * q.z), 1 - 2 * (q.x * q.x + q.z * q.z), 2 * (q.y * q.z + q.w * q.x)};
            aim::PanelQuad quad;
            quad.valid = true;
            quad.origin = {pose.position.x - right.x * w / 2 + up.x * h / 2, pose.position.y - right.y * w / 2 + up.y * h / 2,
                           pose.position.z - right.z * w / 2 + up.z * h / 2};
            quad.u = {right.x * w, right.y * w, right.z * w};
            quad.v = {-up.x * h, -up.y * h, -up.z * h};
            std::array<float, 9> hm{};
            std::array<float, 4> box{};
            if (!aim::panelInEye(quad, view.pose, view.fov.angleLeft, view.fov.angleRight, view.fov.angleUp, view.fov.angleDown, dst.width,
                                 dst.height, hm, box)) return;
            const int32_t x0 = std::clamp(int32_t(std::floor(box[0])), 0, int32_t(t.width)), y0 = std::clamp(int32_t(std::floor(box[1])), 0, int32_t(t.height));
            const int32_t x1 = std::clamp(int32_t(std::ceil(box[2])), 0, int32_t(t.width)), y1 = std::clamp(int32_t(std::ceil(box[3])), 0, int32_t(t.height));
            if (x1 <= x0 || y1 <= y0) return;
            if (!drawn) {
                barrier(cmd, dst.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_ACCESS_TRANSFER_WRITE_BIT,
                        VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
                        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT);
                drawn = true;
            }
            VkRenderPassBeginInfo r{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
            r.renderPass = pass_;
            r.framebuffer = t.framebuffer;
            r.renderArea = {{0, 0}, {t.width, t.height}};
            vk_->vkCmdBeginRenderPass(cmd, &r, VK_SUBPASS_CONTENTS_INLINE);
            vk_->vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_);
            vkCmdBindDescriptorSets_(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, layout_, 0, 1, &set_, 0, nullptr);
            const float push[16] = {hm[0], hm[1], hm[2], 0, hm[3], hm[4], hm[5], 0, hm[6], hm[7], hm[8], 0, u0, v0, u1 - u0, v1 - v0};
            vk_->vkCmdPushConstants(cmd, layout_, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(push), push);
            VkViewport viewport{0, 0, float(t.width), float(t.height), 0, 1};
            VkRect2D scissor{{x0, y0}, {uint32_t(x1 - x0), uint32_t(y1 - y0)}};
            vk_->vkCmdSetViewport(cmd, 0, 1, &viewport);
            vk_->vkCmdSetScissor(cmd, 0, 1, &scissor);
            vk_->vkCmdDraw(cmd, 3, 1, 0, 0);
            vk_->vkCmdEndRenderPass(cmd);
            ++n;
        };
        // a quad in head space (VIEW): where the head was when the UI was placed, as openxr_client's headSpace quad would be
        auto inRoom = [&](bool local, const Pose& pose) { return local ? pose : compose(head, pose); };
        const float W = float(width_), H = float(height_);
        if (p.partCount) {
            for (uint32_t i = 0; i < p.partCount && i < p.parts.size(); ++i) {
                const auto& part = p.parts[i];
                one(inRoom(part.localSpace, part.pose), part.width, part.height, float(part.x) / W, float(part.y) / H,
                    float(part.x + part.pixelsX) / W, float(part.y + part.pixelsY) / H);
            }
        } else {
            Pose pose{{0, 0, 0, 1}, {0, 0, -p.distance}};
            if (p.localSpace) pose = compose(p.origin, pose);
            one(inRoom(p.localSpace, pose), p.width, p.width * H / W, 0, 0, 1, 1);
        }
        return n;
    }

    ~SteadyHud() { destroy(); }

private:
#define FORK_STEADY_API(X) X(vkCreateDescriptorSetLayout) X(vkDestroyDescriptorSetLayout) X(vkCreateDescriptorPool) X(vkDestroyDescriptorPool) \
    X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCreateSampler) X(vkDestroySampler) X(vkCmdBindDescriptorSets)
#define DECL(n) PFN_##n n##_ = nullptr;
    FORK_STEADY_API(DECL)
#undef DECL
    struct Target {
        VkImageView view{};
        VkFramebuffer framebuffer{};
        uint32_t width = 0, height = 0;
    };
    Vulkan* vk_ = nullptr;
    VkCommandPool commandPool_{};
    VkCommandBuffer cmd_{};
    VkFence fence_{};
    bool pending_ = false, copied_ = false;
    std::atomic<bool> ready_{false};
    std::atomic<uint64_t> copies_{0};
    VkImage copy_{};
    VkDeviceMemory copyMemory_{};
    VkImageView copyView_{};
    uint32_t width_ = 0, height_ = 0;
    VkFormat format_ = VK_FORMAT_UNDEFINED, eyeFormat_ = VK_FORMAT_UNDEFINED;
    VkRenderPass pass_{};
    VkPipelineLayout layout_{};
    VkPipeline pipeline_{};
    VkDescriptorSetLayout setLayout_{};
    VkDescriptorPool pool_{};
    VkDescriptorSet set_{};
    VkSampler sampler_{};
    std::unordered_map<VkImage, Target> targets_;
    std::mutex lock_;
    UiQuadPlacement placement_{};

    void barrier(VkCommandBuffer cmd, VkImage img, VkImageLayout from, VkImageLayout to, VkAccessFlags src, VkAccessFlags dst,
                 VkPipelineStageFlags a, VkPipelineStageFlags b) {
        VkImageMemoryBarrier m{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
        m.oldLayout = from; m.newLayout = to; m.srcAccessMask = src; m.dstAccessMask = dst;
        m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        m.image = img; m.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        vk_->vkCmdPipelineBarrier(cmd, a, b, 0, 0, nullptr, 0, nullptr, 1, &m);
    }
    void setup(Vulkan& v) {
        vk_ = &v;
#define LOAD(n) n##_ = reinterpret_cast<PFN_##n>(v.vkGetDeviceProcAddr(v.device, #n)); if (!n##_) throw std::runtime_error(#n);
        FORK_STEADY_API(LOAD)
#undef LOAD
        VkCommandPoolCreateInfo pi{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        pi.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        pi.queueFamilyIndex = v.family;
        vkCheck(v.vkCreateCommandPool(v.device, &pi, nullptr, &commandPool_), "steady UI pool");
        VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        ai.commandPool = commandPool_; ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; ai.commandBufferCount = 1;
        vkCheck(v.vkAllocateCommandBuffers(v.device, &ai, &cmd_), "steady UI command buffer");
        VkFenceCreateInfo fi{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        vkCheck(v.vkCreateFence(v.device, &fi, nullptr, &fence_), "steady UI fence");
        VkDescriptorSetLayoutBinding binding{0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr};
        VkDescriptorSetLayoutCreateInfo dl{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        dl.bindingCount = 1; dl.pBindings = &binding;
        vkCheck(vkCreateDescriptorSetLayout_(v.device, &dl, nullptr, &setLayout_), "steady UI set layout");
        VkDescriptorPoolSize size{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1};
        VkDescriptorPoolCreateInfo dp{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        dp.maxSets = 1; dp.poolSizeCount = 1; dp.pPoolSizes = &size;
        vkCheck(vkCreateDescriptorPool_(v.device, &dp, nullptr, &pool_), "steady UI descriptor pool");
        VkDescriptorSetAllocateInfo ds{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        ds.descriptorPool = pool_; ds.descriptorSetCount = 1; ds.pSetLayouts = &setLayout_;
        vkCheck(vkAllocateDescriptorSets_(v.device, &ds, &set_), "steady UI set");
        VkSamplerCreateInfo si{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        si.magFilter = si.minFilter = VK_FILTER_LINEAR; si.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
        si.addressModeU = si.addressModeV = si.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; si.maxLod = 0;
        vkCheck(vkCreateSampler_(v.device, &si, nullptr, &sampler_), "steady UI sampler");
    }
    void makeCopy(uint32_t w, uint32_t h, VkFormat f) {
        auto& v = *vk_;
        if (pending_) { v.vkWaitForFences(v.device, 1, &fence_, VK_TRUE, 2000000000ull); pending_ = false; }
        if (copyView_) v.vkDestroyImageView(v.device, copyView_, nullptr);
        if (copy_) v.vkDestroyImage(v.device, copy_, nullptr);
        if (copyMemory_) v.vkFreeMemory(v.device, copyMemory_, nullptr);
        copyView_ = VK_NULL_HANDLE; copy_ = VK_NULL_HANDLE; copyMemory_ = VK_NULL_HANDLE; copied_ = false;
        VkImageCreateInfo i{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        i.imageType = VK_IMAGE_TYPE_2D; i.format = f; i.extent = {w, h, 1}; i.mipLevels = i.arrayLayers = 1;
        i.samples = VK_SAMPLE_COUNT_1_BIT; i.tiling = VK_IMAGE_TILING_OPTIMAL;
        i.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT; i.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        vkCheck(v.vkCreateImage(v.device, &i, nullptr, &copy_), "steady UI copy image");
        VkMemoryRequirements req{};
        v.vkGetImageMemoryRequirements(v.device, copy_, &req);
        copyMemory_ = v.allocate(req, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        vkCheck(v.vkBindImageMemory(v.device, copy_, copyMemory_, 0), "steady UI copy memory");
        VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        vi.image = copy_; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = f; vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        vkCheck(v.vkCreateImageView(v.device, &vi, nullptr, &copyView_), "steady UI copy view");
        VkDescriptorImageInfo d{sampler_, copyView_, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
        VkWriteDescriptorSet wr{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        wr.dstSet = set_; wr.dstBinding = 0; wr.descriptorCount = 1; wr.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; wr.pImageInfo = &d;
        vkUpdateDescriptorSets_(v.device, 1, &wr, 0, nullptr);
        width_ = w; height_ = h; format_ = f;
    }
    void makePipeline(VkFormat eyeFormat) {
        auto& v = *vk_;
        eyeFormat_ = eyeFormat;
        VkAttachmentDescription a{};
        a.format = eyeFormat; a.samples = VK_SAMPLE_COUNT_1_BIT; a.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD; a.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        a.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; a.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        a.initialLayout = a.finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        VkAttachmentReference ar{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
        VkSubpassDescription sub{};
        sub.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS; sub.colorAttachmentCount = 1; sub.pColorAttachments = &ar;
        VkSubpassDependency dep{};
        dep.srcSubpass = VK_SUBPASS_EXTERNAL; dep.dstSubpass = 0;
        dep.srcStageMask = dep.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        dep.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        dep.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        VkRenderPassCreateInfo rp{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
        rp.attachmentCount = 1; rp.pAttachments = &a; rp.subpassCount = 1; rp.pSubpasses = &sub; rp.dependencyCount = 1; rp.pDependencies = &dep;
        vkCheck(v.vkCreateRenderPass(v.device, &rp, nullptr, &pass_), "steady UI render pass");
        VkPushConstantRange range{VK_SHADER_STAGE_FRAGMENT_BIT, 0, 64};
        VkPipelineLayoutCreateInfo pl{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        pl.setLayoutCount = 1; pl.pSetLayouts = &setLayout_; pl.pushConstantRangeCount = 1; pl.pPushConstantRanges = &range;
        vkCheck(v.vkCreatePipelineLayout(v.device, &pl, nullptr, &layout_), "steady UI pipeline layout");
        std::array<VkShaderModule, 2> modules{};
        try {
            for (unsigned i = 0; i < 2; ++i) {
                VkShaderModuleCreateInfo sm{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
                sm.pCode = i ? forkEyeUiFragment : uiTransferVertex;
                sm.codeSize = i ? sizeof(forkEyeUiFragment) : sizeof(uiTransferVertex);
                vkCheck(v.vkCreateShaderModule(v.device, &sm, nullptr, &modules[i]), "steady UI shader");
            }
            std::array<VkPipelineShaderStageCreateInfo, 2> stages{};
            for (unsigned i = 0; i < 2; ++i) {
                stages[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
                stages[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT;
                stages[i].module = modules[i]; stages[i].pName = "main";
            }
            VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
            VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
            ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
            VkPipelineViewportStateCreateInfo vp{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
            vp.viewportCount = vp.scissorCount = 1;
            VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
            rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.lineWidth = 1;
            VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
            ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
            VkPipelineColorBlendAttachmentState ba{};
            ba.blendEnable = VK_TRUE;
            ba.srcColorBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; ba.colorBlendOp = VK_BLEND_OP_ADD;
            ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ZERO; ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE; ba.alphaBlendOp = VK_BLEND_OP_ADD;
            ba.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT;
            VkPipelineColorBlendStateCreateInfo bs{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
            bs.attachmentCount = 1; bs.pAttachments = &ba;
            VkDynamicState dynamic[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
            VkPipelineDynamicStateCreateInfo dy{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
            dy.dynamicStateCount = 2; dy.pDynamicStates = dynamic;
            VkGraphicsPipelineCreateInfo gp{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
            gp.stageCount = 2; gp.pStages = stages.data(); gp.pVertexInputState = &vi; gp.pInputAssemblyState = &ia; gp.pViewportState = &vp;
            gp.pRasterizationState = &rs; gp.pMultisampleState = &ms; gp.pColorBlendState = &bs; gp.pDynamicState = &dy; gp.layout = layout_; gp.renderPass = pass_;
            vkCheck(v.vkCreateGraphicsPipelines(v.device, VK_NULL_HANDLE, 1, &gp, nullptr, &pipeline_), "steady UI pipeline");
        } catch (...) {
            for (auto m : modules) if (m) v.vkDestroyShaderModule(v.device, m, nullptr);
            throw;
        }
        for (auto m : modules) v.vkDestroyShaderModule(v.device, m, nullptr);
    }
    Target& target(const TransferImage& dst) {
        auto found = targets_.find(dst.image);
        if (found != targets_.end()) {
            if (found->second.width != dst.width || found->second.height != dst.height) throw std::runtime_error("steady UI target extent changed");
            return found->second;
        }
        if (targets_.size() >= 16) throw std::runtime_error("steady UI target budget");
        auto& v = *vk_;
        Target t{};
        t.width = dst.width; t.height = dst.height;
        VkImageViewCreateInfo i{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        i.image = dst.image; i.viewType = VK_IMAGE_VIEW_TYPE_2D; i.format = eyeFormat_; i.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        vkCheck(v.vkCreateImageView(v.device, &i, nullptr, &t.view), "steady UI target view");
        VkFramebufferCreateInfo fi{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
        fi.renderPass = pass_; fi.attachmentCount = 1; fi.pAttachments = &t.view; fi.width = t.width; fi.height = t.height; fi.layers = 1;
        if (v.vkCreateFramebuffer(v.device, &fi, nullptr, &t.framebuffer) != VK_SUCCESS) {
            v.vkDestroyImageView(v.device, t.view, nullptr);
            throw std::runtime_error("steady UI framebuffer");
        }
        return targets_.emplace(dst.image, t).first->second;
    }
    void destroy() noexcept {
        if (!vk_) return;
        auto& v = *vk_;
        try {
            if (pending_) v.vkWaitForFences(v.device, 1, &fence_, VK_TRUE, 2000000000ull);
            for (auto& [img, t] : targets_) {
                if (t.framebuffer) v.vkDestroyFramebuffer(v.device, t.framebuffer, nullptr);
                if (t.view) v.vkDestroyImageView(v.device, t.view, nullptr);
            }
            if (copyView_) v.vkDestroyImageView(v.device, copyView_, nullptr);
            if (copy_) v.vkDestroyImage(v.device, copy_, nullptr);
            if (copyMemory_) v.vkFreeMemory(v.device, copyMemory_, nullptr);
            if (pipeline_) v.vkDestroyPipeline(v.device, pipeline_, nullptr);
            if (layout_) v.vkDestroyPipelineLayout(v.device, layout_, nullptr);
            if (pass_) v.vkDestroyRenderPass(v.device, pass_, nullptr);
            if (sampler_) vkDestroySampler_(v.device, sampler_, nullptr);
            if (pool_) vkDestroyDescriptorPool_(v.device, pool_, nullptr);
            if (setLayout_) vkDestroyDescriptorSetLayout_(v.device, setLayout_, nullptr);
            if (fence_) v.vkDestroyFence(v.device, fence_, nullptr);
            if (commandPool_) v.vkDestroyCommandPool(v.device, commandPool_, nullptr);
        } catch (...) {
        }
    }
};

}  // namespace evr::fork::steady
