# 0.1.28 on RigB: reproducing RigA's slow rebuild (2026-11-15, 15:55 to 16:30 RigB time)

**Outcome: reproduced on RigB.** The slow draw follows the scene, not the GPU. Indoors in the vault and looking at open
ground, RigB's grid draw is 1.2 to 1.4 ms. With grass and trees filling the view at world scale 2.50 it is 8 to 12 ms,
and with the camera inside foliage the whole rebuild reaches 16 ms, about RigA's 17.6. World scale 1.00 more than halves
it. DLSS Quality instead of Ultra Performance changes nothing. Capping the ray walk at 12 steps (mask 16) takes the slowest
case from 16.2 to 4.4 ms. The guide triangle (GUIDE 320) is always 2.5 to 3.7 times cheaper than GRID 320 here.

## Setup

- Build 0.1.28 (the guide build), RTX 4090, driver 621.01, Vulkan 1.4.357, SteamVR null driver set to 72 Hz for the run
  (put back to 144 after).
- Mod ini: Steve's RigA EnshroudedVR.ini (fetched 2026-11-14), RenderScale 0.8324 so the eye is 3486 x 3031 (RigA 3496 x
  3040), UiAutoHide 0 for the walk. World scale 2.50 from his ini; changed live with the menu row.
- Game settings: Steve's from RigA game_settings.log (Custom, DLSS Ultra Performance, shadows Low, GI Performance,
  detail scattering Disabled, render scale 0.9 ...), applied by `source/vrmod/fork/repro.py`, put back after.
- Field of view on the null driver is 45 / 45 deg each way (RigA 48.1 / 42.1).
- Each phase is 15 s, in the 0.1.28 cycle GRID 320, GUIDE 320, GUIDE 160, GUIDE 80. Numbers are that phase's means.
- Scenes: `scenes/*.png` (Headset Window, left eye, half size). The game starts every load in the vault, so outdoors
  needs a walk-out in the same start (two walk-outs this time).

## Table

"its draw" = the grid (GRID 320) or the one triangle (GUIDE 320); hole fill = the fill pass; pixels = written by the first
picture / by the fill, as a share of the eye image.

| Case | Eye size | World scale | DLSS | Scene | Phase | its draw ms | hole fill ms | pixels first / fill | XR fps |
|---|---|---|---|---|---|---|---|---|---|
| 1 | 3486 x 3031 | 2.50 | Ultra Performance | vault, indoors (lab spot) | GRID 320 | 1.21 | 0.05 | 0.98 / 0.02 | 100.3 |
| 1 | 3486 x 3031 | 2.50 | Ultra Performance | vault, indoors | GUIDE 320 | 0.94 | 0.04 | 0.98 / 0.02 | 100.3 |
| 2a | 3486 x 3031 | 2.50 | Ultra Performance | outdoors, a pine and bushes filling the view, character behind leaves | GRID 320 | 8.42 | 0.32 | 1.35 / 0.18 | 57.7 |
| 2a | 3486 x 3031 | 2.50 | Ultra Performance | same | GUIDE 320 | 2.90 | 0.33 | 0.81 / 0.19 | 89.0 |
| 2b | 3486 x 3031 | 1.00 | Ultra Performance | same | GRID 320 | 3.91 | 0.32 | 1.06 / 0.13 | 81.5 |
| 2b | 3486 x 3031 | 1.00 | Ultra Performance | same | GUIDE 320 | 1.96 | 0.32 | 0.87 / 0.13 | 97.9 |
| 2c | 3486 x 3031 | 2.50 | Ultra Performance | outdoors, trees and bushes behind, character in full view | GRID 320 | 2.32 | 0.24 | 0.94 / 0.13 | 96.7 |
| 2c | 3486 x 3031 | 2.50 | Ultra Performance | same | GUIDE 320 | 1.51 | 0.24 | 0.87 / 0.13 | 100.3 |
| 2d | 3486 x 3031 | 2.50 | Ultra Performance | outdoors, camera inside a tree, grass below, character in view | GRID 320 | 12.11 | 0.33 | 1.49 / 0.28 | 47.3 |
| 2d | 3486 x 3031 | 2.50 | Ultra Performance | same | GUIDE 320 | 3.32 | 0.35 | 0.71 / 0.30 | 85.6 |
| 2e | 3486 x 3031 | 1.00 | Ultra Performance | same | GRID 320 | 4.71 | 0.34 | 1.14 / 0.19 | 76.1 |
| 2e | 3486 x 3031 | 1.00 | Ultra Performance | same | GUIDE 320 | 2.21 | 0.34 | 0.81 / 0.19 | 95.1 |
| 2f | 3486 x 3031 | 2.50 | Quality | same | GRID 320 | 11.72 | 0.32 | 1.47 / 0.27 | 48.5 |
| 2f | 3486 x 3031 | 2.50 | Quality | same | GUIDE 320 | 3.26 | 0.34 | 0.71 / 0.29 | 86.1 |
| 3 | 3486 x 3031 | 2.50 | Ultra Performance | outdoors, open stone terrace to the horizon | GRID 320 | 1.38 | 0.05 | 0.99 / 0.03 | 100.4 |
| 3 | 3486 x 3031 | 2.50 | Ultra Performance | same | GUIDE 320 | 0.93 | 0.05 | 0.97 / 0.03 | 100.5 |

GUIDE 160 and GUIDE 80 were within about 0.3 ms of GUIDE 320 in every case (2a: 2.64 and 2.86 against 2.90; 2b: GUIDE
160 1.94, its GUIDE 80 phase straddled the world scale change). DLSS Quality was set live in the game's Settings > Display (local_settings.json changed to Quality); the XR
frame rate did not move, so **whether the VR eyes really changed DLSS mode live is not verified**.

## Shader masks in the slowest case (EVR_FORK_REBUILD_AB=1, second start)

Phases off (EVR_FORK_REBUILD_OFFON=0, GRID 320 only), masks cycling every 12 s, two full cycles with the camera inside
foliage at world scale 2.50 (`scenes/4_ab_camera_in_foliage.png`). The log's per-variant means are cumulative since the
start, so these are the differences between the lines at 16:27:04 and 16:29:34 (`run2_ab_lines.txt`). Whole rebuild GPU
time per frame:

| Mask | What it turns off | ms |
|---|---|---|
| 0 | nothing | 16.2 |
| 16 | walk capped at 12 steps | 4.4 |
| 32 | hole walk off | 16.1 |
| 48 | 16 + 32 | 4.2 |
| 12 | history off, bilinear colour reads | 15.2 |
| 60 | 4 + 8 + 16 + 32 | 3.1 |

In this window "its draw" averaged 7.3 ms over all masks and the first picture wrote about 1.6 times the eye image. **The
ray walk's length is the cost on RigB in foliage.** On RigA 0.1.17 and 0.1.18 the same masks all stayed at 18.4 to 19.9 ms.
That spot is not known, and the masks were not run in the same scene, so it is not settled whether RigA's cost is the same
mechanism.

## Files

- `run1_phase_lines.txt`: phase lines of the first start (cases 1 to 3).
- `run2_ab_lines.txt`: per-variant, per-step and pixel lines of the second start.
- `scenes/`: one Headset Window shot per case.
- `neck_all.png`: the GUIDE 160 dark square from the 0.1.28 picture check (`C:\VRLab\evidence\EnshroudedVR\2026-11-15\guide028`).
- Originals on RigB: `C:\VRLab\evidence\EnshroudedVR\2026-11-15\repro`.
