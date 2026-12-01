#pragma once
// Fork (scubasteve2365): the in-headset mod menu, its model and its input (STANDARDS.md "Build 1 baseline" and "Mod menu standard",
// docs/MENU_DESIGN.md). Pure: no Windows, no Vulkan, no OpenXR, so it is unit tested (fork_menu_tests.cpp). Drawing is
// fork_menu_draw.hpp, sounds fork_menu_sound.hpp, the quad and the input hooks fork_menu_layer.hpp.
// Structure ported from RiftApartVR's menu (C:\VRLab\games\RiftApartVR\mod\src\main.cpp, MIT, (c) 2026 scubasteve2365):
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
        tab = (tab + d + n) % n;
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

// ---- the Enshrouded rows (docs/MENU_DESIGN.md) ----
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
        infoRow("vr_status", "VR", "Whether VR is running. If it did not start, the reason and what to do."),
        actionRow("recenter", "Recenter", "Puts the view, the HUD and this menu back in front of you, where you look now."),
        numberRow("world_scale", "World scale", "Fork", "WorldScale", 0.25, 4.0, 0.05, 0.25, 1.0, 100, "%", 0,
                  "How big you are in the world. 100% is the game's own size. Higher makes you bigger, so the character and the world look "
                  "smaller, like a table-top miniature (300%: three times smaller). Lower makes them look bigger. Third person only: first "
                  "person is always 100%, and this value comes back when you switch to third person."),
        choiceRow("pitch", "Decoupled pitch", "Pad", "PitchLock", {"Off", "On"}, {"0", "1"}, 1,
                  "On: the camera's up and down tilt does not tilt your view; the world stays level and you look up and down with your head. Off: the view follows the camera's tilt."),
        choiceRow("controller", "Controller", "Fork", "Controller", {"Auto", "Xbox", "PlayStation"}, {"Auto", "Xbox", "PlayStation"}, 0,
                  "Which button names this menu shows. Auto: the pad you last pressed (Xbox if unsure)."),
        choiceRow("auto_recenter", "Automatic recenter", "Fork", "AutoRecenter", {"Off", "On"}, {"0", "1"}, 1,
                  "On: the view recenters once by itself a few seconds after a world loads.", true),
        actionRow("reset_defaults", "Reset to defaults",
                  "Puts every setting of this menu back to its default: world scale, pitch, HUD and menu places, sounds and the rest. "
                  "The game's own graphics settings are not changed (use Load VR baseline settings for those).", true),
        actionRow("snapshot_now", "Snapshot",
                  "Closes the menu and saves both eyes, as you see them, with the settings, in EnshroudedVR\snaps (a PNG, a JPEG and a text file)."),
        actionRow("bug_report", "VR bug report",
                  "momotori's bug report: records the next 30 seconds (and keeps the 10 before) for a report. Closes the menu."),
        actionRow("close", "Close", "Closes this menu (as B or Esc do)."),
    }});
    t.push_back({"Performance", {
        numberRow("resolution", "Resolution", "Picture", "RenderScale", 0.5, 1.5, 0.05, 0.25, 1.0, 100, "%", 0,
                  "Picture size in each eye. 100% is the size your headset asks for. Lower is faster, higher is sharper.", true),
        numberRow("sharpness", "Sharpening", "Picture", "Sharpness", 0.0, 1.0, 0.05, 0.25, 0.2, 100, "%", 0,
                  "Sharpening of the picture in the headset.", true),
        infoRow("eye_size", "Eye size now", "The picture size of each eye as it runs now. The headset software (SteamVR or Virtual Desktop) "
                "sets the size it asks for; Resolution above scales it. A change in SteamVR's resolution shows here after the game restarts."),
        infoRow("upscaler", "Upscaler", "The game's upscaler as it runs now. DLSS runs once per eye."),
        actionRow("vr_baseline", "Load VR baseline settings",
                  "Sets the game's graphics back to what the mod sets on first install: V-Sync off, frame limit off, HDR off, DLSS on. Applies at the next start of the game.", true),
        actionRow("vr_performance", "Load best VR performance",
                  "Sets most of the game's graphics for the highest frame rate in VR: shadows, distance and detail lower, DLSS Quality per eye. Applies at the next start of the game.", true),
        choiceRow("dlss_preset", "DLSS preset", "Fork", "DlssPreset", {"Game default", "K (transformer)", "J (transformer)", "E (older, faster)"},
                  {"0", "11", "10", "5"}, 0,
                  "Which DLSS model each eye uses. Game default: K for Quality, L for Ultra Performance, M for Performance. K was a little "
                  "steadier on leaves than the default in the lab at no cost; E is about 13 % faster with a little more shimmer. Next start.", true),
        choiceRow("edge_margin", "Rebuilt Stereo edge margin", "Fork", "EdgeMargin", {"Off", "Small (2%)", "Medium (4%)"}, {"0", "2", "4"}, 0,
                  "Rebuilt Stereo only: while you turn, a thin strip at the side of the view has nothing fresh to rebuild from. Small and "
                  "Medium draw each eye 2 % or 4 % wider (more pixels, the same sharpness) so that strip is outside your view. "
                  "Costs a little frame rate in Native too. Next start.", true),
        choiceRow("light_test", "Light test", "Fork", "LightTest", {"Normal", "Own lamp shadows", "Own everything"}, {"0", "1", "2"}, 0,
                  "Test row for the lamp-light mismatch in Rebuilt Stereo (0.1.43). On frames that draw only the right eye, that eye "
                  "normally borrows the left eye's lamp shadow map and a few other things. Own lamp shadows: it keeps its own lamp "
                  "shadow map. Own everything: it borrows nothing (lamp shadows, fog, brightness, world detail). Native is not "
                  "affected. Changes at once."),
        choiceRow("stereo", "Stereo", "Picture", "AlternateEyes", {"Native", "Rebuilt Stereo"}, {"0", "1"}, 0,
                  "Native: both eyes drawn every frame (the default and the best picture). Rebuilt Stereo: one eye drawn each frame, "
                  "the other rebuilt from the eye just drawn and its own last picture, by depth. Faster (on the lab PC about 51 "
                  "instead of 32 frames a second, the rebuild costs about 1.7 ms), with small errors on moving things and lights. "
                  "Changes at once."),
    }});
    t.push_back({"HUD", {
        choiceRow("hud_mode", "HUD", "Fork", "HudMode", {"Fixed", "Follows head", "Hidden"}, {"Fixed", "Head", "Hidden"}, 0,
                  "Fixed: the HUD stays in place in the room. Follows head: it moves with your view. Hidden: no HUD."),
        choiceRow("reticle", "Reticle", "Fork", "Reticle", {"Off", "First person only", "Always"}, {"0", "1", "2"}, 1,
                  "A small dot where you are looking, at the distance of what is there, so it does not look doubled. First person "
                  "only (the default) shows it only in first person; Always also in third person. Hidden in menus. Changes at once."),
        choiceRow("hud_autofade", "Auto-fade HUD", "Fork", "HudAutoFade", {"Off", "On"}, {"0", "1"}, 0,
                  "On: the HUD fades out 5 s after its last change and comes back when something changes; button prompts stay. "
                  "Off: the HUD is always shown. Changes at once."),
        choiceRow("hud_element", "Adjust", "", "", {"Whole HUD", "Health and buffs", "Compass", "Quest", "Action bar"}, {"0", "1", "2", "3", "4"}, 0,
                  "Which part the three rows below move and size: the whole HUD, or one element on its own (its place is "
                  "added to the whole HUD's). Each element keeps its own values."),
        choiceRow("hud_lock", "Lock", "", "", {"Off", "On"}, {"0", "1"}, 0,
                  "On: the size and place of the part chosen in Adjust cannot be changed by accident. Off to change them again."),
        numberRow("hud_size", "Size", "Fork", "HudSize", 0.5, 2.0, 0.05, 0.25, 1.0, 100, "%", 0, "Size of the HUD."),
        numberRow("hud_x", "Horizontal", "Fork", "HudX", -1.0, 1.0, 0.02, 0.2, 0.0, 1, " m", 2, "Left and right position of the HUD."),
        numberRow("hud_y", "Vertical", "Fork", "HudY", -1.0, 1.0, 0.02, 0.2, 0.0, 1, " m", 2, "Up and down position of the HUD."),
        numberRow("hud_distance", "Distance", "Fork", "HudDistance", 0.5, 5.0, 0.1, 0.5, 1.5, 1, " m", 1, "How far away the HUD is."),
    }});
    t.push_back({"Mod Menu", {
        numberRow("menu_size", "Size", "Fork", "MenuSize", 0.5, 2.0, 0.05, 0.25, 1.0, 100, "%", 0, "Size of this menu."),
        numberRow("menu_x", "Horizontal", "Fork", "MenuX", -1.0, 1.0, 0.02, 0.2, 0.0, 1, " m", 2, "Left and right position of this menu."),
        numberRow("menu_y", "Vertical", "Fork", "MenuY", -1.0, 1.0, 0.02, 0.2, -0.15, 1, " m", 2, "Up and down position of this menu."),
        numberRow("menu_distance", "Distance", "Fork", "MenuDistance", 0.5, 4.0, 0.1, 0.5, 1.6, 1, " m", 1, "How far away this menu is."),
        choiceRow("menu_sound", "Navigation sound", "Fork", "MenuSound", {"Off", "Low", "Medium", "High"}, {"0", "1", "2", "3"}, 2,
                  "Volume of the menu's clicks."),
    }});
    // momotori's own VR settings (his start menu's VR settings panel, hooks/bug_report.hpp), same ini keys. His
    // "recommended graphics" button is left out: Load best VR performance does that job here.
    t.push_back({"momotori's mods", {
        // his pause menu's "controller VR" panel (hooks/pad_settings.hpp); Reset the view and Pitch lock are Recenter and
        // Decoupled pitch on the General tab, his VR bug report stays in his pause menu
        choiceRow("view", "View", "Mode", "Style", {"Third person", "First person"}, {"PadThird", "PadFirst"}, 0,
                  "momotori's view switch (his pause menu's RT): third person or first person, with the pad. Changes at once."),
        numberRow("view_tilt", "View tilt", "Pad", "Tilt", 0, 90, 1, 10, 0, 1, " deg", 0,
                  "momotori's view tilt (his pause menu's D-pad): turns the view down by this many degrees, for playing reclined. Changes at once."),
        choiceRow("afw_pacing", "Rebuilt Stereo pacing", "Picture", "AfwPacing", {"Every refresh", "Half rate", "Fill"}, {"0", "1", "2"}, 0,
                  "With Stereo on Rebuilt Stereo: Every refresh: a frame for every refresh the game can make. Half rate: a steady two "
                  "refreshes a frame. Fill: the mod's own frame for every refresh (only when the game started in Rebuilt Stereo). Changes at once."),
        choiceRow("real_crouch", "Real crouch", "Body", "RealCrouch", {"Off", "On"}, {"0", "1"}, 1,
                  "Motion controllers only: crouching in the room makes the character sneak."),
        numberRow("crouch_drop", "Crouch depth", "Body", "CrouchDrop", 10, 50, 1, 5, 30, 1, "%", 0,
                  "Motion controllers only: how far your head comes down to sneak, in percent of your standing height."),
        numberRow("swing_speed", "Swing speed", "Melee", "SwingSpeed", 50, 150, 5, 25, 100, 1, "%", 0,
                  "Motion controllers only: how fast a swing must be to attack. Lower: a lighter swing attacks."),
        choiceRow("arm_swim", "Arm swimming", "Body", "ArmSwim", {"Off", "On"}, {"0", "1"}, 1, "Motion controllers only: swim by moving your arms."),
        choiceRow("hit_stop", "Hit stop", "Melee", "HitStop", {"Off", "On"}, {"0", "1"}, 1,
                  "Motion controllers only: when a melee stroke hits, the shown hand and weapon pause a moment."),
        choiceRow("snap_turn", "Snap turn", "Body", "SnapTurn", {"Off", "On"}, {"0", "1"}, 0, "Motion controllers only: the right stick turns in steps."),
        numberRow("snap_angle", "Snap turn angle", "Body", "SnapTurnAngle", 10, 90, 5, 15, 30, 1, " deg", 0, "Motion controllers only: degrees a step."),
    }});
    t.push_back({"Experimental", {
        choiceRow("picture", "Picture", "Fork", "Picture", {"Auto", "Steady", "Panel"}, {"Auto", "Steady", "Panel"}, 0,
                  "How the HUD and menus are shown. Panel: as flat panels the headset software places (sharpest). Steady: drawn into "
                  "the picture of each eye (for Virtual Desktop, where panels can smear when you turn your head). Auto picks Steady "
                  "on Virtual Desktop and Panel everywhere else."),
        infoRow("picture_now", "Picture now", "What Auto picked, for which runtime and headset."),
    }});
    return t;
}

