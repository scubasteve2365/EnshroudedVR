// Fork (scubasteve2365) 0.1.54: the Snapshot's black box (headset feedback 2026-12-24: lamp light differs between the eyes in Rebuilt
// Stereo, only sometimes and mostly in his own world, so the data has to come from his runs). Included by
// hooks/view_resource_probe.cpp inside its namespace. Nothing is read or copied unless a Snapshot armed it.
//
// After the menu's Snapshot has saved its pictures it calls evrForkBlackBox(<snaps\snap-stamp>). The next frame that draws
// the left eye alone and the next that draws the right eye alone (or, in Native, one frame with both) are recorded right
// after that eye's render call: the three Views (left, right, the game's own), the lamp shadow object of each (View+0xf28),
// the objects at View+0xf30 and View+0xed8 that the lamp shadow update takes, the head of each View's streaming object and
// its detail radius, the update's own arguments, and the counts that say where the frame sat: eyes drawn, frames since the
// game's own View was last drawn and with which eye, frames since the last camera jump. Written as
//   <base>-bb.txt   the readable part (the log collector lets .txt through)
//   <base>-bb.dmp   the bytes: "EVRBB1\n", then chunks of name[32], address u64, size u32, bytes (the watcher lets .dmp through)
// Read back and compared by fork/blackbox_read.py.
namespace forkBlackBox {
inline std::atomic<int> armed{0};
inline std::atomic<uint64_t> done{0};
inline std::mutex mutex;
inline std::wstring base;
inline uint64_t armedFrame=0;inline bool armedFrameSet=false;   // 0.1.62: set by the render thread at its first call, see afterEye
inline unsigned have=0;
inline std::string text;
inline std::vector<uint8_t> blob;
// the lamp shadow update's last call from the eye render (shadowUpdateOnce::update), kept only while armed
inline std::array<uint8_t,0x130> lastParameters{};inline uintptr_t lastObject=0;inline uint64_t lastUpdateFrame=0;inline unsigned lastUpdateMask=0;inline bool lastHeld=false,lastSkipped=false;
// counted always (two increments a frame): updates by eyes drawn, for the text
inline std::atomic<uint64_t> updatesByMask[4]{};

// 0.1.67 lab (lamp_log=N request): the next N lamp shadow updates as they are called, to <start>/native-xr/lamp-update-log.bin:
// "EVRLL1\n", then per call frame u64, eyes drawn u32, flags u32 (1 held back, 2 skipped), object u64, the 0x130 argument
// bytes and the object's first 0x400 bytes. Read by fork/light_mismatch_tools/lamplog_read.py.
inline std::atomic<int> lampLog{0};inline std::wstring lampLogPath;inline std::vector<uint8_t> lampLogBlob;
inline void lampLogCall(void* object,void* parameters,unsigned mask,bool held,bool skipped) noexcept {
    try{std::lock_guard<std::mutex> lock(mutex);
        if(lampLog.load()<=0)return;
        const uint64_t frame=liveFrame.frame,o=reinterpret_cast<uintptr_t>(object);const uint32_t m=mask,f=(held?1u:0u)|(skipped?2u:0u);
        const auto put=[&](const void* p,size_t n){lampLogBlob.insert(lampLogBlob.end(),static_cast<const uint8_t*>(p),static_cast<const uint8_t*>(p)+n);};
        put(&frame,8);put(&m,4);put(&f,4);put(&o,8);
        std::array<uint8_t,0x130> a{};std::array<uint8_t,0x400> b{};SIZE_T got=0;
        if(parameters)ReadProcessMemory(GetCurrentProcess(),parameters,a.data(),a.size(),&got);
        if(object)for(size_t at=0;at<b.size();at+=0x100)ReadProcessMemory(GetCurrentProcess(),static_cast<const uint8_t*>(object)+at,b.data()+at,0x100,&got);
        put(a.data(),a.size());put(b.data(),b.size());
        if(--lampLog<=0){std::ofstream out(lampLogPath,std::ios::binary);out.write("EVRLL1\n",7);out.write(reinterpret_cast<const char*>(lampLogBlob.data()),std::streamsize(lampLogBlob.size()));lampLogBlob.clear();}
    }catch(...){}
}
inline void noteUpdate(void* object,void* parameters,unsigned mask,bool held,bool skipped) noexcept {
    ++updatesByMask[mask&3u];
    if(lampLog.load(std::memory_order_relaxed)>0)lampLogCall(object,parameters,mask,held,skipped);
    if(!armed.load(std::memory_order_relaxed))return;
    std::lock_guard<std::mutex> lock(mutex);
    SIZE_T got=0;lastParameters.fill(0);
    if(parameters)ReadProcessMemory(GetCurrentProcess(),parameters,lastParameters.data(),lastParameters.size(),&got);
    lastObject=reinterpret_cast<uintptr_t>(object);lastUpdateFrame=liveFrame.frame;lastUpdateMask=mask;lastHeld=held;lastSkipped=skipped;
}
inline void chunk(const std::string& name,uintptr_t address,size_t bytes){
    char n[32]{};std::snprintf(n,sizeof n,"%s",name.c_str());
    std::vector<uint8_t> data(bytes);
    for(size_t at=0;at<bytes;at+=0x100){SIZE_T got=0;const auto k=std::min<size_t>(0x100,bytes-at);
        if(!address||!ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(address+at),data.data()+at,k,&got))std::fill_n(data.data()+at,k,uint8_t(0));}
    const uint64_t a=address;const uint32_t s=uint32_t(bytes);
    blob.insert(blob.end(),n,n+32);
    blob.insert(blob.end(),reinterpret_cast<const uint8_t*>(&a),reinterpret_cast<const uint8_t*>(&a)+8);
    blob.insert(blob.end(),reinterpret_cast<const uint8_t*>(&s),reinterpret_cast<const uint8_t*>(&s)+4);
    blob.insert(blob.end(),data.begin(),data.end());
}
inline uintptr_t pointerAt(uintptr_t address) noexcept {uintptr_t v=0;SIZE_T got=0;
    if(!address||!ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(address),&v,8,&got)||got!=8)return 0;return v;}
