#pragma once
#include "fork_picture.hpp"
#include "fork_startup_log.hpp"
// Fork (scubasteve2365): the one thing include/evr/openxr_client.hpp needs to know about the mod menu: what it passes and
// the function to call. The menu itself (fork_menu_layer.hpp) lives in the layer only and sets appendHook there, so the
// tests that include the client need no MinHook, GDI or sounds.
#include <evr/vulkan.hpp>
#include <openxr/openxr.h>
#include <atomic>
#include <cstdint>
#include <mutex>

namespace evr::fork::menu {

struct XrAccess {
    XrSession session = XR_NULL_HANDLE;
    XrSpace local = XR_NULL_HANDLE;
    XrSpaceLocation head{XR_TYPE_SPACE_LOCATION};
    evr::Vulkan* vk = nullptr;
    std::recursive_mutex* queueLock = nullptr;
    PFN_xrCreateSwapchain createSwapchain = nullptr;
    PFN_xrEnumerateSwapchainImages enumerateImages = nullptr;
    PFN_xrAcquireSwapchainImage acquireImage = nullptr;
    PFN_xrWaitSwapchainImage waitImage = nullptr;
    PFN_xrReleaseSwapchainImage releaseImage = nullptr;
};
// layers: the frame's layer list; count grows by one when the menu is shown; capacity: the list's size.
using AppendFn = void (*)(const XrAccess&, const XrCompositionLayerBaseHeader** layers, uint32_t& count, uint32_t capacity, bool gameThread);
inline std::atomic<AppendFn> appendHook{nullptr};

}  // namespace evr::fork::menu
