#pragma once
// Fork (scubasteve2365): the in-headset mod menu, its model and its input.
// Pure: no Windows, no Vulkan, no OpenXR, so it is unit tested (fork_menu_tests.cpp). Drawing is
// fork_menu_draw.hpp, sounds fork_menu_sound.hpp, the quad and the input hooks fork_menu_layer.hpp.
// Structure ported from RiftApartVR's menu (the RiftApartVR mod, main.cpp, MIT, (c) 2026 scubasteve2365):
// tabs of rows, blocked rows with a reason, one step per press then repeat (400 ms, then 120 ms), both sticks held 0.5 s.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace evr::fork::menu {

// ---- rows ----
enum class Kind { Action, Choice, Number, Info };
struct Row {
    std::string id;          // stable name, also the log name
    std::string label;
    Kind kind = Kind::Choice;
    std::string section, key;                     // where it saves in EnshroudedVR.ini ("" = not saved)
    std::vector<std::string> choices, values;     // Choice: shown text and the value written
    double min = 0, max = 1, step = 0.1, bigStep = 0.5, scale = 1;   // Number: shown = value * scale
    std::string unit;                             // Number: "%", " m", ...
    int decimals = 0;
    std::string tip;                              // the explanation area
    bool nextLaunch = false;                      // the change applies at the next launch (said in the explanation)
    bool confirm = false;                         // Action: needs a second press
    // Live value
    int choice = 0;
    double number = 0;
    std::string info;                             // Info: the text shown on the right
    std::string blocked;                          // not empty: greyed out, the reason
};
struct Tab {
    std::string name;
    std::vector<Row> rows;
    bool hidden = false;                          // not shown and skipped by LB/RB; its rows still load, save and apply
};

inline std::string numberText(const Row& r) {
    char b[64];
    std::snprintf(b, sizeof b, "%.*f%s", r.decimals, r.number * r.scale, r.unit.c_str());
    return b;
}
inline std::string valueText(const Row& r) {
    switch (r.kind) {
    case Kind::Choice: return r.choices.empty() ? "" : r.choices[size_t(std::clamp(r.choice, 0, int(r.choices.size()) - 1))];
    case Kind::Number: return numberText(r);
    case Kind::Info: return r.info;
    default: return "";
    }
}
// The value as written to the ini.
inline std::string saveText(const Row& r) {
    if (r.kind == Kind::Choice) return r.values.empty() ? std::to_string(r.choice) : r.values[size_t(std::clamp(r.choice, 0, int(r.values.size()) - 1))];
    char b[64];
    std::snprintf(b, sizeof b, "%.*f", std::max(r.decimals + 2, 2), r.number);
    std::string s = b;
    while (s.size() > 1 && s.back() == '0' && s[s.size() - 2] != '.') s.pop_back();
    return s;
}
// Sets the row from an ini text value; false when the text is not a valid value (the row keeps its default).
inline bool loadText(Row& r, const std::string& text) {
    if (text.empty()) return false;
    if (r.kind == Kind::Choice) {
        for (size_t i = 0; i < r.values.size(); ++i)
            if (r.values[i] == text) { r.choice = int(i); return true; }
        return false;
    }
    if (r.kind == Kind::Number) {
        char* end = nullptr;
        const double v = std::strtod(text.c_str(), &end);
        if (end == text.c_str() || !std::isfinite(v)) return false;
        r.number = std::clamp(v, r.min, r.max);
        return true;
    }
    return false;
}

// ---- input ----
// One tick's state of the pad (XInput layout; a DualSense is mapped onto it) and of the keyboard.
struct Pad {
    uint16_t buttons = 0;    // XINPUT_GAMEPAD_* bits
    uint8_t lt = 0, rt = 0;
    int16_t lx = 0, ly = 0;
    bool playstation = false;
};
struct Keys {
    bool menu = false, up = false, down = false, left = false, right = false, enter = false, back = false, tabLeft = false, tabRight = false;
    bool any() const { return menu || up || down || left || right || enter || back || tabLeft || tabRight; }
};
constexpr uint16_t kUp = 0x0001, kDown = 0x0002, kLeft = 0x0004, kRight = 0x0008, kStart = 0x0010, kBackBtn = 0x0020,
                   kLStick = 0x0040, kRStick = 0x0080, kLB = 0x0100, kRB = 0x0200, kA = 0x1000, kB = 0x2000, kX = 0x4000, kY = 0x8000;

