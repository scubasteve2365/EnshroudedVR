# Reverse engineering notes

Every address, offset, hash and function the fork relies on: what it is, how it was found, the game build, and whether
it is **verified live** (seen working in a launch, with the evidence path) or **static only** (read from code or a
disassembly).

momotori's own addresses live in `source/vrmod/include/evr/game_build.hpp` and `source/vrmod/config/profiles/build<id>.json`.
This file is for the fork's own findings and for what we learn about his.

## Game builds

| Steam build | Date | enshrouded.exe SHA-256 (prefix) | TimeDateStamp | SizeOfImage | momotori release | Fork status |
|---|---|---|---|---|---|---|
| 26430625 | 2026-11-05 | `5d9ef2f140b8` | 1793791052 | 44298240 | 0.9.22 | Built and unit tested 2026-11-07, not launched |

Source for the row: `game_build.hpp` at upstream commit `8ce1559`. RigB check 2026-11-07: Steam appmanifest buildid
26430625, `enshrouded.exe` sha256 `5d9ef2f140b8ed49e30dbee655841b89d08baec20f799a1817e171a18a850c77`, equal to
`config/profiles/build26430625.json` (verified by hash, game not launched).

## Known starting points (static only, from the 0.9.22 source)

| Item | Where in the source | Note |
|---|---|---|
| Third person (TPS) view anchor | `hooks/root_camera_bridge.hpp` (`renderAnchor`), `include/evr/camera_mode.hpp` (`padStyle == 2`) | Head view rides the game's third person camera. The seated camera work starts here |
| DLSS evaluate observer | `hooks/dlss_eval_observer.hpp` | Whether each eye has its own DLSS history is not verified |
| Online sync switch | `include/evr/auto_start.hpp` line 156, `hooks/online_sync.hpp` line 31 | `EVR_ONLINE_SYNC=1` when `[Online] Sync=1` |
| Update notice | `layer/mod_update_check.hpp` | Skipped with `EVR_UPDATE_NOTICE=0` |
| Re-match tools for a new game build | `tools/match_functions.py`, `apply_rematch.py`, `shift_rematch.py` | Python 3, `pefile`, `capstone` |

## Earlier lab work

Session 1 (before momotori added TPS in 0.9.15) found a seated camera path in the cutscene camera anchor. Searched RigB
on 2026-11-07: no Enshrouded folder under `C:\VRLab\games` or `C:\VRLab\evidence`, and no lab repo commit names
Enshrouded. Only reference copies of momotori's and ivannikoffm's repos are in `C:\VRLab\reference\stars`. Notes not found.

## Findings log

Newest first. Format: date, game build, what, how found, verified live or static only, evidence path.
Evidence folder for 2026-11-07: `C:\VRLab\evidence\EnshroudedVR\2026-11-07` (RigB). For 2026-11-09: `C:\VRLab\evidence\EnshroudedVR\2026-11-09` (RigB).

