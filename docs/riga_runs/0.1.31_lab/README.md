# 0.1.31 in the lab: the forward splat becomes the Alternate eye rebuild (RigB, 2026-11-16, 19:38 to 20:04)

Steve's save at his Flame Altar, his ini and game settings, world scale 2.50, null driver 72 Hz, eye 3486 x 3031.
The guide (0.1.29's rebuild) and the splat alternated every 15 s in each start (EVR_FORK_SPLAT_CYCLE=1).

## The splat's versions

| Version | Change | Picture |
|---|---|---|
| v3 (0.1.30) | nearest landing within a texel, holes from the background side | faint strip beside the character |
| v4 | the drawn eye's surfaces nearest first, the first one its depth confirms at the exact place; holes from the own picture | strip still there: the seam between the own picture and the drawn eye's colours |
| v5 | the colour's place refined per pixel (distance there, where it lands, twice) | background swam less; strip remains (`splat_v5_halo_zoom.png`) |
| v6 | Rift Apart's order: this eye's own last picture moved to this frame first; the drawn eye only where nearer, where the own picture's thing moves by itself, or where the own picture has a hole | the difference to the drawn eye close to black (`splat_v6_check.png`) |

## v6 against the guide

| Place | Guide whole rebuild | Splat whole rebuild | Frame step guide / splat (rebuilt against drawn, median) | Flicker ratio guide / splat |
|---|---|---|---|---|
| Altar, standing | 1.59 ms | 1.02 ms | 0.42 / 0.45 | 1.00 / 1.00 |
| Trees, standing | 2.99 to 3.03 ms | 1.08 ms | 0.39 / 0.27 | 1.01 / 1.00 |
| Walking back and forth | 1.58 to 1.65 ms | 0.92 to 1.09 ms | (see below) | 1.00 / 1.00 |
| Turning the camera | 1.58 to 1.65 ms | 1.09 ms | (see below) | 1.00 / 1.00 |

XR fps about 100 for both on RigB. The frame step while moving depends on where an 8-frame capture starts in the drawn /
rebuilt order (0.01 to 0.02 from one side, 0.3 to 0.5 from the other, for both rebuilds), so the flicker ratio and the
pictures are the measure there: rebuilt frames stand out no more than drawn ones, and the walking frame's character matches
the next drawn frame (`walk_check.png`; arms differ by the walk's animation).

The own picture is moved with the hooks' stale pose (keptAt), as the guide's own pass does, so a step or a turn by the stick
carries it.

## 0.1.31 by default

Alternate eye uses the splat (mode 2 starts). EVR_FORK_SPLAT=0: the guide. The mask cycle and the guide / splat timing are
off (EVR_FORK_REBUILD_AB=1 always, =2 one cycle; EVR_FORK_SPLAT_CYCLE=1; EVR_FORK_SPLAT_TEST=1). Check start at the altar:
whole rebuild 1.07 to 1.18 ms, 100 XR fps.

On RigA (0.1.30): the splat's v3 ran 0.37 to 0.39 ms and held 72 fps; v6 does about twice the work (two pictures splatted),
so expect under 1 ms there. Not verified until Steve's run.
