# 0.1.30 in the lab (RigB, 2026-11-15 18:30 to 19:03, Steve's save at his Flame Altar, his ini and game settings, 72 Hz)

0.1.30 = the review's PR 5 (colour filter without local arrays, the guide's mode fixed per pipeline) + one shader mask cycle
by default + the eye swapchain format in startup.log + the forward splat rebuild (fork/fork_splat.inl, shaders/fork_splat.comp).

## PR 5

Builds as written. At the altar its draw 0.91 ms, the same as 0.1.29 (RigB was never slow); rebuilt next to drawn shows no
fault (v029_vs_v030.png; the two starts framed the scene differently).

## What 0.1.30 does in Alternate eye, by default (f_default_gpu_timing.txt)

- 0 to 72 s: one cycle of the six shader masks, 12 s each (mask 60 is close to a trivial full-screen pass). RigB: 0 1.64,
  16 1.64, 32 1.50, 48 1.49, 12 1.17, 60 1.01 ms (whole rebuild).
- 72 to 192 s: the guide and the splat alternating every 15 s, each with XR fps and whole rebuild GPU.
- Then the guide (0.1.29's rebuild).
- startup.log: `eye swapchain format 43 (R8G8B8A8_SRGB); the runtime offers 43 50 109 106 97 64 126 124 129 130` (RigB).

## The forward splat (Rift Apart's way)

Compute: every depth texel of the drawn eye moved into the eye left out, nearest kept (atomic min), at the depth's size;
then each output pixel takes the nearest surface that landed within a texel (3 x 3), colour read at the exact place where
the drawn eye's depth agrees (7 %), holes from the background side (farthest landing within 4 texels), else the eye's own
last picture. Three versions in the lab:

| Version | Picture |
|---|---|
| v1: nearest landing in 3 x 3, holes from the own picture | ghost outline beside the character, stripes through near leaves (splat_v1_check.png) |
| v2: only landings within a texel, nearest surface; holes from the background side | leaves clean, the character doubled (the fill carried colour across onto the character) |
| v3: the fill checks the drawn eye's depth before carrying colour | a faint strip at one side of the character; leaves clean (splat_v3_check.png) |

Speed, v3, whole rebuild (the guide's includes its edge tint too):

| Place | Guide | Splat |
|---|---|---|
| Altar | 1.60 ms | 0.51 to 0.67 ms |
| Trees (camera near leaves) | 2.20 to 2.92 ms | 0.77 to 0.87 ms |

Frame step (rebuilt against drawn, median) is still about 5 times the guide's with the splat (2.1 against 0.4): the faint
strip and edge colours. Not yet good enough to be the default picture; it goes to RigA only as a 2-minute timing test.
