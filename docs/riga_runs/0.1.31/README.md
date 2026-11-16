# 0.1.31 on RigA (2026-11-15, start 20:07:46 RigA time; logs fetched 20:19)

RTX 5090, Pimax at 72 Hz, eye 3496 x 3040, world scale 2.50, SteamVR throttling Auto. Alternate eye from 20:08:17 to the
end of the fetched logs; Native was not used in this start. Eye swapchain format 43 (R8G8B8A8_SRGB).

| | 0.1.31 (splat v6, default) | 0.1.30 splat v3 (timed test) | 0.1.30 guide | 0.1.29 guide |
|---|---|---|---|---|
| Alternate eye XR fps | 70 to 72 for the first 3 minutes, then 72.0 steady (20:11:24 to 20:19) | 71.6 to 72.1 | 37 (held at half) to 59 | 52 to 53 |
| Whole rebuild GPU | 0.71 to 0.74 ms (mean over 15000 frames; max 2.93) | 0.37 to 0.39 ms | 8.5 to 9.5 ms | 10.4 ms |
| Game GPU busy | 61 to 66 %, largest batch 10.3 to 15.1 ms | | 94 % | |

Every Alternate eye window had one eye per frame (left only and right only, both eyes 0 to 7). RigB at his altar: the
same build 1.07 to 1.18 ms at about 100 XR fps. fpsVR for this session was not fetched yet (no new file at 20:19).