enum class Sound { None, Move, Change, Tab, Open, Close, Refuse, Confirm };
enum class Event { None, Opened, Closed, Moved, Changed, TabChanged, Activated, AskConfirm, Refused };
struct Outcome {
    Event event = Event::None;
    Sound sound = Sound::None;
    std::string rowId;      // the row an Activated / Changed / AskConfirm / Refused is about
    std::string opener;     // "pad" or "keyboard" for Opened / Closed
};

class Menu {
public:
    std::vector<Tab> tabs;
    int tab = 0, row = 0;
    bool open = false;
    bool playstationNames = false;   // last input came from a DualSense (or the Controller row says PlayStation)
    std::string confirmRow;          // a confirm Action waiting for its second press
    std::string warnTitle, warnText; // not empty: a warning strip under the tabs, on every tab
    std::string note;                // a short message shown in the explanation area (e.g. "Done. 9 settings written")

    // The game must not see input: open, or closed but some button or key still down since closing.
    bool blocking() const { return open || swallowPad_ || swallowKeys_; }
    bool padBlocked() const { return open || swallowPad_; }
    bool keysBlocked() const { return open || swallowKeys_; }

    Row* current() {
        if (tabs.empty()) return nullptr;
        auto& rows = tabs[size_t(tab)].rows;
        return rows.empty() ? nullptr : &rows[size_t(std::clamp(row, 0, int(rows.size()) - 1))];
    }
    Row* find(const std::string& id) {
        for (auto& t : tabs)
            for (auto& r : t.rows)
                if (r.id == id) return &r;
        return nullptr;
    }

    // One tick. now in ms.
    Outcome update(const Pad& pad, const Keys& keys, uint64_t now) {
        Outcome out;
        const bool padIdle = pad.buttons == 0 && pad.lt < 30 && pad.rt < 30 && std::abs(int(pad.lx)) < 8000 && std::abs(int(pad.ly)) < 8000;
        if (swallowPad_ && !open && padIdle) swallowPad_ = false;
        if (swallowKeys_ && !open && !keys.any()) swallowKeys_ = false;
        if (pad.buttons) playstationNames = forceXbox ? false : (pad.playstation || forcePlaystation);
        // The menu key: on the press only.
        if (keys.menu && !keyWas_) {
            keyWas_ = true;
            return toggle("keyboard");
        }
        keyWas_ = keys.menu;
        // Both sticks clicked and held 0.5 s.
        const bool held = (pad.buttons & (kLStick | kRStick)) == (kLStick | kRStick);
        if (!held) {
            holdSince_ = 0;
            holdFired_ = false;
        } else if (!holdSince_) {
            holdSince_ = now ? now : 1;
        } else if (!holdFired_ && now - holdSince_ >= 500) {
            holdFired_ = true;
            return toggle("pad");
        }
        if (!open) return out;
        enum { iUp, iDown, iLeft, iRight, iA, iB, iTabL, iTabR, iCount };
        const bool down[iCount] = {
            (pad.buttons & kUp) || pad.ly > 16000 || keys.up,
            (pad.buttons & kDown) || pad.ly < -16000 || keys.down,
            (pad.buttons & kLeft) || pad.lx < -16000 || keys.left,
            (pad.buttons & kRight) || pad.lx > 16000 || keys.right,
            (pad.buttons & kA) || keys.enter,
            (pad.buttons & kB) || keys.back,
            (pad.buttons & kLB) || pad.lt > 120 || keys.tabLeft,
            (pad.buttons & kRB) || pad.rt > 120 || keys.tabRight,
        };
        for (int i = 0; i < iCount; ++i) {
            bool press = false;
            if (down[i] && !was_[i]) {
                press = true;
                next_[i] = now + 400;
            } else if (down[i] && i <= iRight && now >= next_[i]) {
                press = true;
                next_[i] = now + 120;
            }
            was_[i] = down[i];
            if (!press) continue;
            switch (i) {
            case iUp: return moveRow(-1);
            case iDown: return moveRow(1);
            case iLeft: return change(-1, pad.buttons & kX);
            case iRight: return change(1, pad.buttons & kX);
            case iA: return activate();
            case iB: return toggle(keys.back ? "keyboard" : "pad");
            case iTabL: return moveTab(-1);
            case iTabR: return moveTab(1);
            }
        }
        return out;
    }

    bool forcePlaystation = false, forceXbox = false;   // the Controller row: PlayStation, Xbox (both false: Auto)

