#pragma once
// Fork (scubasteve2365): the menu's two buttons that change the game's own graphics settings (reference v1.10 2a items
// 10 and 11). The game reads Saved Games\keen games\Enshrouded\local_settings.json only when it starts, so both apply at
// the next start. Every value written is logged. They change game settings only, never the menu's or the HUD's placement.
//   VR baseline: what the mod sets on a first VR start: DLSS, HDR off, V-Sync off, frame cap off (momotori's
//     autostart::applyVr plus fork frameLimitOff), the eye-mismatch effects off (none proven in this game yet: R3).
//   Best VR performance: momotori's recommended graphics table (include/evr/recommended_graphics.hpp, the same as his
//     start menu button), plus the baseline above. The card's video memory is not known here, so his "unknown machine"
//     row is used (the 11 GB and larger one).
#include "fork_game_settings.hpp"
#include "fork_menu_layer.hpp"
#include <evr/auto_start.hpp>
#include <evr/recommended_graphics.hpp>

namespace evr::fork::menu {

inline std::string LayerMenu::applyGameSettings(bool performance) {
    const auto path = evr::fork::gameSettingsPath();
    std::string text;
    {
        std::ifstream f(path, std::ios::binary);
        if (!f) return "The game's settings file is not there yet. Start the game once, then try again.";
        std::stringstream s;
        s << f.rdbuf();
        text = s.str();
    }
    std::string out = text, reason, list;
    if (performance) {
        evr::recommend::Applied applied;
        out = evr::recommend::applyGame(out, evr::recommend::recommend(evr::recommend::Machine{}), applied);
        for (const auto& c : applied.changed) list += " " + c;
    }
    evr::autostart::RenderRecord record;
    std::string vr;
    if (!evr::autostart::applyVr(out, "", nullptr, vr, record, reason, "", true)) return "Not changed: " + reason;
    evr::fork::frameLimitOff(vr, nullptr, record);
    for (const auto& c : record.changes) list += " " + c.name + " " + c.original + "->" + c.applied;
    if (vr == text) return "Already set. Nothing to change.";
    const auto temp = path + L".menu-new";
    {
        std::ofstream f(temp, std::ios::binary | std::ios::trunc);
        f.write(vr.data(), std::streamsize(vr.size()));
    }
    if (!MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) return "The game's settings file could not be written.";
    say("game settings written:" + list);
    return "Done. Applies at the next start of the game.";
}

}  // namespace evr::fork::menu

namespace evr::fork::menu {
// The layer is the only place that includes this file: the client calls the menu through appendHook.
inline const bool appendHookSet = (appendHook.store(&layerAppend), true);
}  // namespace evr::fork::menu
