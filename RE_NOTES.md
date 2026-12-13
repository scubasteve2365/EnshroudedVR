# Reverse engineering notes

> Alternate eye slowdown on RigA: independent review brief in [docs/ALT_EYE_SLOWDOWN_BRIEF.md](docs/ALT_EYE_SLOWDOWN_BRIEF.md) (2026-11-15). Probe builds are on hold until the review is done.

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

- 2026-11-10, build 26430625: **game speed holds at 72, 90 and 120 Hz in VR, in every stereo mode, with the game's defaults
  and with the mod's settings (`STANDARDS.md` "Build 1 baseline"). 24 of 24 pass, every window 1.0000.** Conditions for every row:
  VR, focused session (state 5, after the automatic recenter), RigB fake headset (null driver, 3432x2984 per eye) on the
  144 Hz virtual display with the SteamVR rate set as shown (SteamVR's own log: `Updated HMD Prop_DisplayFrequency_Float`
  to 72, 90 and 120 at 13:41, 14:03 and 14:24), mod at 100% resolution, DLSS Quality, standing still in the start vault of
  a new offline world on RigB's VR Lab Steam account. Each case is a fresh launch; the first case at each rate (native, game
  defaults) follows a SteamVR restart. "Game defaults" = the game's own VSync left on (`[Fork] GameVsync=1`, lab test
  switch; settings file `vsync: true` checked after the start) with HDR off (the mod must turn HDR off, momotori found VR
  stops with it on). "Mod settings" = VSync off. Stereo mode from the loader's `AlternateEyes` value and the layer's
  `eye_warp_enabled` / `afw_own_queue` events. Evidence: `evidence\EnshroudedVR\2026-11-10\speed\speed_results.jsonl`
  and the per-case `*_openxr.jsonl`.

  | Rate | Stereo mode | Settings | Game s per real s (2 windows of 20 s) | Ticks per s | Pass |
  |---|---|---|---|---|---|
  | 72 Hz | Native (both eyes) | Game defaults (game VSync on) | 1.0000, 1.0000 | 59.999, 59.999 | yes |
  | 72 Hz | Native (both eyes) | Mod settings (game VSync off) | 1.0000, 1.0000 | 59.999, 59.999 | yes |
  | 72 Hz | AlternateEyes=1 | Game defaults (game VSync on) | 1.0000, 1.0000 | 59.999, 60.000 | yes |
  | 72 Hz | AlternateEyes=1 | Mod settings (game VSync off) | 1.0000, 1.0000 | 60.000, 59.999 | yes |
  | 72 Hz | AlternateEyes=1, EyeWarp=1 | Game defaults (game VSync on) | 1.0000, 1.0000 | 59.999, 59.999 | yes |
  | 72 Hz | AlternateEyes=1, EyeWarp=1 | Mod settings (game VSync off) | 1.0000, 1.0000 | 59.999, 59.999 | yes |
  | 72 Hz | AlternateEyes=1, EyeWarp=2 | Game defaults (game VSync on) | 1.0000, 1.0000 | 60.000, 60.000 | yes |
  | 72 Hz | AlternateEyes=1, EyeWarp=2 | Mod settings (game VSync off) | 1.0000, 1.0000 | 59.999, 59.999 | yes |
  | 90 Hz | Native (both eyes) | Game defaults (game VSync on) | 1.0000, 1.0000 | 59.999, 59.999 | yes |
  | 90 Hz | Native (both eyes) | Mod settings (game VSync off) | 1.0000, 1.0000 | 59.999, 60.000 | yes |
  | 90 Hz | AlternateEyes=1 | Game defaults (game VSync on) | 1.0000, 1.0000 | 59.998, 59.999 | yes |
  | 90 Hz | AlternateEyes=1 | Mod settings (game VSync off) | 1.0000, 1.0000 | 59.998, 59.999 | yes |
  | 90 Hz | AlternateEyes=1, EyeWarp=1 | Game defaults (game VSync on) | 1.0000, 1.0000 | 59.999, 59.999 | yes |
  | 90 Hz | AlternateEyes=1, EyeWarp=1 | Mod settings (game VSync off) | 1.0000, 1.0000 | 59.998, 60.000 | yes |
  | 90 Hz | AlternateEyes=1, EyeWarp=2 | Game defaults (game VSync on) | 1.0000, 1.0000 | 59.999, 59.999 | yes |
  | 90 Hz | AlternateEyes=1, EyeWarp=2 | Mod settings (game VSync off) | 1.0000, 1.0000 | 59.999, 59.999 | yes |
  | 120 Hz | Native (both eyes) | Game defaults (game VSync on) | 1.0000, 1.0000 | 59.999, 60.000 | yes |
  | 120 Hz | Native (both eyes) | Mod settings (game VSync off) | 1.0000, 1.0000 | 59.999, 60.000 | yes |
  | 120 Hz | AlternateEyes=1 | Game defaults (game VSync on) | 1.0000, 1.0000 | 59.999, 59.999 | yes |
  | 120 Hz | AlternateEyes=1 | Mod settings (game VSync off) | 1.0000, 1.0000 | 59.999, 60.000 | yes |
  | 120 Hz | AlternateEyes=1, EyeWarp=1 | Game defaults (game VSync on) | 1.0000, 1.0000 | 59.998, 59.999 | yes |
  | 120 Hz | AlternateEyes=1, EyeWarp=1 | Mod settings (game VSync off) | 1.0000, 1.0000 | 59.999, 59.998 | yes |
  | 120 Hz | AlternateEyes=1, EyeWarp=2 | Game defaults (game VSync on) | 1.0000, 1.0000 | 59.999, 60.000 | yes |
  | 120 Hz | AlternateEyes=1, EyeWarp=2 | Mod settings (game VSync off) | 1.0000, 1.0000 | 59.999, 59.998 | yes |

  Also 144 Hz, native, mod settings, earlier launch: 59.998 and 59.999 ticks/s, 1.0000 (`probe144_native_mod.json`).
  Not verified: a real headset (the fake one paces differently, `TESTING.md` "Performance and measurement"), 144 Hz with game defaults, flat play, other
  scenes, and a player who changes VSync in the game's menu during VR.
- 2026-11-10, build 26430625: **game speed log live** (`fork/fork_game_speed.hpp`; `TECHNIQUES.md` "Stability, reverse engineering and logging"). The hooks
  library finds the 60 Hz tick clock by its layout on a background thread (22 to 24 copies, read only), then every 5 s
  writes `game_speed` to the start's jsonl and a plain line to `EnshroudedVR\logs\game_speed.log`. Headset rate from
  OpenXR's own display period (`evrForkHeadsetPeriod`, the client's shortest `predictedDisplayPeriod`). Evidence:
  `evidence\EnshroudedVR\2026-11-10\game_speed_run3.log`, `speedlog2\*_game_speed.log`, `speedlog\launch_logs`.
  | Situation | Log line (verbatim) |
  |---|---|
  | Normal play, 144 Hz fake headset | `game speed 1.000 game s per real s; 60.03 ticks/s, tick 16.667 ms; 22.3 XR frames/s, headset 144.0 Hz; over 5.0 s` |
  | Pause menu open | `game speed: paused (no game ticks in 5.0 s); 31.7 XR frames/s, headset 36.6 Hz` (before the period fix) |
  | Window a pause started or ended in | `game speed: partly paused (the game stopped or started in this 5.0 s); 14.14 ticks/s; ...` (no warning) |
  | V-Sync turned on in the game's Display menu during VR | `game setting changed during VR: vsync false -> true, frame cap 0 -> 0 (VSync or a frame cap paces the game in VR; the mod turns them off at the next start)` |
  The game writes `local_settings.json` the moment a menu value changes (19:03:42, same second as the toggle), so the
  log watches that file each window. The first build warned falsely on windows a pause began or ended in (0.15, 0.51,
  0.85); fixed by marking a window where the ticks stood still for over 0.5 s as partly paused. A real off-speed warning
  is unit tested only (no safe way found to slow the game's tick in the lab). Time scale: `DaytimeSync.gameTimeScale`
  not located, logged as null. The mod logs a VSync change but does not turn it back off mid-session (`TECHNIQUES.md`
  "Windows, aspect and game settings" asks for that; not done, waiting for Steve).
- 2026-11-10, build 26430625: **default keyboard bindings (Preset A), read from the game's Keyboard & Mouse Bindings
  pages in VR** (`speedlog\keys_*_stack*.png`). Used: W A S D, arrows, Space, Shift, Ctrl, Alt, Tab, Esc, Enter, Delete
  (Delete save data, Delete item), Page Up / Page Down (camera zoom, menu scroll), F1 (Feedback, Show Tutorial, Alt+F1),
  0 to 9, letters B C E F G H I J L M N O P Q R T U V X Y Z, mouse buttons and wheel. Not seen in any row: Insert, Home,
  End, Pause, Scroll Lock, F2 to F12, numpad. A few rows between screenshots were not seen, so "free" is not verified for
  every row. The exe's key list includes Insert, Home, Page Up/Down, Pause, Scroll Lock, F1 to F12 and Numpad0 to 9, so
  a player can rebind them. momotori binds no player keys (F8 only with EVR_CAPTURE_KEY=1).
- 2026-11-10: **the mod does not log game speed yet** (`TECHNIQUES.md` "Stability, reverse engineering and logging"). What adding it takes:
  1. Find the clock from inside the game without a memory scan: the code that writes the tick counter (read-only probe:
     a page-guard or data-breakpoint style watch is too invasive; better a static search for the writer through the
     reflected `DaytimeSync` serializer and its callers), giving a function to hook or a pointer path. About one RigB block.
  2. A fork file that, every 5 s while VR runs, logs game s per real s (ns clock against QueryPerformanceCounter), ticks
     per second and tick length (16.667 ms, fixed), headset rate and XR frames per second (the layer already has
     `predictedDisplayPeriod` and its frame count), and `gameTimeScale` once found; plus a plain-words warning when a
     settled window is more than 5 % off. Small.
  3. VSync or frame cap changed during VR: the mod only sets them in the settings file before the game starts. Catching a
     change made in the game's menu needs the game's settings object in memory (reflected names `vsync`, `fpsCap`) or a
     hook on its apply; not found yet. About one block.
  The temporary probe used here (`fork/clock_probe.py`, `fork/speed_series.py`) runs outside the game and only reads its
  memory; it is not part of the package.
- 2026-11-10, build 26430625: **the game's clock (verified live).** The game simulates in fixed 60 Hz ticks. Its clock is
  three u32 tick counters (ticks, ticks - 1, a third) followed by an int64 game time in nanoseconds = ticks x 16 666 667 ns.
  Found read-only by `fork/clock_probe.py`: memory diff of advancing values, then the game's pause menu: these stop when
  paused and run at 59.97 to 60.1 ticks per real second when playing; rate before and after the pause equal. In that
  launch at `0xbddcccd588` (a low private region; stack-like, moves per launch), so each launch finds it again by that
  layout (`clock_probe.py measure`) and keeps the copy whose ticks and nanoseconds agree; copies on the stack pass too and
  read the same within 0.3 %. Game speed = ticks per second / 60. Where the reflected `DaytimeSync.gameTimeScale` lives is
  not found yet.
- 2026-11-10, build 26430625: **static search for the game's own frame pacing (`TECHNIQUES.md` "Windows, aspect and game settings"), static only.**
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

## Mod menu (fork), build 26430625, 2026-11-10

- **The hooks DLL runs from a numbered copy.** `loader/loader.cpp` ~180 copies `EnshroudedVR\bin\evr_hooks.dll` to
  `EnshroudedVR\run\evr_hooks_<n>.dll` and loads that, so `GetModuleHandleW(L"evr_hooks.dll")` finds nothing. The menu
  (in `evr_diagnostic.dll`) now walks the loaded modules (`K32EnumProcessModules`) and takes the newest one that
  exports `evrForkRequestRecenter`; it checks every 2 s and hands over the saved values when a new copy appears
  (`mod_menu.log`: `hooks library found` at the main menu and again when the world loads). Verified live (menu3:
  `recenter requested`; before the fix: `recenter menu only`).
- **World scale.** momotori's `game::stereoCameras` places each eye at
  `cameraPosition(rootCamera, rotate(orientation, eyeOffsetMetres), anchor.worldUnitsPerMeter)`; the fork sets
  `worldUnitsPerMeter = 1 / scale`. It must be set after `anchor=sceneryAnchor(anchor);` in
  `hooks/view_resource_probe.cpp`: in pad third person (`rootCamera::mode==2`) `rootCamera::renderAnchor(...)` replaces
  the whole anchor, and a value set before that has no effect (verified: worldscale run, near parallax +20.0 px all
  through a 30 s capture that went to 50%). After the move (worldscale2, one capture, view still, keyboard only):
  100% near +17.8 px, 50% near +40.0 px, middle +0.1 to +5.0 px, vertical 0.01 px, then stepping back down as the
  menu returns to 100%. momotori's extras that need scale 1 (`alternateEyes::worldMotion`, the stale-eye pose, the
  motion-controller visuals) switch themselves off at other scales; the shared culling camera is built from the
  unscaled head and views, so at small scales the outer edge of each eye could cull early: not seen, not measured.
- **Comparing separate bug-report captures is not valid.** The pad presses that start a capture move the character, so
  three captures at 100 / 50 / 100% gave near parallax 8.8 / 16.0 / 16.7 px with nothing to do with scale (menu3).
  Change the setting inside one capture, by keyboard (`fork/world_scale_test.py`).
- **HUD tab.** `layer/native_xr.hpp` builds `UiQuadPlacement` and calls `xr.markUiRendered(frame, placement)`; when the HUD
  has no split parts the fork sets mode (Fixed: level pose from the last recenter; Follows head: head pose each frame;
  Hidden: 1 mm wide), width 2 m x size, distance, and offsets along the pose's right and up. Logged per change
  (worldscale2: `HUD quad placed: Fixed / Follows head / Hidden`). The start vault shows no HUD in RigB's Headset
  Window, so the look is not verified. On the null driver the head pose is the origin (centre 0, 0, 0).
- **Load buttons** use momotori's `recommend::applyGame` plus `autostart::applyVr` plus the fork's frame limit off on
  `local_settings.json`; changes apply at the next game start (menu3 log lists each changed key).
- Evidence: `C:\VRLab\evidence\EnshroudedVR\2026-11-10\menu1`, `menu2`, `menu3`, `worldscale`, `worldscale2`.

## RigA hang on 0.1.1 (2026-11-12)

- Steve's 0.1.1 start on RigA, 10:55 RigA time (`C:\VRLab\evidence\EnshroudedVR\2026-11-12\riga_20261112_111216_EnshroudedVR_logs_startup.log`
  and `_loader.log`): loader fine (game build accepted, render settings, OpenXR prepared, waiting for a world), then the
  game's presents stop at 31 and stay there for the 55 s until he closed it. No `xrCreateSession ...` line, no OpenXR call
  running for 2 s, no dialog on the desktop. On RigB the same build creates the session at present 30 to 31 and runs on.
  So on RigA the game's render thread blocks in the mod's session setup at present 31 (`layer/screen_xr.hpp`, presents 30:
  `runtimeGpu`, `createLiveNativeXr`: validateGpu, OpenXrClient init, xrGetSystem / graphics requirements) before
  xrCreateSession, in a call the startup log does not time. Build 1 (no fork code) stopped the same way on RigA, so the
  cause is in momotori's start path or RigA's setup, not the fork's menu. Cause **not found yet**.
- 0.1.2 adds, to see it on RigA's next start: `logs\previous_start.log` (the previous start's loader log, OpenXR log and the
  end of vulkan.jsonl, copied as text at the next start), the PC's implicit OpenXR and Vulkan layers in loader.log, and hang
  stacks in startup.log (every thread, module+offset, when presents stand still 15 s; off with `EVR_FORK_HANG_STACKS=0`).
  Proven on RigB with `[Environment] EVR_FORK_TEST_STALL=900` (present 900 sleeps 25 s): the dump named the present thread
  in `evr_diagnostic.dll` under `SteamOverlayVulkanLayer64.dll` and `enshrouded.exe`, and the game ran on after
  (`C:\VRLab\evidence\EnshroudedVR\2026-11-12\hang_stacks_test\startup.log`). RigB's implicit Vulkan layers: RenderDoc, Steam
  overlay, Steam Fossilize; no implicit OpenXR layers.

- 2026-11-12, low C drive on RigA (Steve): 0.1.3 logs memory and disk at each start and at a hang dump: `memory: RAM free, commit, commit limit, pagefile about, disk free C: and the game drive`. RigB, 32 GB RAM, pagefile on C 8.5 GB at start: at VR start commit 18.9 of 40.3 GB; in a world in VR (RigB clock 11:57) commit 42.4 of 43.3 GB, and Windows had grown the pagefile to 11.5 GB (C free 302.5 to 297.0 GB). So Enshrouded in VR needs the pagefile to grow on a 32 GB PC; on a full C drive it cannot, and the commit limit is reached. Fits RigA's hang; not verified on RigA (RigA's RAM and free space not known yet). Evidence: `C:\VRLab\evidence\EnshroudedVR\2026-11-12\memory\startup_rigb.log` (start line), numbers above read with the same code. fpsVR on RigA: no Enshrouded session on 2026-11-12, only Rift Apart, Ori and Cuphead, which ran fine.

## Alternate eye after Rift Apart's guide, block 1: flicker in real alternation (2026-11-13, RigB clock 21:29 to 21:50)

