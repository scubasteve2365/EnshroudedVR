#pragma once
// Fork (scubasteve2365) 2026-11-17: a one-line tooltip for every mod menu row (headset feedback: "a one-line plain explanation of what the
// setting does, plus its cost or recommended value"). Shown first in the explanation box of the highlighted row
// (fork_menu_draw.hpp), above the longer text. Keyed by row id; fork_menu_tests checks that every row has one.
#include <string>
#include <unordered_map>

namespace evr::fork::menu {

inline const std::unordered_map<std::string, std::string>& briefs() {
    static const std::unordered_map<std::string, std::string> b{
        // General
        {"recenter", "Puts the view, HUD and menu in front of you again."},
        {"world_scale", "How big you are compared with the world (higher makes it look smaller)."},
        {"pitch", "Off: your view tilts with the camera. On: the world stays level. Try On if the tilt is uncomfortable."},
        {"controller", "Which buttons the menu shows: Xbox or PlayStation. Auto is right for most pads."},
        {"auto_recenter", "Recenters the view by itself when a world starts. Recommended: On."},
        {"reset_defaults", "Puts every mod setting back to its default. Press twice."},
        {"snapshot_now", "Saves both eyes and the HUD as pictures in EnshroudedVR\\snaps, for bug reports."},
        {"close", "Closes this menu."},
        // Performance
        {"resolution", "Picture size per eye. Lower is faster, higher is sharper. 100% is what the headset asks for."},
        {"sharpness", "Extra sharpening. Higher is crisper, but leaves shimmer a little more."},
        {"vr_standard", "Loads the picture and graphics settings this mod is tuned with. Press twice."},
        {"stereo", "Native draws both eyes every frame (best picture). Rebuilt Stereo draws one and rebuilds the other (much faster)."},
        // HUD
        {"hud_mode", "Where the HUD sits: fixed in the room, following your head, or hidden."},
        {"reticle", "An aiming dot on what you aim at, where arrows and spells go. Default: when aiming."},
        {"hud_autofade", "On: the HUD fades when nothing changes for 5 s. Off: always shown. Recommended: your taste."},
        {"hud_element", "Picks which part of the HUD the rows below move and size."},
        {"hud_lock", "On: the chosen part cannot be moved by accident."},
        {"hud_size", "Size of the chosen HUD part."},
        {"hud_x", "Moves the chosen HUD part left or right."},
        {"hud_y", "Moves the chosen HUD part up or down."},
        {"hud_distance", "How far away the HUD is. Around 1.5 m is easy to read."},
        // Mod Menu
        {"menu_size", "Size of this menu."},
        {"menu_x", "Moves this menu left or right."},
        {"menu_y", "Moves this menu up or down."},
        {"menu_distance", "How far away this menu is."},
        {"menu_sound", "Volume of the menu's clicks."},
        {"developer", "Shows a tab with test switches. Hidden is right for normal play."},
        // View (on General since 0.1.60)
        {"view_tilt", "Tilts the view down, for playing lying back. 0 for sitting upright."},
        // HUD picture, and the Developer tab
        {"picture", "How the HUD and menus are shown. Auto picks the best for your headset software."},
        {"snapshot_series", "Lab: saves a series of pictures."},
    };
    return b;
}

inline std::string briefOf(const std::string& id) {
    const auto& b = briefs();
    const auto i = b.find(id);
    return i == b.end() ? std::string() : i->second;
}

}  // namespace evr::fork::menu