    // Closes the menu as B would (the Close row).
    Outcome closeNow(const char* by) { return open ? toggle(by) : Outcome{}; }

private:
    Outcome toggle(const char* by) {
        Outcome out;
        open = !open;
        confirmRow.clear();
        note.clear();
        for (auto& w : was_) w = true;   // the key or buttons that opened it count as held: no instant action
        if (!open) {
            swallowPad_ = true;
            swallowKeys_ = true;
        }
        out.event = open ? Event::Opened : Event::Closed;
        out.sound = open ? Sound::Open : Sound::Close;
        out.opener = by;
        return out;
    }
    Outcome moveRow(int d) {
        Outcome out;
        if (tabs.empty() || tabs[size_t(tab)].rows.empty()) return out;
        const int n = int(tabs[size_t(tab)].rows.size());
        row = (row + d + n) % n;
        confirmRow.clear();
        note.clear();
        out.event = Event::Moved;
        out.sound = Sound::Move;
        return out;
    }
    Outcome moveTab(int d) {
        Outcome out;
        if (tabs.empty()) return out;
        const int n = int(tabs.size());
        for (int i = 0; i < n; ++i) {   // to the next tab that is shown
            tab = (tab + d + n) % n;
            if (!tabs[size_t(tab)].hidden) break;
        }
        row = 0;
        confirmRow.clear();
        note.clear();
        out.event = Event::TabChanged;
        out.sound = Sound::Tab;
        return out;
    }
    Outcome refuse(Row& r) {
        Outcome out;
        out.event = Event::Refused;
        out.sound = Sound::Refuse;
        out.rowId = r.id;
        return out;
    }
    Outcome change(int d, bool big) {
        Outcome out;
        Row* r = current();
        if (!r || r->kind == Kind::Info || r->kind == Kind::Action) return out;
        if (!r->blocked.empty()) return refuse(*r);
        note.clear();
        if (r->kind == Kind::Choice) {
            const int n = int(r->choices.size());
            if (n < 2) return refuse(*r);
            r->choice = (r->choice + d + n) % n;
        } else {
            const double step = big ? r->bigStep : r->step;
            const double v = std::clamp(std::round((r->number + d * step) / r->step) * r->step, r->min, r->max);
            if (std::fabs(v - r->number) < 1e-9) return refuse(*r);
            r->number = v;
        }
        out.event = Event::Changed;
        out.sound = Sound::Change;
        out.rowId = r->id;
        return out;
    }
    Outcome activate() {
        Outcome out;
        Row* r = current();
        if (!r) return out;
        if (r->kind == Kind::Choice || r->kind == Kind::Number) return change(1, false);
        if (r->kind != Kind::Action) return out;
        if (!r->blocked.empty()) return refuse(*r);
        if (r->confirm && confirmRow != r->id) {
            confirmRow = r->id;
            out.event = Event::AskConfirm;
            out.sound = Sound::Confirm;
            out.rowId = r->id;
            return out;
        }
        confirmRow.clear();
        out.event = Event::Activated;
        out.sound = Sound::Change;
        out.rowId = r->id;
        return out;
    }

    bool keyWas_ = false, holdFired_ = false, swallowPad_ = false, swallowKeys_ = false;
    uint64_t holdSince_ = 0;
    bool was_[8] = {};
    uint64_t next_[8] = {};
};

// ---- the Enshrouded rows ----
inline Row choiceRow(const char* id, const char* label, const char* section, const char* key, std::vector<std::string> choices,
                     std::vector<std::string> values, int def, const char* tip, bool nextLaunch = false) {
    Row r;
    r.id = id; r.label = label; r.kind = Kind::Choice; r.section = section; r.key = key;
    r.choices = std::move(choices); r.values = std::move(values); r.choice = def; r.tip = tip; r.nextLaunch = nextLaunch;
    return r;
}
inline Row numberRow(const char* id, const char* label, const char* section, const char* key, double min, double max, double step,
                     double big, double def, double scale, const char* unit, int decimals, const char* tip, bool nextLaunch = false) {
    Row r;
    r.id = id; r.label = label; r.kind = Kind::Number; r.section = section; r.key = key;
    r.min = min; r.max = max; r.step = step; r.bigStep = big; r.number = def; r.scale = scale; r.unit = unit; r.decimals = decimals;
    r.tip = tip; r.nextLaunch = nextLaunch;
    return r;
}
inline Row actionRow(const char* id, const char* label, const char* tip, bool confirm = false) {
    Row r;
    r.id = id; r.label = label; r.kind = Kind::Action; r.tip = tip; r.confirm = confirm;
    return r;
}
inline Row infoRow(const char* id, const char* label, const char* tip) {
    Row r;
    r.id = id; r.label = label; r.kind = Kind::Info; r.tip = tip;
    return r;
}