- Guide copied to `docs/Alternate_Eye_Depth_Rebuild_Guide_RiftApart.md` (Rift Apart VR, MIT). Where we stand against its
  steps: 1 to 4 momotori (native, plain alternate eye, depth and motion from DLSS, both cameras each frame); 5 = mode 2
  (momotori: from the drawn eye, his own-history colour in the holes); 6 and 7 = fork mode 3 (own picture first, object
  motion carried); 8 in part ("nearer wins" with the 7 % margin, in the check only); 10 = momotori's `eye_motion_fix`
  (the object part of DLSS's motion doubled for the two-frame history); 9 not looked at.
- New lab tool for flicker as the headset gets it: `fork/fork_seq_capture.hpp` (in momotori's afterCopy and afterWarp: the
  right eye's final picture, consecutive frames, centre crop 1400 x 1400, armed by `native-xr/fork-seq.request`) and
  `fork/flicker_test.py` (native, then Stereo switched live; standing still in the start vault; 24 frames). Scores:
  step = mean change from the frame before; flip = change against the mean of both neighbours (a frame that flips
  against both; smooth animation cancels), overall and on the brightest 2 % of pixels.
- **Mode 3 never rebuilt in real alternation before this block**: momotori's `dlssEval::depthNotes`
  (hooks/dlss_eval_observer.hpp) only switched on for EVR_EYE_WARP 1 or 2, so with 3 there was no depth and no rebuild
  (`warp_by_the_mod:false`, `eye_warp_keep_missed`). Every earlier mode 3 number came from the same-moment check on native
  frames. Fixed: 3 accepted.
- Results, flip on the brightest 2 % (native of the same launch in brackets); overall flip after the slash:

  | | run a | run b | nearest texel (EVR_EYE_WARP_SHARP=4, new option) |
  |---|---|---|---|
  | mode 2 (momotori, the Stereo row) | 2.48 (0.74) / 0.36 | 2.59 (0.76) / 0.40 | 2.86 (0.81) / 0.42 |
  | mode 3 (own picture first) | 3.02 (0.74) / 0.54 | 3.31 (0.88) / 0.58 | 2.98 (0.78) / 0.55 |

  Native overall flip 0.35 to 0.41. Run-to-run spread about 10 %.
- Mode 2 flickers only on bright things, about 3.4 times native: the thin gold trim on the pillars (shine that differs
  between the eyes, taken from the other eye: the guide's step 5 problem) and the character's head and hair edges. Flicker
  map: `C:\VRLab\evidence\EnshroudedVR\keep\flipmaps_native_mode2_mode3.png` (red = flip).
- **Why mode 3 is worse here** (run 20261112-214749, standing): each rebuilt frame matches its own source, the right eye
  drawn one tick before (mean difference 0.33 to 0.34), but drawn right eyes two ticks apart differ by 0.69 to 0.83 while
  standing still (fire, embers, the character's idle movement, DLSS noise). So mode 3 shows old content every other frame
  and everything that changes judders at half the frame rate. Nearest-texel sampling changed nothing: not the filter.
- Next: the guide's step 8 as the combination: per pixel the own picture where the surface stayed the same, the drawn eye
  where content moved or changed (own picture differs clearly from the drawn eye's warped colour), threshold scored with
  flicker_test in real alternation; then step 9 (gaps and edges).

## Alternate eye after Rift Apart's guide, block 2: the drawn eye itself is unstable (2026-11-13, RigB clock 21:55 to 22:20)

- momotori's history settings in real alternation (mode 2, flip on the brightest 2 %, native of the same launch in brackets): EVR_EYE_WARP_HISTORY_BOX=0 3.02 (0.74), BOX=1 2.79 (0.82), BOX=3 2.80 (0.80), HISTORY_MIX=0.3 2.84 (0.78); his default 2.48 to 2.86. None helps.
- Split by frame: in mode 2 the drawn frames stand out from their neighbours more than the rebuilt ones (flip on bright pixels 4.05 drawn against 2.16 rebuilt).
- **Drawn frames are half as stable in alternation**: frames two ticks apart differ by 0.41 in native and by 0.73 to 0.80 between drawn right eyes in alternation (standing still, same launch). So a large part of the flicker is made before any rebuild: the game's own temporal work (DLSS history, which in alternation is two ticks old and fed momotori's motion fix; GI and fog reprojection; reflections) sees one eye only every other tick.
- Next: find which effect makes the drawn eye unstable, as the R3 test did for eye mismatch: in alternation, change one game setting at a time live (volumetric fog, GI, reflections, AO, DLSS mode / DLAA) and score drawn-frame stability (two ticks apart) and bright flip; then fix that effect's history for alternation (or turn it off in Alternate eye) before tuning the rebuild further.

## Alternate eye block 8: movement, mode 2 against mode 3 (2026-11-13, RigB clock 00:50 to 01:20, camera idle movement off)

- `fork/move_test.py`: one start per method; native standing, native turning (right stick 0.3 held while 48 frames are captured), then Alternate eye (live, by request file) standing and turning. Bright flip:

  | | run 1 standing / turning | run 2 standing / turning |
  |---|---|---|
  | native (mode 2 start) | 0.79 / 7.84 | 0.70 / 8.28 |
  | mode 2 | 0.80 / 4.58 | 0.90 / 6.77 |
  | native (mode 3 start) | 0.81 / 7.80 | 0.77 / 8.35 |
  | mode 3 | 7.56 / 4.53 | 9.09 / 5.98 |

- **Mode 2 standing is at native level** (0.80 to 0.90 against 0.70 to 0.81). **Mode 3 in real alternation is broken even standing** (7.6 to 9.1): a bug in its live path (switched on during play, or its kept pictures and object motion), not a tuning question; it stays lab only.
- Turning is not comparable with this score: flip grows with the motion per frame and Alternate eye runs about 50 fps against native's 30, so it looks better than native. A rebuilt-against-drawn ratio of flip is 1.00 by construction (a rebuilt frame that sticks out makes its drawn neighbours stick out the same) and was dropped. Turning needs a motion-compensated score, or the same-moment check (which is valid again now that the drawn eye is shown to be as stable as native).

## Alternate eye block 7: CORRECTION, the camera moved during the captures (2026-11-13, RigB clock 00:05 to 00:45)

- The game's Accessibility option **Idle Camera Movement** ("Performs a cinematic camera dolly motion when idling", `enableIdleCameraTransition` in `Steam\userdata\<account>\1203620\remote\user_settings.json`) moves the camera after some idle seconds. Every flicker test captured native first (about 25 s idle) and Alternate eye later, when the camera had started to move: captures from the third on lost the character (ab_mf3, ab_mf5 pictures). A direct file edit was undone by the game or Steam Cloud; switched off through the game's own Accessibility menu on RigB's lab account (saved false; the earlier file copy in `2026-11-13/user_settings_before.json`). **Blocks 2 to 6 are not valid**: their 'drawn eye twice as unstable' and the large start-to-start spread came from the moving camera; block 1's mode 2 / mode 3 figures were also taken after the native capture and are suspect.
- Same-start A/B with the camera still (`fork/ab_motion_fix.py`, rows set by `native-xr/fork-set.request`, no key presses; menu keys had once moved the character), 48 frames, two starts. Two apart native / alternate (fix on, off, on again); bright flip the same order:

  | Start | two apart | bright flip |
  |---|---|---|
  | ab_mf7 | 0.44 / 0.37, 0.44, 0.43 | 0.79 / 0.97, 1.08, 0.97 |
  | ab_mf8 | 0.46 / 0.41, 0.41, 0.44 | 0.74 / 1.08, 0.98, 1.19 |

- With a still camera the drawn eye in alternation is as stable as native, and the bright flicker of mode 2 standing is 1.3 to 1.5 times native, not 3.4. momotori's DLSS motion fix makes no difference standing (expected: nothing moves). Steve's 'massive flicker and ghosting' then comes from movement (turning, walking), which these standing tests never covered. Next: mode 2 against mode 3 with the camera still, then controlled movement (a steady camera turn by the right stick, a walk) with the same captures.

## Alternate eye block 6: GI interleaved over six starts; 0.1.10 (2026-11-13, RigB clock 23:36 to 00:00)

- GI High and Performance in turn, six starts, mode 2, 48 frames (`2026-11-13/interleave.txt`); drawn eye two apart native /
  alternate, bright flip native / alternate:

  | Start | GI | two apart | bright flip |
  |---|---|---|---|
  | h1 | High | 0.53 / 1.17 | 0.84 / 2.77 |
  | p1 | Performance | 0.53 / 1.05 | 0.79 / 1.98 |
  | h2 | High | 0.50 / 1.16 | 0.89 / 2.18 |
  | p2 | Performance | 0.49 / 0.63 | 1.02 / 1.57 |
  | h3 | High | 0.55 / 0.71 | 1.14 / 1.82 |
  | p3 | Performance | 0.47 / 1.08 | 0.77 / 2.08 |

  Start-to-start spread (0.63 to 1.17) swamps the setting; bright flip may be a little lower with Performance (mean 1.88
  against 2.26), overlapping. GI is not the main cause. 0.1.10 makes the loader's GI change opt-in ([Fork] AltEyeGi=Performance).
  Lesson: a setting in this game can only be judged within one start, or over many interleaved starts.
- 0.1.10 also brings momotori's pause-menu pad settings to the "momotori's mods" tab: View (third / first person, his RT;
  `evrForkSetThirdPerson` calls his `padSettings::switchStyle`) and View tilt (his D-pad; `evrForkSetTilt`), re-read from the
  ini each time the menu opens because his panel changes them too. RigB: tilt 5 in our menu showed "View tilt: 5°" in his
  pause panel; View First person showed "first person (FPS)" (`2026-11-13/v0110`); both set back. His Reset the view and
  Pitch lock are Recenter and Decoupled pitch on General; his VR bug report stays in his pause menu.

## Alternate eye block 5: CORRECTION, block 4's GI result did not repeat (2026-11-13, RigB clock 23:21 to 23:31)

- dynamicGi Performance written before each start, 48 frames, two runs per mode (`2026-11-13/gi_modes.txt`); loader log: GI not touched (`already as VR wants them`), alternation in every run (frames drawn / rebuilt in turn). Drawn eye two apart native / alternate, bright flip native / alternate:

  | Run | two apart | bright flip |
  |---|---|---|
  | mode 2, a | 0.52 / 0.73 | 0.85 / 2.10 |
  | mode 2, b | 0.47 / 0.78 | 0.81 / 2.66 |
  | mode 3, a | 0.48 / 0.67 | 0.79 / 4.09 |
  | mode 3, b | 0.43 / 0.48 | 0.82 / 3.49 |

- Block 4's GI Performance runs (0.45 and 1.0) do not repeat: with the same setting mode 2 is again at 0.73 to 0.78 and 2.1 to 2.7. Separate starts differ more than the settings do (the start's lighting, possibly the in-game time of day). **The GI conclusion is not proven**; 0.1.9's GI change stays (no fps cost, about 5 % darker) but its benefit is not verified. A setting can only be judged within one start: measure, change it in the game's own menu, measure, change back.
- Mode 3 stays worse than mode 2 (bright flip 3.5 to 4.1 against 2.1 to 2.7).

## Alternate eye block 4: the game's GI High is the flicker source (2026-11-13, RigB clock 22:52 to 23:03)

- Repeated, 48 frames each (`fork/flicker_test.py` with FLICKER_N=48), mode 2, standing in the vault; drawn eye two frames
  apart and bright flip, native / alternate:

  | Run | two apart | bright flip |
  |---|---|---|
  | dynamicGi High, a | 0.46 / 0.74 | 0.78 / 2.00 |
  | dynamicGi High, b | 0.47 / 0.70 | 0.77 / 2.58 |
  | dynamicGi Performance, a | 0.45 / **0.46** | 0.85 / **1.01** |
  | dynamicGi Performance, b | 0.45 / **0.45** | 0.83 / **0.99** |

  With GI Performance the drawn eye in alternation is as stable as native and bright flicker falls to about 1.0 (native
  0.8). The game's High GI keeps a history per view that alternation breaks. (Block 3's 24-frame single runs were too short:
  its "GI + AO" run was noise.)
- 0.1.9: a start in Alternate eye lowers dynamicGi High (or above) to Performance in the loader (applyVr's giQuality, recorded
  and put back at the next start in Native or without VR; [Fork] AltEyeGi=Keep leaves it). RigB: alternate start `dynamicGi
  High->Performance`, the next native start back to High. A live Stereo switch cannot change it (the game reads it at start).
- **GI Performance's cost** (`fork/gi_cost.py`, RigB 4090, eye 4200 x 3652, vault, one launch each): native 30.8 fps with High and with Performance; Alternate eye 51.8 and 52.0. No frame time to gain or lose here. Picture (`C:\VRLab\evidence\EnshroudedVR\keep\gi_high_vs_performance.png`, left High, right Performance): about 5 % darker (mean 24.8 against 26.0), a little less bounce light on the pillars; fires and character the same. Not verified in a headset or outdoors.
- Not done: GI Performance's cost in picture and frame time; a fix of GI's history for alternation instead (momotori's
  gi_reproject); the rebuild itself (bright flip 1.0 against 0.8) can now be tuned on a stable drawn eye.

## Alternate eye block 3: game settings in alternation; momotori's pacing parked (2026-11-13, RigB clock 22:00 to 22:50)

- One launch per variant, one key of local_settings.json changed (`fork/settings_flicker.py`), mode 2, standing in the vault;
  drawn eye two frames apart (native / alternate) and flip on the brightest 2 % (native / alternate):

  | Variant | two apart | bright flip |
  |---|---|---|
  | baseline | 0.40 / 0.81 | 0.75 / 2.48 |
  | antiAliasing Dlaa | 0.46 / 0.91 | 0.74 / 2.74 |
  | ssao Disabled | 0.49 / 0.71 | 0.93 / 2.22 |
  | dynamicGi Performance | 0.42 / 0.65 | 0.82 / 1.90 |
  | reflections Performance | 0.43 / 0.83 | 0.82 / 2.61 |
  | fog Low | 0.49 / 0.72 | 0.90 / 2.60 |
  | contactShadows Disabled | 0.40 / 0.78 | 0.81 / 2.57 |
  | dynamicGi Performance + ssao Disabled | 0.43 / 0.74 | 0.81 / 2.47 |

  The combination is no better than the baseline, so the single GI number was most likely the scene's own variation (the
  character's idle movement and the fire differ from run to run more than the 10 % assumed). Settled: the drawn eye is
  about twice as unstable in alternation in every run (0.65 to 0.91 against 0.40 to 0.49). Not settled: which effect;
  needs longer sequences (48 frames) and each variant twice.
- **momotori's alternate eye pacing parked** (Steve 2026-11-13): the loader forces AfwPacing 0 unless [Fork] MomotoriPacing=1,
  the layer's `evrSetAfwPacing` refuses anything but 0 without `EVR_FORK_MOMOTORI_PACING=1`, and the menu row is shown only
  with the switch. RigB 0.1.8 with `AfwPacing=2` saved: alternate eye ran `afw_pacing ... "pacing":0, "fill_prepared":false`.
  No earlier measurement used it: the lab and player inis left AfwPacing at its default 0 (the plain path; one RigB smoke
  test set the menu row to 1 at 21:25 and the next deploy put the lab ini back before any flicker run).

## 0.1.7: Steve's 0.1.6 session and his list (2026-11-12)

- **0.1.6 worked on RigA** (Steve). His sessions (riga_20261112_210328 logs, fpsVR History_1794515785 / 1794516299; Pimax
  Dream Air, SteamVR 2.18.4, 72 Hz, RTX 5090):
  | Session | Stereo | Eye size (fpsVR maxX x maxY) | Frames per second | GPU per frame (fpsVR) |
  |---|---|---|---|---|
  | 20:36 | Native | 4848 x 4216 | about 37 (afw_pacing frames 18033 to 20733 in 72 s) | 17.1 ms average |
  | 20:44 | Alternate eye (EyeWarp 2) | 4116 x 3580 | 50 to 52 (startup.log, game_speed.log; game speed 1.00) | 13.9 ms average |
  SteamVR's base size is 3960 x 3443; Steve lowered SteamVR's resolution between the two sessions and the eye size did
  drop (4848 to 4116, 28% fewer pixels), so his change reached the mod. 0.1.7 shows it: Performance > Eye size now, and
  startup.log `eye size: W x H per eye (the headset software asks for ..., Resolution N%)`.
- **"VR Now Loading..." before VR** is momotori's design (`layer/screen_xr.hpp`): the title and menus show on a flat plate;
  once a world is found the hooks start the eyes, and the game first has to make each eye's View ready (its lighting and
  streaming, `world_readiness_predicate` / `world_lighting_readiness` in view-resource-probe.jsonl; momotori: "never force
  ready"), then calibrate the eyes. RigB: 9.4 s from world found to the first pair (2 to 7 s readiness, 7 to 9 s
  calibration). Shortening it would mean making the eye Views earlier (during the loading screen): not tried.
- **World scale direction** before 0.1.7: `worldUnitsPerMeter = 1/scale`, so 50% doubled the eye separation (a miniature)
  and 200% halved it (worldscale2 2026-11-10: 50% gave 2.25x the near parallax). Steve's rule (2026-11-12): 300% = you
  3x bigger, the world a miniature; 50% = the world bigger. 0.1.7: `worldUnitsPerMeter = scale`, range 25 to 400%, a saved
  value is turned over once ([Fork] WorldScaleMeaning=2). RigB (C:\VRLab\evidence\EnshroudedVR\2026-11-12\v017, snapshots): character parallax 7 px at 100%,
  20 px at 300%.
- **Stereo during play**: `EVR_EYE_WARP` is now always set at the start (the rebuild prepared), and the hooks export
  `evrForkSetAlternateEyes` flips `alternateEyes::requested` (needs the eye-skip policy of the world, desktopSkip). RigB
  (v017): native 28.8 fps, Alternate eye 48.8, native again 29.0 (Resolution 105% left from a test step), no restart.
- **momotori's mods tab**: his start menu's VR settings (real crouch, crouch depth, swing speed, arm swimming, hit stop,
  snap turn and angle) act only with motion controllers (`controllerUiFixture::liveRequested`), so they are greyed out
  unless [Mode] Style=Motion; his alternate eye pacing is live (`evrSetAfwPacing`). His recommended-graphics button is left
  out (Load best VR performance does it). Duplicates already in our menu, same ini keys: Resolution (RenderScale),
  Sharpening, Decoupled pitch (PitchLock), Stereo (AlternateEyes/EyeWarp), HUD auto-hide (UiAutoHide, Developer tab).
- RigB GPU is an RTX 4090; RigA an RTX 5090.

## RigA black screen: CAUSE FOUND, a lock-order deadlock in momotori's layer (2026-11-12)

- Steve's 0.1.5 start, 19:38 RigA time (C:\VRLab\evidence\EnshroudedVR\2026-11-12\riga_20261112_194926_EnshroudedVR_logs_startup.log): OBS and EOS Vulkan add-ons switched off (log), C++ runtime 14.51.36247.0, same freeze at present 31. The new lock line: `layer lock: owner thread 41828 (alive)`, which is `keen Task-Shader01`.
- Owner stack: evrDestroyShaderModule+0x18c -> deviceFn+0x143 -> vulkan-1.dll -> ntdll critical section wait: holding momotori's global `mutex`, deviceFn called the next layer's vkGetDeviceProcAddr, which went into the Vulkan loader and waited for its lock.
- Render thread: screenXr::present -> runtimeGpu -> SteamVR xrGetVulkanGraphicsDeviceKHR -> vulkan-1.dll (holds the loader lock) -> NVIDIA driver -> evrGetPhysicalDeviceProperties -> waits for `mutex`. ABBA deadlock; every other shader thread then waits in note(). RigB never hit it (timing: on RigA the shader threads destroy modules exactly while SteamVR asks for the GPU; RigB's null driver path may not take the loader lock there). OBS and EOS were not the cause.
- Fix 0.1.6 (layer/diagnostic_layer.cpp deviceFn and instanceFn): copy gdpa/gipa and the handle under the lock, call them after it is released. All other gipa/gdpa calls in the layer already did this. Tested on RigB (C:\VRLab\evidence\EnshroudedVR\2026-11-12\v016: title, world, 32 fps in VR, no stall; ctest 149/158 as before). The deadlock itself is not reproduced on RigB, so the fix is verified only by Steve's next start. Handed to RigA 19:54 RigB time.

## RigA hang on 0.1.4: a lock in momotori's layer (2026-11-12)

- Steve's 0.1.4 start, 17:44 RigA time (C:\VRLab\evidence\EnshroudedVR\2026-11-12\riga_20261112_183124_EnshroudedVR_logs_startup.log): memory fine (C: 54.6 GB free, commit 31 of 94.6 GB, pagefile 63 GB), Windows HDR off, screen 8-bit. Presents stop at 31.
- Hang stacks: the present thread waits in MSVCP140 _Mtx_lock from evrGetPhysicalDeviceProperties+0x5c, called by the NVIDIA driver from SteamVR (vrclient_x64) inside screenXr::present+0x87f (runtimeGpu, xrGetVulkanGraphicsDeviceKHR). The 15 game shader threads wait in note() (vulkan.jsonl) on the same lock (evrCreateGraphics/ComputePipelines). All are momotori's global `mutex` (0x1801D4390 in the /MAP). No thread of the 118 holds it; screenXr::present releases it before the call (disassembly).
- RigA-only Vulkan add-ons: OBS's hook (obs-vulkan64.json, graphics-hook64.dll is in the frozen present call), the Epic Online Services overlay; RigB has neither. Not proven to be the cause.
- 0.1.5: those add-ons switched off for the game while VR runs (each layer's disable_environment; [Fork] KeepVulkanOverlays=1 keeps them); the hang dump prints the lock's owner thread (runtime 14.40+: owner +0x48, count +0x4c) and the C++ runtime versions. RigB C:\VRLab\evidence\EnshroudedVR\2026-11-12\v015: RenderDoc switched off by EVR_FORK_DISABLE_VK_LAYERS (not loaded in the process), runtime 14.51.36247.0, forced stall printed `layer lock: owner thread 4294967295 (none)`, game ran on. Handed to RigA 19:00 RigB time.

## 0.1.4: standards items built and tested on RigB (2026-11-12)

Steve's OK (through the coordinator, 2026-11-12) for the 11 code items of HANDOFF.md "Standards v2.1 actions". Evidence in
`C:\VRLab\evidence\EnshroudedVR\2026-11-12\rows014` and `...\start014`.
- One launch, keyboard only (`fork/rows014_test.py`), 10 of 10 checks pass: world scale 1.1 then Reset to defaults puts it
  back to 1.0 (ini); the Close row closes the menu; HUD Adjust Health + Lock On saves `HudVitalsLock=1` and Size is
  refused (`refused hud_size`), Lock Off saves 0; Developer tab (lab ini `[Fork] Developer=1`): Snapshot writes one JPEG,
  Snapshot series five, 4200 x 1826 each (both eyes at half size side by side; looked at `snap-20261112-141429-1.jpg`:
  both eyes, correct parallax, no menu); status.log carries on after 5 minutes with fps, CPU and memory every 5 s.
- The menu picture (`menu_general.bmp`, EVR_FORK_MENU_DUMP=1): General shows VR Running, Reset to defaults, Close, and the
  Developer tab in the tab bar. The 6 tabs fill the bar; the RB hint is cut at the right edge (cosmetic, open).
- Logs at start: `OpenXR runtime: ...steamxr_win64.json, library bin\vrclient_x64.dll (64-bit, matches the game), name
  SteamVR`; `OpenXR add-ons (implicit API layers): none`; Vulkan layers RenderDoc, Steam overlay, Fossilize; `launch
  history: start ... kept in EnshroudedVR\vrlab_logs`; startup.log `OpenXR instance extensions (42)`, `blend modes:
  opaque`, `Windows HDR: \\.\DISPLAY9 HDR off (8 bits)` (from the loader DXGI gave nothing, so it is logged from the
  layer), `game screen: format 37 (8-bit)`.
- Missing runtime (`[Environment] XR_RUNTIME_JSON` at a missing file): `VR DID NOT START: preflight xrCreateInstance
  XrResult=-51` with the plain step, the message box on the desktop over the title screen
  (`start014\vr_did_not_start_desktop.png`), the game on flat at 400 fps. Before 0.1.4 this start was silent.
- -32 retry: proven off-line only (scratch test: -32 once, retried with add-ons off, succeeds; -32 twice gives the error
  with both causes; -51 not retried). The live test with a temporary HKCU OpenXR layer (`C:\VRLab\re\EnshroudedVR\layertest\refuse64.dll`,
  a 64-bit DLL that refuses to load) was blocked by this session's permission check before anything was written; HKCU\Software\Khronos
  checked absent before and after. Not verified live.
- Facing-away recenter of the HUD: RigB's fake head cannot turn, not verified. Installer warnings (runtime, Smart App
  Control) and download-mark removal: not run yet (needs the installer test on a dummy folder).
- Memory again on RigB in a world: commit 42.4 of 43.3 GB at t+300 s, pagefile 11.5 GB (status.log).

## VSync and frame cap held off during VR, build 26430625, 2026-11-10

- **The game's VSync is its desktop swapchain's present mode.** With VSync off the game asks `vkCreateSwapchainKHR` for
  IMMEDIATE; turning V-Sync On in Settings > Display mid-session makes a new swapchain asking FIFO (game stack
  `0x10020e4`, `0x1001cab` vs `0x101aa80` at start). `layer/diagnostic_layer.cpp` `evrCreateSwapchainKHR` now goes
  through `fork/fork_present_mode.hpp`: FIFO or FIFO_RELAXED becomes IMMEDIATE (MAILBOX if refused, the game's own
  request if both are refused). Verified live: vulkan.jsonl `fork_present_mode asked "fifo (VSync)" used "immediate"
  result 0`; the start swapchain `asked "immediate" used "immediate"` (no change). game_speed.log logs the change from
  `local_settings.json` (`vsync false -> true`). Off switch for a control: `EVR_FORK_HOLD_VSYNC_OFF=0`.
- **No frame cap in the game's options.** Settings > Display (all 26 rows), Sound, Game (to HUD Visibility) and
  Accessibility have no frame rate limit. `fpsCap` exists only in `local_settings.json`, which the loader sets to 0 at
  every start (R4). So a player cannot turn a cap on mid-session; Keyboard & Mouse and Controller tabs not opened.
- Seen on the way: Settings > Sound has "Controller Speaker" (DualSense speaker, native support likely; step 3), Game
  has "HUD Visibility" per element and "HUD Aspect Ratio", Accessibility has "Reduce Dynamic Camera Motion" and
  "Idle Camera Movement" (comfort, worth a look for VR defaults).
- Evidence: `C:\VRLab\evidence\EnshroudedVR\2026-11-10\vsync_hold`.

## PlayStation pads (C2), build 26430625, 2026-11-10

- **The exe knows PlayStation pads.** Strings: DirectInput product GUIDs `05c4054c-...-504944564944` (DS4) and
  `0ce6054c-...` (DualSense), `DualSenseGyro`, `DualSenseTouchGesture*`, `adaptiveTriggerStrength`, `gamepadSpeaker`
  (Settings > Sound > "Controller Speaker"), and Steam's `SteamInput007` interface. No Sony pad library, no SDL.
- **RigB's virtual DS4 (ViGEm, VID 054C PID 05C4) does not play the game.** Plugged in mid-game: the game never opened
  it. Plugged in before the start: the game opened its HID path 15 times (`CreateFileW`, read/write, 12 overlapped) and
  read it twice; the character did not move with its stick and Options did not open the start menu (ds4, ds4_early).
  Likely reason, not proven: the game takes PlayStation pads through the Steam Input API, so it needs Steam's
  PlayStation support and a pad Steam accepts. A real DualSense on RigA is the test.
- **The mod's own controls work with a DS4** through `fork/fork_dualsense.hpp` (ported from RiftApartVR
  `dualsense.inc`, MIT, DS4 layout added): the mod opens the HID device shared and read only; L3+R3 0.7 s opened the
  mod menu, Circle closed it, the left stick moved the cursor, and the menu switched itself to PlayStation names
  (Cross Choose, Circle Close; shot `3_menu_open.png`). DualSense report layout: ported as is, not tested here.
