// Fork (scubasteve2365): R2 Auto rule checks (fork_picture.hpp). Same table as OriVR's picturetest.
#include "fork_picture.hpp"
#include <cstdio>
int main() {
    using namespace evr::fork::picture;
    int fail = 0;
    struct Case { const char* name; bool steady; };
    const Case cases[] = {{"SteamVR/OpenXR", false}, {"Oculus", false}, {"Windows Mixed Reality Runtime", false}, {"Pimax", false},
                          {"", false}, {"VirtualDesktopXR", true}, {"Virtual Desktop", true}, {"virtual-desktop", true},
                          {"VisionALVR (VDXR)", true}, {"Meta Quest Link", false}};
    for (const auto& c : cases) {
        const bool got = autoPicksSteady(c.name);
        if (got != c.steady) { ++fail; std::printf("FAIL %s: %d\n", c.name, got); }
    }
    noteRuntime("VirtualDesktopXR", "Quest 3");
    setting = Auto; if (!steady()) { ++fail; std::puts("FAIL auto on VDXR"); }
    setting = Panel; if (steady()) { ++fail; std::puts("FAIL panel override"); }
    noteRuntime("SteamVR/OpenXR", "Pimax");
    setting = Auto; if (steady()) { ++fail; std::puts("FAIL auto on SteamVR"); }
    setting = Steady; if (!steady()) { ++fail; std::puts("FAIL steady override"); }
    setting = Auto;
    std::printf("%s: %s\n", fail ? "FAIL" : "PASS", describe().c_str());
    return fail;
}
