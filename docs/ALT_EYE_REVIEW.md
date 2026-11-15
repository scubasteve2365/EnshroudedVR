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
