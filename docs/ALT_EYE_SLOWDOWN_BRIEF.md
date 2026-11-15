# Alternate eye slowdown on RigA: brief for an independent review

Written 2026-11-15 on RigB, at commit 0.1.26 (`eee4e54`, branch `claude/project-thread-9lr82i`). New probe builds are on
hold until this review is done. Everything below comes from logs in this repo (`docs/riga_runs/`) or from the source at
that commit. Line numbers are for that commit.

## 1. The symptom in one paragraph

On Steve's PC (RigA: RTX 5090, Ultra 9 285K, Pimax Dream Air on SteamVR 2.18.4, 72 Hz, eye image 3496 x 3040 or
3756 x 3264) the mod's Alternate eye mode with momotori's rebuild (EyeWarp mode 2) runs at **36 to 41 XR frames/s**.
With the rebuild switched off in the same session (the eye left out just shows its last picture) it holds **72**. The
rebuild's one render pass takes **16 to 19 ms of GPU time on RigA against 1.6 to 1.9 ms on RigB** (RTX 4090, SteamVR
null driver), roughly 10 times slower on the faster card. On RigB Alternate eye with the rebuild runs about 97 XR fps.
The time is inside one `vkCmdDraw` of the rebuild's grid and does not shrink when that draw covers fewer pixels.

## 2. What mode 2 is and how it is wired into momotori's present path

Alternate eye: the game renders one eye per game frame (left, right, left...). For the eye left out, momotori's
`EyeWarp` rebuilds a picture from the eye that was just drawn (its colour and depth of this frame), re-projected to the
missing eye's pose, with the left-out eye's own last picture used to fill holes. This is all in momotori's Vulkan layer.

Flow per XR frame (files under `source/vrmod/`):

