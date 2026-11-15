# 0.1.27 on RigA (2026-11-15, start 15:15:10 RigA time)

Pimax, SteamVR, 72 Hz, RTX 5090, eye image 3496 x 3040, Alternate eye, Steve standing still. Files: `gpu_timing.log`
(whole file as fetched, appended across starts; this run is from 15:15:10), `startup_head.txt`, `game_speed_xr.txt`,
`fpsvr_History_1794755724.csv` (per second), `fpsvr_phase_summary.txt`. Originals on RigB:
`C:\VRLab\evidence\EnshroudedVR\2026-11-15\riga_20261115_151855_EnshroudedVR_logs_*`.

| Phase (ends) | XR fps | its draw ms | pass start and clear ms | hole fill ms | pixels first / fill | fpsVR GPU ms, busy |
|---|---|---|---|---|---|---|
| NO DEPTH 320 (15:16:04) | 34.7 | 17.04 | 3.03 (the fill, first) | in clear | 0.94 / 0.99 | 28.6, 97 % |
| GRID 320 (15:16:19) | 37.7 | 17.56 | 0.02 | 0.34 | 0.94 / 0.08 | 26.7, 97 % |
| GRID 160 (15:16:34) | 41.0 | 15.50 | 0.01 | 0.39 | 0.92 / 0.08 | 24.7, 97 % |
| GRID 80 (15:16:49) | 45.5 | 13.04 | 0.01 | 0.40 | 0.90 / 0.10 | 20.7, 96 % |
| NO DEPTH 320 (15:17:04) | 34.9 | 17.14 | 3.01 (the fill, first) | in clear | 0.94 / 0.99 | 28.9, 97 % |
| GRID 320 (15:17:19) | 37.8 | 17.63 | 0.02 | 0.34 | 0.94 / 0.08 | 26.7, 97 % |
| GRID 160 (15:17:34) | 41.0 | 15.56 | 0.01 | 0.38 | 0.92 / 0.08 | 24.7, 97 % |

RigB, same build (4090, eye 4200 x 3652): its draw 1.58 (320), 1.37 (160), 1.27 (80), 1.54 (no depth); the whole-picture
fill 2.69 ms.

Reading (arithmetic only): the grid draw falls 17.6 -> 15.5 -> 13.0 ms as vertices fall 16 x, so about 4.6 ms scales with
the vertex count and about 12.5 ms does not. Without depth test or write it is the same 17.1 ms. The hole fill drawn over
the whole picture costs 3.0 ms on RigA (2.7 on RigB at 1.4 x the pixels), so a full-screen pass of this shader's fill mode
is not slow there; the grid's mode is.