- **Handing the PlayStation pad to the game as XInput port 0** (`EVR_FORK_PLAYSTATION_TO_GAME=1`, off by default) is not
  enough: with no Xbox pad attached the game makes no `XInputGetState` calls (the menu's blocked count stayed 0 while
  the merge ran 3736 times for other callers), so it would also need the game's pad rescan. Stopped after three launches.
- momotori's start-menu VR panel (LT view reset, R3 pitch lock) now reads `evrForkPadState` (XInput plus the PlayStation
  pad); not verified, because the start menu never opened with the DS4.
- Evidence: `C:\VRLab\evidence\EnshroudedVR\2026-11-10\ds4`, `ds4_early`, `ds4_togame`.

## R3 outdoors attempt, 2026-11-10 (paused for OriVR)

- **Walked out of the vault with the pad** (one launch, by screenshots): pod room, the door with the blue seal (it opens as
  you walk up), the Cinder Vault, Y at the Flame altar ("Commune with the Flame", story text, A to go on), the doorway
  behind the altar opens to daylight, up the steps, outdoors (ruins, foliage, distant tower). Quest "Reach the Plains".
  Left by Start > Return to Main Menu (character card says 2026-11-10 22:06).
- **The next launches spawned in the vault again.** The series (`fork/r3_series.py`, 22:07 to 22:14) captured baseline,
  contactShadows Disabled and ssao Disabled, all in the pod room, so they only repeat the 2026-11-09 vault series:
  MAD median 1.07 to 1.14 grey levels in all three (noise floor). The saves under Steam `userdata\647088516\1203620\remote`
  (world0.ksd, character0.ksd) are rewritten on every launch. Cause not known: not verified whether the quit stored the
  position, whether Steam Cloud brings back an older world, or whether the game starts the player in the vault until a
  quest step is done. Next with RigB: read world0.ksd's time and size right after the quit and right after the next
  load, and look at the first frame of the next launch.
- The game's HUD shows in the headset view in Fixed mode (quest tracker, vitals, compass, action bar) and fades when idle;
  it comes back on events (closing the inventory, a new quest).
- Evidence: `C:\VRLab\evidence\EnshroudedVR\2026-11-10\r3_outdoors`.
- 2026-11-10 23:00 launch: **the game starts the player in the pod room at every load**, with quest progress kept (tracker
  "Reach the Plains", the vault door open, the Flame altar lit). So the outdoor spot cannot be saved by quitting; each
  outdoor test needs a walk-out in the same launch. A second walk-out by screenshots got lost twice around the altar
  room (about 20 moves); timed camera turns do not repeat because the turn speed ramps up. Stopped, asked Steve.
  The route that worked once: pod room, turn to the door with the blue seal, through it, the altar, the doorway straight
  behind the altar between two braziers, up the steps; the gaps left of the steps are a trap.

## R3 outdoors, live series in one launch, build 26430625, 2026-11-11 (RigB clock 2026-11-10 23:19 to 23:31)

- **Walk-out made repeatable enough**: `fork/walk_helper.py` (Headset Window shots, the HUD compass's quest marker
  "Reach the Plains" found by colour and turned to; stuck detection) plus sight checks; out in about 15 moves. With
  momotori's `UiAutoHide=1` (default) the HUD fades 5 s after its last change and the compass is often left out
  (openxr.jsonl `native_ui_hud ... hidden:true`, `hold_ms 5000`), so the lab ini had `UiAutoHide=0` for this launch only
  (put back to 1 after).
- **Settings changed live** in Settings > Display (cursor and tab are remembered between visits; tabs wrap; values clamp;
  the game writes `local_settings.json` up to about 10 s after a press). Per case: lowest value, back to the pause menu,
  L3 bug report, pairs kept, then the exact number of right presses to put it back. Files compared at the end: the same
  as before but `preset` Custom and `bloomStrength` 33a00000 (1e-7, float rounding); the file was then put back.
- **Result, `fork/eye_mismatch.py` method on far tiles** (top three 256 px tile rows: sky, distant hills, tower; 8 pairs
  each; `C:\VRLab\evidence\EnshroudedVR\2026-11-11\r3_outdoors\far_tiles.txt`):

  | Case | Far MAD (grey levels) | Mean grey | Per 100 grey |
  |---|---|---|---|
  | baseline (first) | 0.46 | 50.5 | 0.91 |
  | contactShadows Disabled | 0.61 | 61.0 | 1.01 |
  | ssao Disabled | 0.55 | 74.3 | 0.74 |
  | reflections Performance | 0.54 | 82.1 | 0.66 |
  | water Performance | 0.56 | 86.3 | 0.65 |
  | fog Low | 0.59 | 88.2 | 0.66 |
  | dynamicGi Performance | 0.64 | 86.2 | 0.74 |
  | bloomStrength -1 | 0.67 | 80.0 | 0.84 |
  | baseline2 (last) | 1.00 | 81.4 | 1.23 |

  All within about 1 grey level, no case below both baselines: **no eye mismatch from any of these settings found
  outdoors.** The whole-picture MAD rose from 2.45 to 6.01 through the run because the game's day went from sunset to
  full daylight in 12 minutes (mean grey 51 to 82) and near foliage cannot be aligned by one shift per tile; that is
  method limit, not the effects (`mismatch.txt`). Lake mist and the brazier glow look the same in both eyes
  (crop checked by eye). Limits: JPEG pairs, the lake is small in view, rain, night and caves not seen.
- Spawn point outdoors not tried: the lab character has no materials for a Flame Altar or bed.

## R2 Picture layer (Auto / Steady / Panel), build 26430625, 2026-11-11 (RigB clock 2026-11-10 23:42)

- **Auto rule** (`TECHNIQUES.md` "Flat panels: quad or projection layer", Steve 2026-11-08) in `fork/fork_picture.hpp`: runtime name lower case, spaces, hyphens and
  underscores removed, "virtualdesktop" or "vdxr" anywhere = Steady, everything else = Panel. `fork_picture_tests`: SteamVR/
  OpenXR, Oculus, Windows Mixed Reality Runtime, Pimax, Meta Quest Link, empty = Panel; VirtualDesktopXR, Virtual Desktop,
  virtual-desktop, VisionALVR (VDXR) = Steady (the last is a real runtime name from a momotori bug report, openxr_client.hpp
  comment of 2026-10-27). The names come from momotori's own `runtime` / `xr_system` reads (one fork line hands them over).
- **Live, SteamVR null driver** (`C:\VRLab\evidence\EnshroudedVR\2026-11-11\steady1`): mod_menu.log `Picture Auto: Panel
  (quad layer), picked for runtime "SteamVR/OpenXR", headset "SteamVR/OpenXR : null"`. Menu row Experimental > Picture.
- **Steady draws the mod menu into each eye's image** with momotori's `EyePanel` (eye_panel.frag homography) in his
  `afterCopy` callback (layer/native_xr.hpp, runs for every eye after the copy into the runtime's image), using that eye's
  pose and field of view from `pendingFrame().views`; the quad layer is then left out. Eye format 43 (R8G8B8A8_SRGB).
  Boxes `1288 1418 2994 2577` (left) and `1206 1418 2912 2577` (right) of 4200x3652: 82 px apart, the parallax of a panel
  1.6 m away; 1800 draws, no failure. Bug report pairs: with Panel the menu is not in the eye pictures, with Steady it is in
  both (`pairs_panel`, `pairs_steady`). Switching Steady > Panel > Auto live logged each step.
- **Not yet in Steady**: momotori's HUD, start-menu plate and title plate. Their pictures are in his UI swapchain (drawn by
  his ui transfer), not on the CPU, so Steady for them needs a copy of his UI image at his draw point. Not verified: how
  Steady looks in a headset (sharpness, edges), and VDXR's real runtime name.
- **Steady for momotori's UI too** (2026-11-11, RigB clock 23:53, `C:\VRLab\evidence\EnshroudedVR\2026-11-11\steady2`, lab ini
  `UiAutoHide=0` for the test, put back after): `fork/fork_steady_hud.hpp`. His UI swapchain has COLOR_ATTACHMENT, TRANSFER_SRC
  and TRANSFER_DST usage, no SAMPLED, so at his UI step (layer/native_xr.hpp, just before `markUiRendered`, after his
  `uiTransfer->draw` submitted) the still-acquired UI image is copied into a sampled image of ours (barriers on the same queue);
  the next frame's `afterCopy` draws each quad of the kept placement (the plate, or its parts with their sub-rectangles) on its
  plane into each eye (shader `shaders/fork_eye_ui.frag`: momotori's eye_panel homography plus a part rectangle, premultiplied
  blend). Head-locked quads (VIEW space) are placed from the head between the two eye views of the frame being drawn. While this
  works the end-of-frame hook leaves his quads out. One frame late, as his own refresh re-submits are. Log: `momotori's UI copied
  for the eyes (1920 x 1080)`, `in an eye image, 1 quad(s)`, `UI quads left out of the frame`. Bug report pairs: HUD (vitals,
  compass, quest tracker) and the mod menu in both eyes only in Steady; Headset Window shows one HUD, same place as Panel.
- Seen in Panel mode: the action bar's slots draw over the bottom of the mod menu (Headset Window `steady2\1_panel.png`); in
  Steady the menu covers them. Not looked into yet.
- **Panel overlap fixed** (2026-11-11, `C:/VRLab/evidence/EnshroudedVR/2026-11-11/overlap`): the menu quad was already the last layer, yet
  SteamVR drew the HUD's action bar (1.5 m) over the menu (1.6 m). Now, while the mod menu is open in Panel mode, momotori's UI
  quads are left out of the frame (log `Panel: momotori's UI quads left out while the mod menu is open`); shots: HUD before,
  menu alone while open, HUD back after closing.

## Alternate eye, step 1 measurements (2026-11-11, RigB clock 00:03)

- Run: `[Picture] AlternateEyes=1`, `EyeWarp=2`, `[Environment] EVR_EYE_WARP_CHECK=30`, `EVR_EYE_WARP_CHECK_CAPTURE=6`, start
  vault, standing then turning (`fork/alt_measure.py`; `C:/VRLab/evidence/EnshroudedVR/2026-11-11/alt_warp2`).
