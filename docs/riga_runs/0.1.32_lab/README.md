# 0.1.32 in the lab: pause menu panel off, Snapshot, VR bug report in the mod menu (RigB, 2026-11-16)

Steve's save at his Flame Altar, his ini and game settings.

1. **momotori's controls out of the pause menu.** hooks/pad_settings.hpp no longer draws its "controller VR" panel over the
   pause menu and reads no pad buttons there (RT view, LT view reset, R3 pitch lock, L3 bug report, D-pad tilt). They are in
   the mod menu: View and View tilt (momotori's mods tab), Recenter and Decoupled pitch (General), and now VR bug report
   (General). EVR_FORK_PAUSE_PANEL=1 brings the panel back. `pause_small.png`: the pause menu with no panel.
2. **Snapshot** (General tab, above Close): closes the menu and saves both eyes of one frame at full size, as the headset got
   them (Native or Alternate eye), in EnshroudedVR\snaps: snap-<time>.png (lossless), .jpg (quality 0.95; RigA's file watcher
   sends .jpg, not .png, so this is the one the lab fetches with `lab.py EnshroudedVR riga_snaps`) and .txt (build, the mod's
   ini, the game's local_settings.json). Taken in the mod's own copy hooks (fork/fork_eye_snap.hpp): nothing is copied or read
   back until it is pressed; the buffers are freed after each save. RigB: two snapshots, Native and Alternate eye, 3486 x 3031
   per eye, saved 1 to 2 s after the press (`snaps_small.png`, `snap-20261116-082111.txt`).
3. **VR bug report** from the mod menu starts recording at once (it waited for the game's pause menu to close before):
   RigB wrote VR_bug_report_20261116-082442.zip 30 s after the press.
