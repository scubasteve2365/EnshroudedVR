# 0.1.28 on RigA (2026-11-15, Alternate eye from 15:45:20 RigA time)

`GPU: NVIDIA GeForce RTX 5090, driver 621.14 (raw 2604892160), Vulkan 1.4.357` (RigB: RTX 4090, driver 621.01, Vulkan 1.4.357).
Pimax, SteamVR, 72 Hz, eye image 3496 x 3040. Files: `gpu_timing.log` (whole file as fetched), `startup_head.txt`,
`game_speed_xr.txt`, `fpsvr_History_1794757493.csv`, `fpsvr_phase_summary.txt`. Originals on RigB:
`C:\VRLab\evidence\EnshroudedVR\2026-11-15\riga_20261115_154854_EnshroudedVR_logs_*`.

In GUIDE phases "pass start and clear" is the grid into the quarter-size guide, "its draw" the one triangle over the picture.

| Phase (ends) | XR fps | guide grid ms | its draw ms | hole fill ms | pixels first / fill | fpsVR GPU ms | fpsVR GPU busy |
|---|---|---|---|---|---|---|---|
| GUIDE 320 (15:45:34) | 51.6 | 0.05 | 10.48 | 0.36 | 0.93 / 0.07 | 18.3 | 96 % |
| GUIDE 160 (15:45:49) | 51.9 | 0.03 | 10.49 | 0.38 | 0.92 / 0.08 | 18.1 | 96 % |
| GUIDE 80 (15:46:04) | 51.9 | 0.02 | 10.47 | 0.43 | 0.90 / 0.10 | 18.1 | 96 % |
| GRID 320 (15:46:19) | 38.1 | (plain clear 0.01) | 17.61 | 0.34 | 0.94 / 0.08 | 26.2 | 97 % |
| GUIDE 320 (15:46:34) | 51.9 | 0.05 | 10.50 | 0.38 | 0.93 / 0.07 | 18.4 | 96 % |
| GUIDE 160 (15:46:49) | 51.9 | 0.03 | 10.46 | 0.39 | 0.92 / 0.08 | 18.2 | 96 % |
| GUIDE 80 (15:47:04) | 51.7 | 0.02 | 10.47 | 0.44 | 0.90 / 0.10 | 18.2 | 96 % |

RigB, same build: guide grid 0.04 to 0.06 ms, its draw 1.28 ms, GRID 320 1.57 to 1.59 ms.

Reading (arithmetic only): the guide grid is cheap on RigA too (0.02 to 0.05 ms at any cell count), so the grid's
triangles were never the cost. The one triangle that runs the grid fragments' code over the picture costs 10.5 ms on RigA
against 1.28 on RigB (8 x), at any cell count; the hole fill (the same shader in its fill mode) 0.34 to 0.44 ms for 7 to
10 % of the pixels. So the slow part is the grid-mode fragment path itself; drawing it from one triangle took 7 ms off
(17.6 to 10.5) and the frame rate went 38 to 52.
