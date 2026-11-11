// Fork tests: fork_game_settings.hpp (frame limit off and back, the seeded defaults go through momotori's applyVr).
#include "fork_game_settings.hpp"
#include "fork_auto_recenter.hpp"
#include "fork_game_speed.hpp"
#include <cstring>
#include <iostream>
#include <stdexcept>
using namespace evr;
using autostart::RenderRecord;

int main() {
    try {
        unsigned n = 0;
        auto ck = [&](bool b, int line = __builtin_LINE()) {
            ++n;
            if (!b) throw std::runtime_error("line " + std::to_string(line));
        };
        const std::string cap60 = "{\n\t\"fpsCap\": 60,\n\t\"vsync\": true\n}";
        size_t b = 0, e = 0;
        ck(fork::number(cap60, "fpsCap", b, e) && cap60.substr(b, e - b) == "60");
        ck(!fork::number(cap60, "missing", b, e) && !fork::number(cap60 + cap60, "fpsCap", b, e));
        ck(!fork::number("{\"fpsCap\": \"60\"}", "fpsCap", b, e));

        // Off, recorded, and back at a start without VR.
        {
            std::string out = cap60;
            RenderRecord r;
            fork::frameLimitOff(out, nullptr, r);
            ck(out.find("\"fpsCap\": 0,") != std::string::npos && r.changes.size() == 1 && r.changes[0].original == "60");
            ck(autostart::restore(out, r) == out);   // momotori's restore leaves the number alone
            std::vector<std::string> back;
            ck(fork::restoreFrameLimit(out, r, &back) == cap60 && back.size() == 1);
            // Through the record's text form, as the loader stores it.
            RenderRecord parsed;
            ck(autostart::parseRecord(autostart::recordText(r), parsed) && fork::restoreFrameLimit(out, parsed) == cap60);

            // A second VR start keeps the first start's original.
            std::string again = out;
            RenderRecord second;
            fork::frameLimitOff(again, &r, second);
            ck(again == out && second.changes.size() == 1 && second.changes[0].original == "60" && fork::restoreFrameLimit(again, second) == cap60);

            // The player changed it in the game since: left alone.
            std::string mine = out;
            mine.replace(mine.find("\"fpsCap\": 0") + 10, 1, "90");
            ck(fork::restoreFrameLimit(mine, r) == mine);
        }

        // No limit: nothing written, nothing recorded. No field: left alone.
        {
            std::string out = "{\"fpsCap\": 0}";
            RenderRecord r;
            fork::frameLimitOff(out, nullptr, r);
            ck(out == "{\"fpsCap\": 0}" && r.changes.empty());
            out = "{}";
            fork::frameLimitOff(out, nullptr, r);
            ck(out == "{}" && r.changes.empty());
        }

        // The seed has every field the VR start needs, and the result puts back to the seed.
        {
            const std::string seed = fork::gameDefaults;
            std::string out, reason;
            RenderRecord r;
            ck(autostart::applyVr(seed, "", nullptr, out, r, reason, "", true));
            fork::frameLimitOff(out, nullptr, r);
            ck(out.find("\"vsync\": false") != std::string::npos && out.find("\"enableHdr\": false") != std::string::npos);
            ck(out.find("\"antiAliasing\": \"Dlss\"") != std::string::npos && out.find("\"fpsCap\": 0") != std::string::npos);
            ck(fork::restoreFrameLimit(autostart::restore(out, r), r) == seed);
        }
        // Lab switch: the game's own VSync stays, HDR still goes off.
        {
            const std::string seed = fork::gameDefaults;
            std::string out, reason;
            RenderRecord r;
            ck(autostart::applyVr(seed, "", nullptr, out, r, reason, "", true));
            fork::keepGameVsync(out, r);
            ck(out.find("\"vsync\": true") != std::string::npos && out.find("\"enableHdr\": false") != std::string::npos);
            for (const auto& c : r.changes) ck(c.name != "vsync");
            ck(autostart::restore(out, r) == seed);
        }
        // Game speed: the clock layout, the line and its warning.
        {
            uint8_t b[24]{};
            const uint32_t t = 10746, t1 = 10745;
            const int64_t ns = 179100003582;
            std::memcpy(b, &t, 4);
            std::memcpy(b + 4, &t1, 4);
            std::memcpy(b + 12, &ns, 8);
            ck(fork::clockLayout(b + 12));
            const int64_t off = ns + 20'000'000'000;
            std::memcpy(b + 12, &off, 8);
            ck(!fork::clockLayout(b + 12));
            fork::SpeedWindow w;
            w.realSeconds = 5;
            w.gameSeconds = 5;
            w.ticks = 300;
            w.xrFrames = 360;
            w.headsetPeriodSeconds = 1.0 / 144;
            bool warn = true;
            ck(std::fabs(w.headsetHz() - 144) < 0.01);
            ck(fork::speedLine(w, true, warn).find("game speed 1.000") == 0 && !warn);
            w.gameSeconds = 6.5;
            ck(fork::speedLine(w, true, warn).find("30 percent faster") != std::string::npos && warn);
            fork::speedLine(w, false, warn);
            ck(!warn);   // not settled yet
            w.partlyPaused = true;   // a pause began in the window: 0.15 game s per real s, but no warning
            w.gameSeconds = 0.76;
            ck(fork::speedLine(w, true, warn).find("partly paused") != std::string::npos && !warn);
            w.partlyPaused = false;
            w.ticks = 0;
            w.paused = true;
            ck(fork::speedLine(w, true, warn).find("paused") != std::string::npos && !warn);
        }
        // Automatic recenter: once, after the delay in focused time; unfocused time does not count.
        {
            fork::AutoRecenter a(5.0, true);
            ck(!a.update(false, 0.0) && !a.update(true, 1.0) && !a.update(true, 3.0));
            ck(!a.update(false, 4.0) && !a.update(false, 100.0));   // the dashboard is up: not counted
            ck(!a.update(true, 101.0) && a.focusedSeconds() == 2.0);
            ck(a.update(true, 104.0));
            ck(!a.update(true, 105.0) && !a.update(true, 500.0));   // only once
            fork::AutoRecenter off(5.0, false);
            ck(!off.update(true, 0.0) && !off.update(true, 100.0));
        }
        std::cout << "PASS " << n << " checks\n";
        return 0;
    } catch (const std::exception& x) {
        std::cout << "FAIL " << x.what() << "\n";
        return 1;
    }
}