- 2026-11-10, build 26430625: **static search for the game's own frame pacing (reference v1.9 section 7), static only.**
  `fork/pacing_scan.py` over `enshrouded.exe`: 262 float and double constants matching tick values in `.rdata`/`.data`,
  872 RIP-relative uses in `.text`. Almost all are packed vector maths (`mulps`, `addps`, `vfmadd213sd` with 1/120, which
  is a polynomial term), not timing: 1/60 is used only by two `mulps` (0x140928c6c, 0x14092bfaf), 12.5 only by `subps`,
  1/72 and 144 by none as scalars. One scalar compare against 60.0f at 0x140bf3852 (`comiss xmm0, [0x1413d5288]`) reads a
  float from a structure before unrelated maths; not a frame-time check as far as read. No frame-time against tick-time
  compare found. Strings that matter: the reflected type `DaytimeSync` with fields `ecsTime`, `gameTime`, `gameTimeScale`
  (at file offset 0x151c9c8, the engine's own clock and its scale), `vsync`, `vsyncIntervalValue`, `fpsCap`,
  `isFpsCapAvailable`, `deltaTime`, `fDeltaTime`. No `timeScale` / `fixedStep` / `targetFrameRate` names. Evidence:
  `evidence\EnshroudedVR\2026-11-10\pacing_scan.txt`. Not verified live: whether `gameTimeScale` ever moves from 1.

- 2026-11-09, build 26430625: **R3 eye-mismatch series, inconclusive in the start vault.** One setting per launch in
  `local_settings.json`, static view, 14 half-size pairs each, `fork/eye_mismatch.py` (after removing parallax, per tile) and
  the left eye's change against the baseline. `evidence\EnshroudedVR\2026-11-09\r3\r3_results.txt`:

  | Case | Mismatch MAD (grey levels) | Picture change against baseline |
  |---|---|---|
  | baseline | 1.01 | 0 by definition |
  | baseline2 (nothing changed) | 0.99 | 1.11, the noise floor |
  | contactShadows Disabled | 0.99 | 1.14 |
  | ssao Disabled | 0.99 | 1.44 |
  | reflections Performance | 1.03 | 1.32 |
  | dynamicGi Performance | 1.01 | 1.13 |
  | fog Low | 0.97 | 1.33 |
  | bloomStrength bf800000 (-1) | 1.17 | 3.24 |

  No setting lowered the mismatch. Contact shadows and GI did not change the picture above noise here, so the vault
  cannot test them; the file names for the lowest reflections and fog values are guesses (`Performance`, `Low`) and were not
  confirmed in the game's menu. `MotionBlur`, `FilmGrain` and `Chromatic` do not appear in `enshrouded.exe` or in its settings.
  `ScreenSpaceReflections` does exist. Needs an outdoor scene with water and fog. Display names differ from file names
  (file `High` shows as Quality).
- 2026-11-09: the game's Display menu shows V-Sync Off after the first-run path. Automatic recenter live: `auto_recenter`
  frame 8243, focused_seconds 5.0, `view_reset` reason auto.
- 2026-11-09, build 26430625: **native stereo on the 144 Hz virtual display at 100% resolution.** Virtual Display Driver
  `\\.\DISPLAY9` 1920x1080 at 144 Hz, primary; null driver `displayFrequency` 144, per eye 3432x2984, which SteamVR scales
  to about 4200x3652 (`native_view_resolution_initialized` 4200x3652 `render_scale` 1.0; eye pair pictures 4188x3652 after
  the 8 px trim of `stereo_check.py`). Bug report: 955 of 955 frames both eyes, 31.8 fps, median 30.5 ms, p99 72 ms,
  predicted display step median 28.1 ms (GPU limited). Stereo script: vertical median 0.00 px, max 0.15 px; full-size pair
  12192 near +34 px, far +4 to +7 px. Evidence: `stereo_check.txt`, `launch1_logs`.
- 2026-11-09: **first run path live.** With `Saved Games\keen games\Enshrouded\local_settings.json` removed, the loader's
  seed (`fork/fork_game_settings.hpp`, the file the game wrote on RigB on 2026-11-07) was accepted by the game: world loaded,
  file afterwards vsync false, enableHdr false, fpsCap 0. Evidence: `launch1_loader.log`, `local_settings_after_first_run.json`.
  On 2026-11-07 the file did not exist until the game wrote it during launch 3, so the first VR start changed nothing.
  `graphics.fpsCap` default is 0; a cap above 0 is covered by the unit test only.
- 2026-11-09: `liveFrame.hands.focused` (`include/evr/motion_actions.hpp`) stays 0 in controller VR on the null driver
  (every row of the bug report's hands.csv), although OpenXR's session is at state 5 (`native-xr/openxr.jsonl`). Do not use
  it as the session focus. Added `evrForkSessionFocused` (layer) over the client's real `state`.

- 2026-11-07, build 26430625, offline fork build (hooks dll `04459d23...`): **DLSS has one instance per eye.** The mod's
  `upscaler_context_snapshot` (pairs 10 and 300) shows `kind` 2 (DLSS; FSR and XeSS pointers 0) on the flat view and
  both eye views, and three different DLSS contexts and NGX feature handles: flat `0x1001e8c3f78` / `0x1eb6a604070`,
  left `0x1001e8c4068` / `0x1eb6a9e3dd0`, right `0x1001e8c4158` / `0x1eb6a9e8830`. The NGX parameter object
  `0x1e9c5ff05f0` is shared (it only carries settings). Separate feature handles = separate DLSS instances, so separate
  temporal history: verified live that the handles differ; that each handle keeps its own history is how NGX works,
  not measured here. Offsets (view+0xf38 kind, context+0xe0/+0xe8) are momotori's (`hooks/view_resource_probe.cpp`
  1534, `hooks/dlss_eval_observer.hpp`). Evidence: `launch3_logs\world-1-vr\view-resource-probe.jsonl`.
- 2026-11-07, build 26430625: **native stereo verified in controller VR TPS on the null driver.** Bug report capture
  (L3 in the start menu) wrote 51 eye pairs, each one file per XR frame (`pair-<frame>.jpg`, both eyes from the same
  frame); `frames.csv` says `eyes_drawn` 3 (both eyes) on all 1298 frames. `fork/stereo_check.py` (phase correlation
  per 256 px tile): vertical offset median 0.00 px, max 0.86 px; horizontal xL-xR far ceiling +1.4 px, far wall +3.8 px,
  near floor and character +28 px on the full-size pair 16443 (3348x2922 per eye); half-size pairs 16939 and 17462
  agree (near +9 and +11 px, far about 0 to 3 px). Near objects shift the right way. Evidence: `stereo_check.txt`,
  `bugreport\bug-report\screenshots`.
- 2026-11-07: frame pacing on the null driver (not a real timing, lab rule): 1298 frames in 29.93 s = 43.3 fps,
  median 21.1 ms, p99 35.0 ms, RTX 4090, render scale 0.8, null driver set to 3432x2984 at 144 Hz. PresentMon gave
  nothing (`lab.py fps`: "is this account in Performance Log Users?").
- 2026-11-07: **offline proven live.** `vulkan.jsonl`: `{"event":"mod_update_check","skipped":"off in this fork"}`;
  `view-resource-probe.jsonl`: `pad_mode_enabled ... "online":false`, `pad_host_parts "online":false`. loader.log:
  `settings: VR=1 Sync=0`. netstat during play (`l3_netstat.txt`): the game's only TCP connection was to
  128.140.56.8:443 (Hetzner, `static.8.56.140.128.clients.your-server.de`, the game's own backend, not the mod);
  nothing to api.github.com (140.82.114.5). Session started as "Offline" in the game's session mode screen.
- 2026-11-07: **launch 1 hang (not understood, did not repeat).** First VR start of the game on RigB: 10 game frames,
  then the main thread waited forever inside SteamVR's `vrclient_x64.dll`, called from `evr_diagnostic.dll`; 0 % CPU,
  window not responding, no compositor connection from the game in `vrcompositor.txt`. The SteamVR dashboard was up
  (Steam sign-in page) during that start. Launch 3, same build, with the dashboard hidden first (`vrcmd --hidedashboard`)
  went straight through. A desktop start (launch 2) in between created no game settings file, so that was not the cause.
  Likely the dashboard holding the OpenXR session at its start; not proven. Evidence: `hang1_threads.jsonl`,
  `launch1_logs`, `hw1.png` (dashboard).
- 2026-11-07: flow to gameplay with a pad on RigB: main menu A (PLAY), A (Start a session), A (My World 1, Steam save),
  Session mode "Offline" preselected, A (Start). VR begins about 2 minutes after the menu; a "First Flameborn reward
  items" pop-up shows once (B closes it). Start menu shows momotori's "controller VR" box (RT, D-pad, LT, R3, L3).

- 2026-11-07, build 26430625: RigB install matches momotori's build profile by exe sha256. Verified by hash, not launched.
