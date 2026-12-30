// Fork (scubasteve2365) 0.1.70: the game's teleport reset, for both eyes in Rebuilt Stereo.
//
// When the player is teleported (fast travel, respawn) the game sets byte 0 of a View's render arguments for one frame
// ("invalidateReadyForRendering", read at 0x12e5b6 of build 27410447). A View that gets it and has moved far (the game
// ignores it "because we are very close to the last position") logs "isReadyForRendering = false", clears View+0x980 and
// resets the upscaler object at View+0x1120 (0xa648f0, one byte). It clears NO light state (HOOK_MAP 2.3): View+0x980 is
// read only by the "ready again" test at 0x13f64f. Rebuilt Stereo draws one eye a frame, so the eye not drawn in that
// one frame never gets the flag. Carrying it to both eyes is harmless and was not the cure for the light that differs
// between the eyes after a fast travel (2026-12-28).
//
// mode 0: only counted and logged. mode 1: the eye left out gets the flag in the next frame it is drawn in, and its
// View's "has a last position" byte (View+0x970) is cleared for that call: the eye was already drawn at the new place
// in a frame before the flag, so without that the game ignores the flag as "very close" (seen live, 0.1.70 first try).
// mode N >= 2 (lab): as 1, and both eyes are drawn in every frame for N frames from the flag on (the touch point sets it).
#pragma once
#include <atomic>
#include <cstdint>
#include <cstdio>
namespace forkTeleportReset {
inline std::atomic<int> mode{0};
inline bool owed[2]{};
inline uint64_t owedFrame[2]{};
inline std::atomic<uint64_t> seen{0},leftOut{0},carried{0};
// Called for each eye drawn, on its copy of the game's arguments, before the game's render call. note: a line for the log.
template<class Note> inline void eye(uint8_t* arguments,size_t eye,unsigned mask,uint64_t frame,uint8_t* hasLastPosition,Note&& note) noexcept {
    if(eye>1||!arguments)return;
    char t[160];
    if(arguments[0]){
        ++seen;owed[eye]=false;
        const bool other=!(mask>>(1-eye)&1);   // the other eye is not drawn in this frame
        if(other){owed[1-eye]=true;owedFrame[1-eye]=frame;++leftOut;}
        std::snprintf(t,sizeof t,"teleport reset: frame %llu eye %u got it (eye mask %u)%s",static_cast<unsigned long long>(frame),unsigned(eye),mask,other?", the other eye is left out":"");
        note(t);
        return;
    }
    if(!owed[eye])return;
    owed[eye]=false;
    const bool give=mode.load(std::memory_order_relaxed)>=1&&frame-owedFrame[eye]<=600;
    if(give){arguments[0]=1;if(hasLastPosition)*hasLastPosition=0;++carried;}
    std::snprintf(t,sizeof t,"teleport reset: frame %llu eye %u was left out at frame %llu, %s",static_cast<unsigned long long>(frame),unsigned(eye),
        static_cast<unsigned long long>(owedFrame[eye]),give?"given now":"not given (off)");
    note(t);
}
}