| Step | Where | What |
|---|---|---|
| 1 | hooks (`alternateEyes::requested`, set by `evrForkSetAlternateEyes`) | The game draws one eye. `pendingFrame().eyeMask` is 1 or 2. Confirmed on RigA: `frames since the last line: left eye only N, right eye only N, both eyes 0` in every Alternate eye window of `gpu_timing.log` (0.1.19 on). |
| 2 | `layer/native_xr.hpp:721` `keepPicture` lambda, calling `EyeWarp::keep` at `include/evr/eye_warp.hpp:362` | After the drawn eye is copied to its headset image, its colour is copied into a kept RGBA8 image (`VK_IMAGE_USAGE_SAMPLED_BIT`), the game's depth is converted by a small pass into a kept R32_SFLOAT image, plus an R16G16 motion image. Recorded into the layer's copy command buffer (same submit as the game's eye copy). |
| 3 | `layer/native_xr.hpp:1544` to `1590` (the loop "The eye left out") | For the eye not drawn and `xr.eyeWarpable(eye)` (`include/evr/openxr_client.hpp:1108`): `runtime` = the acquired headset swapchain image for that eye (`snapshot.imageIndices[eye]`), then `state.warp->draw(...)` (or `drawMode3`). `forkSkipRebuild` (line 1557) is the OFF phase. |
| 4 | `include/evr/eye_warp.hpp:483` `draw()` | `forkUseSlot` (picks a command slot, ring 1..3, line 94), `beginCommands()` (576: reset, begin, TOP_OF_PIPE timestamp), `recordEye()` (601), `submitCommands()` (582). |
| 5 | `include/evr/eye_warp.hpp:601` `recordEye()` | `vkCmdBeginRenderPass` on the headset image (clear colour and depth), bind pipeline, viewport and scissor, then: pass 1 `drawPass` from the drawn eye's kept picture (mode 2: `fromOther`), pass 2 the player's own things (mostly empty), pass 3 the hole fill with the eye's own last picture (`fillPipeline`), `vkCmdEndRenderPass`, then `afterWarp` (`layer/native_xr.hpp:646`: edge tint, lab capture, both near zero). |
| 6 | `include/evr/eye_warp.hpp:469` `drawPass()` | Push constants (`constants()` 454, using `oldToNew()` 442), bind the kept images' descriptor set, `vkCmdDraw(c, cells*cells*6, 1, 0, 0)` at line 473. **Mode 2 sets `cells = 320`** (`layer/native_xr.hpp:638`, `warpFromOther`), so each pass draws 614,400 vertices (204,800 triangles) as a non-indexed grid. `EVR_EYE_WARP_CELLS` (8..512) overrides it. |
| 7 | `include/evr/eye_warp.hpp:582` `submitCommands()` | BOTTOM_OF_PIPE timestamp, end, `vkQueueSubmit(v.queue, ..., fence)`. `v.queue` is the binding's queue: the game's queue in family 0, or the mod's own queue in family 0 when it was created at start (then semaphores, `layer/native_xr.hpp:430` to `447`). With async completion (`native_xr.hpp:891`) the CPU does not wait. |
| 8 | `include/evr/openxr_client.hpp:1110` `markEyeWarped`, then `1635` to `1698` | Both eyes' images go to `xrEndFrame` (line 1698). The left-out eye's swapchain image was acquired around line 1325 and is released at 1656 (1649 if unused). |

Shaders: `shaders/eye_warp.vert` (115 lines, momotori, **unchanged since 0.1.6**). Each vertex fetches the kept depth
with `textureLod` at the cell's four corners (lines 44 to 57, 99), the motion image, and for the own-things pass a 5x5
search (lines 88 to 89). Vertices behind the eye go to clip (10,10). `shaders/eye_warp.frag` (404 lines): ray walk in
the kept picture, history, hole walk; fork additions are spec constants 6 and 7 and a debug mask (section 4).

## 3. Per-build measurements on RigA

All runs: Pimax, SteamVR, 72 Hz, same settings unless noted. "ON" = rebuild running, "OFF" = rebuild skipped in the same
start. RigB figures are from the same build with Steve's settings on the null driver. Run folders are in
`docs/riga_runs/<build>_<date>_<fetch time>/`.

| Build | What it added | RigA result | RigB |
|---|---|---|---|
| 0.1.6 (2026-11-12, eye 4116 x 3580) | (baseline before the fork's rebuild changes) | Alternate eye 50 to 52 XR fps, fpsVR GPU 15 to 19 ms, 96 % busy; native 37 at 4848 x 4216. No rebuild timing existed then. Folder `0.1.6_2026-11-12_210328`, fpsVR `History_1794516299` (alt) and `1794515785` (native). | |
| 0.1.15 (2026-11-14 08:40) | world detection fix | Alternate eye 38.4 to 39.0, fpsVR GPU about 25 ms, 97 %; native 65.5 to 66.9, GPU about 14 ms (fpsVR `History_1794645634`). | native 66 to 68, alt 96 to 99 |
| 0.1.16 | submit timer, rebuild GPU time | **Rebuild GPU 15.8 ms** | 1.87 ms |
| 0.1.17 | shader variant cycle (history.w mask) | every variant 18.4 to 19.9 ms; world scale makes no difference | |
| 0.1.18 | walk caps, history off variants; eye geometry line | no variant helps. Eyes 3756 x 3264, fov 48.2 / 42.2, 0 deg apart, 64 mm | |
| 0.1.19 | eye counts per window | one eye per frame (left only / right only, both 0). Alt 37.7 vs native 71.7. Game's largest batch about 20 ms alt vs 16 native | |
| 0.1.20 | rebuild ON / OFF phases, 20 s each | **ON 34.1 to 34.4, OFF 72.0** (first ON 48.4 while loading). Game GPU busy 96 % ON vs 61 % OFF; largest batch 22 vs 11 to 12 ms | |
| 0.1.21 | completion policy and CPU wait lines | async yes, 1 game queue, no own queue. **CPU waits about 14 ms** on 1197 of 1200 rebuilds. ON 36.7 to 37.0, OFF 72.0 | waits 0.04 ms |
| 0.1.22 | rebuild uses ring slots 1..3 | **CPU waits gone (0.03 ms), fps unchanged**: ON 37.2 to 37.7, OFF 72.0. fpsVR ON GPU 26.5 to 28.7 ms 96 to 97 %, CPU 41 to 44 ms; OFF GPU 7.5 to 8.5 ms 61 to 62 %. VRAM 54 to 55 % of 32 GB | |
| 0.1.23 | per-step timestamps | **first picture 17.45 ms**, hole fill 0.20, everything else about 0. Own queue yes this run (started in Alternate eye). ON 38.6 to 38.8, OFF 72.0; fpsVR ON 26 ms 97 %, OFF 8.2 to 9.5 ms | 1.62 / 0.06 / 0.20 |
| 0.1.24 | first step split; all marks BOTTOM_OF_PIPE | first picture = pass begin and clear 0.01 ms + **its draw 16.25 ms**. ON 40.5, OFF 72.0; fpsVR ON 24.6 to 24.8 ms, OFF 9.2 to 9.3 | |
| 0.1.25 | occlusion pixel counts | first picture's draw writes **0.88 x** the eye image's pixels (hole fill 0.13 x), still **16.80 ms**. ON 35.9 to 38.2, OFF 72.0 | 0.98 x, 1.69 ms |
| 0.1.26 | third phase: render into a private image, then copy to the headset image | **DIRECT 36.8 to 37.0, PRIVATE 36.6 to 36.8, OFF 72.0**. Draw 18.4 ms in both. Pixels 0.94 x. Own queue yes this run | |

Per-phase fpsVR next to the logged phase rates: `docs/riga_runs/fpsvr/phase_summary.txt`. Summary of 0.1.26:
OFF GPU 9.3 to 9.4 ms per frame at 67 to 69 % busy, ON (either variant) 27.1 to 27.2 ms at 97 %. The rebuild adds
about 18 ms of GPU frame time per XR frame, which matches the timestamps.

## 4. Ruled out, with the evidence

| Candidate | Evidence it is not the cause |
|---|---|
| Writing into the SteamVR swapchain image (format, compression, layout) | 0.1.26: rendering into a private image of the same size and format, then `vkCmdCopyImage`, gives the same 18.4 ms draw and the same fps. |
| Overdraw or pixel count | 0.1.25: 0.88 x to 0.94 x the eye's pixels per pass, time 16.3 to 18.4 ms no matter the count; 14 % fewer pixels than RigB, 10 x slower. |
| Fragment shader work (history, moving pixels, flat-ray, bilinear, walk loops, hole walk) | 0.1.17 / 0.1.18: six `history.w` mask variants (flat-ray off, moving off, history off, bilinear, walk cap 12, hole walk off) all 18.4 to 19.9 ms. |
| World scale | 0.1.17: same time at every scale. |
| Game settings, eye geometry, eye size | Same 3496 x 3040 / 3756 x 3264 eyes across all runs; fov and eye angle changed between starts with no effect. RigB with Steve's exact settings: 1.6 to 1.9 ms. |
| CPU waits / fences | 0.1.22: ring slots removed the 14 ms waits (0.03 ms), fps did not move. |
| VRAM | fpsVR 54 to 55 % of 32 GB in use. |
| Both eyes rendered by the game | Eye counts: one eye per frame in every Alternate eye window. |
| Pass start, clear, end, edge tint, own-things pass | 0.1.23 / 0.1.24 per-step timestamps: each 0.00 to 0.02 ms. |
| The mod's own queue vs the game's queue | 0.1.21, 0.1.22, 0.1.24, 0.1.25 ran on the game's queue (own queue no); 0.1.23 and 0.1.26 on the mod's own queue (own queue yes). Same draw time and fps both ways. |
| The function cache (`fork_fn_cache.hpp`) | Off by default since 0.1.13; slowdown unchanged. |
| momotori's pacing setting | 0.1.6's faster run and 0.1.15's slow run both had AfwPacing 0. |

## 5. Open suspects, ranked

1. **Vertex stage of the 320 x 320 grid on this GPU / driver.** 614,400 non-indexed vertices per pass, each with 4+
   `textureLod` fetches from R32F depth and R16G16 motion images in the vertex shader. Time is constant with pixels,
   which points before rasterisation. RigB does the same in 1.6 ms, so this only fits if Blackwell (or this driver) hits
   a slow path here (vertex texture fetch, huge numbers of degenerate or clipped triangles sent to (10,10), or
   attribute throughput). Cheapest test: `EVR_EYE_WARP_CELLS=96` (existing env, no code change) and compare the draw
   time. Not done yet: needs Steve's go.
2. **GPU time-slicing with the game's other queues.** The game's largest batch grows from 12.6 to 20 ms when the
   rebuild is ON, and total GPU busy goes 63 % to 96 %. If the rebuild's draw is interleaved with game async compute
   (another family) at a coarse time slice, the timestamps would include the game's work. Against it: fpsVR's GPU frame
   time also grows by about 18 ms, and own queue / game queue made no difference. Queue families and priorities of the
   game's submits are in `fork/fork_submit_timing.hpp` output (`family N, M cmd buffers` lines) on RigB only.
3. **The sampled kept images or their descriptors.** The draw reads images that were written in the game's copy
   submit of the same frame (step 2). A missing or over-broad barrier could make the driver wait or decompress on
   first sample. Barriers and layouts: `include/evr/eye_warp.hpp` `keep()` from 362 and the descriptor update in
   `drawPass` / `bindKept`. Same code on RigB, so it would again have to be a driver difference.
4. **A driver path specific to Blackwell or the RigA driver version.** No direct evidence; would explain why nothing
   in the shader or the pixel count matters. Driver versions of RigA and RigB are not recorded in these logs.

## 6. Changes between 0.1.6 and now in the rebuild paths

Full diff (ignoring line endings): `docs/riga_runs/diff_0.1.6_to_0.1.26.diff`, made with
`git diff --ignore-cr-at-eol 03e568a eee4e54 -- <files>` over `include/evr/eye_warp.hpp`, `shaders/eye_warp.frag`,
`shaders/eye_warp.vert`, `layer/native_xr.hpp`, `include/evr/openxr_client.hpp`, `fork/fork_eye_warp_mode3.inl`,
`fork/fork_warp_scale.hpp`. 180 lines added, 29 removed. In short:

| Change | Build | Effect on the GPU work |
|---|---|---|
| `eye_warp.vert` | | **No change.** Same grid, same cells = 320 for mode 2 (`native_xr.hpp:638` existed in 0.1.6). |
| `eye_warp.frag`: spec constants 6 (moving pixels skip history, 3x3 neighbourhood) and 7 (flat cells sample the ray's own place); `forkMask()` debug bits from `extra.history.w` | 0.1.11, 0.1.12, 0.1.17 | More fragment work, but masking each part off (section 4) did not change the time. |
| `oldToNew` translation times the menu world scale | 0.1.18 | Push constant only. |
| Rebuild uses ring command slots 1..3 instead of slot 0 with a wait (`forkUseSlot`) | 0.1.22 | Removed CPU waits; no GPU change. |
| Timestamp marks (8 per slot, BOTTOM_OF_PIPE) and an occlusion query pool around passes 1 and 3 | 0.1.23 to 0.1.25 | Diagnostic. The slowdown predates them (0.1.15, 0.1.16). |
| Private image + copy path (`forkUsePrivate`) | 0.1.26 | Diagnostic phase only. |
| `native_xr.hpp`: ON / OFF / PRIVATE phases, completion policy log line | 0.1.20 to 0.1.26 | Diagnostic; OFF skips the draw. |
| `openxr_client.hpp`: eye size readout, eye-count note | 0.1.7, 0.1.19 | CPU only. |
| Outside these files: `auto_start.hpp` always sets `EVR_EYE_WARP` (rebuild prepared even in native, 0.1.7); `dlss_eval_observer.hpp` depth notes also for mode 3; game submits wrapped by `fork_submit_timing` (timestamps one window every 10 s, 0.1.16); `gpu_timing.hpp` pool size; world detection in `hooks/view_resource_probe.cpp` (0.1.15) | | Nothing here touches the rebuild's command buffer. |

What also differed in the 0.1.6 run, not in code: eye 4116 x 3580 (bigger than now), and game settings before
Steve's later changes (VR started in 0.1.6, so the world still had the detail-scattering owner then; Steve later set Detail Scattering to Disabled, which 0.1.15 had to handle). The 0.1.6 alternate eye
ran 50 to 52 fps at 15 to 19 ms of GPU per frame, which leaves at most a few ms for the rebuild then; today OFF is about
9 ms and ON about 27 ms. **Whether the rebuild was really running in that 0.1.6 session is not verified** (no rebuild
timing or eye-count lines existed then; RE_NOTES block "0.1.7" records it as EyeWarp 2 from Steve's settings).

## 7. Where the logs are

In the repo (copied for this review, nothing personal in them):

| Path | What |
|---|---|
| `docs/riga_runs/<build>_<date>_<fetch>/gpu_timing.log` | That run's own lines of RigA's `logs\gpu_timing.log` (the file is appended across starts; earlier runs' lines were cut off). Phase rates, rebuild GPU, per step, pixels, CPU waits, game GPU busy, eye counts, completion policy, eye geometry. |
| `.../mod_menu_stereo.txt` | Stereo and world scale changes from `mod_menu.log`. |
| `.../game_speed_xr.txt` | `game_speed.log` lines: XR frames/s and game ticks every 5 s. |
| `.../startup_head.txt` | First 25 lines of `startup.log` (runtime, eye size, session states). |
| `docs/riga_runs/0.1.6_2026-11-12_210328/` | The 0.1.6 run's `startup.log` head and `game_speed.log`. |
| `docs/riga_runs/fpsvr/History_<unix>.csv` | fpsVR per-second rows from RigA, decoded (RigA local time, GPU ms, CPU ms incl. waits, GPU %, fps, raw bytes). |
| `docs/riga_runs/fpsvr/phase_summary.txt` | fpsVR averaged over each logged ON / OFF / PRIVATE / DIRECT phase. |
| `docs/riga_runs/diff_0.1.6_to_0.1.26.diff` | Section 6. |

Run to fpsVR file: 0.1.6 alt `1794516299`; 0.1.15 `1794645634`; 0.1.16 `1794648991`; 0.1.21 `1794666396` (starts
after that run's phases); 0.1.22 `1794676758`; 0.1.23 `1794730990`; 0.1.24 `1794750171`; 0.1.25 `1794750873`;
0.1.26 `1794751478`. `1794642813` is a 2026-11-14 07:53 start without VR.

Originals on RigB (not in git):

```
RigB: C:\VRLab\evidence\EnshroudedVR\2026-11-14\riga_<yyyymmdd_hhmmss>_EnshroudedVR_logs_*.log
RigB: C:\VRLab\evidence\EnshroudedVR\2026-11-15\riga_<yyyymmdd_hhmmss>_EnshroudedVR_logs_*.log
RigB: C:\VRLab\evidence\EnshroudedVR\2026-11-14\fpsvr\History_*.json / .bin
RigB: C:\VRLab\evidence\EnshroudedVR\2026-11-15\fpsvr\History_*.json / .bin
```

On RigA the mod writes `EnshroudedVR\logs\` in the game folder; they come to RigB with `lab.py EnshroudedVR riga_logs`
and `riga_fpsvr`. RigA's watcher sends only .log / .txt / .ini / .dmp (and fpsVR .json / .bin), so the mod's .jsonl
event logs (pass timing, submit timing per batch) exist only for RigB runs.

## 8. What is ready but held

0.1.27 is built on RigB, not committed and not handed off: a third Stereo choice "Alternate eye (fast)" (the game
renders one eye per frame, no rebuild; `forkNoRebuild`), with the ON / OFF phases off by default. It is a workaround,
not a fix. Waiting for the review and Steve.
