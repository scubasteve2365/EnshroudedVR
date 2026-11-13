# Draft for momotori (not posted; Steve decides if and where)

**Title:** Black screen at the first VR start: lock-order deadlock in `deviceFn` / `instanceFn` (0.9.22)

Hi momotori,

First, thank you for Enshrouded VR MOD. I'm running a small fork of it for seated pad play
(github.com/scubasteve2365/EnshroudedVR), and your work does all the hard parts. I hit a freeze on one of my PCs and
traced it to a lock-order deadlock in the Vulkan layer. Your 0.9.22 code has it too, so I'm passing it on with a small fix.

**What happens**
- At the first VR start the game window and the headset freeze on a black (or last) picture right after the title
  appears: the game stops after its 31st present and never recovers. The flat window is frozen as well.
- It happened on every start on one PC (RTX 5090, Pimax through SteamVR 2.18.4, NVIDIA driver 32.0.16.2114) and never on
  another (SteamVR with its test headset driver). Timing decides it.

**Where it hangs** (thread stacks taken in the game process at the freeze, offsets mapped with the /MAP file)
- The render thread: `evrQueuePresentKHR` -> `screenXr::present` -> `XrPreflight::runtimeGpu` ->
  SteamVR `xrGetVulkanGraphicsDeviceKHR` (vrclient_x64.dll) -> vulkan-1.dll -> NVIDIA driver ->
  `evrGetPhysicalDeviceProperties` -> waits for the layer's global `mutex`. SteamVR is inside the Vulkan loader here,
  holding the loader's own lock.
- The lock owner (read from the `std::mutex` itself: thread id at +0x48) was the game's shader thread
  "keen Task-Shader01": `evrDestroyShaderModule` -> `deviceFn` -> (still holding `mutex`) the next layer's
  `vkGetDeviceProcAddr` -> vulkan-1.dll -> waits for the loader's lock.
- So: shader thread holds the layer lock and wants the loader lock; the render thread (through SteamVR) holds the loader
  lock and wants the layer lock. Every other shader thread then queues up behind it in `note()`.

**The cause**
`layer/diagnostic_layer.cpp` (0.9.22, lines 135 to 146): `deviceFn` and `instanceFn` call `gdpa` / `gipa` while
`mutex` is held. Every other place in the layer already copies the dispatch entry under the lock and calls out after
releasing it (`evrGetPhysicalDeviceProperties`, `evrEnumerateDeviceExtensionProperties`, `dealiasImage`, ...).

**The fix** (tested: the freezing PC now starts every time; the other PC unchanged)

```diff
 template <class F, class H> F deviceFn(H h, const char *name)
 {
-    std::lock_guard<std::mutex> l(mutex);
-    auto it = devices.find(key(h));
-    return it == devices.end() ? nullptr : reinterpret_cast<F>(it->second.gdpa(it->second.device, name));
+    VkDevice device{};
+    PFN_vkGetDeviceProcAddr gdpa = nullptr;
+    {
+        std::lock_guard<std::mutex> l(mutex);
+        auto it = devices.find(key(h));
+        if (it == devices.end()) return nullptr;
+        device = it->second.device;
+        gdpa = it->second.gdpa;
+    }
+    return reinterpret_cast<F>(gdpa(device, name));
 }
 template <class F> F instanceFn(VkInstance h, const char *name)
 {
-    std::lock_guard<std::mutex> l(mutex);
-    auto it = instances.find(key(h));
-    return it == instances.end() ? nullptr : reinterpret_cast<F>(it->second.gipa(h, name));
+    PFN_vkGetInstanceProcAddr gipa = nullptr;
+    {
+        std::lock_guard<std::mutex> l(mutex);
+        auto it = instances.find(key(h));
+        if (it == instances.end()) return nullptr;
+        gipa = it->second.gipa;
+    }
+    return reinterpret_cast<F>(gipa(h, name));
 }
```

Only the two fields are copied (not the whole dispatch struct) so the hot paths don't pay for shared_ptr copies.

Thanks again for the mod.
Steve (scubasteve2365)
