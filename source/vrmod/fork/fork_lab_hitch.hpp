// Fork (scubasteve2365) 0.1.64, lab only: a late frame on request. The light fault between the eyes in Rebuilt Stereo shows
// on a PC that drops frames (about 2 percent reprojected) and has never shown on the test PC at a steady 72. These two
// requests make the render thread late on purpose, to see whether a late frame after a loading is what sets it off.
//   hitch=N          the next frame waits N ms before it begins (once)
//   hitch_loading=N  for 3 s after every loading screen, every 7th frame waits N ms (0: off)
// Nothing runs unless a lab request set it (fork-set.request); no menu row, no ini key.
#pragma once
#include <atomic>
#include <cstdint>
#include <windows.h>
namespace forkLabHitch {
inline std::atomic<int> once{0},afterLoading{0};
inline std::atomic<uint64_t> until{0},count{0};
inline void loadingEnded() noexcept {if(afterLoading.load(std::memory_order_relaxed)>0)until=GetTickCount64()+3000;}
inline void frame(uint64_t frame) noexcept {
    int ms=once.load(std::memory_order_relaxed)?once.exchange(0):0;
    if(!ms){const int a=afterLoading.load(std::memory_order_relaxed);if(a>0&&frame%7==0&&GetTickCount64()<until.load(std::memory_order_relaxed))ms=a;}
    if(ms>0){++count;Sleep(DWORD(ms));}
}
// 0.1.70 lab: the loading stretch held longer, and ended on a chosen frame parity (the hand-over test).
//   load_hold=N   the stretch (the game's own view drawn every frame) lasts N ms longer than the game needs
//   load_end=1/2  it ends only on an odd / an even frame number (the record after_loading.log says which eye that is)
inline std::atomic<int> holdMs{0},endParity{0};
inline bool held(bool loading,uint64_t frame) noexcept {
    static bool was=false;static uint64_t endAt=0;
    const int h=holdMs.load(std::memory_order_relaxed),p=endParity.load(std::memory_order_relaxed);
    if(loading){was=true;endAt=0;return true;}
    if(!was||(h<=0&&!p)){was=false;return false;}
    const auto now=GetTickCount64();
    if(!endAt)endAt=now+uint64_t(h>0?h:0);
    if(now<endAt)return true;
    if(p&&now<endAt+500&&(frame&1)!=uint64_t(p==1?1:0))return true;
    was=false;return false;
}
}
