# 0.1.30 on RigA (2026-11-15, start 19:20 RigA time, ended 19:24)

RTX 5090, driver 621.14, Pimax at 72 Hz, eye 3496 x 3040, world scale 2.50, at his Flame Altar. Native 19:20:45 to 19:20:58,
then Alternate eye. Steve had set SteamVR's per-app throttling for Enshrouded from Fixed (72 Hz, prediction 0) to Auto.
Files: gpu_timing.log (whole), startup_head.txt, game_speed_xr.txt, mod_menu_stereo.txt, fpsvr_History_1794770429.csv,
fpsvr_phase_summary.txt. Originals on RigB: `C:\VRLab\evidence\EnshroudedVR\2026-11-15\riga_20261115_192713_EnshroudedVR_logs_*`.

**Eye swapchain format on RigA: 43 (R8G8B8A8_SRGB)**, the runtime offers 43 50 109 106 97 64 126 124 129 130, the same as RigB.

## The phases

| Phase | XR fps | Rebuild, own timer | fpsVR GPU frame, busy |
|---|---|---|---|
| Native (13 s) | 62 | | 15.2 ms, 75 % |
| Masks cycle, guide (19:21:00 to 19:22:10) | 59 to 63 | 7.4 to 8.6 ms | 15.8 ms, 95 % |
| GUIDE (19:22:13 to 19:22:28) | 59.3 | 8.54 ms | 16.3 ms, 95 % |
| SPLAT (three 15 s stretches) | 71.6 to 72.1 | 0.37 to 0.39 ms | 9.2 to 9.5 ms, 63 to 67 % |
| GUIDE (three later 15 s stretches) | 36.9 to 37.1 (held at half of 72) | 9.35 to 9.55 ms | 10.6 to 11.0 ms, 62 to 65 % |

Masks, whole rebuild (RigB at the same spot in brackets): 0 8.63 (1.64), 16 8.42 (1.64), 32 8.23 (1.50), 48 8.20 (1.49),
12 7.52 (1.17), **60 7.36 (1.01)**.

## What it says

- **The splat runs on RigA at 0.37 to 0.39 ms and holds 72 fps.** It is even a little faster than on RigB (0.5 to 0.7).
  RigA's slowness is not the GPU's: it is how this mod's full-picture fragment passes run there. Mask 60, a nearly
  trivial full-picture pass of the old shader, still costs 7.4 ms on RigA against 1.0 on RigB.
- **The throttling change shows in the pacing, not the cost.** With Auto, the guide's stretches after the first minute sit
  at exactly 36 / 37 fps (half of 72), with the GPU only 62 % busy. No earlier run showed a lock at 36: 0.1.29 (throttling
  then Fixed 72 / 0) ran the guide at about 52 fps, 0.1.20 to 0.1.28 at 34 to 41 (not a clean half). So the old Fixed
  setting did not cause the slowdown, and Auto makes the guide look worse (36) while the splat is unaffected (72).
- **The guide's own timer is not all its own work on RigA.** In the 36 fps stretches the whole GPU frame is 10.6 ms at
  62 % busy, yet the rebuild's timer says 9.4 ms; the game's one eye alone was about 8 ms. The two overlap, so the timer
  holds waiting or other work too. Since 0.1.16 the guide / grid numbers on RigA are spans, not costs.
- **RigB with Enshrouded throttling Fixed (throttling 0, prediction 0) behaves exactly as with Auto**: masks 1.00 to 1.62
  ms, guide 1.61, splat 0.66, 100 fps (`rigb_throttle_fixed72_gpu_timing.log`). The setting does not reproduce RigA's cost.

Against 0.1.29 on RigA: the guide ran 52 to 53 fps with a 10.4 ms rebuild (Fixed throttling); now 59 to 63 unlocked in
the first minute and 37 later (Auto), with the timer at 8.5 to 9.5 ms.
