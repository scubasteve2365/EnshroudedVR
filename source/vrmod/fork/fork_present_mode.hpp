#pragma once
// Fork (scubasteve2365), step 2 of Steve's 2026-11-11 order: VSync stays off for the whole VR session.
// The game's own VSync is the present mode of its desktop swapchain (FIFO = VSync). momotori's layer wraps
// vkCreateSwapchainKHR (layer/diagnostic_layer.cpp); there the fork swaps a FIFO request for IMMEDIATE, then MAILBOX,
// and keeps the game's own request if the driver refuses both. A VSync switch in the game's options makes a new
// swapchain, so this holds mid-session too. Logged as `fork_present_mode` in vulkan.jsonl.
//   [Environment] EVR_FORK_HOLD_VSYNC_OFF=0   leave the game's present mode alone (zero-difference control)
#include <vulkan/vulkan.h>
#include <windows.h>

#include <string>

#include "fork_startup_log.hpp"

namespace evr::fork {

inline bool holdVsyncOff() {
    static const bool on = [] {
        char v[8]{};
        return !(GetEnvironmentVariableA("EVR_FORK_HOLD_VSYNC_OFF", v, sizeof v) == 1 && v[0] == '0');
    }();
    return on;
}

inline const char* presentModeName(VkPresentModeKHR m) {
    switch (m) {
    case VK_PRESENT_MODE_IMMEDIATE_KHR: return "immediate";
    case VK_PRESENT_MODE_MAILBOX_KHR: return "mailbox";
    case VK_PRESENT_MODE_FIFO_KHR: return "fifo (VSync)";
    case VK_PRESENT_MODE_FIFO_RELAXED_KHR: return "fifo relaxed (VSync)";
    default: return "other";
    }
}

inline bool isVsync(VkPresentModeKHR m) { return m == VK_PRESENT_MODE_FIFO_KHR || m == VK_PRESENT_MODE_FIFO_RELAXED_KHR; }

// The game's screen format, logged at each swapchain (LESSONS_LEARNED.md "Game's HDR setting on"): the mod's eyes, HUD and
// menu capture take 8-bit pictures only. A 10-bit or 16-bit swapchain means the game's HDR is on: a plain warning, also
// when it happens during VR (the game's HDR switched on in its options).
inline void noteScreenFormat(const VkSwapchainCreateInfoKHR* info) {
    if (!info) return;
    const VkFormat f = info->imageFormat;
    const bool eight = f == VK_FORMAT_R8G8B8A8_UNORM || f == VK_FORMAT_R8G8B8A8_SRGB || f == VK_FORMAT_B8G8R8A8_UNORM || f == VK_FORMAT_B8G8R8A8_SRGB;
    const bool ten = f == VK_FORMAT_A2B10G10R10_UNORM_PACK32 || f == VK_FORMAT_A2R10G10B10_UNORM_PACK32;
    const bool sixteen = f == VK_FORMAT_R16G16B16A16_SFLOAT;
    std::string text = "game screen: format " + std::to_string(int(f)) + (eight ? " (8-bit)" : ten ? " (10-bit, HDR)" : sixteen ? " (16-bit float, HDR)" : " (other)") +
                       ", colour space " + std::to_string(int(info->imageColorSpace)) + ", " + std::to_string(info->imageExtent.width) + " x " +
                       std::to_string(info->imageExtent.height);
    if (!eight) text += ". WARNING: the game's HDR looks on. The mod's VR picture, HUD and menus need it off: turn HDR off in the game's graphics options (the mod also turns it off at the next VR start)";
    startup::line(text);
}

// Creates the swapchain, with VSync taken out when the game asks for it. `used` and `asked` are for the log line.
template <class Create>
VkResult createWithoutVsync(Create create, VkDevice d, const VkSwapchainCreateInfoKHR* info, const VkAllocationCallbacks* a,
                            VkSwapchainKHR* s, VkPresentModeKHR& asked, VkPresentModeKHR& used) {
    asked = used = info ? info->presentMode : VK_PRESENT_MODE_FIFO_KHR;
    noteScreenFormat(info);
    if (!info || !holdVsyncOff() || !isVsync(info->presentMode)) return create(d, info, a, s);
    VkSwapchainCreateInfoKHR copy = *info;
    for (const VkPresentModeKHR m : {VK_PRESENT_MODE_IMMEDIATE_KHR, VK_PRESENT_MODE_MAILBOX_KHR}) {
        copy.presentMode = m;
        if (create(d, &copy, a, s) == VK_SUCCESS) {
            used = m;
            return VK_SUCCESS;
        }
    }
    return create(d, info, a, s);
}

}  // namespace evr::fork
