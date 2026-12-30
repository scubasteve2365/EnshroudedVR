// Fork (scubasteve2365): fork_startup_log.hpp dialogs() finds this process's message box and its text.
#include "fork_startup_log.hpp"
#include <cstdio>
#include <thread>
int main() {
    std::thread box([] { MessageBoxA(nullptr, "Your graphics driver is out of date", "Enshrouded test", MB_OK); });
    Sleep(1500);
    const std::string found = evr::fork::startup::dialogs();
    std::printf("%s\n", found.c_str());
    const bool ok = found.find("Enshrouded test") != std::string::npos && found.find("graphics driver") != std::string::npos;
    if (HWND w = FindWindowA("#32770", "Enshrouded test")) PostMessageA(w, WM_CLOSE, 0, 0);
    box.join();
    std::printf("%s\n", ok ? "PASS" : "FAIL");
    return ok ? 0 : 1;
}
