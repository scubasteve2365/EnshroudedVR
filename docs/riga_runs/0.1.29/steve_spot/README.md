# 0.1.29 at Steve's own spawn spot, on RigB (2026-11-15, 18:00 to 18:20 RigB time)

**Outcome: at Steve's own spot the rebuild costs about 1 ms on RigB and about 10 ms on RigA. The gap is his PC, not the
scene.** His save (world "My World 1", character Leica, saved 2026-11-15 17:07, right after his 0.1.29 run) loads at his
Flame Altar, outdoors in daylight with trees and grass around (`spawn.png`). On RigA, 0.1.29's triangle took 9.70 to 9.90
ms there; on RigB the same build takes 0.91 ms. No walk setting and no shader mask brings RigB anywhere near RigA's cost.

## Setup

- RigB, RTX 4090, driver 621.01. 0.1.29 (commit 3e6b3cf). SteamVR null driver at 72 Hz (put back to 144 after).
- Steve's save placed in RigB's lab Steam account only (userdata\647088516\1203620\remote), put back from the untouched
  copy (`C:\VRLab\evidence\EnshroudedVR\steve_save\20261115_1724`) before and after every start, so each start begins
  at his spot. Nothing written to his account, his cloud or the share.
- His mod ini (fetched 2026-11-14) with RenderScale 0.8324: eye 3486 x 3031 (RigA 3496 x 3040). World scale 2.50.
  His game settings from RigA game_settings.log (DLSS Ultra Performance, Custom low settings).
- Fov 45 / 45 deg on the null driver (RigA 46.1 / 43.1, eyes 4 deg apart).
- Four starts, `source/vrmod/fork/steve_spot.py`.

## Native, mode 2 (0.1.29's guide and walk), mode 3

| | Native | Mode 2 (shipped 0.1.29) | Mode 3 (own eye first) |
|---|---|---|---|
| XR fps | 74.0 to 74.7 (mode 2 start), 71 to 74 (mode 3 start) | 99.6 to 100.7 | 99.4 to 100.7 |
| Game GPU busy, largest batch | 95 to 96 %, 15.6 to 22.7 ms | 82 to 83 %, 9.7 to 10.3 ms | |
| Whole rebuild | | 1.36 ms | 0.75 ms |
| Pass start and clear (mode 2: the guide grid) | | 0.05 ms | 0.02 ms |
| Its draw | | 0.91 ms | 0.56 ms |
| Hole fill | | 0.18 ms | 0.02 ms |
| Pixels first / fill | | 0.93 / 0.07 | 1.00 / 0.00 |
| Flicker ratio standing (median, min to max) | | 1.001 (0.86 to 1.05) | 1.003 (0.91 to 1.16) |
| Flicker ratio walking | | 1.001 (0.28 to 1.01) | 1.003 (0.97 to 1.13) |

Both Alternate eye modes hold about 100 XR fps on RigB, so here frame rate does not separate them; rebuild time does.
Flicker ratio = how much rebuilt frames stand out against drawn ones in the same captured sequence (1.0 = no more).
Pictures (`mode2_vs_mode3.png`, rebuilt next to drawn): no visible fault in either mode; the two starts face different
ways (mode 2 into the altar's glow, mode 3 at the character), so this is not a same-view picture comparison.

## Walk settings and shader masks at his spot (mode 2)

| Walk setting (EVR_FORK_WALK_CYCLE=1) | its draw ms | hole fill ms |
|---|---|---|
| WALK 0 (as 0.1.28) | 1.02 | 0.17 |
| WALK 3 (shipped) | 0.91 | 0.19 |
| WALK 1 | 0.91 to 0.92 | 0.19 |
| WALK 2 | 1.02 | 0.17 |
| WALK 3, cap 48 | 0.91 | 0.19 |
| WALK 3, cap 24 | 0.91 | 0.19 |

| Shader mask (EVR_FORK_REBUILD_AB=1, cumulative over 160 s) | whole rebuild ms |
|---|---|
| 0 (nothing off) | 1.39 |
| 16 (walk capped at 12) | 1.39 |
| 32 (hole walk off) | 1.25 |
| 48 | 1.25 |
| 12 (history off, bilinear) | 0.87 |
| 60 | 0.71 |

## Verdict

The review's test: several ms with walk settings not helping would mean RigB reproduces RigA's mechanism; under 2 ms
means the gap is his PC. **Under 2 ms in every setting: the gap is his PC.** RigA spends about 10 ms on the same triangle,
at the same spot, settings and eye size, where RigB spends 0.9. The foliage slowdown found on RigB (8 to 16 ms with the
camera in dense leaves) is a separate, scene-dependent cost; his spawn does not trigger it.

## Rift Apart's rebuild against ours (C:\VRLab\games\RiftApartVR\Alternate_Eye_Depth_Rebuild_Guide.md)

| | Rift Apart (Depth Based) | Enshrouded mode 2 (momotori + fork) | Enshrouded mode 3 (fork) |
|---|---|---|---|
| Direction | Forward: a compute pass splats each depth texel of the source into the missing eye (atomic max, nearest wins) | Backward: per output pixel, a ray walk through the kept depth to find the source | Same walk as mode 2, own image first |
| Resolution of the rebuild | Depth at scene (DLSS input) size; the output picks among four texels | Output (eye) size, grid or guide over it | Output size, 96 cells |
| Gaps | 3x3 crack search, then hole fill from the background side (radius 8) | Hole fill pass from the other kept picture, with its own walk | |
| Source order | Own last image first, drawn eye only where nearer or moving | Drawn eye first, own last image only in holes | Own last image first (the R&C order) |
| Moving things | Held image moved by object motion; moving texels from the drawn eye | Fork moving-pixel rule | Object motion carried |
| Cost (4090) | about 0.7 ms at 4048 x 4328 | 0.9 ms here, 8 to 16 ms in dense foliage | 0.56 ms here |

What could make an R&C-style rebuild cheaper or better: no per-pixel walk at all (its cost does not grow with depth
complexity, which is what made foliage slow on RigB), work at the lower depth resolution, and the own-image-first order
that mode 3 already has. Notes for whoever builds it: test it in foliage at world scale 2.50 from day one, and measure a
trivial full-screen pass on RigA early as a baseline, because RigA's fill ran about 2.6 x slower per pixel than RigB's
and a forward splat still ends in full-screen passes.

## Files

`spawn.png` (his view at the spawn), `mode2_vs_mode3.png`, per-start `*_gpu_timing.log` (that start's lines) and
`*_captures.json`. Originals: `C:\VRLab\evidence\EnshroudedVR\2026-11-15\steve_spot`.
