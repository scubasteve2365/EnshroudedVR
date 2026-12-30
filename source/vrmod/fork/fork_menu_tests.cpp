// Fork tests: the mod menu's model, input and drawing (fork_menu.hpp, fork_menu_draw.hpp, fork_menu_sound.hpp).
//   fork_menu_tests.exe [picture.bmp]   with a path: also writes the drawn menu (General tab, World scale selected)
#include "fork_menu.hpp"
#include "fork_dlss_state.hpp"
#include "fork_menu_draw.hpp"
#include "fork_menu_sound.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
#include "fork_version.hpp"
using namespace evr::fork::menu;
static const std::string kShotVersion = std::string("v") + evr::fork::kVersion;   // the pictures show the version being built

static void writeBmp(const char* path, const std::vector<uint8_t>& rgba) {
    std::ofstream f(path, std::ios::binary);
    const uint32_t size = 54 + uint32_t(rgba.size());
    uint8_t h[54]{'B', 'M'};
    std::memcpy(h + 2, &size, 4);
    const uint32_t off = 54, info = 40, w = kWidth, planes = 1 | (32 << 16), img = uint32_t(rgba.size());
    const int32_t hh = -kHeight;
    std::memcpy(h + 10, &off, 4); std::memcpy(h + 14, &info, 4); std::memcpy(h + 18, &w, 4); std::memcpy(h + 22, &hh, 4);
    std::memcpy(h + 26, &planes, 4); std::memcpy(h + 34, &img, 4);
    f.write(reinterpret_cast<const char*>(h), 54);
    std::vector<uint8_t> bgra(rgba.size());
    for (size_t i = 0; i < rgba.size(); i += 4) { bgra[i] = rgba[i + 2]; bgra[i + 1] = rgba[i + 1]; bgra[i + 2] = rgba[i]; bgra[i + 3] = 255; }
    f.write(reinterpret_cast<const char*>(bgra.data()), std::streamsize(bgra.size()));
}

