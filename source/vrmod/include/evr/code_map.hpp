// fork (scubasteve2365) Stage B, 2026-12-13: the mod finds its code addresses in a game build it was not made for.
//
// Every fixed code address of the mod (the hex literals of hooks/, layer/ and include/) has an anchor in
// code_map_table.inc: 40 bytes of the known game exe's instructions from that address, with branch targets and
// RIP-relative displacements left out (fork/stageb/make_code_map.py writes it after each port). At start, when the
// running exe is not the known one, each anchor is looked for in the running exe's .text: first where the anchor
// before it moved to, then within 2 MB, then anywhere; only a single match counts, and an anchor is kept when a neighbour
// within 64 KB moved by the same distance or when its bytes are found once in the whole .text. Every known address is
// then moved by the distance of the anchors around it (forward), and every running address is moved back the same way
// (reverse), so the mod's code compares return addresses with its known numbers as before.
//
// On the known exe the map is the identity and nothing is searched (zero difference). On another exe the mod runs only
// when at least minCoverage of the anchors were kept and the critical signatures are where the map says (a hotfix that shifted the code); a larger update leaves the mod
// off as before, for a port by hand. Offline check against three past game updates: fork/stageb/proto_map.py
// (RE_NOTES.md "Stage B").
#pragma once
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <functional>
#include <mutex>
#include <type_traits>
#include <vector>
#include <windows.h>
namespace evr::codeMap {
struct Entry {uint32_t rva;uint8_t length;uint64_t mask;uint8_t bytes[48];};
#include "code_map_table.inc"
inline constexpr double minCoverage=0.75;   // of all anchors; some are numbers that are not addresses (masks, offsets)
inline constexpr int64_t nearWindow=0x200000;

struct Anchor {uint32_t known;uint32_t running;};
struct State {
    std::once_flag once;
    bool identity=true;      // the known exe, or nothing built yet
    bool usable=true;        // false: another exe and too few anchors found
    unsigned found=0,kept=0,total=0;
    double milliseconds=0;
    uint32_t runningTimeDateStamp=0,runningSizeOfImage=0;
    std::vector<Anchor> byKnown,byRunning;
};
inline State& state(){static State s;return s;}

inline bool matchAt(const uint8_t* at,const Entry& e){
    for(unsigned i=0;i<e.length;i++)if(((e.mask>>i)&1ull)&&at[i]!=e.bytes[i])return false;
    return true;
}
// All places in [lo, hi) where e matches, stopping after two. The longest run of bytes that must match is searched with
// Boyer-Moore-Horspool, the rest of the mask checked at each candidate.
inline unsigned findIn(const uint8_t* image,int64_t lo,int64_t hi,const Entry& e,int64_t& where){
    unsigned run=0,best=0,bestStart=0;
    for(unsigned i=0;i<=e.length;i++){
        if(i<e.length&&((e.mask>>i)&1ull)){++run;continue;}
        if(run>best){best=run;bestStart=i-run;}run=0;
    }
    if(!best||hi-lo<int64_t(e.length))return 0;
    const std::boyer_moore_horspool_searcher searcher(e.bytes+bestStart,e.bytes+bestStart+best);
    const uint8_t* first=image+lo+bestStart;const uint8_t* last=image+hi-(e.length-bestStart-best);
    unsigned hits=0;
    for(auto it=std::search(first,last,searcher);it!=last;it=std::search(it+1,last,searcher)){
        const int64_t start=(it-image)-bestStart;
        if(start>=lo&&start+e.length<=hi&&matchAt(image+start,e)){where=start;if(++hits>1)return hits;}
    }
    return hits;
}

inline void build(const uint8_t* image){
    auto& s=state();
    const auto dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(image);
    const auto nt=reinterpret_cast<const IMAGE_NT_HEADERS64*>(image+dos->e_lfanew);
    s.runningTimeDateStamp=nt->FileHeader.TimeDateStamp;s.runningSizeOfImage=nt->OptionalHeader.SizeOfImage;
    s.total=unsigned(std::size(entries));
    if(s.runningTimeDateStamp==knownTimeDateStamp&&s.runningSizeOfImage==knownSizeOfImage){s.identity=true;s.usable=true;return;}
    s.identity=false;
    LARGE_INTEGER f{},a{},b{};QueryPerformanceFrequency(&f);QueryPerformanceCounter(&a);
    int64_t textBegin=0,textEnd=0;
    auto section=IMAGE_FIRST_SECTION(nt);
    for(unsigned i=0;i<nt->FileHeader.NumberOfSections;i++,section++)
        if(std::memcmp(section->Name,".text",5)==0){textBegin=section->VirtualAddress;textEnd=int64_t(section->VirtualAddress)+section->Misc.VirtualSize;break;}
    struct Found {uint32_t known;int64_t delta;bool unique;};
    std::vector<Found> found;found.reserve(s.total);
    int64_t lastDelta=0;
    for(const auto& e:entries){
        const int64_t guess=int64_t(e.rva)+lastDelta;
        int64_t where=-1;bool unique=false;
        if(guess>=textBegin&&guess+e.length<=textEnd&&matchAt(image+guess,e)){
            // Where the last anchor's distance says: still has to be the only one near.
            int64_t w2=-1;
            if(findIn(image,std::max(textBegin,guess-nearWindow),std::min(textEnd,guess+nearWindow),e,w2)==1)where=guess;
        }
        if(where<0){
            int64_t w=-1;
            if(findIn(image,std::max(textBegin,int64_t(e.rva)-nearWindow),std::min(textEnd,int64_t(e.rva)+nearWindow),e,w)==1)where=w;
        }
        if(where<0){int64_t g=-1;if(findIn(image,textBegin,textEnd,e,g)==1)where=g;}
        if(where<0)continue;
        found.push_back({e.rva,where-int64_t(e.rva),false});
        lastDelta=found.back().delta;
    }
    s.found=unsigned(found.size());
    for(size_t i=0;i<found.size();i++){
        bool neighbour=false,agree=false;
        for(const size_t j:{i-1,i+1}){
            if(j>=found.size())continue;
            if(int64_t(found[j].known)-int64_t(found[i].known)>0x10000||int64_t(found[i].known)-int64_t(found[j].known)>0x10000)continue;
            neighbour=true;if(found[j].delta==found[i].delta)agree=true;
        }
        if(!agree&&!neighbour){
            // Alone: kept only when its bytes are long enough and found once in the whole .text.
            const Entry* e=nullptr;for(const auto& x:entries)if(x.rva==found[i].known){e=&x;break;}
            unsigned strong=0;for(unsigned k=0;k<e->length;k++)strong+=unsigned((e->mask>>k)&1ull);
            int64_t g=-1;agree=strong>=32&&findIn(image,textBegin,textEnd,*e,g)==1;
        }
        if(agree)s.byKnown.push_back({found[i].known,uint32_t(int64_t(found[i].known)+found[i].delta)});
    }
    s.kept=unsigned(s.byKnown.size());
    s.byRunning=s.byKnown;
    std::sort(s.byRunning.begin(),s.byRunning.end(),[](const Anchor& x,const Anchor& y){return x.running<y.running;});
    s.usable=s.total&&double(s.kept)>=minCoverage*double(s.total);
    // Not the game at all (a test program, a tool): stay the identity; the build check refuses it as before.
    if(s.kept<10){s.identity=true;s.usable=false;s.byKnown.clear();s.byRunning.clear();}
    QueryPerformanceCounter(&b);s.milliseconds=double(b.QuadPart-a.QuadPart)*1000.0/double(f.QuadPart);
}
inline const State& ensure(){
    auto& s=state();
    std::call_once(s.once,[&]{build(reinterpret_cast<const uint8_t*>(GetModuleHandleW(nullptr)));});
    return s;
}
// Where an address the map cannot place goes: a block of zeros of the mod's own, so a signature or call check there fails
// (the hook stays out) and a return address never equals it. Counted and logged (unsure).
alignas(4096) inline uint8_t nowhere[0x10000]{};
inline std::atomic<unsigned> unsure{0};
inline bool isEntry(uintptr_t rva){
    auto it=std::lower_bound(std::begin(entries),std::end(entries),rva,[](const Entry& e,uintptr_t r){return e.rva<r;});
    return it!=std::end(entries)&&it->rva==rva;
}
// The distance at rva from the anchors around it (byKnown or byRunning order), or false when they disagree.
template<class Key>
inline bool distanceAt(const std::vector<Anchor>& v,uintptr_t rva,Key key,int64_t& delta){
    auto it=std::upper_bound(v.begin(),v.end(),rva,[&](uintptr_t r,const Anchor& x){return r<key(x);});
    const Anchor* lo=it==v.begin()?nullptr:&*(it-1);
    const Anchor* hi=it==v.end()?nullptr:&*it;
    auto d=[](const Anchor* a){return int64_t(a->running)-int64_t(a->known);};
    if(lo&&key(*lo)==rva){delta=d(lo);return true;}
    if(lo&&hi&&d(lo)==d(hi)){delta=d(lo);return true;}
    if(lo&&!hi&&rva-key(*lo)<0x10000){delta=d(lo);return true;}
    if(hi&&!lo&&key(*hi)-rva<0x10000){delta=d(hi);return true;}
    return false;
}
// A known-build RVA to the running exe's. Outside the known .text, or on the known exe: unchanged.
inline uintptr_t forward(uintptr_t rva){
    const auto& s=ensure();
    if(s.identity||rva<knownTextBegin||rva>=knownTextEnd)return rva;
    int64_t delta=0;
    const bool anchor=std::binary_search(s.byKnown.begin(),s.byKnown.end(),Anchor{uint32_t(rva),0},[](const Anchor& a,const Anchor& b){return a.known<b.known;});
    (void)anchor;
    if(distanceAt(s.byKnown,rva,[](const Anchor& a){return uintptr_t(a.known);},delta))
        return uintptr_t(int64_t(rva)+delta);
    unsure.fetch_add(1,std::memory_order_relaxed);
    return reinterpret_cast<uintptr_t>(nowhere)-reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
}
// A running RVA back to the known build's numbering (return addresses compared with the mod's constants). An address
// the map cannot place gives a number no constant has.
inline uintptr_t reverse(uintptr_t rva){
    const auto& s=ensure();
    if(s.identity||s.byRunning.empty())return rva;
    const uint32_t lo=s.byRunning.front().running,hi=s.byRunning.back().running;
    if(rva+0x10000<lo||rva>hi+0x10000)return rva;
    int64_t delta=0;
    if(distanceAt(s.byRunning,rva,[](const Anchor& a){return uintptr_t(a.running);},delta))return uintptr_t(int64_t(rva)-delta);
    return ~uintptr_t(0);
}
}  // namespace evr::codeMap

namespace evr {
// The game module's base as the mod's code uses it: base+rva moves a known-build RVA to the running exe, address-base
// gives the known-build RVA back. Converts to the plain base for everything else.
// A call instruction at `at` that goes to `target` (rel32 read, so it holds in any build where both moved together).
inline bool callsTarget(uintptr_t at,uintptr_t target){
    const auto p=reinterpret_cast<const uint8_t*>(at);if(*p!=0xe8)return false;
    int32_t d=0;std::memcpy(&d,p+1,4);return at+5+uintptr_t(int64_t(d))==target;
}
struct GameBase {
    uintptr_t real=0;
    GameBase& operator=(uintptr_t v){real=v;return *this;}
    operator uintptr_t() const {return real;}
};
template<class T,class=std::enable_if_t<std::is_integral_v<T>>>
inline uintptr_t operator+(GameBase b,T rva){return b.real+codeMap::forward(uintptr_t(rva));}
template<class T,class=std::enable_if_t<std::is_integral_v<T>>>
inline uintptr_t operator-(T address,GameBase b){return codeMap::reverse(uintptr_t(address)-b.real);}
}  // namespace evr
