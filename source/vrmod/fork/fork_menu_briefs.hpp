#pragma once
// Fork (scubasteve2365) 2026-11-17: a one-line tooltip for every mod menu row (Steve: "a one-line plain explanation of what the
// setting does, plus its cost or recommended value"). Shown first in the explanation box of the highlighted row
// (fork_menu_draw.hpp), above the longer text. Keyed by row id; fork_menu_tests checks that every row has one.
#include <string>
#include <unordered_map>

namespace evr::fork::menu {

inline const std::unordered_map<std::string, std::string>& briefs() {
    static const std::unordered_map<std::string, std::string> b{
        // General
        {"vr_status", "Shows whether VR is running, and why not if it did not start."},
        {"recenter", "Puts the view, HUD and menu in front of you again."},
        {"world_scale", "Third person only: how big you are compared with the world (higher makes it look smaller). First person is always 100%."},
        {"pitch", "On: the view stays level when the camera tilts up or down. Recommended: On (more comfortable)."},
        {"controller", "Which button pictures the menu shows. Auto is right for most pads."},
        {"auto_recenter", "Recenters the view by itself when a world starts. Recommended: On."},
        {"reset_defaults", "Puts every mod setting back to its default. Press twice."},
        {"snapshot_now", "Saves both eyes and the HUD as pictures in EnshroudedVR\\snaps, for bug reports."},
        {"bug_report", "Records the last seconds of VR for a bug report."},
        {"close", "Closes this menu."},
        // Performance
        {"resolution", "Picture size per eye. Lower is faster, higher is sharper. 100% is what the headset asks for."},
        {"sharpness", "Extra sharpening. Recommended: 0% (more makes leaves shimmer more)."},
        {"eye_size", "The picture size each eye is drawn at right now."},
        {"upscaler", "The upscaler the game uses now. DLSS runs once per eye."},
        {"vr_baseline", "Puts the game's graphics back to the mod's VR starting point. Next start."},
        {"vr_performance", "Lowers the costly game graphics for the best frame rate. Next start."},
        {"dlss_preset", "Which DLSS model each eye uses. K: a little steadier leaves, same cost. E: about 13% faster. Next start."},
        {"stereo", "Native draws both eyes every frame (best picture). Rebuilt Stereo draws one and rebuilds the other (much faster)."},
        {"light_test", "Test: which eye's lamp shadows the right eye uses in Rebuilt Stereo. Changes at once."},
        {"edge_margin", "Rebuilt Stereo: draws a little wider so the view's sides stay clean while turning. Costs a little speed. Next start."},
        // HUD
        {"hud_mode", "Where the HUD sits: fixed in the room, following your head, or hidden."},
        {"reticle", "A small aiming dot in the middle of your view, on what you look at. Default: first person only."},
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
        // momotori's mods
        {"view", "Third or first person camera."},
        {"view_tilt", "Tilts the view down, for playing lying back. 0 for sitting upright."},
        {"afw_pacing", "Rebuilt Stereo frame pacing. Recommended: Every refresh."},
        {"real_crouch", "Motion controllers: lowering your head makes you sneak."},
        {"crouch_drop", "Motion controllers: how far your head must drop to sneak."},
        {"swing_speed", "Motion controllers: how fast a swing must be to attack."},
        {"arm_swim", "Motion controllers: swim by moving your arms."},
        {"hit_stop", "Motion controllers: the weapon pauses a moment when it hits."},
        {"snap_turn", "Motion controllers: the right stick turns in steps."},
        {"snap_angle", "Motion controllers: degrees per snap turn."},
        // Experimental and lab
        {"picture", "How the HUD and menus are shown. Auto picks the best for your headset software."},
        {"picture_now", "What Auto picked for your headset."},
        {"snapshot", "Lab: saves both eyes as one picture."},
        {"snapshot_series", "Lab: saves a series of pictures."},
        {"alt_method", "Lab: which rebuild Rebuilt Stereo uses. Next start."},
        {"motion_fix", "Lab: momotori's DLSS motion fix in Rebuilt Stereo. Recommended: On."},
        {"hud_autohide", "Lab: the game reports the Auto-fade HUD needs. Recommended: On. Next start."},
    };
    return b;
}

inline std::string briefOf(const std::string& id) {
    const auto& b = briefs();
    const auto i = b.find(id);
    return i == b.end() ? std::string() : i->second;
}

}  // namespace evr::fork::menu
