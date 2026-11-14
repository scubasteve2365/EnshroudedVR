#pragma once
// Fork (scubasteve2365) 2026-11-13, performance work: GPU time of every game submit batch, without changing the game's
// commands. momotori's gpu_timing (layer/gpu_timing.hpp) marks command buffers begun while its window is open and caught
// almost none of the game's (0.09 ms a frame on RigB). Here, in the layer's vkQueueSubmit / vkQueueSubmit2: for one second
// every EVR_FORK_SUBMIT_TIMING seconds, each batch gets a command buffer with a timestamp before its own command buffers and
// one after them (TOP / BOTTOM of pipe). The results are read one window later (long finished, no waits) and logged as
// fork_submit_timing in vulkan.jsonl: per batch the queue family, CPU time of the call (ms since the window opened), GPU
// start (ms since the window's first GPU start), GPU duration, the number of the game's command buffers and the first one.
// Included at the end of layer/queue_trace.hpp's helpers (FORK_NOTES.md). Off unless EVR_FORK_SUBMIT_TIMING is set.
#include <chrono>
#include "fork_eye_counts.hpp"
#include <filesystem>
#include <fstream>
#include <algorithm>
#include <memory>
#include <unordered_map>
#include <vector>

namespace forkSubmitTiming {
// 0.1.16: on by default every 10 s (a plain line in logs\gpu_timing.log for the RigA watcher); EVR_FORK_SUBMIT_TIMING=0 off
inline unsigned everySeconds() { static const unsigned n = [] { const char* e = std::getenv("EVR_FORK_SUBMIT_TIMING"); return e ? unsigned(std::strtoul(e, nullptr, 10)) : 10u; }(); return n; }
// <start folder>\..\gpu_timing.log (EVR_LAYER_OUTPUT is the start folder)
inline void line(const std::string& text) {
    static const std::string path = [] { const char* o = std::getenv("EVR_LAYER_OUTPUT"); if (!o || !*o) return std::string();
        return (std::filesystem::path(o).parent_path() / "gpu_timing.log").string(); }();
    if (path.empty()) return;
    static std::mutex lm; std::lock_guard<std::mutex> l(lm);
    std::ofstream f(path, std::ios::app); SYSTEMTIME t{}; GetLocalTime(&t);
    char stamp[16]; std::snprintf(stamp, sizeof stamp, "%02u:%02u:%02u  ", t.wHour, t.wMinute, t.wSecond);
    f << stamp << text << std::endl;
}
constexpr uint32_t kQueries = 8192, kCmds = 4096;
struct Family { VkCommandPool pool{}; std::vector<VkCommandBuffer> cmds; uint32_t next = 0; };
struct Batch { uint32_t family = 0; double cpuMs = 0; uint32_t query = 0; uint32_t commands = 0; uint64_t first = 0; };
struct State {
    VkDevice device{}; std::unique_ptr<Vulkan> v; VkQueryPool pool{}; double period = 1; bool failed = false;
    PFN_vkCmdWriteTimestamp writeTs{}; PFN_vkCmdResetQueryPool resetQ{}; PFN_vkGetQueryPoolResults results{};
    std::unordered_map<uint32_t, Family> families;
    bool open = false; uint32_t nextQuery = 0; std::chrono::steady_clock::time_point openedAt{}, lastOpen{};
    std::vector<Batch> batches, pending; uint64_t windows = 0;
};
inline std::mutex m;
inline State s;

inline bool prepare(VkQueue queue) {
    if (s.failed) return false;
    if (s.v) return true;
    try {
        DeviceDispatch dd{};
        { std::lock_guard<std::mutex> lock(mutex); auto found = devices.find(key(queue)); if (found == devices.end()) return false; dd = found->second; }
        auto v = std::make_unique<Vulkan>(); v->gipa = dd.gipa; v->bindInstance(dd.instance);
        v->vkGetDeviceProcAddr = reinterpret_cast<PFN_vkGetDeviceProcAddr>(GetProcAddress(v->module, "vkGetDeviceProcAddr"));
        if (!v->vkGetDeviceProcAddr) throw std::runtime_error("public device dispatcher unavailable");
        uint32_t family = 0; { std::lock_guard<std::mutex> lock(mutex); auto it = queueFamilies.find(queue); if (it != queueFamilies.end()) family = it->second; }
        v->bindDevice(dd.device, dd.physical, family);
        s.writeTs = reinterpret_cast<PFN_vkCmdWriteTimestamp>(v->vkGetDeviceProcAddr(dd.device, "vkCmdWriteTimestamp"));
        s.resetQ = reinterpret_cast<PFN_vkCmdResetQueryPool>(v->vkGetDeviceProcAddr(dd.device, "vkCmdResetQueryPool"));
        s.results = reinterpret_cast<PFN_vkGetQueryPoolResults>(v->vkGetDeviceProcAddr(dd.device, "vkGetQueryPoolResults"));
        auto create = reinterpret_cast<PFN_vkCreateQueryPool>(v->vkGetDeviceProcAddr(dd.device, "vkCreateQueryPool"));
        if (!s.writeTs || !s.resetQ || !s.results || !create) throw std::runtime_error("timestamp functions missing");
        VkPhysicalDeviceProperties props{}; v->vkGetPhysicalDeviceProperties(dd.physical, &props);
        if (props.limits.timestampPeriod <= 0) throw std::runtime_error("no timestamps");
        s.period = props.limits.timestampPeriod;
        VkQueryPoolCreateInfo q{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO}; q.queryType = VK_QUERY_TYPE_TIMESTAMP; q.queryCount = kQueries;
        if (create(dd.device, &q, nullptr, &s.pool) != VK_SUCCESS) throw std::runtime_error("query pool");
        s.device = dd.device; s.v = std::move(v);
        note("fork_submit_timing_ready", "\"every_s\":" + std::to_string(everySeconds()) + ",\"period_ns\":" + std::to_string(s.period));
        return true;
    } catch (const std::exception& e) { s.failed = true; note("fork_submit_timing_failed", "\"reason\":" + jsonString(e.what())); return false; }
}

inline VkCommandBuffer stamp(uint32_t family, uint32_t query, bool first) {
    auto& f = s.families[family];
    if (!f.pool) {
        VkCommandPoolCreateInfo pc{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO}; pc.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT; pc.queueFamilyIndex = family;
        if (s.v->vkCreateCommandPool(s.device, &pc, nullptr, &f.pool) != VK_SUCCESS) return VK_NULL_HANDLE;
        f.cmds.resize(kCmds);
        VkCommandBufferAllocateInfo ca{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO}; ca.commandPool = f.pool; ca.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; ca.commandBufferCount = kCmds;
        if (s.v->vkAllocateCommandBuffers(s.device, &ca, f.cmds.data()) != VK_SUCCESS) { f.cmds.clear(); return VK_NULL_HANDLE; }
    }
    if (f.cmds.empty() || f.next >= kCmds) return VK_NULL_HANDLE;
    VkCommandBuffer c = f.cmds[f.next++];
    s.v->vkResetCommandBuffer(c, 0);
    VkCommandBufferBeginInfo b{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO}; b.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    if (s.v->vkBeginCommandBuffer(c, &b) != VK_SUCCESS) return VK_NULL_HANDLE;
    if (first) { s.resetQ(c, s.pool, query, 2); s.writeTs(c, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, s.pool, query); }
    else s.writeTs(c, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, s.pool, query + 1);
    if (s.v->vkEndCommandBuffer(c) != VK_SUCCESS) return VK_NULL_HANDLE;
    return c;
}

// the last window's results, read when the next one opens
inline void harvest() {
    if (s.pending.empty()) return;
    std::vector<uint64_t> data(size_t(s.nextQuery) * 2);
    std::ostringstream o; o.precision(4); o << std::fixed;
    o << "\"window\":" << s.windows << ",\"batches\":" << s.pending.size() << ",\"list\":[";
    if (s.nextQuery) s.results(s.device, s.pool, 0, s.nextQuery, data.size() * 8, data.data(), 16, VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);
    uint64_t base = UINT64_MAX;
    for (const auto& b : s.pending) if (data[size_t(b.query) * 2 + 1] && data[size_t(b.query + 1) * 2 + 1]) base = std::min(base, data[size_t(b.query) * 2]);
    bool firstOut = true;
    for (const auto& b : s.pending) {
        const size_t a = size_t(b.query) * 2, e = size_t(b.query + 1) * 2;
        if (!data[a + 1] || !data[e + 1]) continue;
        o << (firstOut ? "" : ",") << '[' << b.family << ',' << b.cpuMs << ',' << double(data[a] - base) * s.period / 1e6 << ','
          << double(data[e] - data[a]) * s.period / 1e6 << ',' << b.commands << ',' << (b.first & 0xffffff) << ']';
        firstOut = false;
    }
    o << ']';
    note("fork_submit_timing", o.str());
    {   // the plain summary: the union of the batches' GPU time over the window, and its share of the window
        std::vector<std::pair<double, double>> iv; double lo = 1e18, hi = 0, sum = 0, biggest = 0;
        for (const auto& b : s.pending) { const size_t a = size_t(b.query) * 2, e = size_t(b.query + 1) * 2;
            if (!data[a + 1] || !data[e + 1]) continue; const double st = double(data[a] - base) * s.period / 1e6, ms = double(data[e] - data[a]) * s.period / 1e6;
            iv.push_back({st, st + ms}); lo = std::min(lo, st); hi = std::max(hi, st + ms); sum += ms; biggest = std::max(biggest, ms); }
        std::sort(iv.begin(), iv.end()); double busy = 0, end = -1e18;
        for (const auto& [a, z] : iv) { if (z <= end) continue; busy += z - std::max(a, end); end = z; }
        char text[200]; std::snprintf(text, sizeof text, "game GPU: %zu batches over %.0f ms, busy %.1f ms (%.0f %%), largest batch %.2f ms",
            iv.size(), hi > lo ? hi - lo : 0.0, busy, hi > lo ? 100.0 * busy / (hi - lo) : 0.0, biggest);
        line(text);
        static uint64_t last[4]{};uint64_t now[4];for(int i=0;i<4;++i)now[i]=::evr::fork::eyecount::frames[i].load();
        char eyes[160];std::snprintf(eyes,sizeof eyes,"frames since the last line: left eye only %llu, right eye only %llu, both eyes %llu",
            (unsigned long long)(now[1]-last[1]),(unsigned long long)(now[2]-last[2]),(unsigned long long)(now[3]-last[3]));
        for(int i=0;i<4;++i)last[i]=now[i];line(eyes);
    }
    s.pending.clear();
}

// Opens or closes the window; true while it is open.
inline bool window(VkQueue queue) {
    const unsigned every = everySeconds();
    if (!every) return false;
    const auto now = std::chrono::steady_clock::now();
    if (s.open) {
        if (now - s.openedAt < std::chrono::seconds(1) && s.nextQuery + 2 <= kQueries) return true;
        s.open = false; s.pending.swap(s.batches); s.batches.clear(); return false;
    }
    if (s.lastOpen.time_since_epoch().count() && now - s.lastOpen < std::chrono::seconds(every)) return false;
    if (!prepare(queue)) return false;
    harvest();
    for (auto& [k, f] : s.families) f.next = 0;
    s.nextQuery = 0; s.open = true; s.openedAt = s.lastOpen = now; ++s.windows;
    return true;
}

// vkQueueSubmit through the timer: the batches wrapped while the window is open, as they are otherwise.
template <class Fn>
VkResult submit(VkQueue queue, uint32_t count, const VkSubmitInfo* submits, VkFence fence, Fn fn) {
    if (!everySeconds() || !count) return fn(queue, count, submits, fence);
    std::unique_lock<std::mutex> lock(m);
    if (!window(queue)) { lock.unlock(); return fn(queue, count, submits, fence); }
    uint32_t family = 0; { std::lock_guard<std::mutex> l(mutex); auto it = queueFamilies.find(queue); if (it != queueFamilies.end()) family = it->second; }
    std::vector<VkSubmitInfo> copy(submits, submits + count);
    std::vector<std::vector<VkCommandBuffer>> lists(count);
    const double cpuMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - s.openedAt).count();
    for (uint32_t i = 0; i < count; ++i) {
        bool group = false;
        for (auto n = static_cast<const VkBaseInStructure*>(submits[i].pNext); n; n = n->pNext) if (n->sType == VK_STRUCTURE_TYPE_DEVICE_GROUP_SUBMIT_INFO) group = true;
        if (group || !submits[i].commandBufferCount || s.nextQuery + 2 > kQueries) continue;
        const uint32_t q = s.nextQuery;
        VkCommandBuffer a = stamp(family, q, true), z = a ? stamp(family, q, false) : VK_NULL_HANDLE;
        if (!a || !z) continue;
        s.nextQuery += 2;
        lists[i].reserve(submits[i].commandBufferCount + 2);
        lists[i].push_back(a);
        lists[i].insert(lists[i].end(), submits[i].pCommandBuffers, submits[i].pCommandBuffers + submits[i].commandBufferCount);
        lists[i].push_back(z);
        copy[i].commandBufferCount = uint32_t(lists[i].size()); copy[i].pCommandBuffers = lists[i].data();
        s.batches.push_back({family, cpuMs, q, submits[i].commandBufferCount, uint64_t(reinterpret_cast<uintptr_t>(submits[i].pCommandBuffers[0]))});
    }
    lock.unlock();
    return fn(queue, count, copy.data(), fence);
}
// vkQueueSubmit2 the same way
template <class Fn>
VkResult submit2(VkQueue queue, uint32_t count, const VkSubmitInfo2* submits, VkFence fence, Fn fn) {
    if (!everySeconds() || !count) return fn(queue, count, submits, fence);
    std::unique_lock<std::mutex> lock(m);
    if (!window(queue)) { lock.unlock(); return fn(queue, count, submits, fence); }
    uint32_t family = 0; { std::lock_guard<std::mutex> l(mutex); auto it = queueFamilies.find(queue); if (it != queueFamilies.end()) family = it->second; }
    std::vector<VkSubmitInfo2> copy(submits, submits + count);
    std::vector<std::vector<VkCommandBufferSubmitInfo>> lists(count);
    const double cpuMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - s.openedAt).count();
    for (uint32_t i = 0; i < count; ++i) {
        const auto& in = submits[i];
        bool masked = false;
        for (uint32_t j = 0; j < in.commandBufferInfoCount; ++j) if (in.pCommandBufferInfos[j].deviceMask > 1 || in.pCommandBufferInfos[j].pNext) masked = true;
        if (masked || !in.commandBufferInfoCount || s.nextQuery + 2 > kQueries) continue;
        const uint32_t q = s.nextQuery;
        VkCommandBuffer a = stamp(family, q, true), z = a ? stamp(family, q, false) : VK_NULL_HANDLE;
        if (!a || !z) continue;
        s.nextQuery += 2;
        VkCommandBufferSubmitInfo wa{VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO}; wa.commandBuffer = a;
        VkCommandBufferSubmitInfo wz{VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO}; wz.commandBuffer = z;
        lists[i].push_back(wa);
        lists[i].insert(lists[i].end(), in.pCommandBufferInfos, in.pCommandBufferInfos + in.commandBufferInfoCount);
        lists[i].push_back(wz);
        copy[i].commandBufferInfoCount = uint32_t(lists[i].size()); copy[i].pCommandBufferInfos = lists[i].data();
        s.batches.push_back({family, cpuMs, q, in.commandBufferInfoCount, uint64_t(reinterpret_cast<uintptr_t>(in.pCommandBufferInfos[0].commandBuffer))});
    }
    lock.unlock();
    return fn(queue, count, copy.data(), fence);
}
}
