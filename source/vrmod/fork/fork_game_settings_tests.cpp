// Fork tests: fork_game_settings.hpp (frame limit off and back, the seeded defaults go through momotori's applyVr).
#include "fork_game_settings.hpp"
#include "fork_auto_recenter.hpp"
#include "fork_game_speed.hpp"
#include "fork_vr_display.hpp"
#include "fork_chain.hpp"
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
        // The window and the effects of a VR start (fork_vr_display.hpp): set, recorded, put back; the player's own change stays.
        {
            const auto big = fork::planWindow(0, 0, 3440, 1392, 16, 39);
            ck(big.client.x == 1920 && big.client.y == 1080 && big.position.x == 752 && big.position.y == 136 && big.outer.x == 1936 && big.outer.y == 1119);
            const auto fitted = fork::planWindow(0, 0, 1920, 1032, 16, 39);
            ck(fitted.client.x == 1760 && fitted.client.y == 990 && fitted.position.x == 72 && fitted.position.y >= 0);
            const auto left = fork::planWindow(-2560, 0, 2560, 1400, 16, 39);
            ck(left.position.x == -2248 && fork::pairWord(left.position) == "m2248x140");
            fork::Pair back;
            ck(fork::pairFrom("m2248x140", back) && back.x == -2248 && back.y == 140 && !fork::pairFrom("Fullscreen", back) && !fork::pairFrom("x5", back));

            const std::string seed = fork::gameDefaults;
            const auto start = [&](const std::string& text, const RenderRecord* earlier, RenderRecord& r) {
                std::string out, reason;
                ck(autostart::applyVr(text, "", earlier, out, r, reason, "", true));
                fork::frameLimitOff(out, earlier, r);
                fork::displayForVr(text, out, earlier, r, left, true, true);
                RenderRecord parsed;   // as the loader keeps it
                ck(autostart::parseRecord(autostart::recordText(r), parsed) && parsed.changes.size() == r.changes.size());
                return out;
            };
            const auto flat = [](const std::string& text, const RenderRecord& r) {
                return fork::restoreDisplay(fork::restoreFrameLimit(autostart::restore(text, r), r), r);
            };
            RenderRecord one, two, three;
            const auto vr = start(seed, nullptr, one);
            std::string w;
            ck(fork::displayGet(vr, "windowMode", w) && w == "Windowed" && fork::displayGet(vr, "windowSize", w) && w == "1936x1119");
            ck(fork::displayGet(vr, "forceWindowClientSizeResolution", w) && w == "1920x1080" && fork::displayGet(vr, "windowPosition", w) && w == "m2248x140");
            ck(vr.find("\"x\": -2248,") != std::string::npos && fork::displayGet(vr, "forceFullscreenResolution", w) && w == "0x0");
            ck(fork::displayGet(vr, "bloomStrength", w) && w == "bf800000" && fork::displayGet(vr, "ssao", w) && w == "High");   // named preset: single values not used
            ck(flat(vr, one) == seed);
            ck(start(vr, &one, two) == vr && flat(vr, two) == seed);   // a second VR start keeps the first one's originals

            // The player goes back to full screen in the game: kept, at the next VR start and the one after, and without VR.
            std::string mine = vr;
            ck(fork::displayPut(mine, "windowMode", "Fullscreen"));
            const auto kept = start(mine, &two, three);
            ck(fork::displayGet(kept, "windowMode", w) && w == "Fullscreen" && fork::displayGet(kept, "windowSize", w) && w == "1936x1119");
            RenderRecord four;
            ck(start(kept, &three, four) == kept);
            ck(fork::displayGet(flat(kept, four), "windowMode", w) && w == "Fullscreen" && fork::displayGet(flat(kept, four), "windowSize", w) && w == "0x0");

            // Custom preset: SSAO off and back. The two switches off: neither group touched.
            std::string custom = seed;
            ck(fork::displayPut(custom, "preset", "Custom"));
            RenderRecord c;
            const auto customVr = start(custom, nullptr, c);
            ck(fork::displayGet(customVr, "ssao", w) && w == "Disabled" && flat(customVr, c) == custom);
            std::string none = custom;
            RenderRecord n0;
            fork::displayForVr(custom, none, nullptr, n0, left, false, false);
            ck(none == custom && n0.changes.empty());
            fork::PairAt at;
            ck(!fork::findPair("{\"windowSize\": {\"x\": 1}}", "windowSize", at) && !fork::findPair("", "windowSize", at));
            // Point light shadows: the lowest step raised and put back; other values and named presets left alone.
            const auto lamp = [&](const std::string& text, const RenderRecord* earlier, RenderRecord& r) {
                std::string out, reason;
                ck(autostart::applyVr(text, "", earlier, out, r, reason, "", true));
                fork::lampShadowsForVr(text, out, earlier, r);
                return out;
            };
            std::string low = custom;
            ck(fork::displayPut(low, "pointLightShadows", "Lowest"));
            RenderRecord p1, p2, p3, p4, p5;
            const auto raised = lamp(low, nullptr, p1);
            ck(fork::displayGet(raised, "pointLightShadows", w) && w == "Low" && autostart::restore(raised, p1) == low);
            ck(lamp(raised, &p1, p2) == raised && autostart::restore(raised, p2) == low);   // the next VR start keeps the first original
            std::string high = raised;
            ck(fork::displayPut(high, "pointLightShadows", "High"));   // the player's own choice since: kept, and no longer ours
            const auto keptHigh = lamp(high, &p2, p3);
            ck(fork::displayGet(keptHigh, "pointLightShadows", w) && w == "High" && fork::displayGet(autostart::restore(keptHigh, p3), "pointLightShadows", w) && w == "High");
            std::string again = raised;
            ck(fork::displayPut(again, "pointLightShadows", "Lowest"));   // back on the lowest: raised again
            ck(fork::displayGet(lamp(again, &p2, p4), "pointLightShadows", w) && w == "Low");
            std::string named = low;
            ck(fork::displayPut(named, "preset", "Low") && fork::displayGet(lamp(named, nullptr, p5), "pointLightShadows", w) && w == "Lowest");
            // The game's lowest preset: Custom with the one step raised; put back, the values are the preset's again.
            std::string lowest = low;
            RenderRecord p6;
            ck(fork::displayPut(lowest, "preset", "Lowest"));
            const auto up = lamp(lowest, nullptr, p6);
            ck(fork::displayGet(up, "pointLightShadows", w) && w == "Low" && fork::displayGet(up, "preset", w) && w == "Custom" && autostart::restore(up, p6) == low);
            // VR before with SSAO on, then the lowest preset picked: SSAO stays off at the next VR start, and the preset's value goes back.
            std::string withSsao = custom;
            ck(fork::displayPut(withSsao, "ssao", "Low") && fork::displayPut(withSsao, "pointLightShadows", "Lowest"));
            const auto both = [&](const std::string& text, const RenderRecord* earlier, RenderRecord& r) {
                std::string out, reason;
                ck(autostart::applyVr(text, "", earlier, out, r, reason, "", true));
                fork::lampShadowsForVr(text, out, earlier, r);
                fork::displayForVr(text, out, earlier, r, left, true, true);
                return out;
            };
            RenderRecord q1, q2;
            std::string picked = both(withSsao, nullptr, q1);
            ck(fork::displayGet(picked, "ssao", w) && w == "Disabled");
            ck(fork::displayPut(picked, "preset", "Lowest") && fork::displayPut(picked, "pointLightShadows", "Lowest"));
            const auto next = both(picked, &q1, q2);
            ck(fork::displayGet(next, "ssao", w) && w == "Disabled" && fork::displayGet(next, "pointLightShadows", w) && w == "Low");
            ck(fork::displayGet(flat(next, q2), "ssao", w) && w == "Disabled" && fork::displayGet(flat(next, q2), "pointLightShadows", w) && w == "Lowest");
            // Load standard VR settings: every value in, the window, brightness and the rest of the file as they were, twice the same.
            {
                evr::recommend::Applied a1, a2;
                const auto standard = fork::standardGameSettings(seed, a1);
                for (const auto& [name, value] : {std::pair<const char*, const char*>{"preset", "Custom"}, {"dlss", "UltraPerformance"}, {"dynamicGi", "Balance"}, {"textureAnisotropy", "Ultra"}, {"pointLightShadows", "Low"}, {"nvidiaReflex", "Off"}, {"sharpness", "0"}})
                    ck(fork::displayGet(standard, name, w) && w == value);
                for (const auto& x : a1.missing) std::cout << "not in the seed: " << x << "\n";
                ck(a1.missing.empty() && fork::standardGameSettings(standard, a2) == standard && a2.changed.empty());
                std::string one, two;
                for (const char* name : {"brightness", "windowMode", "windowSize"}) ck(fork::displayGet(seed, name, one) == fork::displayGet(standard, name, two) && one == two);
            }
            // The seed's own Custom check must not see "Custom" elsewhere.
            ck(fork::planWindowHere().client.x >= 1280);
        }
        // Another mod's dinput8.dll: known from ours by the wide text.
        {
            const wchar_t ours[] = L"..EnshroudedVR\\bin";
            const auto* p = reinterpret_cast<const char*>(ours);
            ck(fork::chain::isThisMod(std::vector<char>(p, p + sizeof ours)));
            const std::string other = "EnshroudedVR in narrow text, ReShade";
            ck(!fork::chain::isThisMod(std::vector<char>(other.begin(), other.end())) && !fork::chain::isThisMod({}));
            std::string note;
            ck(!fork::chain::load(L"Z:\\no such folder", note) && note.empty());
        }
        std::cout << "PASS " << n << " checks\n";
        return 0;
    } catch (const std::exception& x) {
        std::cout << "FAIL " << x.what() << "\n";
        return 1;
    }
}