inline float floatAt(uintptr_t address) noexcept {float v=0;SIZE_T got=0;
    if(!address||!ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(address),&v,4,&got)||got!=4)return 0.f;return v;}
inline uint32_t wordAt(uintptr_t address) noexcept {uint32_t v=0;SIZE_T got=0;
    if(!address||!ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(address),&v,4,&got)||got!=4)return 0;return v;}
// 0.1.63: a line per eye drawn, the last 3000 kept (about 40 s), written as <base>-frames.txt with the box: which eye owned
// the effects and the shared updates against the eye drawn, whether the eye took the effects (VfxTakeoverScope), what
// momotori's light sharing did for it (shared_point_lights.hpp Context), and which light list each View holds (the index
// in the graph of View+0x570 and of its copy at +0xc28). The Snapshots of 2026-12-27 showed an eye drawn with an empty
// small-light table; this says what the mod's own path did on the frame it went empty.
// 0.1.64: the line also carries, for each View (left, right, the game's own): its exposure (the post object's +0x3c, its
// inverse +0x44 and last frame's +0x54), whether its picture history counts as valid, its ping-pong index, its GI object's
// ping-pong index, and for the frame: loading or not, whether the right eye's exposure follows the left's, and the counts
// of what moved the own view frame. The Snapshots of 2026-12-27 (L) and the lab's logs show a soft whole-picture
// difference after a loading, which a lamp shadow does not explain; exposure and bounced light (GI) are per View.
inline std::atomic<bool> loading{false};
inline std::deque<std::string> frames;inline std::atomic<uint64_t> ownerOdd{0};
inline void noteFrame(const PairResources& pair,size_t eye,bool takeover,const sharedPointLights::Context& c) noexcept {
    try{
        const unsigned mask=unsigned(liveFrame.eyeMask)&3u;const uint64_t frame=liveFrame.frame;
        const uintptr_t l=pair.created[0],r=pair.created[1],o=pair.originalView;
        const auto index=[](uintptr_t at){return unsigned(wordAt(at+8)&0xffffu);};
        const int owner=worldSharedStages::ownerEye,vfxOwner=worldSharedStages::vfxOwnerEye;
        char t[640];
        std::snprintf(t,sizeof t,"frame %llu eye %u eyes %u serial %llu owner %d effects_owner %d took_effects %d own_view_frame %d both_eye_frames_left %d parity %u"
            " | sharing: borrowed %d failed %d restored %d calls %u own_counter %u source_counter %u bindings %u anchor_lent %d source_view %s"
            " | light list L %u R %u own %u, its copy L %u R %u own %u, counter id L %u R %u own %u, effects L %d R %d own %d",
            static_cast<unsigned long long>(frame),unsigned(eye),mask,static_cast<unsigned long long>(pair.serial),owner,vfxOwner,takeover?1:0,
            refreshStats::lastFrame.load()==frame?1:0,jumpRefresh::left,alternateEyes::parity,
            c.borrowed?1:0,c.failed?1:0,c.parametersRestored?1:0,c.calls,c.ownedCounter,c.sourceCounter,c.lightDescriptors,c.anchorLights?1:0,
            c.sourceView==0?"none":c.sourceView==o?"own":c.sourceView==l?"L":c.sourceView==r?"R":"other",
            index(l+0x570),index(r+0x570),index(o+0x570),index(l+0xc28),index(r+0xc28),index(o+0xc28),
            wordAt(l+0xb6c),wordAt(r+0xb6c),wordAt(o+0xb6c),
            pointerAt(l+layout::viewVfx)?1:0,pointerAt(r+layout::viewVfx)?1:0,pointerAt(o+layout::viewVfx)?1:0);
        std::string line(t);
        try{
            char u[520];const auto post=[](uintptr_t v){return pointerAt(v+layout::viewPost);};const auto gi=[](uintptr_t v){return pointerAt(v+layout::viewGi);};
            const auto valid=[](uintptr_t v){return unsigned(wordAt(v+layout::viewHistoryValid)&0xffu);};
            std::snprintf(u,sizeof u," | loading %d exposure_follows_left %d moved %llu/%llu/%llu/%llu/%llu/%llu"
                " | exposure L %.5g %.5g %.5g R %.5g %.5g %.5g own %.5g %.5g %.5g, history L %u R %u own %u, pingpong L %u R %u own %u, gi pingpong L %u R %u own %u",
                loading.load()?1:0,eyeExposure::target.load()?1:0,
                static_cast<unsigned long long>(refreshStats::kinds[0].load()),static_cast<unsigned long long>(refreshStats::kinds[1].load()),static_cast<unsigned long long>(refreshStats::kinds[2].load()),
                static_cast<unsigned long long>(refreshStats::kinds[3].load()),static_cast<unsigned long long>(refreshStats::kinds[4].load()),static_cast<unsigned long long>(refreshStats::kinds[5].load()),
                floatAt(post(l)+0x3c),floatAt(post(l)+0x44),floatAt(post(l)+0x54),floatAt(post(r)+0x3c),floatAt(post(r)+0x44),floatAt(post(r)+0x54),floatAt(post(o)+0x3c),floatAt(post(o)+0x44),floatAt(post(o)+0x54),
                valid(l),valid(r),valid(o),wordAt(l+layout::viewPingPong),wordAt(r+layout::viewPingPong),wordAt(o+layout::viewPingPong),
                wordAt(gi(l)+0x1c8),wordAt(gi(r)+0x1c8),wordAt(gi(o)+0x1c8));
            line+=u;
            // 0.1.68: each View's render size (View+0xa8 / +0xac, the picture the game draws before the upscaler; +0xb0 / +0xb8 hold the
            // same in every dump so far) and its output size (+0xa0 / +0xa4): would show the game's automatic resolution scale at work
            std::snprintf(u,sizeof u," | render L %ux%u R %ux%u own %ux%u, second L %ux%u R %ux%u own %ux%u, output L %ux%u R %ux%u",
                wordAt(l+0xa8),wordAt(l+0xac),wordAt(r+0xa8),wordAt(r+0xac),wordAt(o+0xa8),wordAt(o+0xac),wordAt(l+0xb0),wordAt(l+0xb4),wordAt(r+0xb0),wordAt(r+0xb4),wordAt(o+0xb0),wordAt(o+0xb4),
                wordAt(l+0xa0),wordAt(l+0xa4),wordAt(r+0xa0),wordAt(r+0xa4));
            line+=u;
        }catch(...){}
        {std::lock_guard<std::mutex> lock(mutex);frames.emplace_back(std::move(line));while(frames.size()>3000)frames.pop_front();}
        // One eye a frame: the drawn eye should own the effects and take them, and borrow nothing. Anything else is logged.
        if(alternateEyes::requested&&(mask==1||mask==2)&&(vfxOwner!=int(eye)||!takeover||c.borrowed||c.failed)){
            const auto n=++ownerOdd;
            if(n<=60||n%300==0)logFile->event("fork_owner_odd","\"count\":"+std::to_string(n)+",\"line\":"+jsonString(t));}
    }catch(...){}
}
inline void finish(){   // mutex held
    std::wstring path=base;std::string t=std::move(text);std::vector<uint8_t> b=std::move(blob);std::string fr;for(const auto& x:frames){fr+=x;fr+="\n";}   // 0.1.63: noteFrame
    text.clear();blob.clear();have=0;armed=0;
    std::thread([path,t,b,fr]{
        try{std::ofstream(path+L"-bb.txt",std::ios::binary)<<t;std::ofstream(path+L"-frames.txt",std::ios::binary)<<fr;
            std::ofstream out(path+L"-bb.dmp",std::ios::binary);out<<"EVRBB1\n";out.write(reinterpret_cast<const char*>(b.data()),std::streamsize(b.size()));}catch(...){}
        ++done;}).detach();
}
// After an eye's render call (recordPair), with that eye's lends still in place.
inline void afterEye(const PairResources& pair,size_t eye) noexcept {
    if(!armed.load(std::memory_order_relaxed))return;
    try{
        std::lock_guard<std::mutex> lock(mutex);
        if(!armed.load())return;
        const unsigned mask=unsigned(liveFrame.eyeMask)&3u;const uint64_t frame=liveFrame.frame;
        // 0.1.62: the Snapshot's thread read liveFrame.frame while the render thread was filling the record for a new frame
        // (once in 13 boxes: a box with only the "gave up" line, 08:52:20 on 2026-12-27). The count starts here instead.
        if(!armedFrameSet){armedFrame=frame;armedFrameSet=true;}
        if(frame>armedFrame+900){text+="\n[gave up: 900 frames without the frames wanted]\n";finish();return;}
        if(mask==3){if(eye!=1)return;}
        else if(mask==1||mask==2){if(have&mask)return;}
        else return;
        const char* tag=mask==3?"both":mask==1?"left":"right";
        std::ostringstream f;f<<std::setprecision(7);
        if(text.empty()){
            f<<"Enshrouded VR black box 4 (fork_blackbox.hpp), armed at frame "<<armedFrame<<"\n";
            f<<"stereo: "<<(alternateEyes::requested?"Rebuilt Stereo":"Native")<<", light_test "<<forkLightTest.load()<<", after_jump "<<forkJumpRefreshFrames.load()<<", refresh_eye "<<forkRefreshEye.load()<<"\n";
            f<<"own view every "<<desktopSkipEvery<<" frames, skip "<<(desktopSkip?"on":"off")<<", candidates "<<desktopSkipCandidates<<", skipped "<<desktopSkipped<<", rendered "<<desktopRendered<<"\n";
            f<<"own view frames so far met: left eye "<<refreshStats::byMask[1].load()<<", right eye "<<refreshStats::byMask[2].load()<<", both eyes "<<refreshStats::byMask[3].load()<<", before the eyes "<<refreshStats::byMask[0].load()
             <<"; eye changes "<<refreshStats::slips.load()<<"\n";
            f<<"what moved or held the own view frame: in the air "<<refreshStats::kinds[0].load()<<", game menu "<<refreshStats::kinds[1].load()<<", piece detail frames "<<refreshStats::kinds[2].load()
             <<", loadings "<<refreshStats::kinds[3].load()<<", both-eye frames in Rebuilt "<<refreshStats::kinds[4].load()<<", lab switch "<<refreshStats::kinds[5].load()<<"\n";
            f<<"lamp_fix "<<forkLampFix.load()<<"; lamp updates that did not follow the object's last frame number, by eyes left / right / both: "<<lampFrame::gaps[1].load()<<" / "<<lampFrame::gaps[2].load()<<" / "<<lampFrame::gaps[3].load()
             <<", of them same parity (stale table): "<<lampFrame::sameParity[1].load()<<" / "<<lampFrame::sameParity[2].load()<<" / "<<lampFrame::sameParity[3].load()<<", renumbered "<<lampFrame::renumbered.load()<<", resets "<<lampFrame::resets.load()<<", rested on own view frames "<<lampFrame::rested.load()<<"\n";
            f<<"lamp shadow updates by eyes drawn: left "<<updatesByMask[1].load()<<", right "<<updatesByMask[2].load()<<", both "<<updatesByMask[3].load()<<"\n";
            f<<"camera jumps seen "<<jumpRefresh::jumps.load()<<", last at frame "<<jumpRefresh::lastJumpFrame.load()<<"\n";
            f<<"alternate eyes: asked "<<alternateEyes::asked<<", single eye frames "<<alternateEyes::single<<", parity "<<alternateEyes::parity<<"\n";
            // black box 3 (0.1.61): momotori's light, decal and effects sharing between the Views (shared_point_lights.hpp,
            // vfx_model_bridge.hpp): a failure there leaves one eye without the effects' lights (fires, lanterns)
            f<<"effects and lights: light binding failures "<<sharedPointLights::lightDescriptorFailures.load()<<" (states "<<sharedPointLights::lightDescriptorStates.load()<<"), decal failures "<<sharedPointLights::decalFailures.load()
             <<", fog failures "<<sharedPointLights::fogFailures.load()<<", frames an eye wrote its own lists "<<sharedPointLights::ownListFrames.load()<<", model bridge failures "<<vfxModelBridge::failures.load()<<" (scopes "<<vfxModelBridge::scopes.load()
             <<"), frames the drawn eye took the effects "<<desktopSkipVfxFrames<<", own view frames with the effects moved to the eye "<<refreshVfxAside<<", own view frames discarded "<<desktopRefreshDiscarded<<", frames the drawn eye did not own or take the effects, or borrowed its lights (0.1.63) "<<ownerOdd.load()<<"\n";
        }
        f<<"\n[frame "<<tag<<"]\n";
        f<<"frame "<<frame<<", eyes "<<mask<<", serial "<<pair.serial<<", paired_frames "<<pair.pairedFrames<<"\n";
        f<<"last own view frame "<<refreshStats::lastFrame.load()<<" (eyes "<<refreshStats::lastMask.load()<<"), "<<(frame-refreshStats::lastFrame.load())<<" frames ago\n";
        f<<"last camera jump "<<(jumpRefresh::lastJumpFrame.load()?std::to_string(frame-jumpRefresh::lastJumpFrame.load())+" frames ago":std::string("none"))<<"\n";
        f<<"lamp update this frame: "<<(lastUpdateFrame==frame?"yes":"no")<<", object 0x"<<std::hex<<lastObject<<std::dec<<", eyes "<<lastUpdateMask<<", object frame before "<<lampFrame::lastSeen.load()<<", frame given "<<lampFrame::lastGiven.load()<<", held back "<<(lastHeld?1:0)<<", skipped as second "<<(lastSkipped?1:0)<<"\n";
        const std::array<std::pair<const char*,uintptr_t>,3> views{{{"left",pair.created[0]},{"right",pair.created[1]},{"own",pair.originalView}}};
        for(const auto& [name,view]:views){
            const auto shadows=pointerAt(view+0xf28),f30=pointerAt(view+0xf30),ed8=pointerAt(view+0xed8),streaming=pointerAt(view+layout::viewStreaming);
            f<<"view "<<name<<" 0x"<<std::hex<<view<<" lamp_shadows 0x"<<shadows<<" f30 0x"<<f30<<" ed8 0x"<<ed8<<" streaming 0x"<<streaming<<std::dec
             <<" radius "<<floatAt(streaming+0xc444)<<" radius_next "<<floatAt(streaming+0xc440)<<" pingpong "<<wordAt(view+layout::viewPingPong)<<" serial "<<pointerAt(view+layout::viewSerial)
             <<" shadow_frame "<<wordAt(shadows+0x118)<<" ed8_flag "<<(wordAt(ed8+0xd08)&0xff)
             <<" effects 0x"<<std::hex<<pointerAt(view+layout::viewVfx)<<std::dec<<" light_counter "<<wordAt(view+0xb6c)<<" grid "<<wordAt(shadows+0x08)<<"x"<<wordAt(shadows+0x0c)
             <<" list 0x"<<std::hex<<pointerAt(view+0x570)<<" gi 0x"<<pointerAt(view+layout::viewGi)<<" lightcache 0x"<<pointerAt(view+layout::viewLightCache)<<std::dec<<"\n";   // 0.1.79 lab: shows the lends of bits 1024, 256 and 64
            const std::string p=std::string(tag)+"."+name;
            chunk(p+".view",view,layout::viewBytes);chunk(p+".f28",shadows,0x400);chunk(p+".f30",f30,0x400);chunk(p+".ed8",ed8,0xe00);
            chunk(p+".stream",streaming,0x1000);chunk(p+".stream_c400",streaming?streaming+0xc400:0,0x100);
            // 0.1.64: the exposure (post) object, the GI object and the light cache of each View, to compare the eyes
            chunk(p+".post",pointerAt(view+layout::viewPost),0x600);chunk(p+".gi",pointerAt(view+layout::viewGi),0x1ce0);chunk(p+".lightcache",pointerAt(view+layout::viewLightCache),0x400);
        }
        {const uint64_t a=0;const uint32_t s=uint32_t(lastParameters.size());char n[32]{};std::snprintf(n,sizeof n,"%s.update_args",tag);
         blob.insert(blob.end(),n,n+32);blob.insert(blob.end(),reinterpret_cast<const uint8_t*>(&a),reinterpret_cast<const uint8_t*>(&a)+8);
         blob.insert(blob.end(),reinterpret_cast<const uint8_t*>(&s),reinterpret_cast<const uint8_t*>(&s)+4);blob.insert(blob.end(),lastParameters.begin(),lastParameters.end());}
        text+=f.str();
        have|=mask;
        if(have==3)finish();
    }catch(...){}
}
}
