#pragma once
// Fork (scubasteve2365): the OpenXR start of the mod's Vulkan layer (TECHNIQUES.md "OpenXR start failures",
// STANDARDS.md "Build 1 baseline"):
//   - logInfo(): the runtime's instance extensions and environment blend modes in startup.log, at every VR start.
//   - makeWithRetry(): on XR_ERROR_FILE_ACCESS_ERROR (-32, an add-on that will not load) the start is tried once more with
//     every implicit OpenXR add-on that has an off switch (its manifest's disable_environment) switched off for this
//     process only. Any failure that is left is reported as VR DID NOT START (fork_vr_failed.hpp).
// Used from layer/diagnostic_layer.cpp and layer/xr_preflight.hpp (FORK_NOTES.md).
#include <windows.h>
#include <openxr/openxr.h>

#include <string>
#include <vector>

#include "fork_env_report.hpp"
#include "fork_startup_log.hpp"
#include "fork_vr_failed.hpp"

namespace evr::fork::xrstart {

inline void logInfo(HMODULE loader, PFN_xrGetInstanceProcAddr gipa, XrInstance instance, XrSystemId system) noexcept {
    try {
        std::string list;
        auto enumerate = loader ? reinterpret_cast<PFN_xrEnumerateInstanceExtensionProperties>(GetProcAddress(loader, "xrEnumerateInstanceExtensionProperties")) : nullptr;
        uint32_t count = 0;
        if (enumerate && XR_SUCCEEDED(enumerate(nullptr, 0, &count, nullptr)) && count && count < 4096) {
            std::vector<XrExtensionProperties> p(count, {XR_TYPE_EXTENSION_PROPERTIES});
            if (XR_SUCCEEDED(enumerate(nullptr, count, &count, p.data())))
                for (uint32_t i = 0; i < count; ++i) list += std::string(list.empty() ? "" : " ") + p[i].extensionName;
        }
        startup::line("OpenXR instance extensions (" + std::to_string(count) + "): " + list);
        PFN_xrVoidFunction f = nullptr;
        std::string modes;
        if (gipa && XR_SUCCEEDED(gipa(instance, "xrEnumerateEnvironmentBlendModes", &f)) && f) {
            auto blend = reinterpret_cast<PFN_xrEnumerateEnvironmentBlendModes>(f);
            uint32_t n = 0;
            if (XR_SUCCEEDED(blend(instance, system, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, 0, &n, nullptr)) && n && n < 16) {
                std::vector<XrEnvironmentBlendMode> m(n);
                if (XR_SUCCEEDED(blend(instance, system, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, n, &n, m.data())))
                    for (auto b : m) modes += std::string(modes.empty() ? "" : " ") + (b == XR_ENVIRONMENT_BLEND_MODE_OPAQUE ? "opaque" : b == XR_ENVIRONMENT_BLEND_MODE_ADDITIVE ? "additive" : b == XR_ENVIRONMENT_BLEND_MODE_ALPHA_BLEND ? "alpha blend" : "other");
            }
        }
        startup::line("OpenXR environment blend modes: " + (modes.empty() ? std::string("not known") : modes));
        envreport::windowsHdr([](const std::string& s) { startup::line(s); });   // here, not in the loader: DXGI is not ready that early
    } catch (...) {
    }
}

// Switches off, for this process, every implicit OpenXR add-on whose manifest names an off switch. Returns their names.
inline std::string disableAddOns() {
    std::string names;
    for (const auto& l : envreport::xrLayers())
        if (!l.disableEnv.empty()) {
            SetEnvironmentVariableA(l.disableEnv.c_str(), "1");
            names += std::string(names.empty() ? "" : ", ") + (l.name.empty() ? l.manifest : l.name) + " (" + l.disableEnv + ")";
        }
    return names.empty() ? std::string("none had an off switch") : names;
}

// make(): builds the OpenXR start (throws std::exception with "XrResult=<n>" in its text when an OpenXR call failed).
template <class Make>
auto makeWithRetry(Make make) -> decltype(make()) {
    try {
        return make();
    } catch (const std::exception& e) {
        const std::string first = e.what();
        if (first.find("XrResult=-32") == std::string::npos) throw;
        const std::string names = disableAddOns();
        startup::line("OpenXR start failed with -32 (" + first + "): trying once more with OpenXR add-ons switched off for this game: " + names);
        try {
            auto made = make();
            startup::line("OpenXR started with the add-ons switched off: " + names);
            return made;
        } catch (const std::exception& again) {
            throw std::runtime_error(std::string(again.what()) + " (also with the OpenXR add-ons switched off: " + names + ")");
        }
    }
}

}  // namespace evr::fork::xrstart
