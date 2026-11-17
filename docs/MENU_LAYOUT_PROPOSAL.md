# Mod menu layout proposal (for Steve's approval, nothing moved yet)

2026-11-17. The menu as it is in 0.1.40 and a proposed clean layout, following the VRLab mod menu standard
(`C:\VRLab\reference\standards\STANDARDS.md` "Mod menu standard": tabs by category, plain labels, developer options hidden,
rows that do nothing removed). Pictures of every tab as it is now: `docs/menu/` (drawn by `fork_menu_tests.exe`, the same
drawing code the headset uses).

## Now (0.1.40)

| Tab | Rows |
|---|---|
| General | VR (status), Recenter, World scale, Decoupled pitch, Controller, Automatic recenter, Reset to defaults, Snapshot, VR bug report, Close |
| Performance | Resolution, Sharpening, Eye size now, Upscaler, Load VR baseline settings, Load best VR performance, DLSS preset, Rebuilt Stereo edge margin, Stereo |
| HUD | HUD, Auto-fade HUD, Adjust, Lock, Size, Horizontal, Vertical, Distance |
| Mod Menu | Size, Horizontal, Vertical, Distance, Navigation sound |
| momotori's mods | View, View tilt, Rebuilt Stereo pacing, Real crouch, Crouch depth, Swing speed, Arm swimming, Hit stop, Snap turn, Snap turn angle |
| Experimental | Picture, Picture now |
| Developer (hidden) | Snapshot, Snapshot series, Rebuilt Stereo method, DLSS motion fix, HUD auto-hide hooks |

Problems: the gamepad player's camera rows (View, View tilt) sit in a tab named after momotori; seven of its ten rows only
work with motion controllers, which Steve does not use; Stereo, the most important performance choice, is the last row of
Performance; Picture is a standard row, not an experiment; two Snapshot rows.

## Proposed

| Tab | Rows, in order | Notes |
|---|---|---|
| General | VR (status), Recenter, Automatic recenter, World scale, View (third / first person), Decoupled pitch, View tilt, Controller, Snapshot, VR bug report, Reset to defaults, Close | Everything about you and the camera in one place. View and View tilt move here from "momotori's mods". |
| Performance | Stereo, Rebuilt Stereo edge margin, Resolution, DLSS preset, Sharpening, Load best VR performance, Load VR baseline settings, Eye size now, Upscaler | Biggest levers first. Edge margin greyed out with the reason while Stereo is Native. Readouts at the bottom. |
| HUD | HUD, Auto-fade HUD, Picture, Picture now, Adjust, Lock, Size, Horizontal, Vertical, Distance | Picture (how panels are shown) is about the HUD and menus: moves here from Experimental. |
| Mod Menu | Size, Horizontal, Vertical, Distance, Navigation sound | Unchanged. |
| Motion controls | Real crouch, Crouch depth, Swing speed, Arm swimming, Hit stop, Snap turn, Snap turn angle | Renamed from "momotori's mods". Shown only when the game runs with motion controllers ([Mode] Style=Motion); gamepad players never see it. |
| Developer (hidden) | Snapshot series, Rebuilt Stereo method, Rebuilt Stereo pacing, DLSS motion fix, HUD auto-hide hooks | Pacing moves here (Every refresh is the only setting players need). |
| Experimental | (empty: tab hidden until there is something to try) | |

Removed: the Developer tab's "Snapshot" (the same as General's Snapshot, older and without the HUD picture).

Every row keeps its id, ini key and tooltip, so nothing a player has saved changes. Once Steve approves, the order and the
tab names are frozen (the standard's freeze rule).

## Questions for Steve

1. OK to move View and View tilt into General and hide the motion controller rows for gamepad play?
2. Picture into the HUD tab, or keep an Experimental tab?
3. Sharpening default: the lab measured 0 % as best for the shimmer (RE_NOTES.md "Shimmer mitigations in VR"); change the
   default from 20 % to 0 %?
