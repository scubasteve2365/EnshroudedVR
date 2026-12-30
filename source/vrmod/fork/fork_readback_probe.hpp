// Fork (scubasteve2365) 0.1.69: which of the game's GPU readbacks are thrown away. Records only, changes nothing.
// The game's log says "Skipping missed download entry of frame N in Queue '' ... You have to call popDownloadEntry()
// every frame!" four times every 30 frames, on both test PCs, in Native and in Rebuilt Stereo. The function that
// throws them away is 0x1030550 (build 27063612; rcx the queue: +0x08 graphics, +0x28 entries of 0xa0 bytes, +0x30
// capacity, +0x38 written, +0x40 read, an entry's frame at +0x40, the graphics' finished frame at +0x580; called by the
// queue's push 0x102b410 and its pop 0x1027af0). This notes, for each queue and each chain of callers, how many entries
// went that way, whether on a frame of the game's own view, and writes each new chain and a total after every loading
// to the after-loading record (fork_after_loading.hpp), so the four readbacks get a name and a View.
#pragma once
namespace forkReadbackProbe {
constexpr uintptr_t rva=0x1030550;
using Fn=void(__fastcall*)(void*);
inline Fn original=nullptr;inline bool enabled=false;
struct Key {uintptr_t queue=0;std::array<uintptr_t,5> chain{};bool operator<(const Key& o) const {return queue!=o.queue?queue<o.queue:chain<o.chain;}};
struct Count {uint64_t missed=0,ownViewFrames=0,left=0,right=0,both=0;};
inline std::mutex mutex;inline std::map<Key,Count> seen;inline std::atomic<uint64_t> total{0};
inline void __fastcall skip(void* queue){
    try{
        const auto q=reinterpret_cast<uintptr_t>(queue);
        const uint64_t written=*reinterpret_cast<const uint64_t*>(q+0x38),readAt=*reinterpret_cast<const uint64_t*>(q+0x40),capacity=*reinterpret_cast<const uint64_t*>(q+0x30);
        const auto entries=*reinterpret_cast<const uintptr_t*>(q+0x28),graphics=*reinterpret_cast<const uintptr_t*>(q+8);
        if(written!=readAt&&capacity&&entries&&graphics){
            const uint64_t finished=*reinterpret_cast<const uint64_t*>(graphics+0x580);
            uint64_t n=0;
            for(uint64_t i=readAt;i!=written&&n<64;++i){if(*reinterpret_cast<const uint64_t*>(entries+(i%capacity)*0xa0+0x40)>=finished)break;++n;}
            if(n){
                Key k;k.queue=q;void* stack[6]{};const USHORT got=RtlCaptureStackBackTrace(1,6,stack,nullptr);
                for(USHORT i=0;i<got&&i<k.chain.size();++i){const auto a=reinterpret_cast<uintptr_t>(stack[i]);k.chain[i]=a>=baseAddress?a-baseAddress:a;}
                const unsigned mask=unsigned(liveFrame.eyeMask)&3u;const bool own=refreshStats::lastFrame.load()==liveFrame.frame;
                bool fresh=false;size_t kinds=0;
                {std::lock_guard<std::mutex> lock(mutex);
                 if(seen.size()<64||seen.count(k)){fresh=!seen.count(k);auto& c=seen[k];c.missed+=n;if(own)c.ownViewFrames+=n;if(mask==1)c.left+=n;else if(mask==2)c.right+=n;else if(mask==3)c.both+=n;}
                 kinds=seen.size();}
                total+=n;
                if(fresh){char t[300];std::snprintf(t,sizeof t,"readback thrown away: queue %llx callers %llx %llx %llx %llx %llx, frame %llu eye mask %u own view frame %d (kind %zu)",
                    static_cast<unsigned long long>(q&0xffffffffu),static_cast<unsigned long long>(k.chain[0]),static_cast<unsigned long long>(k.chain[1]),static_cast<unsigned long long>(k.chain[2]),
                    static_cast<unsigned long long>(k.chain[3]),static_cast<unsigned long long>(k.chain[4]),static_cast<unsigned long long>(liveFrame.frame),mask,own?1:0,kinds);
                    forkAfterLoading::add(t,true);}
            }
        }
    }catch(...){}
    original(queue);
}
// After each loading: every kind with its counts so far.
inline void summary() noexcept {
    try{std::lock_guard<std::mutex> lock(mutex);
        for(const auto& [k,c]:seen){char t[300];std::snprintf(t,sizeof t,"readbacks thrown away so far: queue %llx callers %llx %llx %llx: %llu (own view frames %llu, left only %llu, right only %llu, both eyes %llu)",
            static_cast<unsigned long long>(k.queue&0xffffffffu),static_cast<unsigned long long>(k.chain[0]),static_cast<unsigned long long>(k.chain[1]),static_cast<unsigned long long>(k.chain[2]),
            static_cast<unsigned long long>(c.missed),static_cast<unsigned long long>(c.ownViewFrames),static_cast<unsigned long long>(c.left),static_cast<unsigned long long>(c.right),static_cast<unsigned long long>(c.both));
            forkAfterLoading::add(t);}
    }catch(...){}
}
inline void install(){
    const auto pattern=parsePattern("4C 8B DC 53 48 81 EC 90 00 00 00 48 8B 41 40 48 8B D9 48 39 41 38 0F 84");
    const auto target=baseAddress+rva;
    if(scan(reinterpret_cast<const uint8_t*>(target),pattern.size(),pattern)!=std::vector<size_t>{0})throw std::runtime_error("readback probe signature changed");
    if(MH_CreateHook(reinterpret_cast<void*>(target),reinterpret_cast<void*>(&skip),reinterpret_cast<void**>(&original))!=MH_OK||
       MH_EnableHook(reinterpret_cast<void*>(target))!=MH_OK)throw std::runtime_error("readback probe hook failed");
    enabled=true;
    logFile->event("fork_readback_probe_enabled","\"rva\":\"0x1030550\",\"changes_native_results\":false");
}
}
