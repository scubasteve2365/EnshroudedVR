# 0.1.29 on RigA (2026-11-15, start 16:55:08 RigA time)

RTX 5090, driver 621.14, Pimax at 72 Hz, eye image 3496 x 3040, world scale 2.50. Alternate eye 16:55:40 to 16:56:15
(35 s), then Native to the end of the session (mod_menu_stereo.txt). Files: gpu_timing.log (whole), startup_head.txt,
game_speed_xr.txt, mod_menu_stereo.txt, fpsvr_History_1794761726.csv. Originals on RigB:
`C:\VRLab\evidence\EnshroudedVR\2026-11-15\riga_20261115_170829_EnshroudedVR_logs_*`.

| | Alternate eye (0.1.29) | Native (same start) | Alternate eye 0.1.28 GUIDE 320 |
|---|---|---|---|
| XR fps (game_speed.log) | 52.5 to 53.6 (49.6 to 50.3 while starting) | 66 to 69 | 51.6 to 51.9 |
| pass start and clear (the guide grid) | 0.05 ms | | 0.02 to 0.05 ms |
| its draw (the triangle) | 9.70 / 9.90 ms (two 600-frame windows) | | 10.46 to 10.50 ms |
| hole fill | 0.55 / 0.44 ms | | 0.36 to 0.44 ms |
| pixels first / fill | 0.85 / 0.15, 0.86 / 0.14 | | 0.90 to 0.93 / 0.07 to 0.10 |
| whole rebuild | 10.39 to 10.46 ms | | |
| game GPU busy, largest batch | 93 to 94 %, 11.6 to 12.1 ms | 92 to 94 %, 15.6 to 19.0 ms | |
| fpsVR GPU frame, busy | 18.1 ms, 94 to 96 % (30 s) | 14.5 ms, 93 % (251 s) | 18.1 to 18.4 ms, 96 % |

Frame budget at 72 Hz is 13.9 ms. Alternate eye: 18.1 ms GPU frame minus the 10.4 ms rebuild leaves about 7.7 ms for the
game's one eye and the rest. Native draws both eyes in 14.5 ms. The rebuild alone is therefore larger than the game's
own one-eye frame, and Alternate eye is slower than Native (53 against 68 XR fps).

The walk fix moved RigA's triangle from 10.5 to 9.8 ms (about 7 %). On RigB, in bushes at night at the same settings,
the same change moved it from 3.2 to 1.84 ms (43 %; `lab/`). Steve's spot is not known.