inline std::vector<Tab> enshroudedTabs() {
    std::vector<Tab> t;
    t.push_back({"General", {
        actionRow("recenter", "Recenter", "Puts the view, the HUD and this menu back in front of you, where you look now."),
        choiceRow("auto_recenter", "Automatic recenter", "Fork", "AutoRecenter", {"Off", "On"}, {"0", "1"}, 1,
                  "On: the view recenters once by itself a few seconds after a world loads.", true),
        numberRow("world_scale", "World scale", "Fork", "WorldScale", 0.25, 4.0, 0.05, 0.25, 1.0, 100, "%", 0,
                  "How big you are in the world. 100% is the game's own size. Higher makes you bigger, so the character and the world look "
                  "smaller, like a table-top miniature (300%: three times smaller). Lower makes them look bigger."),
        choiceRow("pitch", "Decoupled pitch", "Pad", "PitchLock", {"Off", "On"}, {"0", "1"}, 0,
                  "Off (the default): your view tilts with the camera when you move the right stick up or down. On: the world stays level and "
                  "you look up and down with your head only. Try On if the camera's tilt makes you uncomfortable."),
        numberRow("view_tilt", "View tilt", "Pad", "Tilt", 0, 90, 1, 10, 0, 1, " deg", 0,
                  "Turns the view down by this many degrees, for playing reclined. 0 for sitting upright. Changes at once."),
        actionRow("reset_defaults", "Reset to defaults",
                  "Puts every setting of this menu back to its default: world scale, pitch, HUD and menu places, sounds and the rest. "
                  "The game's own graphics settings are not changed (use Load standard VR settings for those).", true),
        actionRow("close", "Close", "Closes this menu (as B or Esc do)."),
    }});
    t.push_back({"Performance", {
        choiceRow("stereo", "Render Mode", "Picture", "AlternateEyes", {"Native", "Rebuilt Stereo"}, {"0", "1"}, 0,
                  "Native: both eyes drawn every frame (the default and the best picture). Rebuilt Stereo: one eye drawn each frame, "
                  "the other rebuilt from the eye just drawn and its own last picture, by depth. Much faster, "
                  "with small errors on moving things and lights. "
                  "Changes at once."),
        numberRow("resolution", "Resolution", "Picture", "RenderScale", 0.5, 1.5, 0.05, 0.25, 1.0, 100, "%", 0,
                  "Go above 100% only with frame rate to spare.", true),
        numberRow("sharpness", "Sharpening", "Picture", "Sharpness", 0.0, 1.0, 0.05, 0.25, 0.2, 100, "%", 0,
                  "Sharpening of the picture in the headset.", true),
        actionRow("vr_standard", "Load standard VR settings",
                  "Loads the settings this mod is tuned with. Mod: Render Mode Rebuilt Stereo, Resolution 100%, Sharpening 100%. Game: DLSS Ultra Performance and low "
                  "graphics settings. Render Mode changes at once, the rest at the next start of the game. Camera, world scale, HUD and menu settings stay yours.", true),
    }});
    t.push_back({"HUD", {
        choiceRow("hud_mode", "HUD mode", "Fork", "HudMode", {"Fixed", "Follows head", "Hidden"}, {"Fixed", "Head", "Hidden"}, 0,
                  "Fixed: the HUD stays in place in the room. Follows head: it moves with your view. Hidden: no HUD."),
        choiceRow("reticle", "Aiming dot", "Fork", "Reticle", {"Off", "When aiming", "Always"}, {"0", "3", "2"}, 1,
                  "A small dot on what you aim at, at its distance, so it does not look doubled. It sits where the camera aims, which is "
                  "where arrows and spells go. When aiming (the default): while the game shows its aiming dot (bow, staff, wand). "
                  "Always: all the time. Hidden in menus. Changes at once."),
        choiceRow("hud_autofade", "Auto-fade HUD", "Fork", "HudAutoFade", {"Off", "On"}, {"0", "1"}, 0,
                  "On: the HUD fades out 5 s after its last change and comes back when something changes; button prompts stay. "
                  "Off: the HUD is always shown. Changes at once."),
        choiceRow("hud_element", "Part to adjust", "", "", {"Whole HUD", "Health and buffs", "Compass", "Quest", "Action bar"}, {"0", "1", "2", "3", "4"}, 0,
                  "Which part the three rows below move and size: the whole HUD, or one element on its own (its place is "
                  "added to the whole HUD's). Each element keeps its own values."),
        choiceRow("hud_lock", "Lock this part", "", "", {"Off", "On"}, {"0", "1"}, 0,
                  "On: the size and place of the part chosen in Part to adjust cannot be changed by accident. Off to change them again."),
        numberRow("hud_size", "Size", "Fork", "HudSize", 0.5, 2.0, 0.05, 0.25, 1.0, 100, "%", 0, "Size of the HUD."),
        numberRow("hud_x", "Horizontal", "Fork", "HudX", -1.0, 1.0, 0.02, 0.2, 0.0, 1, " m", 2, "Left and right position of the HUD."),
        numberRow("hud_y", "Vertical", "Fork", "HudY", -1.0, 1.0, 0.02, 0.2, 0.0, 1, " m", 2, "Up and down position of the HUD."),
        numberRow("hud_distance", "Distance", "Fork", "HudDistance", 0.5, 5.0, 0.1, 0.5, 1.5, 1, " m", 1, "How far away the HUD is."),
        choiceRow("picture", "HUD picture", "Fork", "Picture", {"Auto", "Steady", "Panel"}, {"Auto", "Steady", "Panel"}, 0,
                  "How the HUD and menus are shown. Panel: as flat panels the headset software places (sharpest). Steady: drawn into "
                  "the picture of each eye (for Virtual Desktop, where panels can smear when you turn your head). Auto picks Steady "
                  "on Virtual Desktop and Panel everywhere else."),
    }});
    t.push_back({"Mod Menu", {
        numberRow("menu_size", "Size", "Fork", "MenuSize", 0.5, 2.0, 0.05, 0.25, 1.0, 100, "%", 0, "Size of this menu."),
        numberRow("menu_x", "Horizontal", "Fork", "MenuX", -1.0, 1.0, 0.02, 0.2, 0.0, 1, " m", 2, "Left and right position of this menu."),
        numberRow("menu_y", "Vertical", "Fork", "MenuY", -1.0, 1.0, 0.02, 0.2, -0.15, 1, " m", 2, "Up and down position of this menu."),
        numberRow("menu_distance", "Distance", "Fork", "MenuDistance", 0.5, 4.0, 0.1, 0.5, 1.6, 1, " m", 1, "How far away this menu is."),
        choiceRow("menu_sound", "Navigation sound", "Fork", "MenuSound", {"Off", "Low", "Medium", "High"}, {"0", "1", "2", "3"}, 2,
                  "Volume of the menu's clicks."),
        choiceRow("controller", "Controller Button Prompts", "Fork", "Controller", {"Auto", "Xbox", "PlayStation"}, {"Auto", "Xbox", "PlayStation"}, 0,
                  "Which button names this menu shows. Auto: the pad you last pressed (Xbox if unsure)."),
        choiceRow("developer", "Developer tab", "Fork", "Developer", {"Hidden", "Shown"}, {"0", "1"}, 0,
                  "Shown: adds a last tab with test switches used to find faults. Hiding it again does not undo what was set there; "
                  "Reset to defaults (General) does."),
    }});
    return t;
}