// Developer tab ([Fork] Developer=1 in EnshroudedVR.ini; hidden by default, STANDARDS.md "Mod menu standard").
inline Tab developerTab() {
    return {"Developer", {
        actionRow("snapshot", "Snapshot", "Closes the menu and saves both eyes as one picture in EnshroudedVR\\snaps about a second later."),
        actionRow("snapshot_series", "Snapshot series",
                  "Closes the menu and saves 5 pictures of both eyes, 1 s apart, from 3 s after closing, in EnshroudedVR\\snaps."),
        choiceRow("alt_method", "Rebuilt Stereo method", "Fork", "AltEyeMethod", {"Depth rebuild (2)", "Own eye first (3)"}, {"2", "3"}, 0,
                  "Which rebuild Stereo: Rebuilt Stereo uses. 2: momotori's (the default). 3: the fork's own-eye-first test. Next start.", true),
        choiceRow("motion_fix", "DLSS motion fix", "", "", {"Off", "On"}, {"0", "1"}, 1,
                  "Lab: momotori's fix of the DLSS motion vectors in Rebuilt Stereo (the object part doubled for the two-frame history). "
                  "Changes at once, not saved."),
        choiceRow("hud_autohide", "HUD auto-hide hooks", "Picture", "UiAutoHide", {"Off", "On"}, {"0", "1"}, 1,
                  "Lab: momotori's screen reports that the HUD tab's Auto-fade HUD needs. Off: no fade at all, whatever that row says. Next start.", true),
    }};
}

}  // namespace evr::fork::menu
