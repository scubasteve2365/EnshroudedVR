// Fork (scubasteve2365) 0.1.63: a frame by frame record of the game's small-light tables (every live buffer of 12288
// bytes: 3072 words, about 261 of them set when lights are in it, 5 to 9 when it is empty). The Snapshots of 0.1.62 showed
// one eye's table empty in its own frame while that eye had no fire or lantern light; this record shows on which frame a
// table goes empty or fills again. Included by layer/diagnostic_layer.cpp inside its namespace, after fork_light_snap.hpp
// (it uses that file's bufferAudits and mutex).
// Every frame that draws an eye: the tables are copied into one slot of a small staging buffer (at most 6 tables, 74 KB),
// and the slot written 8 frames earlier is read: per table the number of set words, the last word and a hash. The last
// 4096 frames stay in memory; a Snapshot writes them as native-xr/lighttrace.txt (the Snapshot moves it to -tables.txt).
// A line goes to the log whenever a table changes between empty and filled for left-eye, right-eye or both-eye frames.
// It reads only; nothing the game draws with is changed. Off with the eye watch (Developer tab > Eye watch > Off).
namespace forkLightTrace {
constexpr VkDeviceSize kSize = 12288;
constexpr size_t kTables = 6, kSlots = 16, kDelay = 8, kRing = 4096;
struct Slot { bool used = false; uint64_t frame = 0; uint32_t eye = 0, mask = 0; size_t n = 0; std::array<uint64_t, kTables> handle{}; };
inline std::array<Slot, kSlots> slots{};
inline VkBuffer staging{};
inline VkDeviceMemory memory{};
inline uint8_t* mapped = nullptr;
inline VkDevice device{};
inline bool failed = false;
inline uint64_t calls = 0, lastFrame = ~0ull;
inline std::array<std::atomic<uint64_t>, kTables> cached{};
inline size_t cachedCount = 0;
inline std::atomic<bool> stale{true};
inline std::mutex ringMutex;
inline std::deque<std::string> ring;
inline std::atomic<int> dumpIn{0};   // frames until the record is written (a Snapshot sets it)
struct Known { uint64_t handle; uint32_t frames; bool filled; };
inline std::vector<Known> known;
inline uint64_t minuteStart = 0;
inline unsigned minuteLines = 0, minuteDropped = 0;

// From evrDestroyBuffer: a table the record still copies from is gone, look for the tables again before the next copy.
inline void forget(VkBuffer b) noexcept {
    const uint64_t h = uint64_t(reinterpret_cast<uintptr_t>(b));
    for (auto& c : cached) if (c.load(std::memory_order_relaxed) == h) stale = true;
}
inline void digest(const Slot& s, const uint8_t* at) {
    char line[420];
    int used = std::snprintf(line, sizeof line, "frame %llu eye %u eyes %u |", static_cast<unsigned long long>(s.frame), s.eye, s.mask);
    const uint32_t frames = s.mask == 3 ? 3u : (s.eye ? 2u : 1u);
    const uint64_t now = GetTickCount64();
    if (now - minuteStart > 60000) {
        if (minuteDropped) ::evr::fork::startup::line("light table: " + std::to_string(minuteDropped) + " more changes in that minute, not written");
        minuteStart = now; minuteLines = 0; minuteDropped = 0;
    }
    for (size_t i = 0; i < s.n; ++i) {
        const uint8_t* p = at + i * kSize;
        uint32_t words = 0, tail = 0, hash = 2166136261u;
        for (size_t w = 0; w < kSize / 4; ++w) {
            uint32_t v; std::memcpy(&v, p + w * 4, 4);
            if (v) ++words;
            hash = (hash ^ v) * 16777619u;
            tail = v;
        }
        if (used > 0 && size_t(used) < sizeof line)
            used += std::snprintf(line + used, sizeof line - size_t(used), " %06llx words %u tail %u hash %08x |", static_cast<unsigned long long>(s.handle[i] & 0xffffffull), words, tail, hash);
        const bool filled = words >= 64;
        Known* k = nullptr;
        for (auto& e : known) if (e.handle == s.handle[i] && e.frames == frames) k = &e;
        if (!k || k->filled != filled) {
            if (!k) { if (known.size() < 64) known.push_back({s.handle[i], frames, filled}); }
            else k->filled = filled;
            if (minuteLines < 40) {
                ++minuteLines;
                char t[200];
                std::snprintf(t, sizeof t, "light table: %06llx is %s on %s frames (frame %llu, %u words, last word %u)", static_cast<unsigned long long>(s.handle[i] & 0xffffffull),
                              filled ? "filled" : "EMPTY", frames == 3 ? "both-eye" : frames == 2 ? "right-eye" : "left-eye", static_cast<unsigned long long>(s.frame), words, tail);
                ::evr::fork::startup::line(t);
            } else ++minuteDropped;
        }
    }
    std::lock_guard<std::mutex> lock(ringMutex);
    ring.emplace_back(line);
    while (ring.size() > kRing) ring.pop_front();
}
inline void record(VkCommandBuffer cmd, uint32_t eye, uint64_t frame, uint32_t mask, bool on, evr::Vulkan& v, const std::string& output) noexcept {
    if (failed || !on || eye > 1) return;
    if (frame == lastFrame) return;   // a frame that draws both eyes: once
    lastFrame = frame;
    try {
        if (!staging || device != v.device) {
            staging = VK_NULL_HANDLE; memory = VK_NULL_HANDLE; mapped = nullptr; slots = {}; stale = true; calls = 0;
            VkBufferCreateInfo b{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
            b.size = kSize * kTables * kSlots;
            b.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
            vkCheck(v.vkCreateBuffer(v.device, &b, nullptr, &staging), "light trace buffer");
            VkMemoryRequirements req{};
            v.vkGetBufferMemoryRequirements(v.device, staging, &req);
            memory = v.allocate(req, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, VK_MEMORY_PROPERTY_HOST_CACHED_BIT);
            vkCheck(v.vkBindBufferMemory(v.device, staging, memory, 0), "light trace memory");
            void* m = nullptr;
            vkCheck(v.vkMapMemory(v.device, memory, 0, b.size, 0, &m), "light trace map");
            mapped = static_cast<uint8_t*>(m);
            device = v.device;
            ::evr::fork::startup::line("light table record: on (fork_light_trace.hpp)");
        }
        const size_t w = size_t(calls % kSlots), r = size_t((calls + kSlots - kDelay) % kSlots);
        if (slots[r].used) { digest(slots[r], mapped + r * kTables * kSize); slots[r].used = false; }
        if (stale.exchange(false) || calls % 256 == 0) {
            std::array<uint64_t, kTables> found{}; size_t n = 0;
            {
                std::lock_guard<std::mutex> lock(mutex);
                for (const auto& [dev, buffers] : bufferAudits)
                    for (const auto& [buffer, audit] : buffers)
                        if (audit.size == kSize && (audit.usage & VK_BUFFER_USAGE_TRANSFER_SRC_BIT) && audit.memory && n < kTables)
                            found[n++] = uint64_t(reinterpret_cast<uintptr_t>(buffer));
            }
            std::sort(found.begin(), found.begin() + n);
            for (size_t i = 0; i < kTables; ++i) cached[i] = i < n ? found[i] : 0;
            cachedCount = n;
        }
        Slot s; s.used = cachedCount != 0; s.frame = frame; s.eye = eye; s.mask = mask; s.n = cachedCount;
        if (cachedCount) {
            const auto copyBuffer = deviceFn<PFN_vkCmdCopyBuffer>(cmd, "vkCmdCopyBuffer");
            for (size_t i = 0; i < cachedCount; ++i) {
                s.handle[i] = cached[i].load(std::memory_order_relaxed);
                VkBufferCopy region{0, VkDeviceSize(w * kTables * kSize + i * kSize), kSize};
                copyBuffer(cmd, reinterpret_cast<VkBuffer>(uintptr_t(s.handle[i])), staging, 1, &region);
            }
        }
        slots[w] = s;
        ++calls;
        const int d = dumpIn.load(std::memory_order_relaxed);
        if (d > 0 && dumpIn.fetch_sub(1) == 1) {
            std::deque<std::string> copy;
            { std::lock_guard<std::mutex> lock(ringMutex); copy = ring; }
            std::thread([copy, output] {
                try {
                    std::ofstream out(output + "/native-xr/lighttrace.txt", std::ios::binary);
                    out << "Enshrouded VR light table record (fork_light_trace.hpp): one line per frame that drew an eye, oldest first.\n"
                           "eye = the eye drawn (0 left, 1 right), eyes = 1 left, 2 right, 3 both. Per table: handle, words set of 3072, last word, hash.\n";
                    for (const auto& l : copy) out << l << "\n";
                } catch (...) {}
            }).detach();
        }
    } catch (const std::exception& ex) {
        failed = true;
        ::evr::fork::startup::line(std::string("light table record failed, off for this start: ") + ex.what());
    }
}
}  // namespace forkLightTrace