// What "Load standard VR settings" sets in this menu (headset feedback 2026-12-29: the picture settings of his 0.1.77 sessions, nothing that is
// personal taste). Its game settings: fork_vr_display.hpp standardGameSettings.
inline std::vector<std::pair<std::string, std::string>> standardRows() { return {{"stereo", "1"}, {"resolution", "1"}, {"sharpness", "1"}}; }

// Developer tab: test switches (headset feedback 2026-12-25: every test row lives here; the lighting ones are fixed since 0.1.78, LightValues). Always the last tab and always loaded, so its saved
// values apply; shown only with Mod Menu > Developer tab ([Fork] Developer=1).
inline Tab developerTab() {
    return {"Developer", {
        actionRow("snapshot_now", "Snapshot",
                  "Closes the menu and saves both eyes, as you see them, with the settings, in EnshroudedVR\\snaps (a PNG, a JPEG and a text file)."),
        actionRow("snapshot_series", "Snapshot series",
                  "Closes the menu and saves 5 pictures of both eyes, 1 s apart, from 3 s after closing, in EnshroudedVR\\snaps."),
    }};
}

// The lighting switches of Rebuilt Stereo. No menu rows since 0.1.78 (headset feedback 2026-12-29, after two clean sessions on 0.1.77): the values
// of those sessions are fixed here and what an ini still holds for them is not read. Lab requests with the old row ids change them for
// one start. Only the eye watch keeps its ini key ([Fork] EyeWatch: 0 off, 1 Snapshot, 2 Snapshot and both eyes for a moment).
struct LightValues {
    int lampFix = 13;      // no effect while both eyes share one lamp state (one_bounce, the 0.1.77 fix)
    int lightTest = 0;     // 0, 1, 2, 4, 8
    int refreshEye = -1;   // the desktop frame comes with whichever eye is next
    int rebuiltEyes = 0;   // the two eyes drawn in turn
    int afterJump = 0;     // no frames of both eyes after a teleport
    int eyeWatch = 0;
    // Sets one value by its old row id; false for another id or a value the row did not have.
    bool set(const std::string& id, const std::string& text) {
        const auto put = [&](int& to, std::initializer_list<int> allowed) {
            for (const int v : allowed)
                if (text == std::to_string(v)) { to = v; return true; }
            return false;
        };
        if (id == "lamp_fix") return put(lampFix, {29, 13, 16, 0, 33});
        if (id == "light_test") return put(lightTest, {0, 1, 2, 4, 8});
        if (id == "refresh_eye") return put(refreshEye, {-1, 0, 1, 3, 2});
        if (id == "rebuilt_eyes" || id == "fixed_eye") return put(rebuiltEyes, {0, 1, 2});
        if (id == "after_jump") return put(afterJump, {0, 8, 30});
        if (id == "eye_watch") return put(eyeWatch, {0, 1, 2});
        return false;
    }
    int lightTestBits() const { return lightTest == 2 ? 3 : lightTest; }   // "Own everything" is bits 1 and 2
};