- momotori's check runs only on frames that draw both eyes, i.e. the first ~150 frames before alternation starts (5 checks,
  standing). It makes eye 1 from eye 0 of the same frame (his mode 2's core) and compares it with the drawn eye 1:
  `mean_abs_diff` 0.66 to 0.73, holes 0.71 %. From the captured pictures (`metrics.txt`, Rift Apart's metrics): pixels off by
  more than 24 levels 0.09 %, brightest 2 % mean abs error 3.1 to 3.5, all pixels 0.65 to 0.73. Rift Apart for comparison:
  from-other method 1.03 % standing, its final method 0.43 % and bright 0.8.
- Speed: alternate eye 50.2 to 51.9 XR frames/s at 144 Hz on the null driver against about 31.7 for native at 100 %
  (earlier runs), game speed 0.997 to 1.000; the warp's GPU time 1.67 to 1.80 ms, max 2.95 ms (eye_warp lines).
- Not measurable with his check: mode 1 (own last picture warped) and the real alternation over time (flicker), since the
  check needs both eyes drawn in the same frame. Mode 3 work adds an own-history check.

## Alternate eye, flicker measured in real alternation (2026-11-11, RigB clock 00:20 to 01:05)

- Bug report pairs cannot show a made eye: the report draws both eyes on every frame it captures (frames.csv `eyes_drawn` 3
  on all pair frames). Used momotori's own pictures instead (`fork/alt_flicker.py`): the drawn right eye from his check on
  the both-eye frames at the start (`EVR_EYE_WARP_CHECK=20`, `EVR_EYE_WARP_CHECK_CAPTURE=6`) as the reference, the made right
  eye from `EVR_EYE_WARP_CAPTURE=12`, both from `EVR_EYE_WARP_CAPTURE_FROM=8400` (his check pictures only start from that
  frame too). Camera still, start vault. `C:/VRLab/evidence/EnshroudedVR/2026-11-11/alt_flicker`.

  | Mode | Mean abs | Brightest 2 % | Off > 12 |
  |---|---|---|---|
  | noise (drawn vs drawn, over ~120 frames) | 1.1 to 1.6 | 3.9 to 5.6 | 1.0 to 1.5 % |
  | EyeWarp 2, as shipped (history 2) | 1.67 | 10.05 | 1.36 % |
  | EyeWarp 1 (own picture warped) | 2.13 | 10.16 | 2.22 % |
  | EyeWarp 2, `EVR_EYE_WARP_HISTORY=0` | 2.43 | 15.06 | 2.39 % |
  | EyeWarp 2, `EVR_EYE_WARP_HISTORY_MIX=0.5` | 2.42 | 15.63 | 2.77 % |
  | EyeWarp 2, `EVR_EYE_WARP_HISTORY_BOX=1` | 1.71 | 11.94 | 1.40 % |

- momotori's default (EyeWarp 2 with his own-history colour, his answer to the flicker Rift Apart had) is the best of his
  modes; the history takes the bright error from 15 to 10. Where the rest is (`warp2_ref_and_error.png`): the character's
  idle animation, the floating embers and the brazier's flame: things that change over time, because the reference frames
  are ~150 frames earlier than the made ones. So this method cannot separate warp error from animation.
- Next (needs code in his warp, `include/evr/eye_warp.hpp`): a same-moment check: on native frames hold the right eye's kept
  picture for two frames, then make the right eye as alternation would (own held picture plus the left eye of this frame)
  and compare with the real right eye of the same frame (Rift Apart's `rbtest`). Only then is a mode 3 tunable.
- `to_game.py` failed on the first try in several of these launches (the retry worked).

## Items 12, 4 and 5 live (2026-11-11, RigB clock 01:39, `C:/VRLab/evidence/EnshroudedVR/2026-11-11/hud_pitch`)

- **12, Decoupled pitch.** Right stick up 0.6 s with PitchLock On, then Off (menu General row, logged `set pitch = 0`, `= 1`).
  On (`p1`, `p2`): the camera orbits down behind the character and the view stays level (pillars vertical). Off (`p3`,
  `p4`): the view tilts down steeply onto the floor and the character's back. The picture-shift number in the script is not
  usable (the camera moves, the whole picture changes: 0 px reported); the shots are the evidence.
- **4, HUD modes.** Hidden (`h1`): no HUD; Follows head (`h2`) and Fixed (`h3`): the HUD in its place. Each logged
  (`HUD quad placed: Hidden / Follows head / Fixed`). RigB's null headset cannot turn, so following a turning head is for
  a real headset.
- **5, per element.** HUD tab, `Adjust` = Health and buffs, Size 1.25, Horizontal 0.3 m; `Adjust` = Compass, Vertical 0.1 m.
  Saved `HudVitalsSize=1.25`, `HudVitalsX=0.3`, `HudCompassY=0.1`; log `11 part(s)`; shot `e1_elements` against `h3_fixed`:
  the health block larger and to the right, the compass higher, the quest panel unchanged, no seams seen.
- Not covered: per-element placement with momotori's own parts on screen (aim cluster, locked target's bar): his parts
  take over and the elements stay on the plate then.

## Alternate eye mode 3 and the same-moment check, first launches (2026-11-11, RigB clock 08:20 to 08:28)

- **Built** (`fork/fork_eye_warp_mode3.inl` inside momotori's EyeWarp, `fork/fork_alt_eye.hpp`): mode 3 = his recordEye with the
  eye's own kept picture first (depth + its things' own motion, by the game ticks since it was kept) and the other eye's
  picture of this frame in the holes only. Same-moment check (`EVR_FORK_SAME_MOMENT=N`, native frames, `EVR_EYE_WARP=2` makes
  the warp): every N frames the right eye is not kept, so its kept picture is one frame old while the left's is current;
  the right eye is then made with modes 1, 2 and 3 and compared with the real right eye of that frame (`fork_mode_check`).
- **Live** (`C:/VRLab/evidence/EnshroudedVR/2026-11-11/mode3`, `fork/mode_check.py`): the check works (no failures), own picture
  age 2.09 ticks. Standing in the vault, 3 to 4 checks per run:

  | | mode 1 | mode 2 | mode 3 |
  |---|---|---|---|
  | run1 mean / off>24 / bright 2% | 0.60 / 0.08 % / 2.59 | 0.55 / 0.06 % / 2.47 | = mode 1 |
  | run2 mean / off>24 / bright 2% | 0.56 / 0.14 % / 2.38 | 0.50 / 0.13 % / 3.14 | = mode 1 |

  Mode 3 came out identical to mode 1: no object motion was kept. momotori keeps the things' own motion only with his
  refresh pacing (`eyeMotion::keepObjectMotion`, set in native_xr.hpp when his own queue is made, AfwPacing 2), and the
  motion fix pass (`evrFixEyeMotion`, called from the hooks at DLSS) runs only in alternate eye; on native frames there is
  none. Holes were 0 here, so the other eye's fill added nothing either.
- **Check too slow**: with checks every 30 frames the game fell to 3.4 XR frames/s (control without checks: 31 fps, game speed
  1.00 in all). Cause: the CPU reading four full pictures per check from uncached host memory (plus, in run1, 180 MB of PPM
  per captured check). Fixed in code, not yet run: cached readback memory, the real eye read once per check.
- **Next**: object motion for mode 3: keep it in normal alternate eye (set keepObjectMotion with alternate eye on), and for the
  check run the motion fix on native frames too (a hooks-side change: call `evrFixEyeMotion` with frames 1 without handing
  its result to DLSS). Then compare on braziers and the character while walking, where mode 3 should gain.

## Mode 3, second block (2026-11-11, RigB clock 13:11 to 13:50, `C:/VRLab/evidence/EnshroudedVR/2026-11-11/mode3` run3..run5)

- **Object motion now kept**: the layer sets `eyeMotion::keepObjectMotion` for mode 3 and the check; for the check the hooks
  run momotori's `fixMotion` on native frames for the right eye (`forkEye`, frames 1, result not handed to DLSS; log
  `fork_native_motion`; `rightFeature` now also filled when the check is on). **Slowdown fixed**: cached readback memory,
  the real eye read once per check: 21 to 30 XR frames/s with checks every 30 frames (was 3.4), game speed 0.997 to 1.002.
- **The check needed the moved-world pose** (run3 without it: modes 1 and 3 at 3 to 7.6 mean while turning or walking).
  momotori's real draw passes the stale pose; the check now places the own picture with this frame's world motion
  (`compose(perFrame, keptView)`, as his refresh's carried()). Object motion is carried by frames (gain 1); gain 2 was worse.
- **run5 medians** (standing 21 checks, moving 12; mean / brightest 2 % / off>24):

  | | mode 1 | mode 2 (momotori) | mode 3 | mode 3 + nearer wins |
  |---|---|---|---|---|
  | standing | 0.50 / 2.38 / 0.10 % | 0.46 / 2.71 / 0.10 % | 0.49 / 2.35 / 0.09 % | 0.58 / 2.68 / 0.09 % |
  | moving | 1.92 / 9.3 / 1.45 % | 0.80 / 4.48 / 0.26 % | 0.92 / 6.77 / 0.48 % | 0.81 / 3.41 / 0.30 % |

  "Nearer wins" (`recordOwnThenNearer`): own picture first with the depth test, then the other eye's current picture with
  holes at its depth steps (nearer surfaces win: the moving character), then the hole fill. Best on bright pixels while
  moving, but worse standing mean: at nearly equal depth the other eye wins too. Rift Apart's rule is "clearly nearer"
  (7 %): needs a depth margin in the other eye's pass (shaders/eye_warp.vert, momotori's) or a push constant for it.
- Not done yet: crops of the braziers and the character (captures only on standing checks so far), mode 3 in real
  alternation (drawMode3 still uses recordEye without nearer-wins).

## RigA black screen, 2026-11-11 evening (investigation only, nothing launched)

- `lab.py EnshroudedVR riga_logs` (evidence `2026-11-11/riga_20261111_220257_EnshroudedVR_logs_loader.log`): RigA runs
  **build 1** (staged 20261107-100722, offline 0.9.22, before any "Build 1 baseline" work: no settings seed, menu, VSync hold or speed log).
  Three starts, 21:13, 21:14 and 21:17 RigA time (UTC-5), each: settings read (VR=1, Sync=0, RenderScale 0.8, PadThird),
  SteamVR's runtime (`steamxr_win64.json`), `OpenXR is prepared for the eyes` after 5 s, `waiting for a world`, then
  nothing. No world found, no crash dump.
- `riga_fpsvr`: Rift Apart's SteamVR session ended at 21:11:53; **no fpsVR session at all for Enshrouded** (app 1203620) at
  21:13 to 21:20. fpsVR records any app that submits frames to SteamVR, so Enshrouded never got a running session.
- Same picture as RigB's launch 1 hang (2026-11-07): about 10 game frames, then the main thread waited forever in SteamVR's
  vrclient_x64.dll called from evr_diagnostic.dll, no compositor connection; the SteamVR dashboard was up then. On RigA the
  first start came 80 s after Rift Apart closed (SteamVR typically shows its dashboard or home after an app exits).
  RigB's game build is still 26430625 (exe sha256 5d9ef2f140b8...), so not a game update.
- Most likely: the OpenXR session start blocks while the SteamVR dashboard is open (momotori's code, in build 1 and every
  later build). Not proven on RigA.

## RigA black screen: repro on RigB, no hang (2026-11-12, RigB clock 00:03 to 00:15, `C:/VRLab/evidence/EnshroudedVR/2026-11-12/black`)

- Steve: the SteamVR dashboard was not open at the start (he opened it afterwards); he often starts games from it.
- `fork/black_screen_repro.py`, five starts, all reached VR (to_game "VR running") in 77 to 78 s, session focused:
  current build (a) 60 s after another OpenXR app (momotori's `evr_xr_probe`, 900 frames) closed, (b) under the dashboard
  (`vrcmd --showdashboard`), (c) plain; build 1 (rebuilt from commit 7673db4, the code staged 2026-11-07 10:07 that RigA
  runs; binaries not byte-identical) (a) and (b). `hang_stacks.py` was ready for a hang; none came.
- So the cause is specific to RigA (real headset and driver, RTX 5090, the order with Rift Apart, or something on the
  desktop). RigA's watcher sends no .jsonl, so the session states were out of reach. Added so the next RigA start tells:
  - `EnshroudedVR\logs\startup.log` (layer, `fork/fork_startup_log.hpp`): session state changes at once, then every 5 s
    for 5 minutes the state, frames ended, the game's own presents, and an OpenXR call running 2 s or more (from
    momotori's `timed()`); `xrCreateSession` before and after. Checked on RigB: idle to focused within a second of
    `xrCreateSession`, frames climbing.
  - The loader log notes any dialog box the game shows on the desktop (class #32770) with its text, every 5 s for 5
    minutes, when it appears or goes (a box held on the desktop would show nothing in the headset and give no SteamVR
    session). `fork_dialog_tests`: its own message box found with title and text.
  - `lab.json` riga logs: `startup.log`, `startup.old.log`.

## Mode 3, third block: "clearly nearer" margin, crops, motion gain (2026-11-12, RigB clock 00:25 to 00:45)

- Margin: the other eye's depth-tested pass writes its depth scaled by 1.07 (viewport depth range 0..1.07; momotori's
  eye_warp.vert writes 0.49 w / (w + 1), "less" wins), so it only replaces the own picture where clearly nearer
  (`EVR_FORK_NEARER_MARGIN`). Captures now only on checks while the world moves (walking, turning).
- Medians, mean / brightest 2 % / off>24 (`C:/VRLab/evidence/EnshroudedVR/2026-11-12/mode3`, run6 gain 1, run7 gain 1.5):

  | | mode 1 | mode 2 (momotori) | mode 3 | mode 3 + nearer wins |
  |---|---|---|---|---|
  | run6 standing | 0.48 / 1.79 / 0.07 % | 0.42 / 1.65 / 0.04 % | 0.46 / 1.72 / 0.06 % | 0.46 / 1.72 / 0.06 % |
  | run6 moving | 1.82 / 9.45 / 1.36 % | 0.74 / 5.53 / 0.22 % | 0.82 / 6.14 / 0.33 % | 0.81 / 5.15 / 0.28 % |
  | run7 standing | 0.53 / 1.43 / 0.06 % | 0.47 / 1.53 / 0.04 % | 0.52 / 1.39 / 0.05 % | 0.52 / 1.39 / 0.05 % |
  | run7 moving | 1.90 / 9.07 / 1.56 % | 0.78 / 4.26 / 0.20 % | 0.85 / 5.21 / 0.28 % | 0.83 / 4.83 / 0.26 % |

- With the margin, "nearer wins" no longer loses standing (equals mode 3). Character crop while walking (frame 8880,
  `char8880.png` in the scratch run, numbers in mode3_run6): mean error in the crop mode 2 1.03, mode 3 1.14, nearer wins
  1.04; both mode 2 and nearer wins show a faint outline of the character's old place on its left. Gain 1.5 is worse.
- **Across runs 4 to 7: mode 2 is always best on mean and on pixels off; on the brightest 2 % the lead changes between mode 2
  and mode 3 from run to run** (within run-to-run spread). No measurable win for mode 3 over momotori's mode 2 on RigB.
  Mode 3 stays in the code (`EyeWarp=3`, lab-only, not on the Stereo row).

## Alternate eye block 9: ghosting around the character (2026-11-13, game build 26430625, RigB)

- Steve (0.1.6/0.1.10 on RigA): "the most ghosting around the character, quite a heavy amount of it".
- Measure: `fork/mode_check.py` with `EVR_FORK_SAME_MOMENT_CAPTURE=14` (rebuilt right eye and the real right eye of the same
  frame, while running), scored by `fork/char_crop.py` on the crop [0.36, 0.50, 0.64, 1.0]. Frame-rate independent.
  Median of 10 checks. Standing flicker: `fork/flicker_test.py 2`, FLICKER_N=48, bright flip.
- Cause: momotori's withHistory (shaders/eye_warp.frag) reused the eye's own previous picture where the depth matched; the
  third-person character stands beyond ownNear (2 m), so its old place was kept: outline trails, a doubled arm.
- Fix (guide step 8): no history where motionTex at `at`, or otherMotion at `h`, moves by forkMoving px a frame or more,
  over a 3x3 texel neighbourhood (`forkMovingNear`). Spec constant 6, env `EVR_FORK_MOVING_NO_HISTORY` (default 1.5, 0 off).
  motionTex is the things' own motion, so camera turns do not trip it.

| Setting | Crop mean | Off >24 | Standing bright flicker | Evidence (ghost\...) |
|---|---|---|---|---|
| 0.1.10 default | 1.07 | 0.46 % | 0.8 to 1.2 | base |
| Rule off (same build) | 1.13 | 0.60 % | | moving0 |
| Rule, one texel | 0.91 | 0.45 % | 1.15 | moving1.5 |
| Rule, 3x3 (0.1.11) | 1.02 | 0.55 % | 1.10 | near3x3 |
| HISTORY=0 | 0.82 | 0.35 % | 5.6 to 6.0 | EVR_EYE_WARP_HISTORY_0 |

- Run-to-run spread is about 0.1 to 0.3 on the crop mean (mode 1 in the same runs: 1.83 to 2.15), so the numbers alone do not
  separate one texel from 3x3. The worst crops decide: rule off shows dark outline lines on back, arms and leg; one texel
  leaves faint arcs at shoulder and arm edges; 3x3 shows no outline lines, only a small shape shift at the moving arm.
- Evidence: `C:\VRLab\evidence\EnshroudedVR\2026-11-13\ghost\`.
## Alternate eye block 10: mode 3's bug found, a flat-cell shortcut in the shared own-picture warp (2026-11-13, game build 26430625, RigB)

- Mode 3 standing in real alternation: bright flicker 7 to 9 against native about 0.8 (block 8). Each rebuilt frame broke the
  character's outline into cell-sized blocks and pulled the hair and shoulders over the wall; the drawn frames on each side
  matched each other (`C:\VRLab\evidence\EnshroudedVR\keep\head_d_r_d.png`, `diff_mode1_char.png`).
- Ruled out, one launch each (`m3bug\`): carried object motion (EVR_FORK_MODE3_MOTION_GAIN=0: 8.94), the follow pose
  (EVR_EYE_WARP_FOLLOW=0: 7.94), the player's own things (EVR_AFW_OWN_NEAR=0.05: 8.10, EVR_AFW_OWN_CELLS=0: 8.41), the other
  eye (mode 1, momotori's own-picture warp alone: 8.48, the same blocks).
- Proof the warp is the identity: momotori's `eye_warp` log line now carries `fork_kept_orientation`, `fork_orientation`,
  `fork_kept_fov`, `fork_fov`, `fork_kept_at` (fork/fork_alt_eye.hpp poseText, called in layer/native_xr.hpp). Standing:
  kept and current position, orientation and FOV identical; the follow pose the same.
- **Cause** (shaders/eye_warp.frag main, momotori): a grid cell that spans a depth step (head against the far wall) has
  corners at very different distances, so its perspective-correct uv inside is not the fragment's own place. Such a cell
  should take the ray walk, but the walk is chosen by `gap` (how far the ray's places at the cell's near and far distance lie
  apart); with the warp the identity gap is 0, so it took the "one surface" shortcut with the interpolated uv. Mode 2 rarely
  hits it: the eye-to-eye parallax makes gap large at depth steps.
- **Fix**: in that shortcut, when the cell is stepped, the colour is read at the ray's own place at the surface's distance
  (two distanceAt steps, as momotori's hole fill does). Spec constant 7, env `EVR_FORK_FLAT_FROM_RAY` (default 1, 0 off).

  | Standing, bright flip (native same launch) | Fix on | Fix off |
  |---|---|---|
  | mode 3 | 0.87 (0.76) | 8.19 (0.82) |
  | mode 1 | 0.55 (0.87) | 8.48 (0.83), m3bug run |
  | mode 2 | 1.01 (0.90) | 0.8 to 1.2 (earlier runs) |

- Crops: `C:\VRLab\evidence\EnshroudedVR\keep\before_after_drawn_rebuilt.png` (top fix off, bottom on; left
  drawn, right rebuilt). Evidence `2026-11-13\flatray\`.
- Moving (same-moment check while running, char_crop, median of 10; `ghost\flatray`): mode 1 1.71, mode 2 1.01, mode 3
  1.53, mode 4 1.49 (before the fix mode 3 1.56 to 1.63). The fix does not change the moving case: mode 3 still shows a
  blocky arm edge and stair-stepped floor bars while running (`ghost\flatray\worst_9000_real_mode2_mode3.png`, right).
  Mode 2 stays the best method moving; mode 3 is fixed standing but stays lab only. Next for mode 3: those stepped edges in
  motion (the walk's own steps along cells with carried motion).

## Alternate eye block 11: mode 3 while running (2026-11-13, RigB)

- Same-moment check while running, char_crop median (`C:\VRLab\evidence\EnshroudedVR\2026-11-13\ghost\`):

  | Run | mode 1 | mode 2 | mode 3 | mode 4 (nearer wins) |
  |---|---|---|---|---|
  | flatray (block 10 fix) | 1.71 | 1.01 | 1.53 | 1.49 |
  | gain0 (EVR_FORK_MODE3_MOTION_GAIN=0) | 1.64 | 0.99 | 1.36 | 1.30 |
  | movingout (EVR_FORK_MODE3_MOVING_OUT=1.5) | 2.15 | 0.84 | 1.43 | 1.16 |

- Carrying the own picture's things on by their motion does not help (gain 0 is no worse, within the spread).
- New lab rule EVR_FORK_MODE3_MOVING_OUT (eye_warp.hpp forkOwnMovingOut into extras history.z, eye_warp.frag main): mode 3's
  own pass leaves a hole where its picture moves by itself, the other eye fills it. Standing bright flicker 0.69 (native 0.88),
  moving no clear gain (mode 3 off>24 1.56 %, worse); the crop still shows a doubled leg. Default off.
- Mode 2 stays clearly best while running. Mode 3 stays lab only; no more launches on it unless Steve or the coordinator
  asks (mode 2 is the shipping path).

## Steve's 0.1.11 session on RigA (2026-11-13 13:12 to 13:25, Pimax Dream Air, SteamVR 2.18.4, 72 Hz, RTX 5090)

- Logs `C:\VRLab\evidence\EnshroudedVR\2026-11-13\riga_20261113_132425_*` and `riga_20261113_132540_*` (mod_menu.log and
  status.log now fetched too, lab.json), fpsVR `2026-11-13\fpsvr\History_1794575553` (13:12 to 13:18) and `_1794575966`
  (13:19 to 13:25). No crash; sessions ended normally.
- Eye size 3756 x 3264 (the headset's ask, Resolution 100%), DLSS Performance.
- Native: 52 to 55 XR frames/s, game 60 ticks/s; fpsVR 91 to 94 % of frames reprojected (below 72 Hz).
- Alternate eye switched on during play 13:21:43, off 13:22:02 (mod_menu.log): XR frames/s 53 -> 50.1, 45.1, 44.9, then back
  to 53 (game_speed.log). fpsVR's frame times rose in the same seconds. On RigA in this setting **Alternate eye was slower
  than native**. Not explained yet: on 0.1.6 (block "0.1.7") Alternate eye was 50 to 52 against native 37 at a larger eye.
  The warp's GPU time on RigB is 1.9 ms (mode 2, 0.1.11 with the 3x3 rule) against 1.7 to 1.8 before.
- He also: ran Performance > VR performance (game settings for the next start), set Sharpness 0.05, World scale 1.0 -> 2.5.

## Performance evaluation (2026-11-13 afternoon, RigB: RTX 4090, i9-13900K, SteamVR null driver; Steve: "performance has to get much much better")

Tools (source/vrmod/fork): perf_cpu.py (per-thread CPU via psutil and Windows thread names, GPU busy via nvidia-smi, XR fps
from game_speed.log; native then Alternate eye switched live in one start), thread_sampler.py (suspends a thread ~1000 times
a second, module of RIP and callers; no admin needed), settings_perf.py (one game setting per start), gpu_split.py (nvidia-smi
pmon per process). Evidence `C:\VRLab\evidence\EnshroudedVR\2026-11-13\perf\`. Idle camera off, standing in the start vault.

| Case | Eye | Native XR fps | Alternate eye XR fps | GPU busy | Limit |
|---|---|---|---|---|---|
| 144 Hz | 4200 x 3652 | 31.6 | 53.4 | 97 % | GPU |
| 72 Hz (null driver set to 72 for the run) | 4200 x 3652 | 32.3 | 52.5 | 96 to 97 % | GPU |
| RenderScale 0.5 | 2100 x 1826 (DLSS input 1400 x 1217) | 68.6 to 69.6 | 110 to 115 | 96 % | GPU |
| RenderScale 0.3, momotori's deviceFn | 1260 x 1096 | 87.6 to 90.0 | 124 | 92 to 95 % | render thread (one game thread at 0.96 cores) |
| RenderScale 0.3, fork function cache | 1260 x 1096 | 90.7 to 91.5 | 134.9 to 135.5 | 88 to 96 % | render thread |

- Pixels count less than expected: a quarter of the pixels gave 2.1x the fps; fit t = a + b * pixels over the three sizes:
  about 9 ms a native frame (4.5 ms a view) does not depend on resolution, plus about 11 ms per view at 4200 x 3652.
- No game setting moves it (RenderScale 0.5, one start each; settings2): baseline 68.7 / 112.9, shadows Low 70.2 / 114.9,
  GI Performance 69.2 / 114.5, fog Low 69.1 / 111.3, reflections Performance 69.5 / 114.5, point-light shadows Low
  69.6 / 114.6, distance Low 69.3 / 114.6, all of them lowest 69.8 / 114.3 (native / alternate). The first sweep (settings/)
  is not valid: the mod had saved AlternateEyes=1 after the baseline's live switch, so later starts began in alternation.
- GPU per process (pmon, SM %): the game 93 to 95 %, SteamVR's compositor 12.5 % (14 % with no game). The GPU time is the
  game's own work for its views, not the compositor.
- CPU: the busy thread (unnamed, the game's render thread) native 10 to 11 ms a frame, alternate 7 to 7.7 ms: each view
  costs about 3 ms of it. Where it is (sampled, native, after the cache): enshrouded.exe 36 %, NVIDIA's Vulkan driver 24 %,
  ntdll 22 % (waits), momotori's layer 5.5 %, momotori's hooks 4.7 %, C/C++ runtime about 3 %: the mod is about 12 % of the
  thread (about 1.2 ms a frame). Process total 2.5 to 3.4 cores of 32.
- momotori's GPU timer (EVR_GPU_TIMING_EVERY) caught almost none of the game's command buffers (0.09 ms a frame): not usable
  as is.
- Fix 1, built and measured: fork/fork_fn_cache.hpp. deviceFn (every hooked draw, bind and barrier of the game) took the
  layer's global lock and asked the next layer for the function by name each call; now cached without a lock. Render
  thread -0.8 ms a frame; alternate eye +9 %, native +1 to 3 % when CPU bound (control EVR_FORK_FN_CACHE=0 in the same build).
- Not measured: the flat game (no mod) at the same view size. Nothing counts its frames without the mod: PresentMon needs
  the account in "Performance Log Users" (Steve's call). Alternate eye (one view a frame plus the 1 to 2 ms warp) is the
  stand-in for one view.
- RigA (Steve 13:19 run, fpsVR History_1794575966): native 52 to 55 XR fps at 3756 x 3264, DLSS Performance; fpsVR CPU
  18.6 ms, GPU 12.6 ms a frame. RigB's render thread ceiling is about 90 fps on a similar CPU, so RigA is most likely GPU
  bound by the same per-view cost (fpsVR's CPU figure includes waiting). Alternate eye was on for 20 s only (45 fps); on RigB
  it is 1.6x native in every case, including at 72 Hz. Needs a controlled RigA run.
- Steve: world scale changes the alternate eye ghosting strongly (noted, not looked at yet).

### Performance evaluation, part 2: where the GPU time goes (2026-11-13 evening, RigB, RenderScale 0.5, eye 2100 x 1826)

- New timer fork/fork_submit_timing.hpp (EVR_FORK_SUBMIT_TIMING=N: one second every N s, a timestamp before and after each
  game submit batch, no change to the game's commands), read by fork/submit_report.py. In play: the game's GPU work per XR
  frame **13.85 ms native, 8.25 ms Alternate eye** (union of batch times, GPU 95 % busy). Nearly all of it is ONE command
  buffer per frame (12.6 to 13.5 ms native, 7.1 to 7.3 ms alternate); the other ~15 batches a frame add about 0.5 ms; one
  more batch of 0.55 to 0.75 ms appears only in Alternate eye. So one view costs the game about 6 ms of GPU here, about
  1 ms a frame is shared, and the mod's own GPU work is small. Evidence `2026-11-13\perf\submit\submit_report.txt`.
- momotori's in-buffer timer (layer/gpu_timing.hpp, EVR_GPU_TIMING_EVERY) missed the game's frame buffer because its query
  pool held only 4 buffers of 4096 marks and the small buffers came first. Fork fix: 16384 marks a buffer, 24 buffers, read 8
  frames later. Read by fork/pass_report.py. Its marks after every dispatch serialise the GPU (19.3 ms timed for 13.85 real),
  so only the shares count:

  | Native, share of the timed frame | Share | Alternate eye |
  |---|---|---|
  | 1D / indirect dispatches (about 2300 a frame native, 1630 alternate; GPU-driven work that does not scale with pixels) | 43 % | 40 % |
  | dispatches sized to the eye (1400 x 1217 / 8 and halves) | 23 % | 16 % |
  | other 2D dispatches | 11 % | 11 % |
  | render passes (shadow maps 1536 and 1024, the eye, others) | 11 % | 10 % |
  | **dispatches and passes sized 16:9 (1280 x 720: the flat view)** | **9 %** | **12 %** |

- The flat (desktop) view: momotori's desktop skip is on (every 30th frame refreshed; 9500 skipped, about 600 rendered),
  but about 40 dispatches and 8 passes a frame at 1280 x 720 (RigB's 1920 x 1080 screen at DLSS Quality) still run every
  frame, through the same shaders as the eyes. A 640 x 360 windowed game: native 69.1 -> 69.4, alternate 113.8 -> 117.6:
  most of that leftover does not follow the window.
- The 1D / indirect block is the "per view cost no setting changes": native 8.29 ms timed, alternate 5.35: about 2.9 ms
  timed per view plus 2.4 per frame. Candidates for sharing between the eyes (momotori already shares some stages:
  world_shared_* events): the per-view culling and GPU-driven passes. Not looked into yet.
- UI draw gate (layer/ui_draw_capture.hpp, EVR_FORK_UI_DRAW_GATE=1): no measurable change (0.3: native 90.4 -> 91.1,
  alternate 132.8 -> 134.0); off by default.
- **Correction (same evening, EVR_GPU_TIMING_EVERY=37, `perf\passes37`)**: sampling every 60th frame had aliased with the
  desktop refresh (every 30th frame), so every sample was a refresh frame. With 37: the flat view costs nothing on normal
  frames (desktop skip works); on a refresh frame it adds about 4.5 ms (native 18.3 against 14.0; alternate 13.8 against
  8.4), on average about 0.15 ms a frame, but a spike every 30 frames. On normal frames the timed totals match the real
  ones (native 13.98 against 13.85, alternate 8.43 against 8.25):

  | Normal frames | Native | Alternate eye | Per view |
  |---|---|---|---|
  | 1D / indirect dispatches | 5.91 ms (1659) | 3.15 ms (983) | about 2.8 ms (676) |
  | eye-sized dispatches | 4.44 ms | 2.28 ms | about 2.2 ms |
  | other 2D dispatches | 1.46 ms | 0.79 ms | about 0.7 ms |
  | render passes | 1.29 ms | 0.69 ms | about 0.6 ms |
  | copies, barriers | 0.88 ms | 1.51 ms | (alternate adds the rebuild) |

  The 1D / indirect cost is spread over hundreds of pipelines, each 0.1 ms per view or less, all exactly doubled by the
  second view: the game's normal per-view rendering, no single shareable stage. Native stereo costs two views of it.

## RigA 0.1.12: VR did not start (2026-11-13 16:26 RigA time)

- Steve: the game ran flat in a window in the headset. Logs (riga_20261113_170525_*, 170552_*): one start of 0.1.12 at
  16:26:14 (AlternateEyes=0 then, DLSS Ultra Performance, Sharpness 0.05, World scale 2.5); OpenXR session focused, the
  game's picture on the plate at 71 to 72 fps for 3 minutes; `EVR_AwaitWorld begins` 16:26:19 and never returned (no
  world-found.txt), session ended 16:29:40. At 16:28:45 Stereo set to Alternate eye "next start" (no world, no eye-skip
  policy). No later start. On 0.1.11 (13:19) the world was found 25 s after the start.
- Not reproduced on RigB: his ini (riga_20261113_170640_EnshroudedVR.ini, staged and deployed), build HEAD (0.1.12 plus
  timers off): world found, VR running, Alternate eye (stereo_frame eyes 1/2 alternating, eye_warp running, 47 to 51 XR
  fps). Every RigB start since the cache (14:20 on) found its world.
- Not known yet whether Steve loaded a world in that start. The failed start's await log (world-1-await, .jsonl, which
  the watcher does not send) comes along in previous_start.log at his next start.
- 0.1.13: the function cache off by default (EVR_FORK_FN_CACHE=1 to test it); RigB with his ini: VR running, Alternate
  eye 47 to 51 XR fps, Native 31.4 to 31.7 (full eye, 144 Hz null driver). Handed off 17:13 RigB time, receipt deployed.
- 0.1.13 on RigA (19:07, 19:09, 19:10 RigA time, Alternate eye at start, DLSS Ultra Performance): the same, no world found
  in any start. The 19:07 start's await log (vrlab_logs\20261113-190717_previous_start.log, fetched with riga_files; lab.py
  riga_history looks in the game root, the index is in EnshroudedVR\vrlab_logs) holds only await_world_enabled: in 2.5
  minutes not one View passed worldLike for 2 s, so not even the first camera attempt was made.
- Not the code: between 0.1.11 (6a4a96d) and 0.1.13 nothing in hooks/ or loader/ changed (the layer, shaders and fork
  files only); EVR_AwaitWorld and its timing are momotori's, untouched. Not the start delay: the wait never saw a world
  View at all, so nothing started early or late.
- Not his settings: RigB with his ini (Alternate eye at start, world scale 2.5, Tilt 1) and his game settings (the
  "Load best VR performance" values plus DLSS Ultra Performance, settings_perf.py steve_preset): world found, VR runs
  (native 30.5, alternate 48.0 XR fps). Not his PC's add-ons: the Vulkan layers, OpenXR add-ons and overlays switched off
  are the same at the working 13:19 start and at 16:26 and 19:10.
- 0.1.14: fork/fork_await_diag.hpp, called from momotori's await render hook (reads only): EnshroudedVR\logs\await_world.log
  (sent by the watcher, lab.json) every 5 s: render calls, how many with the world bit, how many world-like, and for the
  last View its wrapper flags, features, unknown features and whether the scene links back. RigB: title 0x202206 features
  (unknown 0x200000, no world bit); world 0x1cf27ff, wrapper 0xee727ff, unknown 0, found 1 m 18 s after the start; VR
  runs, Alternate eye 47 XR fps. Handed off 19:21 RigB time, receipt deployed.
- **0.1.14 on RigA (2026-11-14 07:53 RigA time), await_world.log**: the title View first (wrapper 0x102206, features
  0x202206), then from 07:53:47 his world's View on every frame (about 70 a second): wrapper flags **0xea705bf, without the
  world bit 0x40** (momotori's "world detail owner", hooks/view_resource_probe.cpp worldLike and the native diagnostic's
  checks), features 0x14f05ff, unknown features 0, scene links back. RigB's world: wrapper 0xee727ff, features 0x1cf27ff.
  Missing on RigA: wrapper bits 0x400000, 0x2000, 0x200, 0x40; feature bits 0x800000, 0x2000, 0x200. So Steve did reach
  his world; it has no detail owner, worldLike refuses it, VR never starts. On 0.1.11 (13:19) it had one. Suspect: a game
  setting changed after 13:20 ("Load best VR performance" alone, with DLSS Ultra Performance, keeps the bit on RigB).
- 0.1.15 work: the loader copies the game's settings file to EnshroudedVR\logs\game_settings.log at each start (lab.json
  riga logs), fork/await_settings.py tests settings for the world bit.
- **0.1.15 (2026-11-14)**: worldLike and the native diagnostic's check accept a world View whose wrapper has no
  detail-scattering owner (0x40), the other tests unchanged (no unknown feature, the Scene's selected View, then the
  camera); momotori's per-eye setup already treats the owner as optional (detail_scattering_owner_check only with 0x40).
  EVR_FORK_WORLD_WITHOUT_DETAIL=0 restores his test.
- What removes the owner is not found on RigB: detailScattering Disabled / Off / Low, decoObjects, all items lowest with
  useDefaultRenderSettings false, preset Low: the world View's wrapper (0xee727ff) and features (0x1cf27ff) never changed.
  So the RigA world's flags (wrapper 0xea705bf, features 0x14f05ff) come from something else (his world or where the
  character is, his hardware); "Load best VR performance" sets detail, deco and distance to Medium, not off.
- Proof on RigB with EVR_FORK_TEST_NO_DETAIL_BIT=1 (lab: every View read as if it had no owner): control with
  EVR_FORK_WORLD_WITHOUT_DETAIL=0 found no world (as RigA: world-like 0, VR never started); 0.1.15's rule found it
  (world-like 623, world bit 0), VR ran native 31.8, Alternate eye 53.6, native 31.9 XR fps, no crash (`2026-11-14\nodetail`).
  Not tested on RigB: a world that really has no owner (the eye setup without it). Handed off 08:37 RigB time, deployed.

## Steve's 0.1.15 run on RigA (2026-11-14 08:40): VR starts; the setting found; Alternate eye slower there

- VR started (await_world.log: world-like 227, world bit 0, wrapper 0xea705bf). His game settings (game_settings.log,
  `2026-11-14\riga_20261114_084714_*`): useDefaultRenderSettings false, preset Custom, DLSS Ultra Performance, shadows Low,
  contact shadows Disabled, GI Performance, reflections Performance, water Performance, fog Low, SSAO Disabled, distant
  objects Disabled, deco objects Disabled, **detail scattering Disabled**, voxel mesh Low, tessellation Disabled, point-light
  shadows Lowest, texture filtering Off, models Performance; windowed 1920 x 1080.
- RigB with all of them: the world View exactly as RigA's (wrapper 0xea705bf, features 0x14f05ff), 0.1.15 starts VR.
  One at a time (useDefaultRenderSettings false and **preset Custom**: with the preset High the game ignores the single
  values; that is why every earlier RigB settings test changed nothing): **detail scattering Disabled removes the detail
  owner** (wrapper 0xee727bf); deco objects Disabled, distant objects Disabled, tessellation Disabled do not; the
  DLSS/shadows/GI/reflections/water half removes wrapper and feature bit 0x2000, the fog/SSAO/voxel/point-light/texture/
  models half bit 0x200.
- His frame rates (game_speed.log, fpsVR History_1794645634, Pimax 72 Hz): Alternate eye 08:41 to 08:43 38.4 to 39.0 XR fps,
  fpsVR GPU about 25 ms, GPU 97 %; Native from 08:43:24 65.5 to 66.9, GPU about 14 ms, 94 %. RigB with his settings: native
  66.2 to 68.4, Alternate eye 96.4 to 98.9 (also with the null driver at 72 Hz): not reproduced. His 0.1.6 run (Alternate
  eye faster, 50 to 52 against 37) also had AfwPacing 0, so the parked pacing is not the difference.
- 0.1.16: fork_submit_timing on by default every 10 s (EVR_FORK_SUBMIT_TIMING=0 off) writing logs\gpu_timing.log (game GPU
  busy per 1 s window, largest batch) and the eye rebuild's GPU time every 600 rebuilt frames. RigB with his settings:
  native largest batch about 16 ms, 95 % busy; Alternate eye about 10 ms, rebuild 1.87 ms; native 66.8, Alternate eye 97.3.
  Handed off 09:18 RigB time, deployed.

### Steve's 0.1.16 run (2026-11-14 09:36 RigA time): the eye rebuild costs 15.8 ms there

- mod_menu: Native 09:36:45, Alternate eye 09:37:31, Native 09:38:26. gpu_timing.log (`2026-11-14\riga_20261114_094051_*`):

  | RigA 09:36 to 09:39 | Native | Alternate eye |
  |---|---|---|
  | game GPU busy per 1 s window | 93 % | 96 % |
  | game's largest batch (its frame) | 16.8 to 18.4 ms | 17.2 to 17.9 ms |
  | batches per second | about 1080 | about 700 |
  | eye rebuild GPU per rebuilt frame | | **15.8 ms mean (max 18.2)** |

- RigB, his ini (world scale 2.5) and his game settings: rebuild 1.85 to 1.95 ms, also while turning and walking;
  Alternate eye 100 against native 69.5 XR fps. So the rebuild costs about 8 times as much on his PC (RTX 5090, Pimax
  Dream Air), and in Alternate eye the game's own frame does not shrink there (it shares the GPU with the rebuild).
  Not the world scale, not the game settings, not movement.
- 0.1.17: an A/B inside one start: in Alternate eye the rebuild cycles every 12 s through 0 (as is), 1 (no flat-ray fix),
  2 (no moving rule), 4 (no own history), 8 (bilinear colour reads instead of Lanczos), 15 (all four); gpu_timing.log
  writes the mean per variant every 600 rebuilt frames (EVR_FORK_REBUILD_AB=0: off). RigB with his settings: 0: 1.87,
  1: 1.87, 2: 1.70, 4: 1.12, 8: 1.10, 15: 0.79 ms. Handed off 09:55 RigB time, deployed.

### Steve's 0.1.17 run (2026-11-14 10:08 RigA time) and 0.1.18

- mod_menu: Native 10:08:40, Alternate eye 10:10:10 (world scale 250 %), Native 10:11:01, world scale 100 % at 10:11:10,
  Alternate eye 10:11:52. XR fps: native 66.9 to 67.8, Alternate eye 35.4 to 37.8 at both scales. Rebuild GPU per variant
  (gpu_timing.log): 0 19.63, 1 19.33, 2 18.73, 4 18.48, 8 19.55, 15 18.42 ms: none of the fork's steps (flat-ray fix, moving
  rule, own history) nor the Lanczos reads is the cost; momotori's base rebuild takes about 18 ms on his PC against 0.8 ms on
  RigB with everything off. World scale does not change the cost there.
- **World scale bug (found and fixed)**: the game places each eye at the tracked position times the world scale (hooks
  cameraPosition with anchor.worldUnitsPerMeter = the menu's scale); the rebuild's oldToNew used the tracked metres. At 250 %
  the other eye's picture was moved by 40 % of the real separation. Fix: fork/fork_warp_scale.hpp, oldToNew's translation
  times the scale the menu hands to the hooks (EVR_FORK_WARP_WORLD_SCALE=0: as before). RigB at 250 %:

  | 250 % world scale | same-moment mode 2 mean / off>24 / bright | standing bright flicker (native 0.79 to 0.84) |
  |---|---|---|
  | before | 3.27 / 1.75 % / 15.7 | 12.23 |
  | 0.1.18 | 0.37 / 0.03 % / 1.55 | 0.97 |

- 0.1.18 A/B (every 12 s in Alternate eye): 0 as is, 16 ray walk capped at 12 steps, 32 the hole filler's walk off, 48 both,
  12 history off plus bilinear reads, 60 all. RigB 250 %: 2.17, 1.90, 2.15, 1.88, 1.26, 0.74 ms. gpu_timing.log also
  writes the eye geometry once (image size, fov per eye, angle and distance between the eyes, world scale). Handed off
  10:31 RigB time, deployed.

### Steve's 0.1.18 run (2026-11-14 11:09 RigA time): the rebuild loops are not the cost; 0.1.19

- Alternate eye 11:09:35 to 11:10:57 (world scale 100 %, then 250 % from 11:10:38), Native after: XR fps 34.9 to 37.4
  against 68.6 to 69.1. Rebuild GPU per variant: 0 20.18, 16 (ray walk capped at 12) 19.85, 32 (hole walk off) 19.74,
  48 both 19.82, 12 (history off, bilinear) 18.51, 60 all 18.41 ms. RigB the same variants: 2.17 to 0.74 ms. Steve: the
  ghosting above 100 % now looks like 100 % (the 0.1.18 fix works); 100 % still not good enough.
- Eye geometry (gpu_timing.log): image 3756 x 3264, each eye -48.2 48.2 -42.2 42.2 deg (symmetric), eyes turned 0.00 deg
  apart, 64.0 mm apart. Nothing unusual: not the geometry.
- Reading: on his PC the rebuild's GPU span stays about 18 ms whatever its shader does, so the span is not its own work but
  time it shares with other work on the GPU. With his settings the game's largest batch in Alternate eye is 17.2 to 17.9 ms
  on RigA (as native, 16.8 to 18.4) against about 10 ms on RigB (native 16): on his PC the game may still draw both eyes
  in Alternate eye.
- 0.1.19: gpu_timing.log counts frames by the eyes the game drew (stereo_frame eyeMask) every 10 s
  (fork/fork_eye_counts.hpp). RigB: native both eyes 272 to 318 per 10 s; Alternate eye left 268, right 269, both 0.
  Handed off 11:18 RigB time, deployed.

### Steve's 0.1.19 run (2026-11-14 13:15 RigA time): one eye per frame confirmed; 0.1.20 built

- gpu_timing.log (`2026-11-14\riga_20261114_131755_*`): Native 13:15:37, frames per 10 s: both eyes 714 to 718, XR 71.5 to
  71.8 fps, game's largest batch 15.7 to 16.0 ms, busy 89 to 94 %. Alternate eye from 13:16:39: left only 187 to 189 and
  right only 187 to 189 per 10 s, both 0, XR 37.3 to 37.8 fps, largest batch 19.9 to 20.8 ms, busy 96 %, rebuild span
  18.7 ms. **Ruled out: the game drawing both eyes.** A one-eye frame (with the rebuild beside it) costs his GPU more than a
  native two-eye frame. Eye geometry this start: fov -45 45 -42 42 deg, eyes turned 4.00 deg apart (earlier 0.00, 48.2):
  a Pimax setting may have changed.
- 0.1.20: in Alternate eye the rebuild runs 20 s on and 20 s off (the eye left out then shows its last picture at its own
  pose, momotori's plain alternate eye), each phase's XR fps in gpu_timing.log (EVR_FORK_REBUILD_OFFON=0: off); the shader
  A/B cycling is off by default now (EVR_FORK_REBUILD_AB=1). Waiting for RigB to prove it before the hand-off.
- Steve (2026-11-14): nothing changed in Pimax Play. The eye geometry difference between his 0.1.18 start (0.00 deg,
  fov 48.2/42.2) and 0.1.19 start (4.00 deg, fov 45/42) is taken as a reporting difference of the runtime's views
  (one start each, the line is written from the first two rebuilt frames) unless later starts show otherwise.
- Steve lowered SteamVR's per-game resolution for Enshrouded on 2026-11-13. Every RigA start since the 2026-11-13 13:19
  one (0.1.11) has the same eye size, 3756 x 3264 (startup.log "eye size", also in both "eyes:" lines; 0.1.6 at 20:44 on
  2026-11-12 had 4116 x 3580). So the resolution change came before all the Alternate eye comparisons of 0.1.11 to
  0.1.19, does not differ between them, and cannot explain the 0 / 4 deg and 48.2 / 45 deg fov readings (same size, other
  fov).
- 0.1.20 on RigB (lab ini, full eye, High settings): Alternate eye phases, rebuild ON 53.5 / 53.7 XR fps, OFF 59.0 to 59.8:
  the rebuild costs about 10 % there. Handed off 13:33 RigB time, deployed.

### Steve's 0.1.20 run (2026-11-14 13:48 RigA time): the rebuild is the cost on his PC

| Alternate eye, 20 s phases | rebuild OFF | rebuild ON |
|---|---|---|
| XR fps | 72.0, 72.0 (the headset's rate) | 34.1, 34.4 |
| game's largest batch | 11.2 to 12.1 ms | 22.0 to 22.4 ms |
| game GPU busy | 61 to 62 % | 95 to 96 % |
| rebuild GPU span | | 20.6 to 20.7 ms |

Native after 13:51: 676 to 678 frames per 10 s both eyes, largest batch 16.3 to 17.5 ms. With the rebuild, the game's own
one-eye frame doubles; the rebuild's span is about 20 ms whatever its shader does (0.1.18). So the rebuild running beside
the game slows both, not its own work. Suspect: momotori's completion policy (native_xr.hpp: async only when the game made
one queue in its family or the mod's own queue exists); without async the CPU waits for each rebuild on the GPU
(submitCommands wait) and CPU and GPU no longer overlap. Every RigB start: async true.
- 0.1.21 (built, not yet proven on RigB, RigB busy): gpu_timing.log writes the completion policy once (async, the game's
  queue count, the mod's own queue, binding family) and the rebuild's CPU waits (last, longest, waits over 0.5 ms).
- 0.1.21 on RigB: "completion: async yes (requested yes), the game's queues in family 0: 1, the mod's own queue no,
  binding family 0"; rebuild CPU waits: longest 0.04 ms, none over 0.5 ms. Handed off 14:08 RigB time, deployed.

### Steve's 0.1.21 run (2026-11-14 14:21 RigA time): the cause, the CPU wait for the last rebuild

| | his PC (0.1.21) | RigB |
|---|---|---|
| completion policy | async yes, the game's queues 1, own queue no | the same |
| rebuild CPU wait (waitDraw) | about 14 ms each, longest 17.2 ms, 1197 of 1200 over 0.5 ms | longest 0.04 ms, none over 0.5 ms |
| Alternate eye XR fps, rebuild ON / OFF | 36.7 to 37.0 / 72.0 | 53.6 / 59.7 |

- EyeWarp::draw (momotori) and drawMode3 (fork) always used command slot 0, so each rebuild waited for the last frame's;
  on his PC that one still sat behind the game's next frame on the GPU, and the wait held the frame's thread. momotori had
  already made the refresh pairs (drawPair) take a ring of slots 1..3 for this reason ("held the refresh thread, and with
  it the game's thread, for up to 11 ms").
- 0.1.22 (built, waiting for RigB): draw and drawMode3 take the ring too (forkUseSlot; a capture keeps slot 0;
  EVR_FORK_REBUILD_RING=0: slot 0 as before).
- 0.1.22 on RigB (15:31): rebuild CPU waits longest 0.03 to 0.05 ms, none over 0.5 ms; Alternate eye ON / OFF phases
  48.0 / 48.0 XR fps (a pacing step of the 144 Hz null driver: the rebuild costs nothing measurable here now); standing
  bright flicker 0.95 against native 0.79 (0.1.18: 0.97). Handed off 15:35 RigB time, deployed.

### Steve's 0.1.22 run (2026-11-14 17:19 RigA time): the waits are gone, the cost is GPU work of the rebuild

- gpu_timing.log: rebuild CPU waits longest 0.03 to 0.04 ms, none over 0.5 ms (0.1.21: 14 ms each). Phases: ON 37.2 to
  37.7, OFF 71.4 to 72.0 XR fps. The ring removed the wait but not the cost.
- fpsVR History_1794676758 per second (Pimax 72 Hz, RTX 5090): ON GPU frame 23 to 25 ms, GPU 97 %, CPU frame 40 to 43 ms;
  OFF GPU 8.2 to 8.4 ms, GPU 59 to 63 %, CPU 9 to 15 ms. fpsVR's "CPU" includes waiting for the GPU: the rebuild adds about
  16 ms of real GPU work a frame there. VRAM 54 to 55 % of 32 GB (fpsVR histogram): not memory.
- Steve: lowering the game's Render Resolution gave 72 Hz at once, back to slow after a few seconds of walking. 0.1.22
  still switches the rebuild off for 20 s and on for 20 s in Alternate eye; his 72 Hz moments may be those OFF phases.
- 0.1.23 (built, waiting for RigB): GPU timestamps between the rebuild's steps (first picture, own things, hole fill,
  render pass end, edge tint, rest), means in gpu_timing.log ("eye rebuild GPU per step").
- fpsVR: yes, RigA's fpsVR session files (Documents\fpsVR, .json and .bin) are fetched after each run by riga_fpsvr and
  read in every report.
- 0.1.23 on RigB (19:06): per step, first picture 1.62, own things 0.00, hole fill 0.06, pass end 0.00, edge tint 0.20,
  rest 0.00 ms: sum 1.88 against the whole rebuild's 1.88. Handed off 19:08 RigB time, deployed.

### Steve's 0.1.23 run (2026-11-15 08:22 RigA time): the first picture step holds the cost

| per rebuilt frame | his PC | RigB |
|---|---|---|
| first picture (mark 0 TOP_OF_PIPE to after the first drawPass) | 17.45 to 17.48 ms | 1.62 ms |
| own things | 0.00 | 0.00 |
| hole fill | 0.20 | 0.06 |
| pass end, edge tint, rest | 0.01 | 0.20 |
| Alternate eye XR fps ON / OFF | 38.6 to 38.8 / 72.0 | 48 / 48 |

- The first segment holds the render pass begin (clear of the headset's swapchain image and the depth buffer, the layout
  change) and the first draw. Its start mark was TOP_OF_PIPE, which the GPU can write while the game's frame queued before it
  still runs: the 17 ms may be waiting behind the game's work, not the rebuild's.
- 0.1.24 (diagnostics only): mark 0 at BOTTOM_OF_PIPE (after all earlier work in the queue), a new mark after the render
  pass begin: "first picture (pass start and clear X, its draw Y)". RigB busy with another game; 0.1.24 differs from the
  RigB-tested 0.1.23 only in these two timestamps (a timestamp inside a render pass is allowed). Handed off 08:30 RigB time.

### Steve's 0.1.24 run (2026-11-15 13:42 RigA time): the first picture's draw itself

- Per step (mark 0 now after earlier queue work): first picture 16.26 ms = pass start and clear 0.01 + its draw 16.25;
  hole fill 0.39; the rest 0.00 to 0.01. Alternate eye ON 40.5, OFF 72.0 XR fps. RigB: the draw 1.69 ms.
- Not waiting, not the clear: the first drawPass costs about 10 times RigB's on his PC, and none of the shader branches
  (0.1.17, 0.1.18) changed it. Suspect: far more fragments than the eye image (overdraw, e.g. cells with a vertex behind
  the eye placed at clip (10, 10) and stretched over the picture).
- 0.1.25: occlusion queries around the first picture and the hole fill, "pixels drawn per rebuild" in gpu_timing.log.
  RigB (his ini and settings): first picture 15.06 M samples, 0.98 times the eye image (4200 x 3652), hole fill 0.02 times;
  the draw 1.69 ms. Handed off 13:52 RigB time.

### Steve's 0.1.25 run (2026-11-15 13:54 RigA time): not overdraw; a near-constant cost

- Pixels drawn per rebuild (occlusion queries): first picture 9.32 to 9.34 M, 0.88 times the eye image (now 3496 x 3040),
  hole fill 0.13 times; per step: first picture's draw 16.80 ms. Alternate eye ON 35.9 to 38.2, OFF 72.0 XR fps.
- 0.1.24 (eye 3756 x 3264, 12.3 M px): the draw 16.25 ms; 0.1.25 (10.6 M px, 14 % fewer): 16.80 ms. With 0.1.17/0.1.18 the
  shader's work changed nothing either. So the draw costs about one 60 Hz period whatever its pixels and shader: it stalls.
  Suspect: its first write into the runtime's (SteamVR's, shared with the compositor) image waits.
- 0.1.26: in Alternate eye three 20 s phases: DIRECT (rebuilt into the headset's image), OFF, PRIVATE (rebuilt into the mod's
  own image of the same size, then vkCmdCopyImage into the headset's image); fps per phase in gpu_timing.log. RigB: DIRECT
  53.4 to 53.6, OFF 59.4, PRIVATE 53.4 XR fps, no eye_warp_failed. Not verified by picture on RigB: the PRIVATE phase's eye.
  Handed off 14:03 RigB time.

### 0.1.27, the review build (docs/ALT_EYE_REVIEW.md, 2026-11-15)

- From the independent review (branch claude/project-thread-irm0lo, 8cbc599, merged fast-forward). In Alternate eye four
  15 s phases, each a whole picture: GRID 320, GRID 160, GRID 80, NO DEPTH 320 (fill first over the whole picture, then the
  grid with no depth test or write, `forkNoDepthPipeline`). Each phase end writes its XR rate, GPU per step and pixel counts
  to gpu_timing.log. Built on RigB with no compile changes needed; version 0.1.27.
- RigB (RTX 4090, null driver, eye 4200 x 3652, lab ini), one start, 14:36 to 14:38, evidence
  C:\VRLab\evidence\EnshroudedVR\2026-11-15\review027:

  | Phase | XR fps | grid draw ms | first picture ms | hole fill ms | pixels first / fill |
  |---|---|---|---|---|---|
  | GRID 320 | 53.2 to 53.3 | 1.58 to 1.59 | 1.61 to 1.63 | 0.06 | 0.99 / 0.01 |
  | GRID 160 | 53.9 to 54.1 | 1.37 to 1.38 | 1.40 to 1.41 | 0.06 | 0.99 / 0.01 |
  | GRID 80 | 54.3 to 54.5 | 1.27 | 1.29 to 1.30 | 0.05 | 0.99 / 0.01 |
  | NO DEPTH 320 | 46.6 | 1.54 | 4.23 (fill first 2.69) | in "clear" | 0.99 / 1.00 |

  On RigB the grid's vertex count is only about 0.3 ms of the draw (320 to 80 cells: 1.58 to 1.27 ms).
- Pictures (seq capture, rebuilt right eye, `phases_sheet.png`, `edges_sheet.png`): a whole picture in every phase; NO DEPTH
  looks like GRID 320; the edge band beside the character's head and shoulder looks about the same at 320, 160 and 80 cells.
  Flicker scores per capture (flicker_test.score, captures.json) vary more within a phase than between phases.
- No eye_warp failure, every Vulkan call checked (vkCheck throws on a failed pipeline). **Not verified with the Khronos
  validation layer**: the Vulkan SDK is not installed on RigB (installing it is Steve's call).
- Handed off to RigA as 0.1.27: Steve stands still about 2 minutes in Alternate eye (8 phases).

### Steve's 0.1.27 run on RigA (2026-11-15 15:15): the grid draw is slow at every cell count, with or without depth

- Table and files: docs/riga_runs/0.1.27/ (README.md). Its draw: GRID 320 17.6 ms, GRID 160 15.5, GRID 80 13.0, NO DEPTH 320
  17.1; the fill over the whole picture (NO DEPTH, drawn first) 3.0 ms. XR fps 37.7 / 41.0 / 45.5 / 34.8. Steve: none of
  the four performed well.
- So a 16 x smaller grid saves only about 4.6 ms of 17.6, and depth state and draw order save nothing. About 12.5 ms of the
  grid draw does not depend on vertex count, pixels, depth or the target; the same shader's fill mode over the whole
  picture costs 3.0 ms. Next step is the review thread's call; no new probe built.

### 0.1.28, the guide (docs/ALT_EYE_REVIEW.md "Second round", 2026-11-15)

- From the review branch (2bef5a2, merged fast-forward); built on RigB with no changes; version 0.1.28. Phases in Alternate
  eye, 15 s each: GRID 320 (reference), GUIDE 320, GUIDE 160, GUIDE 80. In GUIDE phases "pass start and clear" is the grid
  into the quarter-size guide image, "its draw" the one triangle over the picture. gpu_timing.log now has a "GPU:" line.
- RigB: `GPU: NVIDIA GeForce RTX 4090, driver 621.01 (raw 2604679168), Vulkan 1.4.357` (nvidia-smi: 621.01). RigA was
  32.0.16.2114 (about 621.14) on 2026-11-12, from the deadlock report; 0.1.28 will log it.
- RigB, one start 15:35 to 15:38 (lab ini, eye 4200 x 3652), evidence C:\VRLab\evidence\EnshroudedVR\2026-11-15\guide028:

  | Phase | XR fps | guide grid ("clear") ms | its draw ms | hole fill ms | pixels first / fill |
  |---|---|---|---|---|---|
  | GRID 320 | 52.9 to 53.1 | 0.02 (plain clear) | 1.57 to 1.59 | 0.06 to 0.11 | 0.99 / 0.01 |
  | GUIDE 320 | 53.8 to 53.9 | 0.05 to 0.06 | 1.28 to 1.29 | 0.05 to 0.10 | 0.99 / 0.01 |
  | GUIDE 160 | 53.5 to 53.8 | 0.04 | 1.28 to 1.29 | 0.05 to 0.11 | 0.99 / 0.01 |
  | GUIDE 80 | 53.6 to 53.7 | 0.04 | 1.28 | 0.05 to 0.13 | 0.99 / 0.01 |

- Flicker (rebuilt / drawn flip ratio, 8-frame seq captures, captures.json): about 1.0 in every phase, standing and
  walking (0.87 to 1.14 away from phase boundaries); no phase stands out.
- Pictures (stand_full.png, stand_edges.png, walk_edges.png, neck_all.png): whole in every GUIDE phase; character present
  and whole; GUIDE 320 looks like GRID 320. Defect: GUIDE 160 capture stand01_153551 shows a dark square (about 20 x 15 px
  in the 1400 px crop) on the character's neck in both rebuilt frames; not in the other GUIDE 160 capture, nor in GUIDE
  320 or 80. GUIDE 80 edges look about as stepped as GRID 320. Not checked: held staff and grass (the lab spot is indoors,
  nothing in hand).
- Handed to RigA as 0.1.28.

### Steve's 0.1.28 run on RigA (2026-11-15 15:45): the guide helps, the fragment path is the cost

- docs/riga_runs/0.1.28/README.md. RigA `GPU: NVIDIA GeForce RTX 5090, driver 621.14 (raw 2604892160), Vulkan 1.4.357`
  (RigB 621.01). GUIDE 320 / 160 / 80: 51.6 to 51.9 XR fps, guide grid 0.02 to 0.05 ms, the triangle 10.5 ms, fpsVR GPU
  18.1 to 18.4 ms at 96 %. GRID 320: 38.1 XR fps, its draw 17.6 ms, fpsVR 26.2 ms. Steve: no phase fixed the performance.
- The grid itself costs almost nothing on RigA; the grid-mode fragment path over the picture costs 10.5 ms there against
  1.28 on RigB. No new build; the review thread decides.

### RigB reproduces RigA's slow rebuild in foliage (2026-11-15 15:55 to 16:30, build 0.1.28)

- docs/riga_runs/0.1.28/lab/README.md. Steve's mod ini and game settings, eye 3486 x 3031, null driver at 72 Hz, world
  scale 2.50. Its draw, GRID 320 / GUIDE 320: vault 1.21 / 0.94 ms; open terrace to the horizon 1.38 / 0.93; trees behind
  the character 2.32 / 1.51; pine and bushes filling the view 8.42 / 2.90 (1.35 x the eye's pixels drawn); camera inside a
  tree 12.11 / 3.32 (1.49 x). World scale 1.00 at the same spots: 3.91 / 1.96 and 4.71 / 2.21. DLSS Quality: no change
  (not verified that the live change reached the VR eyes).
- Masks in a foliage spot (EVR_FORK_REBUILD_AB=1, GRID 320 only): whole rebuild 16.2 ms with nothing off, 4.4 with the walk
  capped at 12 steps, 16.1 hole walk off, 15.2 history off and bilinear, 3.1 with all four. On RigB the ray walk's length
  in foliage is the cost. RigA's 0.1.17 masks did not show this (its spot unknown); not settled that it is the same.
- So the 4090 against 5090 gap was most likely the scene: RigB's earlier tests were all in the vault.

### 0.1.29, the walk fix (review a5e28c3, 2026-11-15), partial RigB proof, handed off unproven at Steve's request

- Builds unchanged; lab-only EVR_FORK_WALK_CYCLE=1 (commit 3e6b3cf) cycles the guide triangle through six walk settings,
  15 s each, in one start. RigB 16:47 to 16:54, Steve's ini and game settings, eye 3486 x 3031, 72 Hz, world scale 2.50,
  outdoors at night, camera inside dense bushes (docs/riga_runs/0.1.29/lab/). Its draw (two cycles each):
  WALK 0 (as 0.1.28) 3.19 to 3.22 ms, 87 XR fps; WALK 3 (default) 1.84; WALK 1 1.88; WALK 2 3.12 to 3.14; WALK 3 CAP 48
  1.51; WALK 3 CAP 24 1.26 (all 100 fps). Vault, same start: 0.84 to 1.06 for all.
- Flicker ratio (rebuilt / drawn) 1.00 to 1.01 median for every variant, but the scene was dark (mean grey 3): weak test.
  Not done: walking flicker, scene 2a, the neck square, a lit 2d. The 1.5 ms target was met only with CAP 48.
- Handed to RigA as 0.1.29 at Steve's request before the proof (steady: guide on, walk 3, cap 128, no phases, no cycle).

### Steve's 0.1.29 run on RigA (2026-11-15 16:55): the walk fix barely moves RigA; Native beats Alternate eye

- docs/riga_runs/0.1.29/README.md. Alternate eye 35 s: 52.5 to 53.6 XR fps, triangle ("its draw") 9.70 / 9.90 ms (0.1.28:
  10.5), hole fill 0.44 to 0.55, whole rebuild 10.4 ms, fpsVR 18.1 ms at 94 to 96 %. Native in the same start: 66 to 69
  XR fps, fpsVR 14.5 ms at 93 %.
- The walk fix saved about 0.7 ms on RigA against 1.4 ms (43 %) on RigB in foliage. RigA's cost still does not follow the
  walk length (as 0.1.18's walk caps). Not settled why; his spot is unknown.
- RigB, second start 17:11 to 17:19 (lit, sunrise; a ledge with the character, ruins and forest below; not dense:
  docs/riga_runs/0.1.29/lab/scene_lit.png). Its draw 0.86 to 1.28 ms for every walk setting. Flicker ratio median 0.995 to
  1.02 for all six settings, standing and walking (flicker_captures_lit.json). Pictures (lit_heads_by_variant.png,
  lit_character_by_variant.png): no neck square at 320 cells, character edges alike for WALK 0, 3, CAP 48, CAP 24. A lit,
  dense foliage spot was not reached in this start; the dense numbers are the night-bush ones above.
- RigA questions: fpsVR keeps VRAM only as a whole-session histogram (vramusage, % of 32 GB): 0.1.29's session (12 min,
  35 s of it Alternate eye) sat at 46 to 47 %; no per-second or dedicated / shared split, so Alternate eye vs Native
  cannot be told apart. The eye image format is only in the .jsonl (`eye_warp_enabled` format 43 = R8G8B8A8_SRGB on RigB),
  which the RigA watcher does not send: RigA's format is not verified. RigA startup.log: eye 3496 x 3040, "the headset
  software asks for 3496 x 3040, Resolution 100%"; game screen format 37, same as RigB.

### 0.1.29 at Steve's own spawn on RigB (2026-11-15 18:00 to 18:20): the gap is his PC

- docs/riga_runs/0.1.29/steve_spot/README.md. His save in RigB's lab account loads at his Flame Altar (outdoors, daylight).
  Mode 2: triangle 0.91 ms, whole rebuild 1.36, about 100 XR fps (Native 74). On RigA at the same spot: 9.7 to 9.9 ms.
  Walk 0 1.02 / walk 3 0.91; masks 0.71 to 1.39 ms. Mode 3: 0.56 ms draw, 0.75 whole, same 100 fps. Flicker ratio 1.00
  standing and walking in both modes.
- Verdict by the review's test: under 2 ms everywhere, so RigA's 10 ms is his PC, not the scene.

### 0.1.30 (2026-11-15): PR 5, the mask cycle by default, the eye format line, and a forward splat rebuild

- docs/riga_runs/0.1.30_lab/README.md. Splat (compute, Rift Apart's way): whole rebuild 0.5 to 0.9 ms against the guide's
  1.6 to 2.9 at Steve's altar and in the trees; picture v3 close but a faint strip beside the character remains.
- 0.1.30's default in Alternate eye: 72 s mask cycle (mask 60 = near-trivial pass), then 120 s guide / splat alternating,
  then the guide. startup.log names the eye swapchain format (RigB 43 = R8G8B8A8_SRGB).

### Steve's 0.1.30 run on RigA (2026-11-15 19:20): the compute splat is fast there; throttling only changed pacing

- docs/riga_runs/0.1.30/README.md. Eye swapchain format on RigA 43 (R8G8B8A8_SRGB), as RigB.
- SPLAT 0.37 to 0.39 ms, 72 XR fps, fpsVR 9.2 to 9.5 ms at 63 to 67 %. GUIDE timer 8.5 to 9.5 ms; 59 fps in the first
  minute, then held at 36 / 37 (half of 72) with the GPU 62 % busy. Mask 60 (near-trivial pass of the old shader) 7.36 ms
  against RigB's 1.01.
- Steve had changed Enshrouded's SteamVR throttling from Fixed (72, prediction 0) to Auto before this start (the whole run
  behaves the same way; the 36 lock never appeared before). Fixed throttling did not cause the slowdown; Auto adds the
  half-rate lock to the guide. RigB with throttling 0 / prediction 0: identical to Auto (masks 1.00 to 1.62, guide 1.61,
  splat 0.66, 100 fps).
- The guide's timer overlaps other GPU work on RigA (9.4 ms inside a 10.6 ms frame at 62 % busy): a span, not a cost.
- Next: make the splat's picture good enough to be the Alternate eye rebuild; it already avoids RigA's problem.

### 0.1.31 (2026-11-16): the splat (v6, own picture first) is the Alternate eye rebuild

- docs/riga_runs/0.1.31_lab/README.md. v6 = Rift Apart's order (own last picture moved first, drawn eye where nearer,
  moving or a hole), per-pixel refined colour place, edges confirmed by the drawn eye's depth. At Steve's altar and trees:
  frame step 0.45 / 0.27 against the guide's 0.42 / 0.39, flicker ratio 1.00 standing, walking and turning; 1.0 to 1.1 ms
  against the guide's 1.6 to 3.0. Default in 0.1.31; EVR_FORK_SPLAT=0 for the guide; test phases off.

### Steve's 0.1.31 run on RigA (2026-11-15 20:07): Alternate eye holds 72

- docs/riga_runs/0.1.31/README.md. Splat v6 by default: whole rebuild 0.71 to 0.74 ms (RigB 1.07 to 1.18), Alternate eye
  70 to 72 XR fps for 3 minutes then 72.0 steady, game GPU 61 to 66 % busy. The RigA slowdown is gone with the compute
  rebuild. Native not used in this start; fpsVR not fetched yet.

### Rift Apart's guide (docs/Alternate_Eye_Depth_Rebuild_Guide_RiftApart.md) against 0.1.31 (2026-11-16)

| Guide step | 0.1.31 | Evidence |
|---|---|---|
| 1 Native stereo first, kept | Done | Native is the default Stereo; native runs in every RigA log (0.1.29: 66 to 69 XR fps). |
| 2 Plain alternate eye (skip one eye per tick, send its last image) | Done (momotori) | gpu_timing.log "left eye only / right eye only, both eyes 0"; EVR_FORK_SPLAT... off phases of 0.1.20 to 0.1.26 ran plain. |
| 3 Depth, motion vectors, projection from DLSS's inputs | Done (momotori) | hooks/dlss_eval_observer.hpp depth notes (keepPicture), layer/eye_motion_fix.hpp; kept R32 depth + R16G16 object motion per eye. |
| 4 Both eyes' cameras every tick | Done (momotori) | the eye left out is rebuilt at this frame's pose (native_xr.hpp, snapshot.views[eye]). |
| 5 First rebuild from the drawn eye: forward splat, nearest wins, 3 x 3 crack close, colour where depth agrees (7 %) | Done (0.1.30 / 0.1.31) | fork/fork_splat.inl, shaders/fork_splat.comp stages 0 to 2; 7 % check; docs/riga_runs/0.1.30_lab, 0.1.31_lab. |
| 6 Own last image first, drawn eye where nearer or nothing | Done (0.1.31, v6) | splat v6; frame step 0.45 / 0.27 against the guide's 0.42 / 0.39 at Steve's altar / trees. |
| 7 Move the held image by the things' own motion | Not done | v6 uses the own picture's object motion only to switch to the drawn eye (step 8); held texels are not moved by it. |
| 8 Moving things from the drawn eye | Partly | v6: an own texel that moved by itself 1.5 depth texels or more over its frame is not used (drawn eye instead). The guide's test is 0.003 x distance per tick, where both images see the same surface. |
| 9 Gaps and edges: holes from the background side (radius 8); four depth texels per output pixel, the one the source depth agrees with best | Partly | Holes: v6 takes the own picture at the pixel's place (v3's background side, radius 4, was dropped in v4). Edges: v6 tries the landings within a texel nearest first, confirms with the drawn eye's depth at the exact place, then refines the place twice; not the guide's four-texel pick. |
| 10 DLSS motion vectors in alternate eye (object part doubled) | Done (momotori) | layer/eye_motion_fix.hpp + shaders/eye_motion_fix.comp: camera part from depth and the two cameras, object part times objectScale (2 with one eye a frame), fed to DLSS instead of the game's (EVR_AFW_MOTION_FIX, default on). |
| Testing: score against the real eye in native | Partly | fork/mode_check.py (same-moment check of modes 1 to 3: both eyes drawn, right eye rebuilt from left, compared with the real right); not wired to the splat yet. |
| Testing: paired tests (same frame, two settings) | Not done | |
| Testing: source-view tint | Not done | |
| Testing: GPU-side counters | Partly | occlusion pixel counts of the grid / fill (0.1.25); none in the splat. |
| Testing: motion blur, grain off for comparisons | Not checked | Steve's game settings are used as they are; to check in local_settings.json. |

### 0.1.32 (2026-11-16): items 1 and 2 of Steve's list

- docs/riga_runs/0.1.32_lab/README.md. Pause menu panel off (EVR_FORK_PAUSE_PANEL=1 back); Snapshot (both eyes, full size,
  PNG + JPEG + settings text, nothing on the GPU until pressed); VR bug report from the mod menu (starts at once).

### Item 5, audit of momotori's per-frame work (2026-11-16, read-only pass; not measured yet)

Play defaults come from include/evr/auto_start.hpp:136-161 (EVR_DESKTOP_MIRROR=1, EVR_UI_CAPTURE=1, EVR_LOG_BUFFERED=0,
EVR_LOG_NAME_CAP=300, EVR_PLAY_LOG=1, EVR_XR_ASYNC_COMPLETION=1; EVR_EYE_WARP always set since fork 0.1.7). Candidates to A/B at
Steve's Flame Altar, most likely costly first:

| Candidate | Where | How often | Switch |
|---|---|---|---|
| Desktop mirror: full-size copy of the right eye + blit to the game's window, plus the desktop UI's second full-screen draw | stereo_transfer.hpp:333, desktop_mirror.hpp:79/89, ui_transfer.hpp:312 | every frame / present | EVR_DESKTOP_MIRROR=0, EVR_DESKTOP_UI=0 |
| UI target copied to a mapped host buffer (about 8 MB), read only by capture paths | ui_draw_capture.hpp:213 | every UI pass | none (needs one) |
| Log flush after every event; about a dozen events built per frame (runtime_eye_pose x2, native_frame_begin, native_eye_source, native_ui_frame_evidence, native_completion_cpu_timing, game_frame, stereo_frame, ...), names capped at 300 writes but strings still built | log.hpp:154, native_xr.hpp:989-1759, openxr_client.hpp:1602-1710 | every frame | EVR_LOG_BUFFERED=1 (flush only) |
| Hooks: logWorldColorState, 3 large events with game-memory reads, per eye | view_resource_probe.cpp:1051-1094 | every eye, every frame | none |
| Fork submit timing: 2 timestamp command buffers per game submit for 1 s in 10, a mutex on every submit | fork/fork_submit_timing.hpp:149-168 | always | EVR_FORK_SUBMIT_TIMING=0 |
| Eye history: half-size blit of both eyes | eye_history.hpp:73 | every 500 ms | EVR_BUG_HISTORY=0 |
| Rebuild inputs kept (colour copy, depth pass, motion copy) per eye even in Native (EVR_EYE_WARP always set) | eye_warp.hpp:471-491 | every eye, every frame | none (fork 0.1.7 choice) |
| ui-capture.request file-exists check | ui_draw_capture.hpp:241 | every present | none |
| CPU waits: previous transfer fence, UI fence, mirror slot fence | stereo_transfer.hpp:249, ui_transfer.hpp:226/250, desktop_mirror.hpp:79 | every frame | (one frame of slack each) |
| Fork rebuild timestamps / occlusion queries | eye_warp.hpp:226-228, 729-754 | every rebuild (the splat skips the marks) | none |

### Real-eye scoring (Rift Apart's "Testing"), 2026-11-16 10:57, RigB at Steve's Flame Altar

fork/realeye.py: Native, every 30 frames the right eye made by each rebuild from its one-frame-old picture plus this frame's
left eye and compared with the real right eye of the same frame (paired: all modes on the same frames). Median per phase,
mean grey difference / share of pixels off by more than 24 / brightest 2 % difference (docs/riga_runs/realeye):

| Rebuild | Standing (51 checks) | Turning (42) | Walking (41) |
|---|---|---|---|
| 1 own picture warped | 0.81 / 0.0007 / 0.40 | 8.80 / 0.059 / 10.8 | 6.40 / 0.038 / 1.58 |
| 2 momotori's grid | 0.92 / 0.0019 / 0.40 | 7.20 / 0.042 / 7.88 | 6.40 / 0.038 / 1.56 |
| 3 own first | 0.82 / 0.0007 / 0.40 | 8.80 / 0.059 / 10.8 | 6.40 / 0.038 / 1.58 |
| 4 own + nearer | 0.82 / 0.0007 / 0.40 | 8.80 / 0.059 / 10.8 | 6.40 / 0.038 / 1.58 |
| 5 splat (0.1.31) | 0.83 / 0.0012 / 0.40 | 7.47 / 0.045 / 10.8 | 6.11 / 0.035 / 1.58 |
| 6, 7, 8 splat + steps 7 / 7, 8 / 7, 8, 9 | same as 5 | same as 5 | same as 5 |

- The splat is the best or near best: walking it is lowest; turning only the grid is lower (7.20 against 7.47), and on the
  brightest pixels while turning the grid is clearly lower (7.9 against 10.8): the own picture's highlights from a turned head.
- Steps 7 to 9 changed nothing measurable here. Steps 7 and 8 act only on own texels with object motion; the motion fix ran
  4 times in this start (vulkan.jsonl afw_motion_fix), so the own picture most likely had no valid motion in the check:
  **not exercised, not proven useless**. Step 9 acts only where neither picture has anything. Default stays off.
- Next for this tool: make sure the check frames carry the own eye's object motion, and score with something moving.

### 0.1.33 (2026-11-16): Snapshot with the HUD; the clipped prompt and the shimmer, first look

- Snapshot also saves momotori's HUD picture (-hud.png with transparency, -hud.jpg over black): RigB at the altar, 1920 x 1080,
  the HUD and no mod menu (docs/riga_runs/0.1.33_lab/snapshot_hud.jpg).
- "ed / Sitting / Sleeping" in that HUD picture: the game's own scrolling text box (flat, VR=0: "Sheltered / Sitting / S",
  flat_altar.png). Not the mod.
- Clipped button prompt: Steve's runs all log "HUD quad placed ... 0 part(s)": his HUD is one plate, the fork's element split
  (fork_menu_layer.hpp splitHud) does not cut it. momotori's notes (hooks/target_mark.hpp): the game's spatial HUD (interaction
  prompts, enemy bars, lock-on arrow) is projected with the game's own flat camera (65 deg) into the HUD picture. Hypothesis,
  not verified: a plant inside the headset's wider view but outside the flat camera's frame gets its prompt clipped at the HUD
  picture's edge. Next: a harvestable object near the altar, prompt up, Snapshot (HUD picture) at the view's edge vs centre.
- Shimmer on vegetation: present flat (VR=0, mod loaded, VR off): leaf edges against the sky change from frame to frame
  (flat_shimmer_diff.png). Flat DLSS Quality vs Ultra Performance did not separate it from the wind sway and rain (tree box
  frame difference 2.95 to 3.64 vs 2.83 to 3.23). Next: a calm, dry moment; and a run without the mod's DLLs.
- Audit A/B, 2026-11-16 11:11 to 11:31, RigB at Steve's altar, his settings, 72 Hz, Native (GPU-bound; Alternate eye sits at a
  100 fps ceiling on RigB and does not show it): normal 73.5 / 73.5 XR fps, lean (EVR_DESKTOP_MIRROR=0, EVR_DESKTOP_UI=0,
  EVR_FORK_SUBMIT_TIMING=0, EVR_LOG_BUFFERED=1, EVR_BUG_HISTORY=0) 74.2 / 74.3: about 1 % faster. Not split per switch yet.
  Costs of each: the mirror is the game on the monitor (Steve's call); buffered logs can lose the last lines in a crash; the
  history is the bug report's 10 s before the press; the submit timer is ours (diagnostic, can be off by default).

### 0.1.34 (2026-11-16): the clipped button prompt, cause found and fixed

- Not the 65 degree flat camera. Lab, Steve's Flame Altar, VR, Picture Panel, 0.1.33 (evidence
  C:\VRLab\evidence\EnshroudedVR\2026-11-16\prompt4): with the altar right of the view's middle, the headset showed
  "Y Commune wit" (s3.png), but the HUD picture of that moment (Snapshot -hud.png, o_cut) holds the whole "Commune with the
  Flame", x 1304..1604 of 1920. The cut sits at x 1480 every time ("Commune with the Fla" in n_altar, the text from x 1208).
- Cause: momotori's HUD auto-hide (include/evr/hud_fade.hpp, HudLayout). While the HUD is faded it keeps only two fixed areas
  shown: the column x 560..1300 and the band x 0..1480, y 280..880 (the band stops at 1480 so the pinned recipes in the top
  right can fade, his 2026-10-13 change). A prompt whose thing stands right of the middle starts in the band and runs past
  x 1480; its end fades with the HUD. Steve's "Press Y to harv" fits: the plant right of the view's middle.
  The fork's HUD split and momotori's spatial part (partAt, target_hud: "no_target" in this run) were not involved.
- Fix (fork/fork_hud_prompt.hpp, reachPastBand): from the HUD's small copy the auto-hide already makes (120 x 67 cells), a run of
  filled cells (alpha 6 or more, one thin cell allowed) that starts in the band's last cell and goes on past x 1480 is kept
  shown too, the first group of touching rows only, 10 px above and below. Pinned recipes start right of 1480 and do not
  join. One more push constant rectangle in ui_transfer.frag (keepPrompt, push range 96 to 112 bytes).
  EVR_FORK_HUD_PROMPT=0 turns it off. Unit test tests/fork_hud_prompt_tests.cpp uses the cells of the o_cut snapshot.
- Verified on RigB, same spot and view, 0.1.34: the whole "Commune with the Flame" shows (prompt5\t3.png, prompt5\u3.png with the
  final build); log fork_hud_prompt_kept area [1480,656,1616,681] and [1480,634,1568,670] while the HUD was hidden.
  Not verified in a headset; RigB's mirror window shows the HUD layer here.

### 0.1.35 (2026-11-16): Auto-fade HUD switch, Off by default (Steve: "can we make the HUD autofade turn off?")

- HUD tab row "Auto-fade HUD" ([Fork] HudAutoFade, Off by default), live: the layer reads momotori's screen reports
  (uiHudMode) only while it is On; Off is his "no fade" path (opacity 1). His [Picture] UiAutoHide=1 still has to be set at the
  start (the default; it lets the hooks report), the Developer tab row for it is renamed "HUD auto-hide hooks".
- Verified on RigB 12:30, Steve's altar, VR (evidence C:\VRLab\evidence\EnshroudedVR\2026-11-16\hudfade): Off, 12 s after
  the start the HUD is fully shown (a_off_12s.png); switched On by the lab request, 12 s later it is gone (b_on_12s.png; log
  native_ui_hud opacity 1 at frame 10873, hidden at 11489, about 6 s); switched Off again, back at once (c_off_again.png).
  No native_ui_hud lines at all while Off.

### Shimmer on vegetation: the game's own (2026-11-16 12:33 to 12:44, RigB, flat)

- Steve's save at the altar, his game settings, flat (VR=0) at the same view, four starts alternating the mod loaded and the mod
  off (new lab switch [Fork] ModOff=1: the loader sets nothing up, loader.log "status: Off: [Fork] ModOff=1"). 90 frames of the
  monitor at 72 a second each (fork/shimmer_ab.py), upper 45 % of the picture (trees against the sky). flicker = median
  |b - (a + c) / 2| of three frames in a row, step = median |b - a|. Calm and dry, low sun (sheet.png).

| Start | Mod | flicker | step | flicker / step |
|---|---|---|---|---|
| 0 | loaded, VR=0 | 0.548 | 0.716 | 0.765 |
| 0 | off | 0.497 | 0.628 | 0.792 |
| 1 | loaded, VR=0 | 0.713 | 0.925 | 0.771 |
| 1 | off | 0.691 | 0.899 | 0.769 |

- The same with the mod off: the leaves' frame-to-frame flicker is the game's (its temporal upscaler on thin foliage in the
  wind), not the layer. The level moves with the light between rounds, not with the mod. Evidence: C:\VRLab\evidence\EnshroudedVR\2026-11-16\shimmer.
- Not measured: whether the mod's Sharpening (Performance tab, 0.2 by default in VR) makes it look stronger in the headset.
  Cheap thing for Steve to try: Sharpening 0.


### Shimmer mitigations in VR (2026-11-16 12:47 to 13:50, RigB, Native, Steve's altar and settings)

- fork/vr_shimmer.py: one start per condition, two rounds, 48 right-eye frames (1400 x 1400 centre crop, upper half: trees against
  the sky), flicker = median |b - (a + c) / 2|; XR fps over 10 s as the cost (RigB's null driver is not capped at 72 here).
  Round-to-round noise is about 0.02. Evidence: C:\VRLab\evidence\EnshroudedVR\2026-11-16\vrshimmer (first run, no cost) and
  vrshimmer2.

| Setting (Ultra Performance unless named) | Flicker r1 / r2 | XR fps r1 / r2 |
|---|---|---|
| UltraPerformance, game default preset (L), DLSS 310.9.1 | 0.281 / 0.254 | 71.9 / 73.0 |
| Performance (preset M) | 0.325 / 0.295 | 55.5 / 56.1 |
| Quality (preset K) | 0.290 / 0.263 | 48.0 / 45.6 |
| DLAA (preset K) | 0.466 / 0.542 | 30.8 / 32.2 |
| Preset E forced (hook) | 0.295 / 0.296 | 81.0 / 82.1 |
| Preset K forced | 0.248 / 0.258 | 73.7 / 75.5 |
| Preset J forced | 0.250 / 0.274 | 73.6 / 74.2 |
| Texture LOD bias -1 more (layer) | 0.255 / 0.274 | 70.9 / 71.7 |
| Indirect lighting (dynamicGi) High | 0.261 / 0.241 | 66.5 / 66.7 |
| Indirect lighting Ultra | 0.244 / 0.261 | 61.8 / 61.3 |
| (first run) mod Sharpening 0.2 vs 0 | 0.432 / 0.420 vs 0.345 / 0.312 | - |

- The game asks NGX for preset K (Quality, Balanced, DLAA), L (UltraPerformance), M (Performance), each with the top bit set
  (0x8000000B ...). The hook (hooks/dlss_eval_observer.hpp forkPreset, EVR_FORK_DLSS_PRESET) replaced them (log
  fork_dlss_preset); E took effect on the game's own DLL 310.9.1 (the CNN model: 13 % faster). So the newer DLL (310.9.16,
  NVIDIA-signed, kept in C:\VRLab\reference\NVIDIA-DLSS\dll, not deployed) was not needed. The NGX log or indicator would need
  an HKLM registry change (Steve's call): not done.
- The game already sets the DLSS texture bias: its 16x anisotropic samplers have mipLodBias -1.585 (log2 of 1/3, Ultra
  Performance). fork/fork_lod_bias.hpp (EVR_FORK_LOD_BIAS) added -1 to 29 samplers: no change beyond noise.
- Reading: no setting cuts the shimmer by much. Sharpening raises it (keep 0). Preset E is a little worse. Preset K is a little
  better than the default L in both rounds (about 0.25 vs 0.27) at no cost. Indirect lighting High or Ultra: about the same
  flicker, 8 or 15 % slower. Lower fps means more change per frame, so DLAA's number is high partly from its 31 fps. The
  headset is the judge: a DLSS preset row for Steve to compare.

### Real-eye scoring with object motion, steps 7 to 9 (2026-11-16 13:57, RigB, Steve's altar, evening light)

- Why steps 7 to 9 scored the same as the plain splat this morning: the splat's own-picture pass (stages 0 and 1) was pushed
  without flag 8 (own motion valid), so step 7's carry by motion ((flags & 24) == 24 in project()) never ran. Fixed in
  fork/fork_splat.inl (pushFor(own, fmt | 4 | (ownMotion ? 8 : 0))). The "motion fix ran 4 times" was the log's cap of 3
  lines, not the runs: a probe (fork_native_eval, fork_native_motion_skip in hooks/dlss_eval_observer.hpp) showed the native
  check frames' motion fix runs on every right-eye evaluation with no skips.
- fork/realeye.py, evidence C:\VRLab\evidence\EnshroudedVR\2026-11-16\realeye2 (checks.jsonl). Medians of the per-check mean
  grey difference against the real right eye, the same checks for every mode (paired):

| Rebuild | Stand (51) | Turn (41) | Walk (41) |
|---|---|---|---|
| 2 grid / guide (momotori) | 0.54 | 12.42 | 10.07 |
| 5 splat (0.1.31, default) | 0.48 | 12.91 | 9.97 |
| 6 splat + step 7 | 0.48 | 12.89 | 9.92 |
| 7 splat + steps 7, 8 | 0.48 | 12.89 | 9.95 |
| 8 splat + steps 7, 8, 9 | 0.48 | 12.89 | 9.94 |

- Step 7 now acts: a small gain walking (0.5 %), none standing. Steps 8 and 9 add nothing here. Not made the default for so
  little; EVR_FORK_SPLAT_STEPS=16 turns it on. The grid is still better while turning (12.42 vs 12.91), the splat walking.

### World motion at any World scale: the main turning and walking error (2026-11-16 14:20 to 14:45, RigB)

- Why the same-moment check's turning and walking errors were 10 to 13 for every rebuild (standing 0.5), with no holes: the
  check saw no world motion at all (fork_mode_check "world_moved": false in all 162 checks of realeye2). Probe
  (fork_world_motion_skip, hooks/view_resource_probe.cpp): anchor.worldUnitsPerMeter is 2.5, and momotori's world motion
  and stale pose are made only when it is 1. The fork's World scale (0.1.7) writes it, so since then neither was made at any
  scale but 1: Alternate eye did not carry the stick's turn or walk into the kept eye (eye_warp "kept_followed": 0).
- Fix (hooks/view_resource_probe.cpp): both computed at any scale, the camera offset divided by the units per metre as
  game_stereo.hpp's stereoCameras / trackingPointFromWorld do. EVR_FORK_SCALED_MOTION=0: momotori's (scale 1 only).
- Same-moment check after the fix (realeye3, all 162 checks world_moved true):

| Rebuild | Turn before / after | Walk before / after |
|---|---|---|
| 2 grid / guide (momotori) | 12.42 / 2.14 | 10.07 / 2.04 |
| 5 splat (default) | 12.91 / 1.16 | 9.97 / 1.28 |
| 8 splat + steps 7, 8, 9 | 12.89 / 1.15 | 9.94 / 1.26 |

  About 90 % less error; the splat is now clearly the best rebuild while moving.
- Real Alternate eye (fork/alt_motion_ab.py, alt_motion_ab): with the fix every rebuilt frame follows the stale pose
  (kept_followed 4800 of 4800, 4200 of 4200), without it none. The rebuilt-vs-drawn flicker ratio is 1.00 either way (turn
  1.0004 / 1.0006 on, 1.0012 / 1.0003 off), so that metric does not show the difference; the effect in the headset is not
  verified here.
- Audit split (audit_split, 14:00 to 14:30, Native, Ultra Performance, 144 Hz): normal 72.2 / 71.7 fps; mirror off 72.5 /
  72.3, desktop UI off 72.5 / 71.3, submit timer off 72.2 / 71.0, buffered log 71.5 / 71.1, bug history off 70.8 / 71.2.
  None is outside the noise: nothing to switch off.

### What is left of the Alternate eye error, and Catmull-Rom reads (2026-11-16 14:40 to 15:00, RigB, 0.1.37 / 0.1.38)

- Per region, splat (mode 5) against the real right eye, 4 checks while moving (realeye3, same-*-err5.png, err_sheet.png):
  sharp edges (top 10 % gradient, mostly leaves and branches against the sky, the character's outline) 39 to 40 % of the
  error on 9 % of the picture (mean 4.9 to 5.6); upper half inside the trees 29 to 34 %; grass 24 to 28 %; the character's
  box 4 to 5 %. 60 to 84 % of the pixels off by more than 24 lie on edges. No holes. A thin strip at the right border (the
  part the drawn left eye does not see) comes from the own picture.
- Candidate for the edges: colour reads with a Catmull-Rom filter (9 bilinear taps, shaders/fork_splat.comp sampleCR, flag
  128) instead of one bilinear tap, which softens thin edges at part-pixel offsets. Same-moment check mode 9 (realeye4):

| Rebuild | Stand (49) | Turn (38) | Walk (40) |
|---|---|---|---|
| 2 grid / guide (momotori) | 0.42 | 1.16 | 1.06 |
| 5 splat, bilinear (0.1.37) | 0.42 | 0.93 | 0.78 |
| 9 splat, Catmull-Rom | 0.42 | 0.84 | 0.75 |

  Pixels off by more than 24: 0.0010 / 0.0011 turning (a trace of ringing). Cost in real alternation (eye_warp gpu_mean_ms,
  two starts each): bilinear 1.218 / 1.223 ms, Catmull-Rom 1.259 / 1.249 ms, about +0.03 ms.
- 0.1.38: Catmull-Rom is the default (EVR_FORK_SPLAT_STEPS default 128; =0 the bilinear reads). Verified: the real rebuild
  runs 1.253 ms (the Catmull-Rom cost).

### Rebuilt Stereo's one-eye shadow blink: momotori's shadow map copy (2026-11-17, RigB, Steve's altar in daylight)

- Steve on 0.1.38: sun spots under trees blink on and off in one eye only, not always the same eye, never in Native, sometimes
  starting up to about 10 s after switching back; "an almost cyclic count".
- Measured (fork/eye_blink.py, fork/blink_ab.py; both eyes now captured: fork_seq_capture.hpp "N E" request): one eye's
  shadowed areas are lifted about 30 to 45 % for one drawn frame (and the rebuilt frame after it, which reuses it), exactly every
  30 frames (flashes at frames 9 and 39, 14 and 44, 7 and 37, 15 and 45 of 48-frame runs); grey 20..60 x1.30..1.34, grey above 60
  unchanged: shadows, not exposure. Native: none.
- Not the cause: a per-eye frame number for the cascade schedule (hooks/shadow_projection_bridge.hpp +0x168, the game's frame
  counter, verified live): flashes with and without (blink_ab: 20 / 28 and 30 / 4). Left in, off by default
  (EVR_FORK_SHADOW_EYE_FRAMES=1). momotori's shadow history probe no longer matches this game build (signature changed).
- The cause: layer/shadow_share.hpp copies the first eye's sun shadow map layer into the second eye's when the first eye drew it
  "this present or one before" (the one before was for the desktop present between the eyes in Native). In Rebuilt Stereo the
  first eye was drawn the frame before, so the second eye got last frame's map under last frame's cascade fit.
  EVR_SHARE_SHADOW_MAP=0 (blink_share): normal 24 / 27 flashes in one eye per 8 x 48 frames, sharing off 0 / 0 in both eyes.
- Fix (0.1.39): no copies while frames draw one eye (layer/native_xr.hpp sets shadowShare::singleEyeUntil 4 presents ahead on each
  single-eye frame; log fork_shadow_share_skipped). Native keeps the copy. EVR_FORK_SHARE_SINGLE_EYE=1: copies as before.
  blink_fix, two rounds: fixed 0 / 0 flashes in both eyes, old 30 / 7 in one eye; XR fps 106.9 / 106.8 fixed, 106.9 / 106.4 old
  (the copy saves no shadow pass: each eye draws its own map, the copy only overwrote it).

### Rebuilt Stereo improvement candidates, scored (2026-11-17, RigB, Steve's altar, 0.1.39)

- fork/realeye.py with REALEYE_ROUTE facing the altar's flame for the standing phase (realeye5), medians:

| Rebuild | Stand (48, flame in view) | Turn (39) | Walk (40) |
|---|---|---|---|
| 2 grid / guide (momotori) | 0.54 | 1.60 | 0.81 |
| 5 splat, bilinear | 0.54 | 1.09 | 0.74 |
| 9 splat, Catmull-Rom (0.1.38 default) | 0.54 | 1.08 | 0.71 |
| 10 = 9 + effects from the drawn eye (flag 256) | 0.64 | 1.09 | 0.72 |

  Mode 10 (where both pictures see the same surface but the colours differ a lot, take the drawn eye) is worse everywhere
  (bright pixels 1.25 to 2.79 standing): the drawn eye's colour there brings its own parallax error. Rejected; flag 256 stays
  for the check only.
- Shares of the error of mode 9 in the 4 moving captures (same-*.ppm): the right-border strip that only the eye's own picture
  covers is 0 to 44 px of 3486 wide and 0 to 6 % of the error (only while turning right); sharp edges 19 to 41 %; the rest,
  spread thin over the picture, 54 to 81 % (about the standing level: one frame of time between the pictures).
- Ranking for Steve's list: (1) edges, already improved by 0.1.38's Catmull-Rom reads, the largest share left; (2) the border
  strip, small, fixable only by drawing a few % wider than the view (a cost); (3) animated effects from the drawn eye: worse,
  rejected; (4) the rest is the one-frame time difference itself.

### 0.1.40 (2026-11-17): step 7 on, edge margin option, ideas scored, menu tooltips

- Guide step 7 cost in the real rebuild (fork/step7_cost.py, eye_warp gpu_mean_ms, 2 starts each): 128 (without) 1.265 / 1.272
  ms, 144 (with) 1.269 / 1.250 ms: nothing measurable. On by default since 0.1.40 (EVR_FORK_SPLAT_STEPS default 144). Steps 8
  and 9 stay off (no gain).
- Edge margin (include/evr/openxr_client.hpp forkEdgeMargin, EVR_FORK_EDGE_MARGIN percent; menu "Rebuilt Stereo edge margin"
  Off / Small 2 % / Medium 4 %, [Fork] EdgeMargin through the loader, next start): each eye drawn that much wider left and
  right with that many more pixels (swapchain 3486 to 3695 at 6 %); the field submitted is the one drawn. Cost (Native, Ultra
  Performance, XR fps, 2 rounds, margin_cost): 0 % 71.4 / 72.4, 2 % 70.5 / 72.3, 4 % 70.8 / 71.0, 6 % 70.5 / 71.2, about 1 to
  2 %. Its gain is the border strip (0 to 6 % of the turning error, 0 to 44 px), computed from the strip's width, not measured
  in the headset.
- Ideas scored with the same-moment check (realeye6 Ultra Performance, realeye7 Quality), medians stand / turn / walk:

| Rebuild | Ultra Performance | Quality (depth 2x finer) |
|---|---|---|
| 2 grid / guide | 0.42 / 1.19 / 0.97 | 0.46 / 1.16 / 1.01 |
| 9 splat, Catmull-Rom (default) | 0.39 / 0.87 / 0.75 | 0.41 / 0.90 / 0.75 |
| 11 = 9 + 50/50 blend at drawn-eye depth edges (flag 512) | 1.68 / 2.02 / 1.98 | 1.30 / 1.69 / 1.50 |

  The edge blend is much worse: rejected. A finer depth (Quality renders twice as fine each way) gives the same error: a
  higher-resolution depth for the splat would not help. Temporal smoothing of the rebuilt eye at edges was not built: it holds
  the edge a frame longer, the same kind of lag that made "effects from the drawn eye" and the edge blend worse.
- Menu: a one-line tooltip for every row (fork/fork_menu_briefs.hpp, shown first in the explanation box; fork_menu_tests checks
  every row has one); long tabs get shorter rows so the box keeps room. Pictures of every tab: docs/menu (fork_menu_tests.exe
  <bmp> <folder>). Layout proposal for Steve: docs/MENU_LAYOUT_PROPOSAL.md.

### Steve's 0.1.40 run (2026-11-17 12:58, RigA) and what applies live (2026-11-17, RigB)

- His start: mod Resolution 100 % (eye 3496 x 3040), Rebuilt Stereo, Sharpness 0, [Fork] DlssPreset=11 (K). Game settings at
  that start (game_settings.log): DLSS Balanced, render scale 1, shadows Medium, contact shadows on, indirect lighting High,
  SSAO Medium, point light shadows Medium, models Quality, texture filtering High. His 0.1.38 starts (2026-11-16 19:10) also
  had DLSS Balanced (loader.log "dlss Balanced->Balanced"); on 2026-11-15 he had Ultra Performance, shadows Low, GI
  Performance, SSAO off, models Performance, render scale 0.9.
- At Balanced the game itself asks for preset K (0x8000000B), so the K row changed nothing for him.
- fpsVR (72 Hz): 0.1.38 run 2026-11-16 19:11 GPU median 7.8 / p90 10.5 / p99 18.2 ms, CPU 10.5 / 12.2 / 18.4, reprojected
  10 %; 0.1.40 run 2026-11-17 12:58 GPU 9.9 / 13.3 / 19.5, CPU 10.9 / 16.4 / 24.0, reprojected 40 %. The GPU's p90 is at the
  72 Hz budget (13.9 ms) and the CPU's p90 above it: both limit.
- Live in VR or not (RigB, Native, his 2026-11-17 settings, game paused menu then play): DLSS Balanced to Ultra Performance in
  the game's own menu: written to local_settings.json at once, XR fps 37.5 / 37.1 before, 37.1 after, 36.8 after closing the
  menu. Shadows Medium to Performance: no change either. After a restart (back to back, same spot): Balanced Native 36.0 /
  36.3 fps, Rebuilt Stereo 57.9 / 58.8; Ultra Performance Native 51.1 / 49.0, Rebuilt Stereo 77.2 / 77.1. The game's graphics
  settings apply in VR only at the next start (verified for DLSS mode and shadows).

### 0.1.41 (2026-11-17): World scale is third person only

- hooks/view_resource_probe.cpp: in momotori's first person (pad style 1) the anchor's units per metre are 1 (life size); the
  menu's value is kept and used again in third person; the ini is not written. Log fork_world_scale_used on each change. RigB:
  scale 2.5 (pad style 2), view=PadFirst 1.0, view=PadThird 2.5; EnshroudedVR.ini still WorldScale=2.5.

### 0.1.42 (2026-11-18): first person Rebuilt Stereo fixed, stick looks up and down in first person, reticle

- First person Rebuilt Stereo (Steve: "doesn't quite work right"). Same-moment check in the pad's first person (realeye.py with
  REALEYE_REQUEST="stereo=0|view=PadFirst"), before: splat stand 1.08 / turn 7.32 / walk 12.12 (realeye_fp2), near things doubled
  (the altar's rim twice). Check modes 12 (the previous frame's world motion) and 13 (none) ruled out a one-frame offset. Cause:
  since 0.1.41 the game draws first person at world scale 1, but the rebuild's eye separation (fork/fork_warp_scale.hpp
  forkWarpWorldScale) still came from the menu's World scale (2.5). Fix: the hooks tell the layer the scale they draw with
  (evrForkSetWarpWorldScale, layer/native_xr.hpp) whenever it changes; the menu no longer sets it. After (realeye_fp3): stand 0.41,
  turn 0.97, walk 1.37. Third person after (realeye_tp): stand 0.44, turn 0.86, walk 0.97 (before 0.39 / 0.87 / 0.75; the grid
  moved the same way, 0.97 to 1.10 walking: the scene, not the change; third person's scale path gives 2.5 as before).
  Swinging was not scored.
- Pad first person looks up and down with the right stick (Steve: "vertical head lock off"): hooks/root_camera_bridge.hpp anchor()
  takes the game camera's pitch in pad style 1 (EVR_FORK_FIRST_PERSON_PITCH=0: level as before). Third person keeps Decoupled
  pitch; the menu value is not changed or written. RigB mirror shots (2026-11-18\fp): stick up shows the sky, down the ground.
- Reticle (fork/fork_reticle.hpp): the plain game shows none for melee (flat, mod off, Rusty Sword idle and with LT; Steve has no
  ranged weapon on his bar, so ranged not checked). A dot straight ahead of the left eye at the distance under the middle of the
  view (the kept left-eye depth's centre 3 x 3 texels, read one frame late, fork_splat.inl forkCopyCentre), drawn into both eyes
  with momotori's dot, only during play and not while his motion-controller aim mark shows. Menu (HUD tab) "Reticle": Off / First
  person only (default) / Always, live. RigB: fork_reticle distance 6.8 m ahead, 0.70 m looking down; the dot's two pictures sit
  closer together far away and further apart near, as they should (2026-11-18\ret r0_zoom.png, r1_zoom.png).

### Steve's Rebuilt Stereo mismatch in a lantern-lit cave (2026-11-30, RigA snap, 0.1.42; RigB repro not reached yet)

- Steve: "There is some mismatched shaders when in rebuilt stereo". One snapshot pair fetched (`lab.py EnshroudedVR riga_snaps
  "EnshroudedVR\snaps"`; the default folder vrlab_snaps is empty): snap-20261130-213550, Rebuilt Stereo, eye 4228 x 3676, his
  settings that start: DLSS Performance, shadows Low, point light shadows Low, dynamic GI Performance, reflections Performance,
  SSAO off. A mine/cave lit by a hanging lantern (docs/riga_runs/0.1.42/steve_cave/pair_quarter.jpg).
- What differs (left_wall_L_vs_R.jpg, the right eye shifted 45 px for parallax): the rock face left of and above the lantern
  is lit orange in the left eye and dark in the right eye, a large soft-edged area; the right wall matches. eye_mismatch.py on
  the whole pair: MAD median 2.48, p90 5.37. Lighting from the lantern (its point-light shadow or the indirect light), not a
  texture or material. Which eye that frame drew is not recorded in the 0.1.42 .txt (added in the lab build, see below).
- RigB, 0.1.42 and the lab build, Steve's altar: no mismatch outside. Same-frame pairs (new lab request `eyesnap=1`, the menu's
  Snapshot; `fork/light_mismatch.py snaps`) at sunrise, MAD median per pair: Native 3.11 / 3.37 / 3.59 / 4.37 / 4.36 / 4.04,
  Rebuilt Stereo 3.93 / 4.24 / 4.58 / 3.78 / 3.91 / 3.84 (foliage motion dominates; no Rebuilt-only area). At night by the
  altar flame (sequential per-eye captures, `light_mismatch.py`, noisy with the flame's flicker): Rebuilt 1.3 to 3.9, Native
  1.3 to 3.7, no persistent area. So far it needs an enclosed space lit by a placed light.
- Candidates read in the code (not tested yet): in a frame that draws the right eye only, the right eye borrows the left eye's
  many-lights shadow object (point-light shadow atlas, View+0xf28), streaming, fog and exposure (view_resource_probe.cpp
  afwShareLeft, EVR_AFW_SHARE_LEFT=0 / EVR_SHARE_MANY_LIGHT_SHADOWS=0 switch them off); each eye keeps its own dynamic GI
  object, updated only in its own frames, so any GI schedule on the game's frame number would see one parity per eye (as the
  shadow cascades did, fork_shadow_frame). A/B of those switches needs the cave.
- RigB trap found tonight: this session's shell runs elevated. A game started from it is elevated too, and the Vulkan loader
  (1.4.357) then ignores VK_LAYER_PATH, so the mod's layer never loads ("the mod's Vulkan layer did not prepare OpenXR", no
  vulkan.jsonl, the game's enshrouded.log lists no VK_LAYER_EVR_diagnostic). SteamVR started elevated gives xrCreateInstance -2
  to an unelevated game. Fix used: start SteamVR and the game through explorer.exe (unelevated), then `lab.py launch` (claims
  RigB, "already running") and the pad sequence of to_game.py.

### Saves load at the spawn point, not where you quit (2026-12-01, RigB lab account, game build 26430625)

- Steve asked. Lab saves backed up first (C:\VRLab\backup\EnshroudedVR\saves-2026-12-01). Walked about 60 m into the forest
  (quest marker 367 m to 425 m): quit to main menu and load again in the same game, the character was at the Flame Altar (371 m);
  quit to desktop, restart, load: the meadow by the altar (367 m), the same spot as every start that day. Screenshots in
  C:\VRLab\evidence\EnshroudedVR\2026-12-01 (walked_b, reload_menu, walked_c, restart_load). So a save made in the cave loads at
  his altar: no use for the repro.

### 0.1.43 (2026-12-01): "Light test" row for the cave mismatch, snapshot names the drawn eye

- Performance tab, "Light test": Normal / Own lamp shadows / Own everything, live, [Fork] LightTest. Only frames that draw the
  right eye alone change: Own lamp shadows keeps the right eye's own point-light shadow atlas (View+0xf28) instead of the left
  eye's; Own everything lends none of the left eye's objects (as EVR_AFW_SHARE_LEFT=0: streaming, point-light shadows, fog,
  exposure). Native is untouched. There is no GI row: momotori does not share GI between the eyes at all by default (each eye
  keeps its own; EVR_GI_BORROW_SCREEN / gi share are opt-in), so there is nothing to switch off there.
- RigB, Steve's altar in daylight, Rebuilt Stereo, his settings, two rounds of 30 s each: XR fps median 73.6 / 73.7 Normal,
  73.8 / 73.9 Own lamp shadows, 73.9 / 73.7 Own everything; no crash, no warnings. Log fork_light_test on each change:
  setting 0 lent true / atlas lent true, 1 true / false, 3 false / false. Same-frame MAD 6.27 / 4.43, 5.56 / 3.71, 4.88 / 5.89
  (foliage noise, no lamps here: not a verdict).
- The snapshot .txt now has "this frame: left eye drawn, right eye rebuilt" (or the other way, or both drawn).

### Port to Enshrouded build 27063612 (2026-12-01, fork 0.1.44; Steve: "lets go independent")

- Game update: Steam build 26430625 (enshrouded.exe 5d9ef2f140b8...) to 27054636 (9dc2f50dbc4e..., 07:52) to 27063612 (20f1d447dffb...,
  TimeDateStamp 1796136902, SizeOfImage 0x2a7c000). 0.1.43 on RigA said "Off: this version of the game is not the one the mod was made
  for" (the build gate). momotori had no port yet (his latest 0.9.27, 2026-11-24, for 26430625).
- Old exe for the comparison: Steam console `download_depot 1203620 1203621 7226436020230696061 2394347199373614354` (manifest from
  RigB's depotcache, dated with the old install); exact sha256. Kept in C:\VRLab\re\EnshroudedVR\exe (also 27054636 and 27063612, the
  matcher caches and reports). The rest of the 29.5 GB download deleted (CLEANUP_LOG).
- Addresses: momotori's tools/match_functions.py + apply_rematch.py, hooks and layer: 837 addresses, 195 patterns rebuilt; hooks 395 of
  421 sites matched (the rest structure offsets). By hand: 10 in-function patterns whose bytes changed (fog camera load rbp+0x2b6a8 ->
  0x2b6e8, vfx gates, transparent constants rbp+0x3fd0 -> 0x3fe0 and rows 0x4840 -> 0x4850, UI sender 0x47d4e0 -> 0x480af0, bow spawn),
  3 call-byte arrays, 34 call sites / tables the tool does not scan (struct-initializer arrays: stable frustum callers, view collectors
  0x1e1ba0 -> 0x1e40f0 and 0x1bc810 -> 0x1beb00, attachment callers, vfx model callers, ...), and literals the tool took for addresses
  (bounds 0x1000000 and 0x100000, 0x7d0000, settings offset 0x34088) put back.
- Structure changes found live (RigB, each with a log line or dump; the build check passes, the hook then fails on its own check):
  | Object | 26430625 | 27063612 | How found |
  |---|---|---|---|
  | ECS query task state: tick / entity tables | +0x820 / +0x830 | +0x828 / +0x838 | EVR_LAYOUT_DUMP=1 state dump (root camera "invalid entity/tick table"); both tried in root_camera, +8 in 10 observers |
  | Graphics backend: instance / physical / device | +0x778 / 0x780 / 0x788 | +0x788 / 0x790 / 0x798 | layer create_device against game_session_queue_lease (the instance was read as the device) |
  | Backend device context {device, physical, -, platform} | +0x15e8 | +0x1600 | fork_backend_layout / fork_backend_platform scans |
  | Platform queue table / count | +0xdd0 / 0xdd8 | +0xdd8 / 0xde0 | fork_backend_platform |
  | Render owner (View+0): settings bytes, scene, view, pools, marker, resolution | 0x84, 0x98, 0xa0, 0xa8, 0xd8, 0xe8; size 0xf8 | 0x8c, 0xa0, 0xa8, 0xb0, 0xe0, 0xf0; size 0x100 | fork_owner_dump (width/height/scale unchanged at 0x1c/0x20/0x24) |
  | View head 0x30..0xf0 | config 0xc4, light/decal/second/fog capacities 0xc4/0xc8/0xcc/0xd0, DoF request 0x6c | +0xc: 0xd0, 0xd0/0xd4/0xd8/0xdc, 0x78 | factory 0x106d40 and constructor 0xfdb10 diff; crash in the factory, then "point light capacities differ" |
  The rest of the View (0x240.., lights 0x570.., counters 0xb50.., 0xf28, 0xfa0, 0x1110..) and the size 0x1140 are unchanged (votes of
  the old instructions' displacements against the same instructions in the new build).
- Build check: include/evr/game_build.hpp supported(): the header of 27063612, or three critical signatures at their places (render
  0x12dd90, eye projection 0x11bc70, clustered lights 0x67980). Used by the loader, the layer and the hooks (14 places).
- RigB result (27063612, Steve's ini, null driver, night): VR starts, both eyes drawn; Native 24.9 / 25.2 XR fps, Rebuilt Stereo 41.4 /
  41.6 (eye 4200 x 3652 at RenderScale 1.0); third and first person; HUD layer captured; mod menu opens and closes with input held back;
  Light test row present. Same-frame MAD 2.0 to 2.2 in all four (docs/port_27063612/*.jpg).
- Still off (the hook's own check refuses; the feature stays out, the rest runs):
  head_visibility (the game's culling shader changed: sha256 no longer 79a390a3...; hides the head for hands-only/first person with
  motion controllers), the shadow receiver and GI probe replacement shaders (the game's shaders changed; the game's own are used, as in
  flat), hit_event_intake and input_shadow (motion-controller melee/inputs). Already off in 26430625 too: water_feedback, input_sender_copy,
  input_picking, terrain_ready and download_feedback diagnostics. Not checked: Quest / Virtual Desktop, water, building, menus inside the
  game, long sessions.
- RigB trap again: the session shell is elevated; the game and SteamVR must start through explorer.exe.

### Port to Enshrouded build 27093864 (2026-12-03, fork 0.1.45) and the 0.1.44 cross-check

- Game update: 27063612 to 27093864 (Hotfix 1.0.2.3, enshrouded.exe sha256 12360f808cd3..., TimeDateStamp 1796228141, SizeOfImage
  0x2a7b000; RigB's copy dated 2026-12-03 07:10). 0.1.44 on RigA (Steve 2026-12-03 16:41) logged "Off: this version of the game is
  not the one the mod was made for": the three critical signatures moved (render 0x12dd90 -> 0x12dcf0, eye projection 0x11bc70 ->
  0x11bb60; clustered lights 0x67980 unchanged). Whole .text shifted (every page differs). Exe kept in
  C:\VRLab\re\EnshroudedVR\exe\12360f80-build27093864.
- momotori released 0.9.28 (port to 27063612) and 0.9.29 (port to 27093864) meanwhile (upstream b3c9c16, Unlicense). Used as a
  reference map, not merged.
- Cross-check of 0.1.44 against his 0.9.28 (same exe): 391 of 395 shared address changes agree. Our 0.1.44 port had these wrong
  or missing, fixed in 0.1.45 from his side (commit a32e0e1): Patch 1.0.2.0 input layout (ClientCursorInput +8: mask 0x3a8, digital
  0x3b0, toggleConfig 0x5a0, inputMode 0x5a9, whole 0x608; player input +8; ClientPlayerSettings 12 -> 16), input bit numbers
  (BuildingModeFlyHorizonLock added at 40: RangedCombatArm 50 -> 51, Sneak 55 -> 56), ready byte context+0x2c61 -> +0x2cb1, cursor
  camera +0x640 -> +0x650, UI bundle (input assets +0x5a0, hud 0xd918 -> 0xdee8), ammo list (+0x3d8, 105 entries), impact query
  0x4a0 -> 0x490, collider task state 0x840 -> 0x848, building cursor pattern, prompt pad function (ours hooked a byte-identical
  duplicate), input UI state offset 0x36f20 -> 0x358e0, two rel32 reads one byte early (head visibility 0xb0b5f, ui state
  0xbdc3ce), the hotplug table 0xfdc158, owner settings 0x8c -> 0x90, masks/bounds 0x100000 that our tool had moved to 0x101820
  (freezing vignette flag, melee and event bounds), hit intake queue offset, head-hiding shader patch and GI lighting shader ids
  for the new shaders, and his teardown fault guard (native_xr.hpp + DllMain). Not taken: the shadow receiver replacement
  (needs a newly prepared shader from the new game shader; stays off as in 0.1.44).
- 0.1.45 addresses for 27093864 (commit 8d26df9): 634 literal changes from his 0.9.29 map, 18 from tools/shift_rematch.py where his
  map has none (water displacement, test fixtures), water caller/counter by hand, 8 pattern / call-byte strings. A static
  check (scratch script: every {rva,"pattern"} pair and each file's rva+pattern) gives 142 matching, and the same 35 the
  checker misreads at 0.1.44 against 27063612 (not real failures). ctest 150 of 159 (the usual 9 environment / motion
  fixtures fail).
- Not verified yet: a run on RigB (RigB was busy with another game).

## 0.1.46 (2026-12-03, build 27093864): loading panel and warm-up time

- Plate during warm-up: 1920 x 1080 (screen_xr_ready), format 37. EVR_SCREEN_XR_DUMP=0,60 in [Environment] dumps world plate frame 60 to logs\<start>\native-xr\screen-plate-world.rgba8 (raw RGBA). Panel 540 x 135 at the lower edge: p146_plate_world60.png. Verified live on RigB.
- Warm-up, openxr.jsonl: native_frame_begin +280.77 s, screen_plate_world_frame +281.15, first stereo_frame / native_game_pair_submitted +290.56: 9.8 s from world found to the first pair.

## Port to Enshrouded build 27234833 (2026-12-12, fork 0.1.47)

- Game update of 2026-12-09/10: Steam build 27093864 to 27234833 (enshrouded.exe sha256 598f0973a2bc5752..., TimeDateStamp
  1796740897, SizeOfImage 0x2a7c000; game's own "Build version 1321983" on the title screen). Steve on RigA 2026-12-12: VR did not
  start (the build check switched the mod off, as in earlier updates; his log not fetched). Exe kept in
  C:\VRLab\re\EnshroudedVR\exe\598f0973-build27234833.
- momotori released 0.9.34 (commit 550732d, 2026-12-10) for this exe: a pure address port (shift_rematch, four call distances
  by hand, the water counter read). Applied to the fork with `git cherry-pick -n 550732d`; 16 files conflicted only because of the
  fork's comments and edits near the lines, and were resolved by applying each of his changed lines onto ours when the code part
  of his old line matched exactly one of our lines (100 lines). By hand: game_build.hpp header and the critical signatures
  (render 0x12dcf0 -> 0x12dd40, eye projection 0x11bb60 -> 0x11bbb0, clustered lights 0x67980 unchanged; each found once in the
  new exe), vfx_decal_rebase second payload caller 0x1b4b55 -> 0x1b4ba5, hotplug table 0xfdc9e8 -> 0xfdcd18 (entry 0xfdc9c5 ->
  0xfdccf5). His new files level_catch_up.hpp and motion_matrix_watch.hpp left out (not in the fork).
- Static checks (scratch scripts, 2026-12-12): no old address that his commit moved is left in our code; for all 893 code
  literals inside .text, the bytes at the new address in 27234833 match the bytes at the old address in 27093864 except constants
  and masks (0x100000, 0xffffff, ...), data offsets that also match his port, and two diagnostics he moved himself (terrain
  ready, cpu arena). Build: Release OK, ctest 150 of 159 (the same 9 environment / motion fixtures as before).
- RigB run (2026-12-12 20:01 to 20:18, lab ini, null driver at 72 Hz, lab world): build check passes, 50 hooks report enabled,
  only the same 5 optional ones skipped (water_feedback, input_sender_copy, input_picking, terrain_ready, download_feedback),
  GI reproject skipped as before. Native: same-frame pair level (median dy 0.00 px, max 0.13) with near tiles shifted more
  than far (bottom +38, middle +12, top +6 px). Rebuilt Stereo: right eye drawn, left rebuilt, median dy 0.00, parallax
  bottom +46 / middle +26 / top +4 px. Mod menu opened and closed by keyboard, snapshot worked. Not checked: first person,
  Quest / VD, fps on RigA.


## Stage B: code map, the mod finds its addresses at start (2026-12-13, fork 0.1.48, game build 27234833)

Goal (Steve 2026-12-12): port game hotfixes ourselves, no momotori. Instead of rewriting ~650 fixed addresses per hotfix, the mod
now maps them itself at start.

How it works (`source/vrmod/include/evr/code_map.hpp`, table `code_map_table.inc`, generator `fork/stageb/make_code_map.py`):
- 487 anchors: a 40 byte signature at each address the mod uses in .text, taken from the known exe (27234833). Call and jump
  distances and RIP-relative offsets are wildcards (capstone).
- At start on an exe whose header differs: each anchor is searched at its expected place (shifted like the last one found), then
  within 2 MB, then in the whole .text. Only a single match counts.
- An anchor is kept if a neighbour within 64 KB moved by the same distance, or if it is alone and unique in .text with at least
  32 fixed bytes.
- Every address the mod uses goes through `evr::GameBase` (`baseAddress + rva` maps forward, `x - baseAddress` maps back). Between
  two kept anchors that moved by the same distance the address moves with them; where they disagree the address is "unsure" and
  points at a 64 KB zero block owned by the mod, so that feature fails safe instead of writing into the wrong place.
- The mod runs only if at least 75 % of anchors are kept and the critical signatures sit at their mapped places; otherwise it stays
  off as before. On the known exe the map is the identity (zero difference). With under 10 anchors kept (not the game, unit tests)
  it is the identity too.
- Byte checks that held call distances were changed to wildcards or to `evr::callsTarget` (checks a call's target): root camera
  bridge, projection call at 0x12ecf6, bow spawn, shared resolution 0x54870, object watch 0x1c0b30 (found by
  `fork/stageb/pattern_audit.py`).
- Log line `fork_code_map`: known_build, usable, anchors, found, kept, ms, exe_time_date_stamp.

Offline check against the two past hotfixes (`code_map_check`, compared with our verified ports by `check_cpp_map.py`):

| Older exe | Placed right | Wrong | Unsure (fail safe) | Result |
|---|---|---|---|---|
| 27093864 (hotfix 1.0.2.3) | 431 | 0 | 22 | mod runs |
| 27063612 | 452 | 0 | 18 | mod runs |
| 26430625 (Patch 2, big update) | | | | stays off, 56 % kept |

Search time about 0.28 s offline (Boyer-Moore-Horspool).

Live on RigB:
- 0.1.48 on 27234833: `fork_code_map known_build true`, 50 hooks on, the same 5 optional hooks off as 0.1.47, Native pair level
  by script (median dy 0, max 0.75 px; parallax 46/22/3 px near to far). Zero difference: verified.
- 0.1.48 on the old 27093864 exe (swapped in by hand, the game's data files stay at 27234833): `known_build false, usable true,
  found 414, kept 409, 276 ms`, 48 hooks on (head_visibility and status_vignette fell to unsure and were skipped), VR started and
  showed stereo. About 6 s later the game crashed: ACCESS_VIOLATION in enshrouded.exe+0x105843e reading 0xd40000020a, no mod
  frame on the stack (dump enshrouded_20261213_064430, read with `fork/stageb/dump_where.py`).
- Control: the same old exe with VR=0 played over 90 s in the world without a crash. So the crash is not explained by the exe and
  data mismatch alone. Cause: not verified. Candidates: a hook that was mapped right but whose game structure offsets changed in
  that hotfix (the code map moves code addresses, not field offsets), or the exe/data mismatch in a path only VR reaches.
- Next test when time allows: run 0.1.46 (exact port for 27093864) on that old exe with VR=1. If it crashes the same way the code
  map is cleared; if not, compare which hooks differ.

Caveats:
- The map moves code addresses only. Structure field offsets and data addresses (.rdata/.data) are not mapped; a hotfix that
  changes them still needs a hand port.
- Anchors in duplicated functions (building_cursor_ray, fishing_charge, head_visibility) are often unsure; longer signatures would
  help.
- After every port, regenerate the table from the new exe: `py -3.12 -I source/vrmod/fork/stageb/make_code_map.py source/vrmod
  <new exe>`.
