// Fork (scubasteve2365) 0.1.69: the hand-over after a loading, recorded in full. Records only, changes nothing.
// The light fault between the eyes starts within a second of a loading's end (a fast travel home) and the log events
// that would show the hand-over are capped in the first seconds of a session. So: while the game loads and for 25 s
// after it, one short line per eye drawn goes to <logs>\after_loading.log (the layer gives the path once, export
// evrForkAfterLoadingFile). The layer's eye watch adds a line per frame with each eye's mean brightness in the same
// window (export evrForkAfterLoadingNote), and the readback probe (fork_readback_probe.hpp) its lines.
// A line: ms (GetTickCount64), frame, eye drawn, eye mask, own view frame, loading | ready L R own (View+0x980) |
// history valid L R own | the eye's CPU tasks: complete, status streaming, status fog, polls, microseconds |
// lent: streaming, lamp shadows | terrain detail radius L R when they differed on this frame | exposure L R own |
// streaming object L R own and its job flag (+0x368) | lamp shadow object's own frame count L R (+0x118).
#pragma once
namespace forkAfterLoading {
inline std::mutex mutex;
inline std::wstring path;
inline std::string pending;
inline std::atomic<bool> loadingNow{false};
inline std::atomic<uint64_t> endedAt{0};
inline std::atomic<unsigned> number{0};
constexpr uint64_t kWindowMs=25000;
// 0: no window. 1: the game loads. Else 1 + milliseconds since the loading ended.
inline uint64_t state() noexcept {
    if(loadingNow.load(std::memory_order_relaxed))return 1;
    const uint64_t e=endedAt.load(std::memory_order_relaxed);if(!e)return 0;
    const uint64_t now=GetTickCount64();return now>=e&&now-e<kWindowMs?now-e+2:0;
}
inline void flushLocked() noexcept {   // mutex held
    if(pending.empty()||path.empty()){if(path.empty()&&pending.size()>(1u<<20))pending.clear();return;}
    try{std::ofstream out(path,std::ios::binary|std::ios::app);out<<pending;}catch(...){}
    pending.clear();
}
inline std::atomic<bool> on{false};   // 1.0.0: set once a file is given (only with the Developer tab shown); off: nothing is built or kept
inline void add(const std::string& line,bool flushNow=false) noexcept {
    if(!on.load(std::memory_order_relaxed))return;
    try{std::lock_guard<std::mutex> lock(mutex);pending+=line;pending+='\n';if(flushNow||pending.size()>(128u<<10))flushLocked();}catch(...){}
}
inline void loading(bool on,uint64_t frame) noexcept {
    try{
        loadingNow=on;const uint64_t now=GetTickCount64();
        if(on)++number;else endedAt=now;
        std::time_t t=std::time(nullptr);std::tm local{};localtime_s(&local,&t);char s[160];
        std::snprintf(s,sizeof s,"== loading %u %s at %02d:%02d:%02d, ms %llu, frame %llu",number.load(),on?"begins":"ends",local.tm_hour,local.tm_min,local.tm_sec,
            static_cast<unsigned long long>(now),static_cast<unsigned long long>(frame));
        add(s,true);
    }catch(...){}
}
struct Tasks {bool complete=true;unsigned s0=0,s1=0,polls=0;long long us=0;};
inline Tasks lastTasks;inline bool lentStreaming=false,lentShadows=false;   // the render thread's
inline void tasks(bool complete,unsigned s0,unsigned s1,unsigned polls,long long us) noexcept {lastTasks={complete,s0,s1,polls,us};}
inline void lends(bool streaming,bool shadows) noexcept {lentStreaming=streaming;lentShadows=shadows;}
inline bool lentBounce=false;inline void bounceLent(bool v) noexcept {lentBounce=v;}   // 0.1.77
inline bool wasOpen=false;
template<class Pair> inline void eyeDone(const Pair& pair,size_t eye) noexcept {
    if(!on.load(std::memory_order_relaxed))return;
    const uint64_t st=state();
    if(!st){if(wasOpen){wasOpen=false;add("== window ends",true);}return;}
    wasOpen=true;
    try{
        using forkBlackBox::pointerAt;using forkBlackBox::wordAt;using forkBlackBox::floatAt;
        const uintptr_t l=pair.created[0],r=pair.created[1],o=pair.originalView;
        const auto byteAt=[](uintptr_t at){return unsigned(wordAt(at)&0xffu);};
        const auto str=[](uintptr_t v){return pointerAt(v+layout::viewStreaming);};
        const auto post=[](uintptr_t v){return pointerAt(v+layout::viewPost);};
        const auto lamp=[](uintptr_t v){return pointerAt(v+viewManyLightShadows);};
        const bool radius=worldSharedStages::detailRadius::lastDiffSerial.load()==pair.serial;
        char t[1000];
        std::snprintf(t,sizeof t,"%llu f %llu eye %u mask %u own %d load %d | ready %u %u %u | hist %u %u %u | tasks %d %u %u %u %lld | lent %d %d | radius %.3f %.3f"
            " | exp %.5g %.5g %.5g | str %llx %llx %llx job %u %u %u | lamp %u %u | post %.4g %.4g %.4g / %.4g %.4g %.4g / %.4g %.4g %.4g | adapt %.4g %.4g / %.4g %.4g / %.4g %.4g rs %u %u | bounce %d",
            static_cast<unsigned long long>(GetTickCount64()),static_cast<unsigned long long>(liveFrame.frame),unsigned(eye),unsigned(liveFrame.eyeMask)&3u,
            refreshStats::lastFrame.load()==liveFrame.frame?1:0,st==1?1:0,
            byteAt(l+layout::viewReady),byteAt(r+layout::viewReady),byteAt(o+layout::viewReady),
            byteAt(l+layout::viewHistoryValid),byteAt(r+layout::viewHistoryValid),byteAt(o+layout::viewHistoryValid),
            lastTasks.complete?1:0,lastTasks.s0,lastTasks.s1,lastTasks.polls,lastTasks.us,lentStreaming?1:0,lentShadows?1:0,
            radius?1.f/worldSharedStages::detailRadius::lastLeft.load():0.f,radius?1.f/worldSharedStages::detailRadius::lastRight.load():0.f,
            floatAt(post(l)+0x3c),floatAt(post(r)+0x3c),floatAt(post(o)+0x3c),
            static_cast<unsigned long long>(str(l)&0xffffffu),static_cast<unsigned long long>(str(r)&0xffffffu),static_cast<unsigned long long>(str(o)&0xffffffu),
            byteAt(str(l)+0x368),byteAt(str(r)+0x368),byteAt(str(o)+0x368),
            wordAt(lamp(l)+0x118),wordAt(lamp(r)+0x118),
            floatAt(post(l)+0x24),floatAt(post(r)+0x24),floatAt(post(o)+0x24),floatAt(post(l)+0x28),floatAt(post(r)+0x28),floatAt(post(o)+0x28),   // 0.1.74: what the post passes read beside the shared exposure
            floatAt(post(l)+0x510),floatAt(post(r)+0x510),floatAt(post(o)+0x510),
            floatAt(post(l)+0x2c),floatAt(post(r)+0x2c),floatAt(post(l)+0x34),floatAt(post(r)+0x34),floatAt(post(l)+0x38),floatAt(post(r)+0x38),byteAt(post(l)+0x30),byteAt(post(r)+0x30),lentBounce?1:0);   // 0.1.75: the adapted values
        add(t);
    }catch(...){}
}
}
