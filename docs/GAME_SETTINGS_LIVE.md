# Which game graphics settings apply live in VR (RigB, 2026-11-17)

How it was tested (`source/vrmod/fork/settings_live.py`): Steve's save at his Flame Altar, his 2026-11-17 game settings, VR
Native. The game's pause menu, Settings, DISPLAY: the world behind the menu is frozen, so a setting that applies at once changes
the eye picture. Per setting, 6 right-eye frames before and after moving the setting one step (then moved back); the number is
the mean grey difference of the two pictures against the paused picture's own noise (0.39 in VR). The same in flat with the mod
fully off ([Fork] ModOff=1, the game alone; noise 1.43, a noisier measure, and it ran with Steve's 15 Nov values).
The VR scene was overcast evening: no sun shadows were visible, so for shadow and lighting settings "no change seen" does not
prove "restart needed". Evidence: `C:\VRLab\evidence\EnshroudedVR\2026-11-17\settings_vr`, `settings_flat` and the flat shots in
that folder.

Restart measurements (back to back, same spot, his 17 Nov settings): DLSS Balanced Native 36.0 / 36.3 fps, Rebuilt Stereo
57.9 / 58.8; Ultra Performance Native 51.1 / 49.0, Rebuilt Stereo 77.2 / 77.1. In the menu during VR, DLSS Balanced to Ultra
Performance changed the fps from 37.5 to 37.1 (none), also after closing the menu.

| Setting | Evening run, VR (noise 0.39) | Sunny run, VR (noise 0.49) | Flat, mod off (noise 1.43) | Result in VR |
|---|---|---|---|---|
| DLSS mode | 0.37 | - | 2.52 | Restart (verified: no fps change live, +35 % after a restart) |
| 3D Render Scale | 0.22 | - | 2.19 | Restart (no change live; changes live in flat) |
| Sharpness | 0.38 | 0.30 | 1.48 | Restart (no change live in either scene) |
| Bloom Strength | 0.42 | - | 1.31 | Restart (no change live) |
| Indirect Lighting | 0.42 | 0.29, fps 38.1 -> 37.7 | 1.30 | Restart (no change live; about 8 % fps after a restart, shimmer test 2026-11-16) |
| Shadows | 0.23 | 0.31, fps 37.7 -> 37.7 | 1.29 | No live change, even with sun shadows in view; after a restart Low vs Medium about 1 to 2 % fps (37.6 / 37.7 vs 36.4 / 36.8): cheap either way |
| SSAO | 0.26 | 0.29 | 0.79 | No live change; after a restart Off vs Medium about 1 to 2 % fps: cheap either way |
| Contact Shadows | 1.81 | 5.84 | 1.09 | Live (the character's shading changes at once) |
| Distant Objects | 0.63 | - | 1.11 | Live (the far trees change) |
| Tessellation | 0.90 | - | 1.49 | Live (the ground's surface changes) |
| Small Foliage | 0.25 | - | 6.77 | Restart in VR (changes a lot live in flat, not at all in VR) |
| Voxels | 0.25 | - | 2.00 | Restart in VR (changes live in flat, not in VR) |
| Texture Filtering | 0.41 | 0.56 | 1.18 | Not verified: no change seen live (would be subtle in any view) |
| Point Light Shadows | 0.25 | 0.27 | 1.89 | Not verified: the altar flame was in view but cast no visible shadow; flat changed |
| Reflections | 0.39 | 0.65 | 0.89 | Not verified: no water or shiny surfaces in view |
| Water | 0.40 | 0.64 | 0.79 | Not verified: no water in view |
| Fog | 0.40 | 0.70 | 1.23 | Not verified: no change seen in clear daylight |
| Models | 0.39 | 0.67 | 0.80 | Not verified: no change seen |
| Voxel Detail Models | 0.38 | 0.64 | 0.78 | Not verified: no change seen |

The sunny run (2026-11-17 15:13, `settings_vr_day`): daytime, facing the altar with its flame at the edge and dappled sun shadows
on the grass; XR fps before and after each change in the menu. Values a little above the noise (0.56 to 0.70) came with no fps
change and no visible difference in the pictures.

## Game or mod?

Small Foliage, Voxels, Render Scale and DLSS change at once in the game alone (flat, mod off) but not in VR, while Contact
Shadows, Tessellation and Distant Objects change at once in VR too. So the restart need comes, at least partly, from how the VR
mod draws: momotori's layer makes its own View per eye (`pair.created[0/1]`, hooks/view_resource_probe.cpp) when the world
loads, and settings the game keeps per View (render size and DLSS, the foliage and voxel detail) stay as they were when those
Views were made; settings the game keeps for the whole world reach every View at once.

Proposed fix (not built, needs reverse engineering): when the game applies a changed graphics setting (its settings struct, the
same one hooks/game_hud_visibility.hpp reads at the frontend +0x34088), rebuild the two eye Views, or copy the changed per-View
values from the game's own View into them. Render scale and DLSS mode also need the eye pictures and the DLSS features made
again at the new size, so those two may stay "restart". Until then: change graphics settings, then restart the game.

## Mod settings (from the mod menu's own flags, checked against the code)

Live: World scale, Decoupled pitch, Controller, Stereo, HUD tab, Mod Menu tab, View, View tilt, Rebuilt Stereo pacing, the
motion controller rows, Picture, DLSS motion fix. Next start: Resolution, Sharpening, DLSS preset, Rebuilt Stereo edge margin,
Automatic recenter, HUD auto-hide hooks, Rebuilt Stereo method.
