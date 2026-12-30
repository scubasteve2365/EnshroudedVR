#pragma once
// Fork (scubasteve2365) 2026-11-13: a lock-free cache for momotori's deviceFn (layer/diagnostic_layer.cpp). Every hooked
// command of the game (each draw, bind, barrier) looked its next function up under the layer's one global lock and by name;
// the game records on many threads, so they queued on that lock (headset feedback: "CPU usage is really high in every mode").
// Entries are written once under the layer's lock and read without it: (name pointer, device dispatch) -> function.
// EVR_FORK_FN_CACHE=0 turns it off.
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vulkan/vulkan.h>

namespace forkFnCache {
constexpr size_t kSize = 4096, kProbe = 32;
struct Entry { std::atomic<const char*> name{nullptr}; std::atomic<void*> dispatch{nullptr}; std::atomic<PFN_vkVoidFunction> fn{nullptr}; };
inline Entry table[kSize];
// 0.1.13: off by default (EVR_FORK_FN_CACHE=1 on) while the headset PC's 0.1.12 start that never found its world is not explained
inline bool on() { static const bool v = [] { const char* e = std::getenv("EVR_FORK_FN_CACHE"); return e && !std::strcmp(e, "1"); }(); return v; }
inline size_t slot(const char* n, void* d) {
    uint64_t h = (uint64_t(reinterpret_cast<uintptr_t>(n)) * 0x9E3779B97F4A7C15ull) ^ (uint64_t(reinterpret_cast<uintptr_t>(d)) >> 4);
    return size_t(h ^ (h >> 29)) & (kSize - 1);
}
inline PFN_vkVoidFunction find(const char* n, void* d) noexcept {
    const size_t s = slot(n, d);
    for (size_t i = 0; i < kProbe; ++i) {
        auto& e = table[(s + i) & (kSize - 1)];
        const char* en = e.name.load(std::memory_order_acquire);
        if (!en) return nullptr;
        if (en == n && e.dispatch.load(std::memory_order_relaxed) == d) return e.fn.load(std::memory_order_relaxed);
    }
    return nullptr;
}
// under the layer's lock
inline void put(const char* n, void* d, PFN_vkVoidFunction f) noexcept {
    const size_t s = slot(n, d);
    for (size_t i = 0; i < kProbe; ++i) {
        auto& e = table[(s + i) & (kSize - 1)];
        const char* en = e.name.load(std::memory_order_relaxed);
        if (en == n && e.dispatch.load(std::memory_order_relaxed) == d) return;
        if (!en) { e.dispatch.store(d, std::memory_order_relaxed); e.fn.store(f, std::memory_order_relaxed); e.name.store(n, std::memory_order_release); return; }
    }
}
// under the layer's lock, when a device goes: its entries are emptied (the table is then rebuilt by use)
inline void forget(void* d) noexcept {
    bool any = false;
    for (auto& e : table) if (e.dispatch.load(std::memory_order_relaxed) == d) { any = true; break; }
    if (any) for (auto& e : table) e.name.store(nullptr, std::memory_order_release);
}
}