// How Rebuilt Stereo fills the thin band beside a near thing that neither eye's picture saw. No menu row since 0.1.60 (the player
// 2026-12-27); [Fork] RebuiltGaps written by hand still works: 0 the eye's last picture unmoved, 1024 the nearest background
// stretched over it, 5120 the same with sharp sky. Anything else: the default (9216, the magenta test, is lab request only).
constexpr int kRebuiltGaps = 0;   // also what the player plays with (his ini of 2026-12-27)
inline int rebuiltGapsFrom(const std::string& ini) {
    for (const int v : {0, 1024, 5120})
        if (ini == std::to_string(v)) return v;
    return kRebuiltGaps;
}

// The game's Point light shadows on its lowest step gives 128 shadow tiles (16 x 8) for all small lights, the next step 384. On the
// lowest, lamp light was seen to differ between the eyes in Rebuilt Stereo; a step up seemed to clear it (not proven), so the texts
// promise nothing. tiles: what the game draws with now, 0 not known yet; file: the value in the game's settings file, "" not known.
constexpr int kLowestLampTiles = 128;
// The eyes take a changed value when the world is entered again, so a raised setting has its own text until then.
enum class LampWarn { None, Lowest, Reenter };
inline LampWarn lampWarning(int tiles, const std::string& file) {
    if (file == "Lowest") return LampWarn::Lowest;
    if (tiles <= 0 || tiles > kLowestLampTiles) return LampWarn::None;
    return file.empty() ? LampWarn::Lowest : LampWarn::Reenter;
}
inline const char* lampWarnTitle(LampWarn w) {
    return w == LampWarn::Lowest ? "Point Light Shadows (Settings, Display) is on Ultra Performance" : w == LampWarn::Reenter ? "Point Light Shadows is raised, but not in use yet" : "";
}
inline const char* lampWarnText(LampWarn w) {
    return w == LampWarn::Lowest    ? "Lamp light can differ between your eyes. Set it to Performance, then enter the world again."
           : w == LampWarn::Reenter ? "Leave to the main menu and enter the world again to use it."
                                    : "";
}

// Every tab of the menu, the Developer tab last and hidden.
inline std::vector<Tab> allTabs() {
    auto t = enshroudedTabs();
    t.push_back(developerTab());
    t.back().hidden = true;
    return t;
}

}  // namespace evr::fork::menu
