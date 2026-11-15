# Alternate eye slowdown on RigA: independent review (2026-11-15)

Written from the code at `1d58937` and the logs in `docs/riga_runs/`, without access to RigA or RigB. Nothing here is
measured by me. Where a point is reasoning and not proof it says so.

## Outcome

No logic error in the code explains the slowdown, and the cause is **not proven**. The evidence does narrow it to one
draw and three properties of that draw. One run of the build in this branch separates the three, and two of its four
phases are the fix if the top suspect is right.

## What the logs prove

| Point | Evidence |
|---|---|
| The extra time is real GPU occupancy, not a wait on the CPU | fpsVR: GPU 97 % busy with the rebuild, 61 to 69 % without. Frame period = 9.3 ms (one eye) + the draw's time in every run (0.1.20 to 0.1.26). |
| It is inside one `vkCmdDraw`: the grid of the first picture | 0.1.24 to 0.1.26 marks, all BOTTOM_OF_PIPE: 16.25 to 18.4 ms between the mark before and the mark after that draw. |
| It is not the target image | 0.1.26: same 18.4 ms into a private image. |
| It is not a vsync or compositor wait | The time is not a multiple of 13.9 ms and moves between sessions (15.8 to 20.6 ms). Native runs at 66 to 72 with no headroom and does not collapse, so the compositor cannot be taking many ms per missed refresh. |
| It is not the pictures it reads, the uniform buffer or the target | The hole fill is in the same render pass, reads the same four kept images and the same uniform buffer, writes the same target, and costs 0.35 ms for 8 % of the pixels on RigA (about 4.4 ms a full picture, the same per pixel as RigB). |
| It is not the layer's own hooks | The mod's own Vulkan calls do pass through the layer (`Vulkan::bindDevice` takes the loader's functions), but `evrCmdDraw`, `evrCmdBindPipeline` and the create hooks only count and log for a render pass like this one; none adds GPU commands. |
| It is not time shared with the game's work | Same result on the game's queue and on the mod's own queue. On one queue nothing can run between two marks of one command buffer. |

## What is weaker than the brief says

- "The time does not depend on the pixel count" rests on eye sizes 14 % apart and coverage 0.88 to 0.94, while the time
  itself moves 15.8 to 20.6 ms between sessions at one size. A cost per pixel written is not excluded by that alone.
- The game's "largest batch" growing from 12.6 to 20 ms does not show the game's work slowing: a batch starts with a
  TOP_OF_PIPE stamp, which the GPU writes while the rebuild before it still runs.
- The 0.1.6 run does not show the rebuild was once fast on RigA: it had no rebuild timing, another eye size and other
  game settings.

## What is left

The slow grid draw and the fast hole fill differ in exactly three ways:

| Property | Grid draw (slow) | Hole fill (fast) | Why it could matter | Phase that tests it |
|---|---|---|---|---|
| Vertices | 614,400, each with 4 depth reads in the vertex shader | 3 | The only cost that stays the same when pixels and fragment work change, which is what the variants show | GRID 160, GRID 80 |
| Depth state | compare ALWAYS, depth write on, fragments may be discarded | compare LESS, no write | A cost per pixel written | NO DEPTH 320 |
| Order | first draw after the clears | later | Clears can be done with the first draw | NO DEPTH 320 (the fill is first there) |

My ranking: vertices first (reasoning, not proof). None of the three is expensive on a healthy GPU, and the same draw
takes 1.7 ms on RigB, so whichever it is will be a driver path on RigA's card. That part cannot be read out of the code.

## The build in this branch

In Alternate eye, four phases of 15 s, each a whole usable picture:

| Phase | What changes | If the draw gets fast |
|---|---|---|
| GRID 320 | nothing (today's rebuild) | |
| GRID 160 | a quarter of the vertices | vertex load: ship a coarser grid |
| GRID 80 | a sixteenth of the vertices | the same; the time should fall with the cell count squared |
| NO DEPTH 320 | fill first over the whole picture, then the grid with no depth test or write | depth writes or first-draw clears: keep 320 cells and drop the depth buffer from the grid |

Each phase end writes three lines to `logs\gpu_timing.log`: the XR rate, the GPU time per step and the pixel counts of
that phase. In NO DEPTH the fill is counted under "pass start and clear" and "its draw" is the grid alone; the fill
runs on every pixel there, so that phase's frame rate is not a fair one, only its "its draw" number is.

A coarser grid should cost little picture quality: since momotori's change of 2026-10-23 every fragment of a cell over
a depth step finds its own place along its ray (`eye_warp.frag`), so the cell size sets how many fragments take that
path, not where edges fall. A walk is capped at 128 steps; at 80 cells a cell is about 44 pixels, still under the cap
for the depth steps of a third person view. This is from reading the shader: **the picture at 160 and 80 is not
verified** and needs Steve's eyes in the same run.

## If all four phases are slow

Then the cost is in what all four share: writing colour from a grid of small triangles, or the vertex shader's reads at
any count. The next step is then one phase with the grid's vertices sent off the picture after their depth reads
(vertex work only, the whole eye from the fill), which needs one line in `eye_warp.vert`.

## Second round (2026-11-15, after 0.1.27 on RigA)

All four phases were slow on RigA (`docs/riga_runs/0.1.27/`):

| Phase | Grid draw ms, RigA | RigB | What it rules out |
|---|---|---|---|
| GRID 320 | 17.6 | 1.58 | |
| GRID 160 | 15.5 | 1.37 | |
| GRID 80 | 13.0 | 1.27 | The vertex count: a sixteenth of the vertices saves a quarter of the time, and not in step with the count |
| NO DEPTH 320 | 17.1 | 1.54 | Depth test, depth writes, being the first draw |
| The hole fill over the whole picture (NO DEPTH) | 3.0 | 2.69 | A slow target, slow pictures to read, or this shader being slow as such |

Put together with the earlier shader variants (0.1.18: history off, plain colour reads and the walk capped save 1.8 of
20 ms on RigA): the grid's draw over the whole picture costs about 13 ms there that follow neither its vertices, its
depth state nor the work of its fragments, and one triangle over the same pixels with the same shader and heavier reads
does not have that cost. **The mechanism is still not known.** It is something in how RigA's card or driver draws a
picture-sized grid of small triangles with this shader. The driver versions of RigA and RigB were never recorded; the
next build writes the GPU and driver into `gpu_timing.log` ("GPU: ..."). If they differ, RigB with RigA's driver may
show the slow draw in the lab (Steve's call: a driver install).

### What the next build does (0.1.28): the guide

It stops asking the grid to draw the picture. The grid is drawn into a small image, a quarter of the picture a side
(a sixteenth of the pixels), and only writes what a fragment used to take from its cell: the cell's nearest and
farthest distance and the distance at the place. The picture itself is drawn by one triangle. Each of its fragments
reads the guide's 3 x 3 texels around its place, takes their nearest and farthest distance as its cell's range and then
does what a grid fragment does today: finds its own place along its ray (momotori's walk and the flat-ray fix,
unchanged), reads the colour, takes the history. No guide texel: a hole, filled as today.

| Phase (15 s each) | Grid | Picture |
|---|---|---|
| GRID 320 | 320 cells, whole picture (reference) | by the grid |
| GUIDE 320 | 320 cells into the guide | one triangle |
| GUIDE 160 | 160 cells into the guide | one triangle |
| GUIDE 80 | 80 cells into the guide | one triangle |

In a GUIDE phase the log's "pass start and clear" is the grid into the guide and "its draw" is the triangle.

What the result means:

| RigA result | Meaning | Next |
|---|---|---|
| Guide grid about 1 ms, triangle 3 to 5 ms | The cost followed the grid's pixels. Fixed: ship the guide | pick the cells by picture |
| Guide grid still 10 ms or more | The cost is per draw of this grid, whatever its pixels | drop the grid: ranges from a depth pyramid, no small triangles at all |
| Triangle 13 ms or more | The grid fragments' code path itself is slow on RigA, not the grid | split that path into its own shader |

Not the same picture as the grid, by design, in three places (to check on RigB by flicker score and by eye):

- A fragment's range comes from 3 x 3 guide texels (about 12 pixels a side), not from its one cell, so more fragments
  walk their ray and fewer take the stretched place. The place found is the ray's own in both cases.
- A fragment on one surface takes its ray's own place after three steps from the guide's distance, where the grid gave
  the interpolated place.
- A cell squeezed thinner than 4 pixels in the new picture can miss the guide. Its neighbours within one texel still
  bring its range.

The guide is used for the plain rebuild only (not the refresh pair with the depth test, not the pass of the player's
own things, not with carried motion). The guide image is bound in both sets while the grid draws into it; the grid's
pipeline never reads it (shader constant 8 = 1), which drivers accept and the validation layer may remark on.

**Not built, not tested.** The two shaders compile with glslangValidator 15.1; the C++ was written without a build PC.

## Third round (2026-11-15, after 0.1.28 on RigA and the lab's reproduction)

0.1.28 on RigA (`docs/riga_runs/0.1.28/`): the grid into the guide costs 0.02 to 0.05 ms, so the grid is out. The one
triangle that runs the grid fragments' code costs 10.5 ms (RigB indoors 1.28). Alternate eye went from 38 to 52 fps.
Drivers: RigA 621.14, RigB 621.01, so not the driver.

The lab then reproduced the slow draw on RigB (`docs/riga_runs/0.1.28/lab/`): **it follows the scene, not the card.**

| RigB, Steve's settings | GRID 320 ms | GUIDE 320 ms |
|---|---|---|
| Vault, or open ground to the horizon | 1.2 to 1.4 | 0.9 |
| A pine and bushes filling the view, world scale 2.50 | 8.4 | 2.9 |
| The same, world scale 1.00 | 3.9 | 2.0 |
| Camera inside a tree, world scale 2.50 | 12.1 | 3.3 |
| The same, walk capped at 12 steps (whole rebuild 16.2) | 4.4 | |

Cause, as far as the lab shows it: momotori's ray walk. A fragment in a cell over a depth step walks its ray a pixel a
step, up to 128 steps, with two depth reads a step. Leaves and grass make most of the picture such cells, and the
world scale multiplies the eyes' distance and so the length of every walk. The grid adds its own share: there it draws
1.35 to 1.49 times the picture (stretched cells over each other), each fragment walking; the guide draws every pixel once.

My earlier reading was wrong in one point: the 0.1.18 variants on RigA (walk capped: 19.7 against 20.2 ms) made me rule
the walk out. Those lines do not fit the lab's result, and the scene of that run is not known. **Whether RigA's cost is
the same walk is not proven until a build with the fix runs there.**

### The fix (0.1.29)

| Change | Effect on the picture | Switch |
|---|---|---|
| The guide is the rebuild (320 cells), no phases | as 0.1.28's GUIDE 320 | `EVR_FORK_GUIDE=0`: the grid; `EVR_FORK_REBUILD_OFFON=1`: the four phases |
| A walk steps a texel of the kept depth, not a pixel of the picture (with DLSS Ultra Performance a third as many steps) | none meant: steps inside one depth texel meet nothing new, the crossing is refined by bisection as before | `EVR_FORK_WALK` bit 1 |
| The thin thing's second depth read only when the surface found lies before the next step | none: the same test, read later | `EVR_FORK_WALK` bit 2 |
| The most steps of a walk as a setting | 128 as before | `EVR_FORK_WALK_CAP=8..128` |

To prove in the lab before any hand-off, in the tree scene at world scale 2.50: "its draw" with `EVR_FORK_WALK=0` and
`=3`, flicker standing and walking against 0.1.28's GUIDE 320, and one run with `EVR_FORK_WALK_CAP=48` for its picture
and time. Open: the dark square on the neck in one GUIDE 160 capture (`lab/neck_all.png`); not seen at 320.

Shaders compile (glslangValidator 15.1). The C++ is not built.

## Fourth round and hand-back (2026-11-15 evening)

0.1.29 on RigA (`docs/riga_runs/0.1.29/`): the triangle still costs 9.7 to 9.9 ms (0.1.28: 10.5). Alternate eye 53 fps,
Native 66 to 69 in the same start. The walk change saved 7 % there and 43 % in the lab's bushes.

Then the lab loaded Steve's own save on RigB and stood at his spot (`docs/riga_runs/0.1.29/steve_spot/`):

| Same save, same spot, same settings | RigB (4090) | RigA (5090) |
|---|---|---|
| The triangle ("its draw"), mode 2 | 0.91 ms | 9.7 to 9.9 ms |
| Whole rebuild | 1.36 ms | 10.4 ms |
| Walk settings and caps | 0.91 to 1.02 ms, no effect | 7 % |
| Alternate eye / Native fps | 100 / 71 to 75 | 53 / 66 to 69 |

**Verdict: the scene is not the cause on RigA.** The scene cost the lab found (camera inside leaves) is real and is
fixed or bounded by 0.1.29, but it is a second, separate cost. What is left is something about RigA itself: one
picture-sized draw of this fragment shader runs about ten times slower there than on a slower card with the same save.

What every run so far rules out on RigA: the grid and its vertices (guide: 0.02 to 0.05 ms), depth state, the target
image (private image, 0.1.26), which queue, CPU waits, the driver version (621.14 against 621.01), the length of the
walks, the scene. What it does not rule out:

| Suspect | Why it is still open | Cheapest check |
|---|---|---|
| The 5090 runs this shader's compiled program badly (one big program with every mode, loops over local arrays) | Everything in the program is slow together, whatever branch is taken; the fill mode of the same program is also about 2.6 times slower per pixel on RigA | This commit: the colour filter without local arrays (same weights, checked to 1e-8) and the mode fixed when the guide's pipelines are made, so their program holds no other mode's code. `EVR_FORK_LEAN=0` undoes the second |
| Any picture-sized draw of the mod's is slow on RigA | Never measured: every draw timed there used this program | On RigA `EVR_FORK_REBUILD_AB=1`: mask 60 is close to a trivial pass (RigB at his spot: 0.71 ms). If it is still several ms there, it is not the shader's work |
| A setting on RigA outside the game (SteamVR per-app video settings, Pimax Play, NVIDIA control panel overrides) | Not looked at | Steve reads them off, no build |
| The time is not this draw's own (the GPU shares it with the compositor) | The frame's sum fits "one eye 7.7 ms + rebuild 10.4 ms", which argues against, but 7.7 was never measured by itself there | fpsVR's compositor frame time in Alternate eye against Native |

My advice for what comes next, for the build thread:

1. An R&C-style rebuild (splat at the depth's size, crack fill, one colour read) has fixed work per pixel and a small
   program. If the first suspect is right it sidesteps it; if the second is right nothing in a fragment shader will, and
   a compute pass is the one thing not yet tried on RigA. It is the better long-term path either way.
2. Whatever is tried, measure it at Steve's Flame Altar spot at world scale 2.50, never in the vault.
3. Put one cheap known pass on RigA's log early (mask 60, or a plain copy), so the lab's numbers can be scaled to RigA
   before a rebuild is tuned.
4. For RigA today: Native. Alternate eye there costs 13 to 16 fps against Native until the cause is found.

This review ends here at Steve's request (2026-11-15: use it only for this issue). Shaders compile (glslangValidator
15.1); the C++ of this round is not built.
