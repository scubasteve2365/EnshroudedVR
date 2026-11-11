// Fork (scubasteve2365), included inside momotori's class EyeWarp (include/evr/eye_warp.hpp, public section), so it can
// drive his passes. Alternate eye mode 3 (reference 2a, Rift Apart's final method, Steve 2026-11-11 "build mode 3 first"):
// the eye left out is made from ITS OWN last picture, moved by depth to this frame's view and carried on by its things'
// own motion (the game's motion vectors less the camera's, kept with the picture: layer/eye_motion_fix.hpp), and the
// other eye's picture of this frame fills only the holes. momotori's mode 2 is the other way round (the other eye first,
// its own last picture for colour where the surface matches). Both use his recordEye; only the order and the motion differ.
// See fork/fork_alt_eye.hpp for the switches and the same-moment check that compares the modes.

    // Mode 3 into the runtime image of the eye left out (as draw()). motion: game frames to carry the own picture's things on.
    std::vector<uint8_t> drawMode3(uint32_t eye, const TransferImage& runtime, const XrView& now, bool capture, bool wait,
                                   const XrPosef* keptAt, float motion) {
        if (!canWarp(eye, false)) throw std::logic_error("eye warp mode 3 without the eye's own kept picture");
        use(0); waitDraw();
        if (capture) ensureReadback();
        beginCommands();
        recordEye(cmd, eye, runtime, now, false, kept[1 - eye].valid, keptAt, nullptr, motion, 0, capture);
        return submitCommands(capture || wait, capture);
    }

    // The same-moment check: the eye made with mode 1, 2 or 3 into a scratch picture, compared with that eye's real picture of
    // this frame (`drawn`, the runtime image in COLOR_ATTACHMENT_OPTIMAL, both eyes drawn this frame) while its kept picture is
    // the last frame's (the caller kept only the other eye this frame). Every 2nd pixel each way. Waits for the GPU.
    struct ModeCheck { double mean = 0, offShare = 0, bright = 0, holes = 0; uint64_t compared = 0; };
    ModeCheck checkMode(int mode, uint32_t eye, const TransferImage& drawn, const XrView& now, float motion, bool copyReal,
                        std::vector<uint8_t>* madeOut = nullptr, std::vector<uint8_t>* drawnOut = nullptr) {
        if (eye >= 2 || !kept[eye].valid || drawn.width != width || drawn.height != height) throw std::logic_error("mode check inputs");
        waitAll(); use(0);
        const auto bytes = VkDeviceSize(width) * height * 4;
        if (!scratch) {
            makeImage(scratch, scratchMemory, width, height, format, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, "mode check image");
            scratchView = view(scratch, format, VK_IMAGE_ASPECT_COLOR_BIT);
            VkFramebufferCreateInfo fi{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO}; fi.renderPass = pass;
            std::array<VkImageView, 2> attachments{scratchView, depthBufferView}; fi.attachmentCount = 2; fi.pAttachments = attachments.data();
            fi.width = width; fi.height = height; fi.layers = 1;
            vkCheck(v.vkCreateFramebuffer(v.device, &fi, nullptr, &scratchFramebuffer), "mode check framebuffer");
        }
        if (!checkReadback[0]) {
            for (unsigned i = 0; i < 2; ++i) {
                VkBufferCreateInfo b{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO}; b.size = bytes; b.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
                vkCheck(v.vkCreateBuffer(v.device, &b, nullptr, &checkReadback[i]), "mode check readback");
                VkMemoryRequirements req{}; v.vkGetBufferMemoryRequirements(v.device, checkReadback[i], &req);
                checkReadbackMemory[i] = v.allocate(req, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, VK_MEMORY_PROPERTY_HOST_CACHED_BIT);   // cached: the CPU reads it (uncached: 3 fps)
                vkCheck(v.vkBindBufferMemory(v.device, checkReadback[i], checkReadbackMemory[i], 0), "mode check readback memory");
            }
        }
        // the scratch as a runtime-like target: recordEye's pass and the edge tint (afterWarp) as on a real alternate frame
        TransferImage target{};
        target.image = scratch; target.width = width; target.height = height; target.format = format;
        target.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; target.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
        beginCommands();   // recordEye makes the scratch's own view and framebuffer through target(), as for a runtime image
        const uint32_t other = 1 - eye;
        if (mode == 3) recordEye(cmd, eye, target, now, false, kept[other].valid, nullptr, nullptr, motion, 0, false);
        else if (mode == 2) recordEye(cmd, eye, target, now, true, true, nullptr, nullptr, 0, 0, false);
        else recordEye(cmd, eye, target, now, false, false, nullptr, nullptr, 0, 0, false);
        barrier(cmd, scratch, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
        VkBufferImageCopy region{}; region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; region.imageExtent = {width, height, 1};
        v.vkCmdCopyImageToBuffer(cmd, scratch, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, checkReadback[0], 1, &region);
        if (copyReal) {   // the real eye once per check (the first mode); the others compare with the same bytes
            barrier(cmd, drawn.image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                    VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
            v.vkCmdCopyImageToBuffer(cmd, drawn.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, checkReadback[1], 1, &region);
            barrier(cmd, drawn.image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                    VK_ACCESS_TRANSFER_READ_BIT, VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
                    VK_PIPELINE_STAGE_ALL_COMMANDS_BIT);
        }
        barrier(cmd, scratch, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                VK_ACCESS_TRANSFER_READ_BIT, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT);
        VkMemoryBarrier host{VK_STRUCTURE_TYPE_MEMORY_BARRIER}; host.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT; host.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
        v.vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &host, 0, nullptr, 0, nullptr);
        submitCommands(true, false);
        ModeCheck result;
        void* madeRaw{}; void* drawnRaw{};
        vkCheck(v.vkMapMemory(v.device, checkReadbackMemory[0], 0, bytes, 0, &madeRaw), "mode check map");
        vkCheck(v.vkMapMemory(v.device, checkReadbackMemory[1], 0, bytes, 0, &drawnRaw), "mode check map");
        const auto* made = static_cast<const uint8_t*>(madeRaw);
        const auto* real = static_cast<const uint8_t*>(drawnRaw);
        if (madeOut) madeOut->assign(made, made + size_t(bytes));
        if (drawnOut) drawnOut->assign(real, real + size_t(bytes));
        // the brightest 2 percent of the real picture: a histogram of its brightness first
        std::array<uint64_t, 766> histogram{};
        for (uint32_t y = 0; y < height; y += 2) for (uint32_t x = 0; x < width; x += 2) {
            const size_t i = (size_t(y) * width + x) * 4; ++histogram[size_t(real[i]) + real[i + 1] + real[i + 2]]; }
        uint64_t total = 0; for (auto h : histogram) total += h;
        uint64_t above = 0; int threshold = 765;
        while (threshold > 0 && (above + histogram[size_t(threshold)]) * 50 <= total) above += histogram[size_t(threshold--)];
        double sum = 0, brightSum = 0; uint64_t covered = 0, holes = 0, off = 0, brightCount = 0;
        for (uint32_t y = 0; y < height; y += 2) for (uint32_t x = 0; x < width; x += 2) {
            const size_t i = (size_t(y) * width + x) * 4;
            if (made[i + 3] == 0) { ++holes; continue; }
            const double d = (std::abs(int(made[i]) - int(real[i])) + std::abs(int(made[i + 1]) - int(real[i + 1])) + std::abs(int(made[i + 2]) - int(real[i + 2]))) / 3.0;
            sum += d; ++covered; if (d > 24) ++off;
            if (int(real[i]) + real[i + 1] + real[i + 2] > threshold) { brightSum += d; ++brightCount; }
        }
        v.vkUnmapMemory(v.device, checkReadbackMemory[0]); v.vkUnmapMemory(v.device, checkReadbackMemory[1]);
        result.compared = covered;
        result.mean = covered ? sum / double(covered) : 0;
        result.offShare = covered ? double(off) / double(covered) : 0;
        result.bright = brightCount ? brightSum / double(brightCount) : 0;
        result.holes = (covered + holes) ? double(holes) / double(covered + holes) : 0;
        return result;
    }
