# Fork notes

Steve's fork (scubasteve2365/EnshroudedVR) of momotori01/ENSHROUDED-VR-MOD. This file lists every place where the fork
changes momotori's code, so an upstream merge knows where to look.

## Branches

| Branch | What it holds |
|---|---|
| `upstream` | An exact mirror of momotori01/ENSHROUDED-VR-MOD `main`. Never commit to it. Update it with a fast forward only |
| `main` | Steve's mod: `upstream` plus the fork's changes. Started equal to upstream 0.9.22 (commit `8ce1559`, game build 26430625) |
| feature branches | One per piece of work, merged into `main` when proven |

## Independent since 0.1.44 (2026-12-01)

Steve: "yeah, lets go independent". The fork ports game updates itself and no longer waits for momotori. The first port was
Enshrouded build 27063612 (RE_NOTES.md "Port to Enshrouded build 27063612"): momotori's own carry-over tools
(`vrmod/tools/match_functions.py`, `apply_rematch.py`) plus hand fixes, then structure checks live on RigB. Consequences:

- `upstream` stays a mirror for reference. momotori's 0.9.23 to 0.9.27 are not merged; cherry-pick candidates: 0.9.23 freeze fix
  and freeze recorder, 0.9.24 freeze at VR start and the mod's environment kept out of other programs, 0.9.25 DLSS model choice
  and one hand untracked, 0.9.26 held items list, 0.9.27 VR with NVIDIA's presentation layer in the driver.
- Every address of `hooks/` and `layer/` now belongs to the fork's port; a momotori merge would conflict on most of them. Take his
  fixes as cherry-picks of logic, never his address changes.
- The build check is `include/evr/game_build.hpp` `supported()` (the header, or the critical signatures).
- Old executables and the matcher's caches: RigB `C:/VRLab/re/EnshroudedVR/exe` (not in git). For the next update: keep the
  current exe before Steam replaces it, or fetch it with the Steam console's `download_depot` (manifest from Steam's depotcache).
- Stage B (0.1.48, 2026-12-13): the code map (`include/evr/code_map.hpp`) finds every code address at start on a changed exe;
  details and limits in RE_NOTES.md "Stage B". After each port: keep the new exe in `C:/VRLab/re/EnshroudedVR/exe/<sha8>-build<n>`,
  run `py -3.12 -I source/vrmod/fork/stageb/make_code_map.py source/vrmod <exe>` to regenerate `code_map_table.inc`, and run
  `fork/stageb/pattern_audit.py` against the previous exe to find byte checks that still hold call distances.
