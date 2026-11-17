// Fork tests: the mod menu's model, input and drawing (fork_menu.hpp, fork_menu_draw.hpp, fork_menu_sound.hpp).
//   fork_menu_tests.exe [picture.bmp]   with a path: also writes the drawn menu (General tab, World scale selected)
#include "fork_menu.hpp"
#include "fork_menu_draw.hpp"
#include "fork_menu_sound.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace evr::fork::menu;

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
        m.tabs = enshroudedTabs();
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
        ck(m.row == 2 && m.current()->id == "world_scale");   // row 0 is the VR status (0.1.4)
        // Right changes the number by one step, saved text follows.
        Keys rt; rt.right = true;
        auto o = m.update(idle, rt, t += 16);
        ck(o.event == Event::Changed && o.rowId == "world_scale" && std::fabs(m.current()->number - 1.05) < 1e-9);
        ck(saveText(*m.current()) == "1.05" && valueText(*m.current()) == "105%");
        m.update(idle, none, t += 16);
        // A choice wraps; its saved value is the ini's.
        m.update(idle, dn, t += 16); m.update(idle, none, t += 16);
        ck(m.current()->id == "pitch" && saveText(*m.current()) == "1");
        m.update(idle, rt, t += 16); m.update(idle, none, t += 16);
        ck(saveText(*m.current()) == "0" && valueText(*m.current()) == "Off");
        // Load: values from the ini, bad text keeps the default.
        Row r = m.tabs[0].rows[2];
        ck(loadText(r, "0.5") && r.number == 0.5 && loadText(r, "9") && r.number == 4.0 && !loadText(r, "x") && r.number == 4.0);   // 0.1.7: up to 400%
        // Tabs with Page Down / Page Up, row resets.
        Keys pd; pd.tabRight = true;
        ck(m.update(idle, pd, t += 16).event == Event::TabChanged && m.tab == 1 && m.row == 0);
        m.update(idle, none, t += 16);
        // A confirm action needs two presses.
        for (int i = 0; i < 4; ++i) { m.update(idle, dn, t += 16); m.update(idle, none, t += 16); }   // 0.1.7: Eye size now row
        ck(m.current()->id == "vr_baseline");
        Keys en; en.enter = true;
        o = m.update(idle, en, t += 16);
        ck(o.event == Event::AskConfirm && m.confirmRow == "vr_baseline");
        m.update(idle, none, t += 16);
        o = m.update(idle, en, t += 16);
        ck(o.event == Event::Activated && o.rowId == "vr_baseline" && m.confirmRow.empty());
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

        // Tones: a valid WAV, none at Off.
        const auto w = toneWav(Sound::Move, 2);
        ck(w.size() > 44 && std::memcmp(w.data(), "RIFF", 4) == 0 && toneWav(Sound::Move, 0).empty());

        // Drawing: the whole picture, opaque panel alpha, not empty.
        m.open = true; m.tab = 0; m.row = 1; m.playstationNames = false;
        Painter p;
        const auto img = p.draw(m, "fork 0.9.22", "Insert");
        ck(img.size() == size_t(kWidth) * kHeight * 4 && img[3] == kPanelAlpha);
        if (argc > 1) writeBmp(argv[1], img);
        // 2026-11-17: every row, the Developer tab's too, has a one-line tooltip (fork_menu_briefs.hpp)
        {
            auto all = enshroudedTabs();
            all.push_back(developerTab());
            for (const auto& tab : all)
                for (const auto& r : tab.rows)
                    if (briefOf(r.id).empty()) throw std::runtime_error("no tooltip for row " + r.id);
            ck(true);
            // with a third argument (a folder): each tab drawn with its first row selected, menu-<k>-<tab>.bmp (Steve's review set)
            if (argc > 2) {
                Menu shot;
                shot.tabs = all;
                shot.open = true;
                for (size_t k = 0; k < all.size(); ++k) {
                    shot.tab = int(k);
                    shot.row = 0;
                    std::string name = all[k].name;
                    for (auto& c : name) if (!std::isalnum(static_cast<unsigned char>(c))) c = '_';
                    writeBmp((std::string(argv[2]) + "/menu-" + std::to_string(k) + "-" + name + ".bmp").c_str(), p.draw(shot, "fork 0.9.22", "Insert"));
                }
            }
        }
        std::cout << "PASS " << n << " checks\n";
        return 0;
    } catch (const std::exception& e) {
        std::cout << "FAIL " << e.what() << "\n";
        return 1;
    }
}
