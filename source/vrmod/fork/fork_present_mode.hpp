#pragma once
// Fork (scubasteve2365), step 2 of Steve's 2026-11-11 order: VSync stays off for the whole VR session.
// The game's own VSync is the present mode of its desktop swapchain (FIFO = VSync). momotori's layer wraps
// vkCreateSwapchainKHR (layer/diagnostic_layer.cpp); there the fork swaps a FIFO request for IMMEDIATE, then MAILBOX,
// and keeps the game's own request if the driver refuses both. A VSync switch in the game's options makes a new
// swapchain, so this holds mid-session too. Logged as `fork_present_mode` in vulkan.jsonl.
//   [Environment] EVR_FORK_HOLD_VSYNC_OFF=0   leave the game's present mode alone (zero-difference control)
#include <vulkan/vulkan.h>
#include <windows.h>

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

// Creates the swapchain, with VSync taken out when the game asks for it. `used` and `asked` are for the log line.
template <class Create>
VkResult createWithoutVsync(Create create, VkDevice d, const VkSwapchainCreateInfoKHR* info, const VkAllocationCallbacks* a,
                            VkSwapchainKHR* s, VkPresentModeKHR& asked, VkPresentModeKHR& used) {
    asked = used = info ? info->presentMode : VK_PRESENT_MODE_FIFO_KHR;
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