- Ports so far: 0.1.44 (27063612, own tools), 0.1.45 (27093864, momotori's 0.9.29 map as reference), 0.1.47 (27234833, momotori's
  0.9.34 port commit 550732d cherry-picked and applied line by line onto the fork's files; RE_NOTES.md "Port to Enshrouded build
  27234833"). His address-only port commits apply cleanly this way when they come out first; check them against the exe anyway.

## Rules

1. New code (seated camera, mod menu, HUD panels, installer) goes in **new files**, under `source/vrmod/fork/` or a
   `fork_` prefix, never inside momotori's big files.
2. A change to a momotori file is a small call into the new code, or a changed default. Each one gets a row below.
3. Never reformat momotori's files. His style is long single lines; a reformat turns every merge into a conflict.
4. Credit momotori01 in the README and THIRD-PARTY-NOTICES. His code is Unlicense; the fork is MIT.

## New files of the fork

| File | What |
|---|---|
| `source/vrmod/fork/stage_package.ps1` | Builds the package into `<repo>\stage` (what `lab.json` deploys): our Release binaries, plus the two shaders, `shaders.txt` and `data\profile` from momotori's release zip of the same version (`source\references\momotori-release-<version>\unz`), each checked against the sha256 in his `PACKAGE_MANIFEST.json`. Writes our own manifest (repository `scubasteve2365/EnshroudedVR`), refuses `Sync=1`, never ships `Update-EnshroudedVR.ps1`. `-LabIni` also writes `EnshroudedVR.ini` with `VR=1`, `Style=PadThird`, `Sync=0`. Needed because `tools/pack_release.ps1` uses momotori's unpublished `vrmod\output` and `vrmod\test_env`. After an upstream merge, download his new release zip first |
| `source/vrmod/fork/fork_game_settings.hpp`, `fork_game_settings_tests.cpp` | R4: seeds the game's settings on a true first run, `fpsCap` off and back. The test file also covers the recenter |
| `source/vrmod/fork/fork_auto_recenter.hpp` | R5: one recenter after 5 s of focused world frames. `[Environment] EVR_FORK_AUTO_RECENTER=0` turns it off, `EVR_FORK_AUTO_RECENTER_S` sets the delay |
| `source/vrmod/include/evr/code_map.hpp`, `code_map_table.inc`, `fork/stageb/` | Stage B (0.1.48): code map that finds every code address at start on a changed exe; `evr::GameBase` replaces the plain `baseAddress` (touch points: view_resource_probe.cpp `baseAddress` type and `gameAt`, game_build.hpp, diagnostic_layer.cpp, native_cpu_arena.hpp, plus wildcarded call bytes in bow_spawn_observer, shared_resolution, object_watch, root_camera_bridge). Tools: make_code_map.py (generator), code_map_check.cpp and check_cpp_map.py (offline check), pattern_audit.py, dump_where.py |
| `source/vrmod/fork/stereo_check.py` | Vertical offset and parallax per tile, from a bug report's pair picture |
| `source/vrmod/fork/fork_game_speed.hpp` | Game speed log: finds the game's 60 Hz tick clock by its layout (read only), every 5 s writes game s per real s, ticks/s, tick length, XR frames/s, headset rate, a warning over 5 %, and any VSync or frame cap change in the game's settings file during VR. To the start's jsonl and `EnshroudedVR\logs\game_speed.log` |
| `source/vrmod/fork/clock_probe.py`, `speed_series.py`, `pacing_scan.py` | Lab tools for the game speed test (outside the game, read only) and the static pacing search |

## Updating from momotori (when he releases for a new game patch)

Run on RigB in `C:\VRLab\games\EnshroudedVR`:

```powershell
git fetch upstream
git checkout upstream
git merge --ff-only upstream/main
git push origin upstream
git checkout main
git merge upstream
```

Then walk the touch point table below: check each row still applies, rebuild, run the tests, and check the network
defaults (section "Offline defaults") again, because a merge can bring a momotori default back.

## Touch points in momotori's files

| File | Line (at 0.9.22) | Change | Why | Status |
|---|---|---|---|---|
| `source/vrmod/layer/mod_update_check.hpp` | 42 (new line in `start()`) | `start()` logs `mod_update_check` `"skipped":"off in this fork"` and returns before any look-up | Update check off (Steve, 2026-11-07) | Built, tests pass 2026-11-07. Log line not verified live |
| `source/vrmod/tools/pack_release.ps1` | 69 | No longer copies `Update-EnshroudedVR.ps1` into the package | Update check off | Edited 2026-11-07. Script not run (needs `vrmod/output` shaders, see HANDOFF.md) |
| `source/vrmod/tools/pack_release.ps1` | 7 | `-Repository` default `scubasteve2365/EnshroudedVR` | No momotori repo in the package manifest | Edited 2026-11-07. Script not run |
| `source/vrmod/settings/vr_setting_app.cpp` | 664, 683, 693, 732, 733 | No newest release line; `startLatestCheck()` and `startUpdate()` return at once; row reads "Version"; "Update now" button hidden | Update check off | Built 2026-11-07. Window not looked at (not verified) |
| `source/vrmod/package/Update-EnshroudedVR.ps1` | 13 | `$DefaultRepository = 'scubasteve2365/EnshroudedVR'` | Safety, script no longer shipped | Edited 2026-11-07 |
| `source/vrmod/include/evr/mod_update.hpp` | 16 | `defaultRepository="scubasteve2365/EnshroudedVR"` | Safety, unused with the check off | Built, `mod_update` test passes 2026-11-07 |
| `source/vrmod/tests/mod_update_tests.cpp` | 15, 16 | Manifest parse test uses `scubasteve2365/EnshroudedVR` | Follow the new default | Passes 2026-11-07 |
| `source/vrmod/config/EnshroudedVR.defaults.ini` | 13 | `[Online] Sync=0` | Co-op sync off by default | Edited 2026-11-07. `"online":false` in a live log not verified |
| `source/vrmod/include/evr/vr_settings.hpp` | 139 | `Values{... online=false ...}` | Sync off when the ini has no `Sync` line | Built, `vr_settings` test passes 2026-11-07 |
| `source/vrmod/tests/vr_settings_tests.cpp` | 23 | Expects `read("").online` false | Follow the new default | Passes 2026-11-07 |
| `source/vrmod/loader/loader.cpp` | include after `game_build.hpp`; first line of `applyRenderSettings`; before `list` in `applyRenderSettings`; `restore` in `restoreRenderSettings` | Include `fork/fork_game_settings.hpp`; seed the game's defaults when its settings file is missing; `fpsCap` off and restored | Baseline R4 | Live 2026-11-09 (first run, seed accepted). `fpsCap` above 0: unit test only |
| `source/vrmod/config/EnshroudedVR.defaults.ini` | 16 | `RenderScale=1.0` | Item 3, Steve 2026-11-09: default 100% | Live 2026-11-09 |
| `source/vrmod/include/evr/vr_settings.hpp` | 139 | `renderScale=1.` | Item 3 | Built, `vr_settings` test passes |
| `source/vrmod/include/evr/recommended_graphics.hpp` | 61 | 11 GB and up: `"1.0"` | Item 3 | Built, `recommended_graphics` test passes |
| `source/vrmod/tests/vr_settings_tests.cpp`, `tests/recommended_graphics_tests.cpp` | 21; 22 and 40 | Follow the 100% default | Item 3 | Pass |
| `source/vrmod/CMakeLists.txt` | after `add_test(NAME auto_start ...)` | Fork test target `fork_game_settings_tests` | Tests for the fork files | Pass |
| `source/vrmod/hooks/view_resource_probe.cpp` | first include; the view reset block before `asked=` | Include `fork/fork_auto_recenter.hpp`; one automatic recenter, logged `auto_recenter`, reason `auto` | Baseline R5. Off: `[Environment] EVR_FORK_AUTO_RECENTER=0` | Built. Not yet seen live |
| `source/vrmod/include/evr/openxr_client.hpp` | 533 (public) | `forkSessionFocused()` | R5: `hands.focused` stays 0 in pad mode | Built |
| `source/vrmod/layer/native_xr.hpp` | before `evrSkipNativeXr` | Export `evrForkSessionFocused` | R5 | Built |
| `source/vrmod/hooks/view_resource_probe.cpp` | include after the R5 include; one line before `asked=` in the view reset block | Include `fork/fork_game_speed.hpp`; per world frame `GameSpeedLog::update` | Game speed log (`TECHNIQUES.md` "Stability, reverse engineering and logging"). Off: `[Environment] EVR_FORK_GAME_SPEED=0` | Live 2026-11-10 |
| `source/vrmod/loader/loader.cpp` | after `frameLimitOff` | `[Fork] GameVsync=1` keeps the game's own VSync at a VR start | Lab test switch for the game speed test with game defaults. Not for players | Live 2026-11-10 (speed series) |
| `source/vrmod/include/evr/openxr_client.hpp` (public) and `layer/native_xr.hpp` | next to the R5 lines | `forkHeadsetPeriod()` and export `evrForkHeadsetPeriod` | Game speed log: the headset rate from OpenXR's display period | Live 2026-11-10 (144.0 Hz) |
| `source/vrmod/include/evr/openxr_client.hpp` | include after `<mutex>`; game thread end frame before `pending.endAttempted = true`; refresh thread before `xrEndFrame (refresh)` | Include `fork/fork_menu_hook.hpp`; one line each that lets the mod menu add its quad to the layer list | Mod menu (`fork/fork_menu_layer.hpp`), MENU_DESIGN.md | Live 2026-11-10 (menu1) |
| `source/vrmod/layer/diagnostic_layer.cpp` | top includes, global scope | Include `fork/fork_menu_game_settings.hpp` (menu, Load buttons, installs the hook) | Mod menu | Live 2026-11-10 (menu1) |
| `source/vrmod/layer/native_xr.hpp` | before `xr.markUiRendered(frame,placement)` | When the HUD has no parts: `layerMenu().hud(placement, xr.headLocation)` sets mode, size and position from the HUD tab | Mod menu HUD tab | Placement logged live 2026-11-10, look not verified |
| `source/vrmod/hooks/view_resource_probe.cpp` | end of file | Exports `evrForkRequestRecenter`, `evrForkSetPitchLock`, `evrForkSetWorldScale`, `evrForkSetAutoRecenter` | Menu rows Recenter, Decoupled pitch, World scale, Automatic recenter | Recenter and pitch live 2026-11-10 (menu1) |
| `source/vrmod/hooks/view_resource_probe.cpp` | after `anchor=sceneryAnchor(anchor);` (the pad camera replaces the anchor before it) | `anchor.worldUnitsPerMeter=1.0/worldScale` | Menu World scale (momotori's stereo code already scales the eye offsets by it) | Live 2026-11-10 (worldscale2) |
| `source/vrmod/layer/diagnostic_layer.cpp` | include after the menu include; `evrCreateSwapchainKHR` (the create calls go through `forkCreate`, one `fork_present_mode` note) | VSync request (FIFO) swapped for IMMEDIATE or MAILBOX | Step 2: VSync held off all session. Off: `[Environment] EVR_FORK_HOLD_VSYNC_OFF=0` | Live 2026-11-10 (vsync_hold) |
| `source/vrmod/hooks/pad_settings.hpp` | `prepare()`, before the overlay lookup | `getState` = the layer's `evrForkPadState` when it exists | C2: momotori's start-menu VR panel also hears a PlayStation pad | Built, not verified (start menu not opened by the DS4) |
| `fork/fork_menu_game_settings.hpp`, `fork/fork_dualsense.hpp` (fork files, in the layer) | at layer load | Hooks on CreateFileW, ReadFile, GetOverlappedResult (the game's Sony pad handles only), a HID reader thread, export `evrForkPadState`, XInputGetCapabilities hook | C2. Off: `EVR_FORK_PLAYSTATION=0`; hand to the game: `EVR_FORK_PLAYSTATION_TO_GAME=1` | Mod controls live with a DS4 2026-11-10 |
| `source/vrmod/include/evr/openxr_client.hpp` | before `log.event("xr_system"` | `picture::noteRuntime(props.runtimeName, name)` | R2 Auto: the runtime and headset names | Live 2026-11-11 |
| `source/vrmod/layer/native_xr.hpp` | in `afterCopy`, before the throw's guide | `drawn = layerMenu().steadyDraw(cmd, dst, views, eye, vk, format, drawn)` | R2 Steady: his UI and the mod menu drawn into each eye image | Live 2026-11-11 (steady1) |
| `source/vrmod/CMakeLists.txt` | after `fork_menu_tests` | Test target `fork_picture_tests` | R2 Auto rule | Pass |
| `source/vrmod/layer/native_xr.hpp` | after the HUD tab line, before `markUiRendered` | `layerMenu().noteUi(xr, uiIndex, placement)` | R2 Steady: copy of his UI image for the eyes | Live 2026-11-11 (steady2) |
| `source/vrmod/shaders/fork_eye_ui.frag` (fork file) and `CMakeLists.txt` (custom command, `evr_ui_transfer_shaders` list) | | Shader for his UI in the eyes | R2 Steady | Built, live |
| `source/vrmod/include/evr/eye_warp.hpp` | in the class, before `writePpm` | `#include fork/fork_eye_warp_mode3.inl` (drawMode3, checkMode) | Alternate eye mode 3 and its check | Built, check live 2026-11-11 |
| `source/vrmod/layer/native_xr.hpp` | EVR_EYE_WARP parse; keep lambda; the warp's draw call; before momotori's warp check | `3` accepted; `alt::skipKeep`; `drawMode3` when mode 3; `alt::sameMomentCheck` | Mode 3, same-moment check | Check live 2026-11-11 |
| `source/vrmod/layer/diagnostic_layer.cpp` | top includes | `#include fork/fork_alt_eye.hpp` | Mode 3 | Built |
| `source/vrmod/include/evr/vr_settings.hpp`, `include/evr/auto_start.hpp`, `tests/vr_settings_tests.cpp` | EyeWarp range; EVR_EYE_WARP map; test | 0..3, `3` passed on, 3 kept / 4 refused | Mode 3 | Tests pass |
| `source/vrmod/include/evr/openxr_client.hpp` | session_state; `timed()`; both `frames++`; around `xrCreateSession` | `startup::noteState`, `callBegin`/`callEnd`, `++xrFrames`, notes | startup.log (RigA black screen) | Live 2026-11-12 |
| `source/vrmod/layer/diagnostic_layer.cpp` | `evrQueuePresentKHR` | `++startup::presents` | startup.log: the game's own presents | Live 2026-11-12 |
| `source/vrmod/loader/loader.cpp` | includes; before "environment of a VR start set" | `fork_startup_log.hpp`; a thread logging the game's desktop dialogs for 5 minutes | RigA black screen | Built, dialog finder tested |
| `source/vrmod/CMakeLists.txt` | evr_diagnostic; tests | `/MAP` (hang_stacks names); `fork_dialog_tests` | Diagnostics | Built |
| `source/vrmod/config/EnshroudedVR.defaults.ini` | 5, 6 | `VR=1`, `Style=PadThird` (were 0 and Motion) | Players start in seated third person VR with a pad, the fork's goal | ctest 149/158 (the 9 known) 2026-11-12 |
| `source/vrmod/fork/stage_package.ps1` (fork file) | README, licences, version | The fork's player README as README.txt, momotori's as README-momotori.txt, `licenses/EnshroudedVR-fork-MIT.txt`, version.txt and manifest carry the fork version (`fork/fork_version.hpp`) | Package | Staged 2026-11-12 |
| `source/vrmod/loader/loader.cpp` | include after the startup log include; one line before `g.session=` | `fork/fork_env_report.hpp`: previous start copied into `logs\previous_start.log`, implicit OpenXR and Vulkan layers logged | RigA hang diagnosis | RigB 2026-11-12 |
| `source/vrmod/layer/diagnostic_layer.cpp` | the fork's present line in `evrQueuePresentKHR` | `startup::onPresent()` (count, present thread, lab stall switch) instead of `++presents` | Hang stacks in startup.log | RigB 2026-11-12 |
| `source/vrmod/layer/diagnostic_layer.cpp` | include after the fork includes; the preflight's `make_shared`; the `preflight_fallback` catch | `fork/fork_xr_start.hpp`: the OpenXR start tried once more without add-ons on -32 (`makeWithRetry`); a failed start reported as VR DID NOT START (`fork/fork_vr_failed.hpp`) | 0.1.4, TECHNIQUES.md "OpenXR start failures" | Missing runtime on RigB 2026-11-12; -32 retry tested off-line only |
| `source/vrmod/layer/xr_preflight.hpp` | include; one line after `xrGetInstanceProperties` | `xrstart::logInfo`: instance extensions, blend modes, Windows HDR in startup.log | 0.1.4 | RigB 2026-11-12 |
| `source/vrmod/layer/screen_xr.hpp` | `screen_xr_failed` (session) and the present catch | VR DID NOT START when the headset session cannot be made | 0.1.4 | Static (not provoked on RigB) |
| `source/vrmod/loader/loader.cpp` | include `fork_vr_failed.hpp`; the `VR is not started` line; the fork line before `g.session=` | VR DID NOT START on the monitor; launch history (`vrlab_logs`), runtime and add-on details | 0.1.4 | RigB 2026-11-12 |
| `source/vrmod/layer/diagnostic_layer.cpp` | `deviceFn`, `instanceFn` (near line 140) | GetProcAddr of the next layer called after the layer lock is released (was called under it) | Fix for the RigA black screen: lock-order deadlock with the Vulkan loader's lock (RE_NOTES "RigA black screen: CAUSE FOUND"). Upstream candidate for momotori | RigB 2026-11-12; RigA pending |
| `source/vrmod/hooks/view_resource_probe.cpp` | top include; `awaitWorld::render`; `EVR_AwaitWorld` loop; `onlineFlat::worldLike`; the native diagnostic's world check | `fork/fork_await_diag.hpp`: await_world.log; a world without the detail-scattering owner (wrapper 0x40) accepted (EVR_FORK_WORLD_WITHOUT_DETAIL=0 off; EVR_FORK_TEST_NO_DETAIL_BIT=1 lab) | RigA VR did not start 0.1.12 to 0.1.14 | RigB 2026-11-14 |
| `source/vrmod/loader/loader.cpp` | `applyRenderSettings` after reading the settings | copy to logs\game_settings.log | diagnosis | RigB 2026-11-14 |
| `source/vrmod/include/evr/eye_warp.hpp`, `fork/fork_eye_warp_mode3.inl` | `draw`, `drawMode3`, new `forkUseSlot` | the rebuild takes the ring of command slots 1..3 (no wait for the last frame's); EVR_FORK_REBUILD_RING=0 slot 0 | RigA Alternate eye 37 against 72 XR fps | RigB 2026-11-14 |
| `source/vrmod/include/evr/eye_warp.hpp` (oldToNew), `fork/fork_warp_scale.hpp`, `fork/fork_menu_layer.hpp` (world scale hand-over) | the rebuild's translation times the world scale; EVR_FORK_WARP_WORLD_SCALE=0 off | ghosting above 100 % | RigB 2026-11-14 |
| `source/vrmod/layer/native_xr.hpp` | eye_warp log line, the eye loop, the completion policy | gpu_timing.log lines (rebuild GPU, variants, geometry, CPU waits, completion), rebuild on/off phases (EVR_FORK_REBUILD_OFFON=0 off) | diagnosis | RigB 2026-11-14 |
| `source/vrmod/include/evr/openxr_client.hpp` | top include; stereo_frame | `fork/fork_eye_counts.hpp` frames by eyes drawn | diagnosis | RigB 2026-11-14 |
| `source/vrmod/shaders/eye_warp.frag` (`lanczosWeights`, `lanczosRow`, `lanczosAt` rewritten without local arrays; constant 11 `forkModeConst` in `modeOf`, `separationOf`, `ownByDistance`), `include/evr/eye_warp.hpp` (`Special::forkModeConst`, set to 1 for the guide's two pipelines) | the same colour filter with vectors in place of arrays; the guide's pipelines know their mode when made | RigA runs this program ten times slower than RigB at Steve's own spot; a leaner program is one open suspect. EVR_FORK_LEAN=0: the mode read at run time again | docs/ALT_EYE_REVIEW.md "Fourth round" | Shader compiles, weights equal to 1e-8; C++ not built, not tested (2026-11-15) |
| `source/vrmod/shaders/eye_warp.frag` (constants 9 `forkWalk`, 10 `forkWalkCap`, `forkWalkSteps`, the thin thing's read in `nextCrossing`), `include/evr/eye_warp.hpp` (`Special::forkWalk`, `forkWalkCap`), `layer/native_xr.hpp` (`forkOffOn` now only with =1, `forkGuideOn`) | a walk steps a depth texel a step and reads the thin thing's second depth only where it can decide; the guide is the default rebuild, phases off by default | Lab: the rebuild's cost is the ray walk in scenes of leaves and grass (16.2 ms, capped 4.4). EVR_FORK_WALK=0, EVR_FORK_WALK_CAP, EVR_FORK_GUIDE=0, EVR_FORK_REBUILD_OFFON=1 | docs/ALT_EYE_REVIEW.md "Third round" | Shaders compile; C++ not built, not tested (2026-11-15) |
| `source/vrmod/shaders/eye_warp.vert`, `eye_warp.frag` (constant 8 `forkGuide`, binding 4 `forkGuideTex`; in the fragment shader's grid part `uv`, `dist`, `cellRange` are read through `gUv`, `gDist`, `gRange`), `include/evr/eye_warp.hpp` (`forkGuide*`, `forkGpu`, set layout binding 4, pool size 8, `Special::forkGuide`, `recordEye`), `layer/native_xr.hpp` (phases) | the grid into a quarter-size guide image, the picture by one triangle that reads it; phases GRID 320 / GUIDE 320 / 160 / 80; the GPU and driver into gpu_timing.log | 0.1.27 on RigA: the grid's draw is slow whatever its cells, depth or fragment work, one triangle is not. EVR_FORK_REBUILD_OFFON=0: no phases, no guide | docs/ALT_EYE_REVIEW.md "Second round" | Shaders compile; C++ not built, not tested (2026-11-15) |
| `source/vrmod/include/evr/eye_warp.hpp` (`forkNoDepth`, `forkNoDepthPipeline`, `forkStepReset`, `recordEye`), `layer/native_xr.hpp` (the phases before the eye loop) | a fourth grid pipeline without depth test or write; in `recordEye` the fill first and the grid after it when `forkNoDepth`; phases GRID 320 / 160 / 80 / NO DEPTH 320, 15 s each, replacing DIRECT / OFF / PRIVATE | Review build: which property of the grid draw costs 16 to 18 ms on RigA (vertex count, depth writes, first draw). EVR_FORK_REBUILD_OFFON=0: no phases | docs/ALT_EYE_REVIEW.md | Not built, not tested (written without a build PC, 2026-11-15) |
| `source/vrmod/shaders/eye_warp.frag`, `include/evr/eye_warp.hpp` | forkMask (extras history.w) | rebuild A/B variants, EVR_FORK_REBUILD_AB=1 (off by default) | diagnosis | RigB 2026-11-14 |
| `source/vrmod/include/evr/auto_start.hpp` | `EVR_EYE_WARP` in `vrEnvironment` | Always set (2 when none) so the rebuild is prepared and Stereo switches during play | 0.1.7 Stereo live | RigB 2026-11-12; `tests/auto_start_tests.cpp` line 99 changed to match |
| `source/vrmod/hooks/view_resource_probe.cpp` | world scale line (worldUnitsPerMeter); exports after `evrForkSetWorldScale` | World scale turned over (= scale, 0.25 to 4); `evrForkSetAlternateEyes`, `evrForkSetBody` | 0.1.7 Steve's list | RigB 2026-11-12 |
| `source/vrmod/include/evr/openxr_client.hpp` | after the `swapchain` log event | `startup::noteEye` (eye size readout and log line) | 0.1.7 | RigB 2026-11-12 |
| `source/vrmod/loader/loader.cpp` | before `vrEnvironment` | momotori's AfwPacing forced to 0 unless [Fork] MomotoriPacing=1; sets `EVR_FORK_MOMOTORI_PACING` | Steve 2026-11-13: his pacing parked so it cannot touch the fork's alternate eye | RigB 2026-11-13 |
| `source/vrmod/layer/native_xr.hpp` | `evrSetAfwPacing` (his start-menu panel calls it) | refuses pacing 1 and 2 without `EVR_FORK_MOMOTORI_PACING=1` | the same | RigB 2026-11-13 |
| `source/vrmod/hooks/dlss_eval_observer.hpp` | `depthNotes` | EVR_EYE_WARP 3 accepted (mode 3 needs the depth) | mode 3 in real alternation | RigB 2026-11-13 |
| `source/vrmod/shaders/eye_warp.frag`, `include/evr/eye_warp.hpp` | `colourAt`, the SHARP parse | EVR_EYE_WARP_SHARP=4 nearest texel (lab option, no gain measured) | alternate eye block 1 | RigB 2026-11-13 |
| `source/vrmod/shaders/eye_warp.frag`, `include/evr/eye_warp.hpp` (Special, specialEntries) | `withHistory` start and after `inside(h)`; spec constant 6 | No own-picture history where anything within a texel moves by itself (`forkMovingNear`), EVR_FORK_MOVING_NO_HISTORY (px a frame, default 1.5, 0 off) | Ghosting around the character, RE_NOTES block 9 | RigB 2026-11-13, 0.1.11 |
| `source/vrmod/shaders/eye_warp.frag`, `include/evr/eye_warp.hpp` (Special, specialEntries) | `main`, the `gap < flatPixels` branch; spec constant 7 | A stepped cell's colour at the ray's own place, not the interpolated uv; EVR_FORK_FLAT_FROM_RAY (default 1, 0 off) | Mode 1/3 bug, RE_NOTES block 10 | RigB 2026-11-13 |
| `source/vrmod/layer/native_xr.hpp` | the `eye_warp` log line | `::evr::fork::alt::poseText(...)`: kept and current orientation, FOV, follow pose | RE_NOTES block 10 | RigB 2026-11-13 |
| `source/vrmod/layer/diagnostic_layer.cpp` | `deviceFn` (now `deviceFnUncached` + a cached `deviceFn`), the layer's GetDeviceProcAddr (uncached), `evrDestroyDevice` (`forkFnCache::forget`) | `fork/fork_fn_cache.hpp`: function pointers cached per (name, device) without the global lock; EVR_FORK_FN_CACHE=0 off | Performance: render thread -0.8 ms a frame, Alternate eye +9 % when CPU bound (RE_NOTES performance block) | RigB 2026-11-13 |
| `source/vrmod/layer/native_xr.hpp` | first line of his afterCopy and afterWarp lambdas | `fork::seq::record` (lab capture of the right eye, off unless a request file) | alternate eye flicker measurement | RigB 2026-11-13 |
| `source/vrmod/loader/loader.cpp` | `applyRenderSettings`, before `applyVr` | GI High lowered to Performance for a start in Alternate eye (applyVr's giQuality; [Fork] AltEyeGi=Keep) | the game's GI is the main alternate eye flicker (RE_NOTES block 4) | RigB 2026-11-13 |
| `source/vrmod/hooks/view_resource_probe.cpp` | exports after `evrForkSetPitchLock` | `evrForkSetTilt`, `evrForkSetThirdPerson` (his pause panel's tilt and view switch) | 0.1.10 momotori's mods tab | RigB 2026-11-13 |
| `source/vrmod/hooks/view_resource_probe.cpp` | after `afwShareLeft`; the eye render's `leftShared` and `shadowLend` lines; before `evrForkSetAlternateEyes` | `forkLightTest`: on right-eye-only frames, bit 1 keeps the right eye's own point-light shadow atlas, bit 2 lends none of the left eye's objects; log `fork_light_test`; export `evrForkSetLightTest` | 0.1.43 menu row Light test (Steve's cave lamp mismatch). Normal = momotori's behaviour | Live on RigB 2026-12-01 (lt) |
| `source/vrmod/fork/fork_auto_recenter.hpp` (fork file) | | `autoRecenterAllowed` and `worldScale` atomics | Set through the exports above | Built |

## Planned touch points: offline and update check (made 2026-11-07, see the table above)

**Decision (Steve, 2026-11-07): the update check is OFF completely.** No in-game update notice, no check when the
settings exe starts, no "Update now" button. Players update by hand from the release page. Co-op sync is off by default.
The mod makes no network calls of its own.

Found by reading 0.9.22 on 2026-11-07 (cloud session). Made on RigB on 2026-11-07, see "Touch points" above. Kept here
as the record of what each line was before.

| File | Line (0.9.22) | Now | Fork change |
|---|---|---|---|
| `source/vrmod/layer/mod_update_check.hpp` | 41 (`start()`) | Looks up the latest release once per game start | Return at once, log `mod_update_check` with `"skipped":"off in this fork"`, state stays 0 (no notice) |
| `source/vrmod/tools/pack_release.ps1` | 69 | Copies `Update-EnshroudedVR.ps1` into the package | Do not copy it |
| `source/vrmod/settings/vr_setting_app.cpp` | 731 and the version text (about 661 to 671) | "Update now" button, newest release line, says the updater "is missing" when it is absent | Hide the button and the newest release line; keep the installed version line |
| `source/vrmod/tools/pack_release.ps1` | 7 | `-Repository` default `momotori01/ENSHROUDED-VR-MOD` (written into `PACKAGE_MANIFEST.json`) | `scubasteve2365/EnshroudedVR`, so nothing in the package names momotori's repo even with the check off |
| `source/vrmod/package/Update-EnshroudedVR.ps1` | 13 | `$DefaultRepository = 'momotori01/ENSHROUDED-VR-MOD'` | `scubasteve2365/EnshroudedVR` (script no longer shipped; changed for safety) |
| `source/vrmod/include/evr/mod_update.hpp` | 16 | `defaultRepository="momotori01/ENSHROUDED-VR-MOD"` | `scubasteve2365/EnshroudedVR` (unused with the check off; changed for safety) |
| `source/vrmod/tests/mod_update_tests.cpp` | 15 to 18 | Test expects momotori's repository | Follow the new default |
| `source/vrmod/config/EnshroudedVR.defaults.ini` | 13 | `[Online] Sync=1` | `Sync=0` |
| `source/vrmod/include/evr/vr_settings.hpp` | 139 | `Values{... online=true ...}` (default when the ini has no `Sync` line) | `online=false` |
| `source/vrmod/tests/vr_settings_tests.cpp` | 23 | Expects `read("").online` true | Expect false |

Proof needed on RigB: the mod log shows the skipped update check and `"online":false`, and a network capture or the
firewall log shows no connection from the mod.

## Offline defaults: what talks to the network in 0.9.22

| What | Where | When | How to stop it |
|---|---|---|---|
| In-game update notice: `GET api.github.com/repos/<repo>/releases/latest` (WinHTTP) | `layer/mod_update_check.hpp` | Once per game start, when the main menu plate is made or the start menu panel asks | Env `EVR_UPDATE_NOTICE=0`, or a repo default change (above) |
| Settings exe update check and "Update now" (PowerShell, downloads and installs the release zip) | `package/Update-EnshroudedVR.ps1`, `settings/vr_setting_app.cpp` | Every start of "Enshrouded VR setting.exe"; install on button press | Repo default change (above); manifest `repository` field |
| Co-op body sync: datagrams mod to mod over Steam (`ISteamNetworkingMessages`) | `hooks/online_sync.hpp`, `hooks/steam_link.hpp`, set by `include/evr/auto_start.hpp` line 156 (`EVR_ONLINE_SYNC`) | Every VR start while `[Online] Sync=1` (the default) | `Sync=0` in the ini; defaults change (above) |
| Steam game language, read only, no network | `hooks/spell_panel.hpp`, `hooks/bug_report.hpp` | Panel drawing | Leave as is |

The game itself still uses Steam and its own online code. On RigB the firewall rule from SETUP_GUIDE.md step 4 blocks
it. Not verified yet that the game opens a solo world with that rule in place.
| fork/fork_splat.inl, shaders/fork_splat.comp (new); include/evr/eye_warp.hpp (draw: recordSplat first; EYE_WARP_API + vkCreateComputePipelines, vkCmdDispatch; include; destroySplat), CMakeLists.txt (fork_splat_compute.h), layer/native_xr.hpp (forkSplat per frame) | 0.1.30 / 0.1.31: the forward splat rebuild, default for Alternate eye since 0.1.31 (EVR_FORK_SPLAT=0: the guide) |
| hooks/pad_settings.hpp (frame: no panel or pad reads over the pause menu unless EVR_FORK_PAUSE_PANEL=1), hooks/bug_report.hpp (forkFromMenu: begins at once), hooks/view_resource_probe.cpp (evrForkBugReport) | 0.1.32: momotori's pause-menu controls only in the mod menu |
| fork/fork_eye_snap.hpp (new; layer/native_xr.hpp afterCopy and afterWarp call eyesnap::record), fork/fork_snapshot.hpp (startEyeSnap, PNG), fork/fork_menu.hpp + fork_menu_layer.hpp (Snapshot, VR bug report rows) | 0.1.32: Snapshot of both eyes at full size |
| fork/fork_hud_prompt.hpp (new), tests/fork_hud_prompt_tests.cpp (new), include/evr/ui_transfer.hpp (UiFade.keepPrompt; push range 112), shaders/ui_transfer.frag (keepPrompt rectangle), layer/native_xr.hpp (include; reachPastBand after keepWide), CMakeLists.txt (test) | 0.1.34: HUD auto-hide keeps a whole button prompt past x 1480 (EVR_FORK_HUD_PROMPT=0: off) |
| fork/fork_hud_prompt.hpp (fadeOn, evrForkSetHudFade), layer/native_xr.hpp (uiHudMode read only while fadeOn), fork/fork_menu.hpp (HUD tab: Auto-fade HUD, [Fork] HudAutoFade, default Off; Developer row renamed), fork/fork_menu_layer.hpp (applyMomotori sets it live) | 0.1.35: HUD auto-fade switch, Off by default (Steve) |
| loader/loader.cpp (begin: [Fork] ModOff=1 returns before any setup) | lab: the game without the mod through lab.py deploy (shimmer A/B) |
| hooks/dlss_eval_observer.hpp (setUI / setI: forkPreset, EVR_FORK_DLSS_PRESET), loader/loader.cpp ([Fork] DlssPreset sets it), fork/fork_menu.hpp (Performance tab: DLSS preset) | 0.1.36: DLSS render preset row (Game default / K / J / E), next start |
| fork/fork_lod_bias.hpp (new), layer/diagnostic_layer.cpp (vkCreateSampler intercepted: logged, EVR_FORK_LOD_BIAS added) | lab: texture LOD bias test (the game already sets -1.585 at Ultra Performance) |
| hooks/view_resource_probe.cpp (world motion and stale pose at any World scale, forkScaledMotion / EVR_FORK_SCALED_MOTION=0; probes fork_world_motion_*), hooks/dlss_eval_observer.hpp (probes fork_native_eval / fork_native_motion_skip) | 0.1.37: Alternate eye follows stick turns and walking again at World scale other than 1 |
| shaders/fork_splat.comp (sampleCR, readColour, flag 128), fork/fork_splat.inl (step flags & 240, default 128), fork/fork_eye_warp_mode3.inl + fork/fork_alt_eye.hpp (check mode 9) | 0.1.38: Catmull-Rom colour reads in the Alternate eye rebuild (EVR_FORK_SPLAT_STEPS=0: bilinear) |
| fork/fork_menu.hpp, fork/fork_menu_layer.hpp, fork/install/README.txt, config/EnshroudedVR.defaults.ini (comment), fork/fork_eye_snap.hpp (log line), fork/fork_snapshot.hpp (Stereo line in the .txt) | 0.1.39: "Alternate eye" is called "Rebuilt Stereo" for players (Steve 2026-11-17); ini keys and EVR_ names unchanged |
| fork/fork_seq_capture.hpp ("N E" request: either eye), fork/flicker_test.py (capture eye=), fork/eye_blink.py (new) | lab: per-eye frame sequences for the one-eye lighting blink |
| layer/shadow_share.hpp (singleEyeUntil: no copies in single-eye frames; EVR_FORK_SHARE_SINGLE_EYE=1 as before), layer/native_xr.hpp (sets it), hooks/shadow_projection_bridge.hpp (per-eye frame number, off by default, EVR_FORK_SHADOW_EYE_FRAMES=1) | 0.1.39: Rebuilt Stereo's one-eye shadow blink fixed |
| shaders/fork_splat.comp (flag 256, effects from the drawn eye; check mode 10), fork/realeye.py (REALEYE_ROUTE) | lab: Rebuilt Stereo improvement candidates |
| include/evr/openxr_client.hpp (forkEdgeMargin: shapeViews widens, swapchain wider), loader/loader.cpp ([Fork] EdgeMargin), fork/fork_menu.hpp (edge_margin row), fork/fork_splat.inl (default steps 144) | 0.1.40: Rebuilt Stereo edge margin option, guide step 7 on |
| fork/fork_menu_briefs.hpp (new), fork/fork_menu_draw.hpp (brief first, shorter rows on long tabs), fork/fork_menu_tests.cpp (every row has a brief; tab pictures) | 0.1.40: one-line tooltips |
| hooks/view_resource_probe.cpp (worldUnitsPerMeter 1 in pad first person), fork/fork_menu.hpp + fork_menu_briefs.hpp (World scale text) | 0.1.41: World scale third person only |
| layer/native_xr.hpp (evrForkSetWarpWorldScale, evrForkSetFirstPerson, reticle drawing, forkCopyCentre call), hooks/view_resource_probe.cpp (tells both), fork/fork_menu_layer.hpp (no warp scale from the row; reticle row), fork/fork_splat.inl (forkCopyCentre / forkCentreMetres), fork/fork_reticle.hpp (new), hooks/root_camera_bridge.hpp (first person pitch), fork/fork_menu.hpp + briefs (Reticle row), fork/fork_alt_eye.hpp (check modes 12, 13) | 0.1.42: first person Rebuilt Stereo, stick pitch in first person, reticle |
| layer/screen_xr.hpp ("VR Now Loading..." text replaced; bar buffer; loadingShown steady), fork/fork_loading_panel.hpp (new: GDI panel in the menu style, "VR initializing", sweeping gold bar) | 0.1.46: Steve 2026-12-03, own loading notice |
| fork/fork_menu.hpp + fork_menu_briefs.hpp ("momotori's mods" tab becomes "Perspective": View and View tilt kept, the 7 motion control rows removed; Rebuilt Stereo pacing row moved to Performance) | 0.1.46: Steve 2026-12-03, Perspective tab |