int main(int argc, char** argv) {
    try {
        unsigned n = 0;
        auto ck = [&](bool b, int line = __builtin_LINE()) { ++n; if (!b) throw std::runtime_error("line " + std::to_string(line)); };
        Menu m;
        m.tabs = allTabs();
        // The row with this id, and the cursor put on it.
        auto go = [&](const char* id) {
            for (size_t i = 0; i < m.tabs.size(); ++i)
                for (size_t j = 0; j < m.tabs[i].rows.size(); ++j)
                    if (m.tabs[i].rows[j].id == id) { m.tab = int(i); m.row = int(j); return true; }
            return false;
        };
        Pad idle;
        Keys none;
        uint64_t t = 1000;

        // Closed: nothing happens, nothing blocked.
        ck(m.update(idle, none, t).event == Event::None && !m.blocking());
        // Insert opens on the press only, and closes on the next press.
        Keys ins; ins.menu = true;
        ck(m.update(idle, ins, t += 16).event == Event::Opened && m.open && m.keysBlocked());
        ck(m.update(idle, ins, t += 16).event == Event::None);   // held: no repeat
        ck(m.update(idle, none, t += 16).event == Event::None);
        // Arrows move, wrap; key repeat after 400 ms then every 120 ms.
        Keys dn; dn.down = true;
        ck(m.update(idle, dn, t += 16).event == Event::Moved && m.row == 1);
        ck(m.update(idle, dn, t += 200).event == Event::None);
        ck(m.update(idle, dn, t += 250).event == Event::Moved && m.row == 2);
        ck(m.update(idle, dn, t += 130).event == Event::Moved && m.row == 3);
        m.update(idle, none, t += 16);
        Keys up; up.up = true;
        m.update(idle, up, t += 16); m.update(idle, none, t += 16);
        m.update(idle, dn, t += 16); m.update(idle, none, t += 16);
        m.update(idle, up, t += 16); m.update(idle, none, t += 16);
        ck(m.row == 2 && m.current()->id == "world_scale");   // after Recenter and Automatic recenter (1.0.0: no View row)
        // Right changes the number by one step, saved text follows.
        Keys rt; rt.right = true;
        auto o = m.update(idle, rt, t += 16);
        ck(o.event == Event::Changed && o.rowId == "world_scale" && std::fabs(m.current()->number - 1.05) < 1e-9);
        ck(saveText(*m.current()) == "1.05" && valueText(*m.current()) == "105%");
        m.update(idle, none, t += 16);
        // A choice wraps; its saved value is the ini's.
        m.update(idle, dn, t += 16); m.update(idle, none, t += 16);
        ck(m.current()->id == "pitch" && saveText(*m.current()) == "0");   // Off by default since 0.1.60
        m.update(idle, rt, t += 16); m.update(idle, none, t += 16);
        ck(saveText(*m.current()) == "1" && valueText(*m.current()) == "On");
        // Load: values from the ini, bad text keeps the default.
        Row r = *m.find("world_scale");
        ck(loadText(r, "0.5") && r.number == 0.5 && loadText(r, "9") && r.number == 4.0 && !loadText(r, "x") && r.number == 4.0);   // 0.1.7: up to 400%
        // Tabs with Page Down / Page Up, row resets.
        Keys pd; pd.tabRight = true;
        ck(m.update(idle, pd, t += 16).event == Event::TabChanged && m.tab == 1 && m.row == 0);
        m.update(idle, none, t += 16);
        // A confirm action needs two presses.
        ck(go("vr_standard") && m.tab == 1);
        Keys en; en.enter = true;
        o = m.update(idle, en, t += 16);
        ck(o.event == Event::AskConfirm && m.confirmRow == "vr_standard");
        m.update(idle, none, t += 16);
        o = m.update(idle, en, t += 16);
        ck(o.event == Event::Activated && o.rowId == "vr_standard" && m.confirmRow.empty());
        m.update(idle, none, t += 16);
        // Moving away cancels a pending confirm.
        m.update(idle, en, t += 16); m.update(idle, none, t += 16);
        m.update(idle, up, t += 16); m.update(idle, none, t += 16);
        ck(m.confirmRow.empty());
        // A blocked row refuses.
        m.row = 0;
        m.current()->blocked = "test";
        ck(m.update(idle, rt, t += 16).event == Event::Refused);
        m.current()->blocked.clear();
        m.update(idle, none, t += 16);
        // Esc closes; the keyboard stays blocked until every key is up.
        Keys esc; esc.back = true;
        ck(m.update(idle, esc, t += 16).event == Event::Closed && !m.open && m.keysBlocked());
        ck(m.update(idle, esc, t += 16).event == Event::None && m.keysBlocked());
        m.update(idle, none, t += 16);
        ck(!m.keysBlocked() && !m.padBlocked());
        // Both sticks held 0.5 s open it; not before.
        Pad sticks; sticks.buttons = kLStick | kRStick;
        ck(m.update(sticks, none, t += 16).event == Event::None);
        ck(m.update(sticks, none, t += 400).event == Event::None && !m.open);
        ck(m.update(sticks, none, t += 120).event == Event::Opened && m.open);
        ck(m.update(sticks, none, t += 600).event == Event::None);   // still held: only once
        m.update(idle, none, t += 16);
        // Pad navigation; B closes; the pad stays blocked until released.
        Pad a; a.buttons = kDown;
        ck(m.update(a, none, t += 16).event == Event::Moved);
        m.update(idle, none, t += 16);
        Pad b; b.buttons = kB;
        ck(m.update(b, none, t += 16).event == Event::Closed && m.padBlocked());
        m.update(b, none, t += 16);
        ck(m.padBlocked());
        m.update(idle, none, t += 16);
        ck(!m.padBlocked());
        // PlayStation names follow a DualSense press.
        Pad ps; ps.buttons = kA; ps.playstation = true;
        m.update(ps, none, t += 16);
        ck(m.playstationNames);
        m.update(idle, none, t += 16);

        // Developer tab (0.1.57): last, hidden at first and skipped by LB and RB; shown, it is reached and holds every test row.
        {
            Menu d;
            d.tabs = allTabs();
            const int last = int(d.tabs.size()) - 1;
            ck(d.tabs[size_t(last)].name == "Developer" && d.tabs[size_t(last)].hidden);
            Keys pu; pu.tabLeft = true;
            uint64_t u = 1000;
            d.update(idle, ins, u += 16); d.update(idle, none, u += 16);
            ck(d.update(idle, pu, u += 16).event == Event::TabChanged && d.tab == last - 1);
            d.update(idle, none, u += 16);
            ck(d.update(idle, pd, u += 16).event == Event::TabChanged && d.tab == 0);
            d.update(idle, none, u += 16);
            d.tabs[size_t(last)].hidden = false;
            ck(d.update(idle, pu, u += 16).event == Event::TabChanged && d.tab == last);
            for (const char* id : {"snapshot_now", "snapshot_series"}) {
                int in = 0, out = 0;
                for (int i = 0; i <= last; ++i)
                    for (const auto& row : d.tabs[size_t(i)].rows)
                        if (row.id == id) ++(i == last ? in : out);
                ck(in == 1 && out == 0);
            }
            Row* sw = d.find("developer");
            ck(sw && saveText(*sw) == "0" && loadText(*sw, "1") && valueText(*sw) == "Shown");
            // the rows folded away or dropped are gone, and no id is there twice
            for (const char* id : {"vr_status", "eye_size", "upscaler", "picture_now", "snapshot", "bug_report", "rebuilt_gaps", "afw_pacing", "alt_method", "motion_fix",
                                   "light_test", "lamp_fix", "refresh_eye", "rebuilt_eyes", "after_jump", "eye_watch", "dlss_preset", "vr_performance", "vr_baseline", "edge_margin", "hud_autohide", "view", "first_person_offset"}) ck(!d.find(id));   // 1.0.0: third person only
            // 0.1.60: View and View tilt are on General, the Perspective tab is gone; the Rebuilt gaps value comes from the ini alone
            ck(d.tabs.size() == 5 && d.tabs[0].name == "General");
            for (const char* id : {"view_tilt"}) ck(std::any_of(d.tabs[0].rows.begin(), d.tabs[0].rows.end(), [&](const Row& x) { return x.id == id; }));
            {   // 1.0.0: the aiming dot keeps its saved numbers; the old first person only (1) falls back to the default
                Row* r = d.find("reticle");
                ck(r && saveText(*r) == "3" && valueText(*r) == "When aiming" && !loadText(*r, "1") && saveText(*r) == "3" && loadText(*r, "2") && valueText(*r) == "Always" && loadText(*r, "3"));
            }
            {   // 0.1.78: the lighting values are those of the clean sessions; lab requests take the old rows' values and nothing else
                LightValues v;
                ck(v.lampFix == 13 && v.lightTestBits() == 0 && v.refreshEye == -1 && v.rebuiltEyes == 0 && v.afterJump == 0 && v.eyeWatch == 0);
                ck(v.set("light_test", "2") && v.lightTestBits() == 3 && v.set("light_test", "8") && v.lightTestBits() == 8 && v.set("refresh_eye", "-1") && v.set("fixed_eye", "2") && v.rebuiltEyes == 2);
                ck(!v.set("eye_watch", "") && !v.set("after_jump", "9") && !v.set("pitch", "1") && v.eyeWatch == 0 && v.afterJump == 0 && v.set("after_jump", "8") && v.afterJump == 8);
            }
            ck(lampWarning(128, "") == LampWarn::Lowest && lampWarning(0, "Lowest") == LampWarn::Lowest && lampWarning(384, "Lowest") == LampWarn::Lowest &&
               lampWarning(128, "Low") == LampWarn::Reenter && lampWarning(0, "") == LampWarn::None && lampWarning(384, "Low") == LampWarn::None);
            ck(rebuiltGapsFrom("") == kRebuiltGaps && rebuiltGapsFrom("x") == kRebuiltGaps && rebuiltGapsFrom("1024") == 1024 && rebuiltGapsFrom("0") == 0 && rebuiltGapsFrom("9216") == kRebuiltGaps);
            for (const auto& [id, value] : standardRows()) { Row* x = d.find(id); ck(x && loadText(*x, value)); }
            std::vector<std::string> ids;
            for (const auto& tab : d.tabs) for (const auto& row : tab.rows) ids.push_back(row.id);
            std::sort(ids.begin(), ids.end());
            ck(std::adjacent_find(ids.begin(), ids.end()) == ids.end());
        }

        // 1.0.0: Rebuilt Stereo only while DLSS runs in the eyes (fork_dlss_state.hpp)
        {
            namespace ds = evr::fork::dlssState;
            ds::Watch w;
            ck(!w.frame(0) && !w.tellMenu());                                    // a world without a call yet: both eyes
            uint64_t calls = 0;
            ck(w.frame(++calls) && w.frame(++calls));                            // the first call: one eye may be left out
            for (int i = 1; i < ds::kMissed; ++i) ck(w.frame(calls));            // a few frames late are nothing
            ck(!w.frame(calls) && !w.tellMenu());
            for (int i = 0; i < ds::kTellMenu; ++i) w.frame(calls);
            ck(!w.frame(calls) && w.tellMenu());                                 // FSR 3 or none: both eyes for good, the menu says so
            w.newWorld();
            ck(!w.frame(calls) && w.tellMenu());                                 // and keeps saying it in the next world
            ck(w.frame(++calls) && !w.tellMenu());                               // DLSS again: at once
            w.newWorld();
            ck(!w.frame(calls) && !w.tellMenu() && w.frame(++calls));
        }
        // Tones: a valid WAV, none at Off.
        const auto w = toneWav(Sound::Move, 2);
        ck(w.size() > 44 && std::memcmp(w.data(), "RIFF", 4) == 0 && toneWav(Sound::Move, 0).empty());

        // Drawing: the whole picture, opaque panel alpha, not empty.
        m.open = true; m.tab = 0; m.row = 1; m.playstationNames = false;
        Painter p;
        const auto img = p.draw(m, kShotVersion, "Insert");
        ck(img.size() == size_t(kWidth) * kHeight * 4 && img[3] == kPanelAlpha);
        if (argc > 1) writeBmp(argv[1], img);
        // 2026-11-17: every row, the Developer tab's too, has a one-line tooltip (fork_menu_briefs.hpp)
        {
            auto all = allTabs();
            for (const auto& tab : all)
                for (const auto& r : tab.rows)
                    if (briefOf(r.id).empty()) throw std::runtime_error("no tooltip for row " + r.id);
            ck(true);
            // with a second argument (a folder): each tab drawn with its first row selected, menu-<k>-<tab>.bmp (the review set);
            // a third argument "release" leaves the Developer tab hidden, as players see the menu (docs/readme)
            if (argc > 2) {
                Menu shot;
                shot.tabs = all;
                shot.tabs.back().hidden = argc > 3 && std::string(argv[3]) == "release";
                shot.open = true;
                for (size_t k = 0; k < all.size(); ++k) {
                    if (shot.tabs[k].hidden) continue;
                    shot.tab = int(k);
                    shot.row = 0;
                    std::string name = all[k].name;
                    for (auto& c : name) if (!std::isalnum(static_cast<unsigned char>(c))) c = '_';
                    writeBmp((std::string(argv[2]) + "/menu-" + std::to_string(k) + "-" + name + ".bmp").c_str(), p.draw(shot, kShotVersion, "Insert"));
                }
                // a long explanation (World scale) with PlayStation buttons, and an action asking to confirm
                shot.playstationNames = true;
                shot.tab = 0;
                shot.row = 2;
                writeBmp((std::string(argv[2]) + "/check-longest-playstation.bmp").c_str(), p.draw(shot, kShotVersion, "Insert"));
                shot.playstationNames = false;
                shot.tab = 1;
                shot.row = 0;
                shot.find("stereo")->blocked = evr::fork::dlssState::kReason;
                writeBmp((std::string(argv[2]) + "/check-no-dlss.bmp").c_str(), p.draw(shot, kShotVersion, "Insert"));
                shot.find("stereo")->blocked.clear();
                shot.warnTitle = lampWarnTitle(LampWarn::Reenter);   // the Point light shadows strip, on every tab
                shot.warnText = lampWarnText(LampWarn::Reenter);
                shot.tab = shot.row = 0;
                writeBmp((std::string(argv[2]) + "/check-warning-raised.bmp").c_str(), p.draw(shot, kShotVersion, "Insert"));
                shot.warnTitle = lampWarnTitle(LampWarn::Lowest);
                shot.warnText = lampWarnText(LampWarn::Lowest);
                for (size_t k = 0; k < all.size(); ++k) {
                    shot.tab = int(k);
                    shot.row = 0;
                    writeBmp((std::string(argv[2]) + "/check-warning-" + std::to_string(k) + ".bmp").c_str(), p.draw(shot, kShotVersion, "Insert"));
                }
                shot.warnTitle.clear();
                shot.tab = 1;
                shot.row = 3;
                shot.confirmRow = "vr_standard";
                writeBmp((std::string(argv[2]) + "/check-confirm.bmp").c_str(), p.draw(shot, kShotVersion, "Insert"));
            }
        }
        std::cout << "PASS " << n << " checks\n";
        return 0;
    } catch (const std::exception& e) {
        std::cout << "FAIL " << e.what() << "\n";
        return 1;
    }
}
