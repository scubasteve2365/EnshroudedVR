# Handoff

> Alternate eye slowdown on RigA: independent review brief in [docs/ALT_EYE_SLOWDOWN_BRIEF.md](docs/ALT_EYE_SLOWDOWN_BRIEF.md) (2026-11-15). Probe builds are on hold until the review is done.

## Evidence (2026-12-06)

First pass under RULES.md "Cleaning up evidence": 36.6 GB freed (5172 uncited captures). evidence\EnshroudedVR now holds 0.4 GB (logs, json, csv), keep\ 0.01 GB (5 cited pictures). Run `lab.py EnshroudedVR purge` and `space` before every hand-off.

## Latest: 0.1.48 (2026-12-13), Stage B code map (built and checked on RigB, not handed off)

- The mod now finds its game code addresses at start, so a small hotfix should not turn VR off. On today's game it changes
  nothing (verified on RigB: same hooks, level stereo pair). RE_NOTES.md "Stage B".
- Offline against the two past hotfixes: 0 wrong addresses, about 95 % placed, the rest fail safe. A big patch still turns VR off.
- Open: on the older exe 27093864 swapped in on RigB, VR started and then the game crashed in its own code after 6 s; the same
  exe without VR played fine. Cause not verified. Next: run 0.1.46 on that exe as a control.
- Nothing new for Steve to test: 0.1.47 on RigA plays the same.

## Earlier: 0.1.47 (2026-12-12), port to Enshrouded build 27234833 (game update of December 9)

- Steve 2026-12-12: VR did not start on RigA. Cause: the game updated from 27093864 to 27234833 and the build check turned the
  mod off. momotori ported the same exe in 0.9.34 (commit 550732d, address changes only); applied onto the fork line by line,
  plus the build header and critical signatures by hand. RE_NOTES.md "Port to Enshrouded build 27234833".
- RigB: VR starts in the world, 50 hooks on, the same 5 optional hooks off as in 0.1.45. Native and Rebuilt Stereo pairs
  checked by script (level, near shifted more than far). Menu and snapshot work. Nothing else changed from 0.1.46.
- For Steve: start a world as usual and play a few minutes in his usual mode; fps should match 0.1.45/0.1.46 (71 to 72).
- Evidence: C:\VRLab\evidence\EnshroudedVR\2026-12-12\p147 (snapshots used for the check). Old snaps that sat in the game's
  EnshroudedVR\snaps folder on RigB (2026-11-30 to 12-03) were moved there too.

## Earlier: 0.1.46 (2026-12-03), Perspective tab and VR initializing panel

- Steve played 0.1.45 on RigA (17:36 to 17:55, SteamVR, 71 to 72 fps, no crash): looks pretty good, menu opens and closes. Cave light and bow not tested yet (no bow in his save).
- Mod menu: momotori's tab renamed Perspective. Kept View (third/first person) and View tilt; removed real crouch, crouch drop, swing speed, arm swim, hit stop, snap turn, snap angle. The Rebuilt Stereo pacing row (hidden unless [Fork] MomotoriPacing=1) moved to Performance. RigB: menu opened by pad, Perspective tab, View set PadFirst then PadThird (mod_menu.log 19:43).
- Loading notice: momotori's blinking "VR Now Loading..." replaced by fork/fork_loading_panel.hpp, a navy panel with gold frame, "VR initializing" in Georgia and a gold bar sweeping along a track (2.4 s there and back). RigB plate dump: C:\VRLab\evidence\EnshroudedVR\keep\p146_plate_world60.png.
- Why VR cannot start at the very beginning: stereo needs the world camera; the title and menus are a flat 2D picture, shown on the plate. After a world is found the game must make each eye's View ready (lighting, streaming) and the eyes calibrate: RigB 9.8 s this run (native_frame_begin to the first pair), 9.4 s before. Shortening it would mean making the eye Views during the loading screen: not tried.
- Handed to RigA, receipt deployed. Next: Steve's look at the panel and tab, then the cave Light test, Stage B.

## Earlier: 0.1.45 (2026-12-03), port to Enshrouded build 27093864 (Hotfix 1.0.2.3) plus 0.1.44 port fixes

- 0.1.44 never ran on RigA: the game updated to 27093864 on 2026-12-03 and the build check switched the mod off (RigA log
  16:41). 0.1.45 is ported to 27093864 using momotori's 0.9.29 address map as a reference (his port of the same exe), and
  fixes about 20 mistakes in our 0.1.44 port found by comparing with his 0.9.28 (input layout and bit numbers of Patch
  1.0.2.0, UI offsets, masks, two off-by-one call reads, prompt pad). RE_NOTES.md "Port to Enshrouded build 27093864".
- RigB (2026-12-03, lab ini, null driver, first lab world at the altar, daylight): build check passes, VR runs, 48 hooks
  report enabled, now including head visibility, hit intake and input shadow (off in 0.1.44); only the 5 optional hooks that
  were already off in 26430625 are skipped. Native and Rebuilt Stereo same-frame pairs look right (both eyes, level, parallax
  only; MAD 6.4 to 7.0, wisps and foliage moving). Stick turn and walk, Y prompt with the pad glyph, mod menu open/close with
  input held back all seen. Rebuilt Stereo 40 XR fps at eye 4200 x 3652 on RigB (not comparable to RigA).
- Still off: shadow receiver replacement (needs a new prepared shader), GI reproject finds the new shader but skips
  ("lighting set 2 not tracked"), as good as off like in 0.1.44. Not checked: first person, Quest / VD, the cave.
- LESSONS_LEARNED.md v1.7 checked 2026-12-03: nothing new for this build (HDR forced off by the render settings line, pad
  hooks live and counted in mod_menu.log; DualSense and late-DLL entries as before).

## Before: 0.1.44 (2026-12-01), port to Enshrouded build 27063612 (independent of momotori)

- The game update of 2026-12-01 (27054636 then 27063612) turned the mod off. Ported by the fork (FORK_NOTES.md "Independent since
  0.1.44", RE_NOTES.md "Port to Enshrouded build 27063612"). RigB: VR runs, both eyes, Native and Rebuilt Stereo, third and first
  person, HUD, menu. Still off: head visibility shader, shadow receiver / GI probe replacement shaders, two motion-controller
  observers. Light test row kept for the cave test.

## Before: 0.1.43 (2026-12-01), Light test row for the cave lamp mismatch

- Steve's cave snap (2026-11-30): rock by a hanging lantern lit in the left eye, dark in the right, Rebuilt Stereo. Not
  reproduced on RigB outdoors (altar day and night). Saves load at the spawn point, so a cave save cannot bring RigB there.
- Performance tab "Light test" (live): Normal / Own lamp shadows / Own everything, right-eye-only frames only. No fps cost on
  RigB. Snapshot .txt names the drawn eye. Waiting for Steve's cave run. RE_NOTES.md "0.1.43".
- RigB: this shell is elevated; start SteamVR and the game through explorer.exe or the mod's layer does not load (RE_NOTES.md
  "Steve's Rebuilt Stereo mismatch in a lantern-lit cave").

## Before: 0.1.42 (2026-11-18), first person fixes and a reticle

- First person Rebuilt Stereo works like third person (the rebuild used the menu's world scale). Right stick looks up and down in
  pad first person. Reticle (HUD tab: Off / First person only / Always). RE_NOTES.md "0.1.42".

## Before: 0.1.41 (2026-11-17), World scale third person only

- First person is always life size; the menu's World scale comes back in third person. Game graphics settings apply in VR only
  after a restart (RE_NOTES.md "Steve's 0.1.40 run").

## Before: 0.1.40 (2026-11-17), tooltips, edge margin, step 7

- Every menu row has a one-line tooltip. Performance tab: "Rebuilt Stereo edge margin" (Off / Small / Medium, about 1 to 2 %
  frame rate, next start). Guide step 7 on (free). Layout proposal waiting for Steve: docs/MENU_LAYOUT_PROPOSAL.md.

## Before: 0.1.39 (2026-11-17), one-eye shadow blink fixed, "Rebuilt Stereo" name

- The blink: momotori's shadow map copy gave one eye last frame's map every 30 frames in Rebuilt Stereo. No copies in single-eye
  frames now: 0 flashes (was 30 and 7 per 384 frames), same fps. RE_NOTES.md "one-eye shadow blink".
- "Alternate eye" is "Rebuilt Stereo" in the menu, README, log lines and the snapshot .txt; ini keys unchanged.
- For Steve: Rebuilt Stereo at the altar in daylight, look at the sun spots under the trees for a minute, also after switching
  Stereo back and forth.

## Before: 0.1.38 (2026-11-16), 0.1.37 plus sharper Alternate eye edges

- 0.1.37's world motion fix, plus Catmull-Rom colour reads in the rebuild: same-moment error turning 0.93 to 0.84, walking
  0.78 to 0.75, +0.03 ms (RE_NOTES.md "Catmull-Rom reads").
- For Steve: Stereo Alternate eye, turn and walk; leaf outlines against the sky should hold better.

## Before: 0.1.37 (2026-11-16), Alternate eye world motion at World scale 2.5

- Since 0.1.7 (World scale) Alternate eye did not carry the stick's turning and walking into the kept eye at any scale but 1.
  Fixed; same-moment check error turning 12.9 to 1.2, walking 10.0 to 1.3 (RE_NOTES.md "World motion at any World scale").
- For Steve: Stereo Alternate eye, turn with the right stick and walk: ghosting and edge errors should be much less.

## Before: 0.1.36 (2026-11-16), DLSS preset row

- Performance tab: "DLSS preset" (Game default / K / J / E), next start. Verified on RigB: [Fork] DlssPreset=11 gives K in both
  eyes' DLSS (log fork_dlss_preset). Shimmer table: RE_NOTES.md "Shimmer mitigations in VR".
- For Steve: compare Game default and K at the altar for leaf shimmer (restart the game after changing it).

## Before: 0.1.35 (2026-11-16), Auto-fade HUD switch

- HUD tab: "Auto-fade HUD", Off by default (Steve), changes at once. On: momotori's fade with the 0.1.34 prompt fix.
  Verified on RigB (RE_NOTES.md "0.1.35").

## Before: 0.1.34 (2026-11-16), the clipped button prompt fixed

- Cause: momotori's HUD auto-hide keeps a fixed area shown while the HUD is faded, ending at x 1480 of 1920; a prompt for a
  thing right of the view's middle ran past it and lost its end. Not the 65 degree flat camera. RE_NOTES.md "0.1.34".
- Fix: fork/fork_hud_prompt.hpp keeps the rest of a prompt that runs past that line. Verified on RigB at Steve's altar
  ("Commune with the Flame" whole, was "Commune wit"). EVR_FORK_HUD_PROMPT=0 turns it off.
- For Steve: harvest a plant with it right of the view's middle; the whole "Press Y to harvest" should show.
- Still open from his list: shimmer (calm, dry moment and a run without the mod), real-eye scoring with object motion for
  steps 7 to 9, audit split per switch.

## Standard RigB test spot (Steve's rule, 2026-11-15: test near where he plays)

- **Now: Steve's own world.** His RigA save (world "My World 1", character Leica, saved 2026-11-15 17:07) is placed in
  RigB's lab account; it loads at his Flame Altar, outdoors in daylight (docs/riga_runs/0.1.29/steve_spot/spawn.png).
  `source/vrmod/fork/steve_spot.py` puts the untouched copy back before and after each start
  (`C:\VRLab\evidence\EnshroudedVR\steve_save\20261115_1724`), so every start begins there. Use his ini and game
  settings (`repro.py`) and the null driver at 72 Hz. Fetch a newer save from him when he moves his spot.
- Older fallback, before his save:

- Until his save can come to RigB: outdoors in foliage, world scale 2.50, his RigA EnshroudedVR.ini (RenderScale set so the
  eye is about 3496 x 3040) and his game settings from game_settings.log (`source/vrmod/fork/repro.py start`), null driver
  at 72 Hz. The vault is not representative: the rebuild there is 1 ms, in foliage 8 to 16 ms (docs/riga_runs/0.1.28/lab).
- Walk-out from the vault: through the door with the blue seal, the Cinder Vault, the doorway behind the altar between two
  braziers (jump the ledge), then left into the bushes. Scene shots in docs/riga_runs/0.1.28/lab/scenes.
- His save: RigA `C:\Program Files (x86)\Steam\userdata\<his id>\1203620\remote\` (world0.ksd, character0.ksd,
  global.ksd). The watcher cannot fetch it (path and .ksd not allowed): needs Steve to copy it to the drop share, or a
  watcher change. RigB's lab saves are backed up in C:\VRLab\backup\enshrouded_saves_2026-11-15.

## Test build 0.1.27 (2026-11-15): the review build

- What it is: the independent review's test (docs/ALT_EYE_REVIEW.md). In Alternate eye the rebuild cycles four 15 s
  phases: GRID 320 (as before), GRID 160, GRID 80, NO DEPTH 320. Each is a whole picture. gpu_timing.log gets the frame
  rate, GPU per step and pixels of each phase.
- RigB: builds clean, all four phases whole, RigB table in RE_NOTES.md "0.1.27, the review build".
- For Steve: Alternate eye, stand still about 2 minutes (two rounds of the four phases). Say if any 15 s stretch looks
  worse at the edges of the character.
- Held, not sent: "Alternate eye (fast)" (local branch held/alt-eye-fast and a stash on RigB).

Where Enshrouded VR stands right now. Update at the end of every work block.

Last updated: 2026-11-07, RigB first launch block (three launches, native stereo in controller VR TPS proven).

## State

| Item | Value |
|---|---|
| Repo | github.com/scubasteve2365/EnshroudedVR (private) |
| RigB clone | `C:\VRLab\games\EnshroudedVR`, remotes `origin` (Steve's fork) and `upstream` (momotori01/ENSHROUDED-VR-MOD) |
| Working branch | `claude/project-thread-9lr82i`: upstream 0.9.22 + docs + offline changes + `lab.json` + `fork/stage_package.ps1` |
| `upstream` / `main` | Both still at momotori 0.9.22 (`8ce1559`, game build 26430625) |
| Game on RigB | `D:\SteamLibrary\steamapps\common\Enshrouded`, Steam build 26430625, fully installed. `enshrouded.exe` sha256 `5d9ef2f140b8ed49e30dbee655841b89d08baec20f799a1817e171a18a850c77`, same as momotori's `config/profiles/build26430625.json` |
| Last good build | Offline build of 0.9.22 (stage of 2026-11-07 10:07), deployed on RigB (69 of 69 sha256 OK) and played in controller VR TPS on the null driver: native stereo, DLSS per eye, update check off, sync off, all shown in the logs. Hooks `evr_hooks.dll` sha256 `04459d23f6f2c45e8afdfcd5cb2ccaef8bec51a31d8238e0a0e882cace0a8e66`, layer `evr_diagnostic.dll` `132532214f09d57a7dc92f4483f85916223c71bb10510218939f60e44429f11f`, `dinput8.dll` `b9f3fbae5513a294452f6ce24a75a0579d57f01c0a46eb91bf8fa744a791920b` |
| On RigA | Build 1 (the last good build above), receipt `deployed` 2026-11-07 10:41 RigA time |

### Binaries of the offline build (RigB, 2026-11-07)

| File (under `source\vrmod`) | Offline build sha256 | Unchanged 0.9.22 build sha256 |
|---|---|---|
| `build\bin\Release\evr_view_resource_probe.dll` (ships as `evr_hooks.dll`) | `04459d23f6f2c45e8afdfcd5cb2ccaef8bec51a31d8238e0a0e882cace0a8e66` | `9fe531b963526a65...` |
| `build\bin\Release\evr_diagnostic.dll` | `132532214f09d57a7dc92f4483f85916223c71bb10510218939f60e44429f11f` | `d6336a0ed155fcab...` |
| `build\bin\Release\openxr_loader.dll` | `d302a276b27fa256526e71f60f84ac1709376097ded0ebf36c9269eb900486c3` | same |
| `dist\dinput8.dll` | `b9f3fbae5513a294452f6ce24a75a0579d57f01c0a46eb91bf8fa744a791920b` | `46b8f02a573728a7...` |
| `dist\Enshrouded VR setting.exe` | `a31f2c47d78886221a732724c5e5ff5d4502c3fcafacbef950522690cf87dd04` | `cafd74db6cae650e...` |

Builds are not byte reproducible against momotori's release (different compiler and SDK versions); his 0.9.22 zip is
in `source\references\momotori-release-0.9.22` for comparison.

## Toolchain on RigB

| Tool | Version | Where |
|---|---|---|
| Visual Studio Build Tools 2022 | 17.14.37827.9, MSVC 14.44.35207 | `C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools` |
| Windows SDK | 10.0.26100.0 | |
| CMake / CTest | 3.31.6-msvc6 (bundled with the Build Tools, not on PATH) | `...\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin` |
| Python | 3.12.10 (`py -3.12`) | |
| git | 2.56.0.windows.4 | |
| Visual Studio 2019 | Not installed. Not needed: the VS 2022 generator builds 0.9.22 with no source change | |

Build commands used (Git Bash on RigB, from `C:\VRLab\games\EnshroudedVR\source`):

```
cmake -S vrmod -B vrmod/build -G "Visual Studio 17 2022" -A x64
cmake --build vrmod/build --config Release --parallel
ctest --test-dir vrmod/build -C Release --output-on-failure --timeout 300
```

## SDKs (`source\references`, git ignored)

| Folder | Version | Source |
|---|---|---|
| `OpenXR-SDK` | release-1.1.65, commit `24a1f2b92d21` | https://github.com/KhronosGroup/OpenXR-SDK (source, CMake builds the loader) |
| `OpenXR-SDK-Source` | release-1.1.65, commit `a9f14c416e38` | https://github.com/KhronosGroup/OpenXR-SDK-Source (hello_xr shaders for tests) |
| `Vulkan-Headers` | v1.4.368, commit `88487f687f31` | https://github.com/KhronosGroup/Vulkan-Headers |
| `minhook` | commit `8af6b4acae5a` (the commit momotori names in THIRD_PARTY_NOTICES.md) | https://github.com/TsudaKageyu/minhook |
| `renderdoc\1.46\RenderDoc_1.46_64` | RenderDoc 1.46 portable, zip sha256 `9ca4d09ecaba2cc791168660d6fc2a7e3d70fe67146e87ec05c5f8dea70772f7` | https://renderdoc.org/stable/1.46/RenderDoc_1.46_64.zip |
| `renderdoc\source-v1.46` | tag v1.46, commit `e4bd23b671d3` | https://github.com/baldurk/renderdoc (replay header for `evr_renderdoc`) |
| `openvr` | v2.15.6, commit `0924064316de` | https://github.com/ValveSoftware/openvr (virtual headset tools) |
| `momotori-release-0.9.22` | momotori's release zip, sha256 `4f9cd96e96a3b901a4476867ea06ad39ede561c69e1df1c565e37048e0cfdf81` | `gh release download EnshroudedVR-0.9.22 -R momotori01/ENSHROUDED-VR-MOD`. Reference for the package layout, profile and shaders |
| `vulkan-sdk` | Not fetched (one test only, `body_payload`) | |

momotori's exact OpenXR, Vulkan and OpenVR versions are in a `references/manifest.json` he does not publish, so the
newest tags were used. The build needed no change for them.

## Build and test results (RigB, 2026-11-07)

| Build | Result | ctest |
|---|---|---|
| 0.9.22 unchanged | Built, 0 errors | 146 of 155 pass, 9 fail |
| 0.9.22 + offline changes | Built, 0 errors | 146 of 155 pass, the same 9 fail. `vr_settings` and `mod_update` pass |

The 9 failures, all missing inputs that momotori does not publish (BUILD.md: "the test saves and the Mock test data
(`vrmod\test_env`)" are not included), none caused by our build:

| Test | Output | Missing |
|---|---|---|
| recorded_fov_xr, tracking_recovery, motion_xr, head_gesture_xr | `FAIL xrCreateInstance XrResult=-6` | Pose CSVs in `test_env` (`world-real-head-optics-1963.csv`, `tracking-protocol.csv`, `motion-hands-faces.csv`, `head-gesture-*.csv`) |
| head_gesture_fixture | `FAIL native gesture fixture invariant 226` | `test_env/head-combat-hands.csv` |
| right_hand_speed | `FAIL right-hand sequence invariant 1` | `test_env/right-hand-speed-*` |
| motion_guard_fixture, melee_repeat_fixture | `FAIL after 1: measured profile` | `test_env/right-hand-speed-profile.txt` and hand CSVs |
| body_payload | `Layer 0 does not exist ... VkResult=-6` | Vulkan SDK validation layer (`references\vulkan-sdk`) |

Logs (RigB): `C:\Users\vrlab\AppData\Local\Temp\claude\...\scratchpad\ctest1.log` and `ctest2.log` (session temp, not kept).

## momotori repo name: what is left

`grep -rI "momotori01/ENSHROUDED"` over the repo (SDKs and build folder left out), and a byte search (ASCII and UTF-16)
of every built .dll and .exe:

| Where | Hit | Action |
|---|---|---|
| Every built binary | None | |
| `README.md` line 54 | Download link to momotori's Releases page | Change when the fork's README is written (players read it) |
| `source/BUILD.md` line 52 | Text: `-Repository` default `momotori01/ENSHROUDED-VR-MOD` | Doc only, update with the README |
| `ENSHROUDED_BRIEF.md`, `FORK_NOTES.md`, `HANDOFF.md`, `reference/VR_TEST_RIG_HANDOFF.md` | Credits and history | Keep |
| `.git/config` | The `upstream` remote | Keep |

## lab.json and packaging

- `lab.json` is written: game exe `D:\SteamLibrary\steamapps\common\Enshrouded\enshrouded.exe`, app ID 1203620, log
  `EnshroudedVR\logs\loader.log`, 69 deploy files (the 0.9.22 package layout), 68 RigA files (the settings exe is left
  out: RigA's watcher blocks .exe).
- Every `from` points into `stage\` (git ignored), filled by `source\vrmod\fork\stage_package.ps1 -LabIni` (see
  FORK_NOTES.md "New files"). Deployed 2026-11-07: 69 of 69 sha256 OK.
- Why a stage folder: `pack_release.ps1` cannot run from the repo. It needs the two replacement shaders from
  `vrmod/output/...` and writes `data/profile` with `run_play_session.ps1`, which needs `test_env` files. None of that is
  published, so the stage script takes those files from momotori's 0.9.22 release zip, hash checked against his manifest.
- The lab ini in the stage has `VR=1`, `Style=PadThird`, `Sync=0`. A RigA hand-off would overwrite Steve's
  `EnshroudedVR.ini` with it; that is what we want for the first baseline, but say so in the hand-off note.
- Logs on RigA: the watcher reads .log/.txt/.ini only. momotori's per-start logs are `.jsonl` in
  `EnshroudedVR\logs\<time>\`, so `riga_logs` gets `loader.log` only. If we need the .jsonl files from RigA, that is a
  watcher change for Steve (or the mod's own bug report zip).

## RigA watcher

Nothing to add on RigA. Watcher version 5 finds the game folder from the Steam app ID in each hand-off manifest
(`vrdrop-games.json` is no longer used, `tools\vrdrop\install-vrdrop.ps1` step 2). `lab.json` carries
`steam_appid` 1203620 and the `riga` block. Enshrouded must be installed through Steam on RigA.

## Done

- 2026-11-07 (cloud): repo access confirmed, `upstream` and `main` pushed from momotori 0.9.22, code read for network
  calls (see `FORK_NOTES.md`), these docs written.
- 2026-11-07 (RigB): cloned, SDKs fetched, 0.9.22 built with VS 2022 and tested, offline changes made, built and
  tested, `lab.json` written, game install checked (build and exe hash match).
- 2026-11-07 (RigB, first launch block): stage script, deploy, three launches (RE_NOTES.md "Findings log"):
  | Launch | Mode | Result |
  |---|---|---|
  | 1 | VR TPS | Hung after 10 frames inside SteamVR's runtime while the SteamVR dashboard was up. Logs kept |
  | 2 | Desktop (VR=0) | Main menu fine, quit from the menu |
  | 3 | VR TPS, dashboard hidden first | Offline world "My World 1", VR running, bug report capture, all checks below |
  | Check (launch 3) | Result |
  |---|---|
  | Update check | `mod_update_check "skipped":"off in this fork"` |
  | Co-op sync | `"online":false`, loader `Sync=0` |
  | GitHub | No connection (netstat); the game's own TCP to 128.140.56.8:443 (Hetzner) only |
  | Stereo | 51 pairs, same XR frame per pair; vertical offset median 0.00 px (max 0.86); near +28 px, far +1 to +4 px |
  | Both eyes every frame | `eyes_drawn` 3 on 1298 of 1298 frames |
  | DLSS | Separate DLSS context and NGX feature handle for the left eye, the right eye and the flat view |
  | Frame rate (null driver, not real timing) | 43.3 fps, median 21.1 ms, p99 35.0 ms |
- Saves backed up before use: `C:\VRLab\backup\EnshroudedVR\saves-2026-11-07` (RigB). The game saved My World 1 during
  launch 3; the backup holds the files from before.

## Open questions

1. Answered 2026-11-07: Steve wants the update check off completely (in-game notice and settings exe). Co-op sync off by default.
2. Answered 2026-11-07: Steve says no firewall rule is needed. The game opened an Offline session; it still talks to its own backend (128.140.56.8:443).
3. Answered 2026-11-07: each eye has its own DLSS instance (separate NGX feature handles, RE_NOTES.md). That each keeps its own history follows from NGX, not measured.
4. Does 0.9.22 work on Quest 3 through Virtual Desktop? momotori says "tested with SteamVR" only (not verified)
5. Launch 1 hang: was it the SteamVR dashboard? Did not repeat with the dashboard hidden. Watch for it on RigA (players dismiss the dashboard themselves).
6. PresentMon gives nothing on RigB ("is this account in Performance Log Users?"). Steve's call if we want it.
7. The earlier Enshrouded lab folder (session 1, cutscene camera anchor) is not on RigB: nothing under
   `C:\VRLab\games` or `C:\VRLab\evidence`, and no lab repo commit mentions Enshrouded. Where are those notes, if anywhere?

## RigA black screen (2026-11-11 evening)

RigA runs build 1. Three starts stopped after "waiting for a world" with no SteamVR session (fpsVR). Not reproduced on RigB in five starts (after another VR app, under the dashboard, plain; build 1 and current). The current build writes `startup.log` and logs desktop dialogs in the loader log, both fetched by `riga_logs`, so the next RigA start shows where it stops. RE_NOTES "RigA black screen".

## Player package (2026-11-12)

- Version: **0.1.1** (`source/vrmod/fork/fork_version.hpp`, shown in the menu as v0.1.1 and in version.txt as "Enshrouded VR 0.1.1, based on momotori 0.9.22"). Test builds count up 0.1.2, 0.1.3 until the first public release.
- `source/vrmod/fork/stage_package.ps1` (without -LabIni) then `source/vrmod/fork/package_release.ps1` lay out `release\EnshroudedVR-<version>\`: `Install Enshrouded VR.bat`, `README.txt`, `files\`. `-Zip` makes the zip: only when Steve says ship.
- Installer (`fork/install/Install Enshrouded VR.bat`, from the Rift Apart installer): finds the game through Steam's libraries (app 1203620), keeps a foreign dinput8.dll as .before-vr, checks every file's sha256, keeps the player's EnshroudedVR.ini on update, offers Microsoft's VC++ runtime if missing; uninstall puts the old dinput8.dll back and leaves the ini and logs. Tested 2026-11-12 on a dummy game folder (install, reinstall keeping a changed ini, uninstall) and its Steam search on RigB's real install.
- Player README (`fork/install/README.txt`): credits momotori (Unlicense), fork MIT, install, menu, PlayStation pads via Steam Input, uninstall, logs. Players' defaults: VR=1, PadThird, Sync=0.

## Baseline table (`STANDARDS.md` "Build 1 baseline", updated 2026-11-11)

Source: `C:\VRLab\reference\standards\STANDARDS.md` "Build 1 baseline" on RigB (v2.1; the rows were set from the old single file v1.5, VRLab commit 1545642, moved unchanged). **Every item
is due before the first build Steve tests** (he has tested none yet; build 1 on RigA does not count). Before that build,
each row must read Done with evidence (a log line, a number or a snapshot looked at), or N/A as agreed with Steve.
Cost: S = under one RigB block, M = about one block, L = several blocks.

| # | Item | Status | Evidence or reason | Cost |
|---|---|---|---|---|
| 1 | Recenter button (and runtime recenter) | Done | 2026-11-10 menu3: General row Recenter, log `recenter requested` (view, HUD and menu). `evidence\EnshroudedVR\2026-11-10\menu1`, `menu3`, `worldscale2` | S |
| 2 | Explanation area | Done | Every row has its text in the box under the list (menu3 shots `1_playstation_names.png`, `2_confirm_prompt.png`) | S |
| 3 | Resolution, 100% = OpenXR size, now and next launch shown | Done | Default 100% live 2026-11-09: loader `RenderScale=1.0`, eye images 4200x3652 (`native_view_resolution_initialized`). Menu row (Performance tab) saves `[Picture] RenderScale` marked next start: menu2 log `set resolution = 1.1 (next start)` | S |
| 4 | HUD mode Fixed / Follows head / Hidden | Done on RigB, head follow for Steve | 2026-11-11 hud_pitch: Hidden shows no HUD, Follows head and Fixed show it in place (shots h1..h3, log lines). momotori's `UiAutoHide=1` fades the HUD 5 s after its last change. A turning head is only in a real headset | S |
| 5 | HUD placement, per element | Done | 2026-11-11 hud_pitch: HUD tab `Adjust` (Whole HUD, Health and buffs, Compass, Quest, Action bar), each with its own Size / Horizontal / Vertical; the plate is cut into 11 parts; shot e1_elements: health block larger and moved, compass higher, quest unchanged | M |
| 6 | Mod menu placement, separate | Done | Own quad, room fixed, Size / Horizontal / Vertical / Distance rows on the Mod Menu tab (menu1) | S |
| 7 | Tabs | Done | General, Performance, HUD, Mod Menu; LB/RB, Page Up/Down, Q/E (menu1, menu3, worldscale2) | S |
| 8 | Navigation sound, volume to Off | Built, not heard | Generated tones, Off / Low / Medium / High. RigB has no ears: not verified that they sound right | M |
| 9 | World scale | Done | 2026-11-10 worldscale2, one capture, view held still: 100% near +17.8 px, 50% near +40.0 px (x2.25), back toward 100% as the menu steps up; vertical 0.01 px all through. Comfort at other scales: Steve | M |
| 10 | Load VR baseline settings button | Done | Confirm on second press; menu3 log `vr_baseline: Already set. Nothing to change.` | M |
| 11 | Load best VR performance button | Done | Confirm on second press; menu3 log `game settings written: preset High->Custom shadows High->Low ...`, applies at the next start | S |
| 12 | Decoupled pitch (momotori's PitchLock, default On) | Done | 2026-11-11 hud_pitch: right stick up, On: view stays level while the camera orbits (p1, p2); Off: view tilts down (p3, p4); toggled live from the menu (log) | S |
| C1 | Xbox pad standard | Done | Gameplay since 2026-11-07; menu by pad in menu1 and menu3 | S |
| C2 | DualSense mapped, Controller row | Mod side done (DS4), game side open | Mod menu opens, works and shows PlayStation names with RigB's virtual DS4. The game itself did not play with that DS4 (likely needs Steam Input). Not verified with a real DualSense: Steve | M |
| C3 | Hold both sticks 0.5 s on both pads | Done (Xbox) | menu1 and menu3 `menu opened by pad`; DualSense: with C2 | S |
| K | Keyboard: Insert opens, arrows, Enter, Esc, Page Up/Down navigate, game gets no input, key repeat debounced | Done | menu1, stereo_row, steady tests: Insert opened and Esc closed, keyboard records held back from the game (`key records`), rows changed with arrows | S |
| R1 | Native stereo | Done | 2026-11-09 on the 144 Hz virtual display at 100%: 955/955 frames both eyes, vertical 0.00 px (max 0.15), near +34 px, far +4 to +7 px. `evidence\EnshroudedVR\2026-11-09\stereo_check.txt` | S |
| R2 | Picture layer by runtime | Done on RigB, headset look open | Experimental > Picture (Auto, Steady, Panel); Auto picks Panel on SteamVR (log). Steady draws momotori's HUD and plates and the mod menu into both eye images and leaves the quads out (2026-11-11 steady1, steady2: in the bug report pairs only in Steady). How it looks in a headset, and VDXR's runtime name: Steve | M |
| R3 | Eye-mismatch effects found and off | Done (none found) | 2026-11-11 outdoors, one launch, seven settings changed live (contact shadows, SSAO, reflections, water, fog, GI, bloom) with a baseline before and after: far-tile mismatch 0.46 to 1.00 grey levels in every case, none stands out. Same verdict as the vault series. Film grain, motion blur and CA are not in the game. `evidence\EnshroudedVR\2026-11-11\r3_outdoors` | M |
| R4 | VSync and frame limits off on first run | Done | 2026-11-09 with the settings file deleted: loader log "first run ... wrote the game's defaults" and "vsync true->false"; file afterwards vsync false, fpsCap 0; the game's Display menu shows V-Sync Off. A cap above 0 is unit tested only Mid-session (2026-11-10): V-Sync turned On in the game's options gets a non-VSync swapchain (vulkan.jsonl `fork_present_mode asked fifo used immediate`); the game has no frame cap option, `fpsCap` is reset at each start | S |
| R5 | Automatic recenter at start | Done | 2026-11-09: `auto_recenter` frame 8243, focused_seconds 5.0, `view_reset` reason auto. Once per start | S |
| R6 | Game speed holds at every headset rate, measured in VR | Done (RigB fake headset) | 2026-11-10: 72, 90, 120 Hz x native, AlternateEyes, EyeWarp 1 and 2 x game defaults (VSync on) and mod settings: 24 of 24 at 1.0000 game s per real s (60.0 ticks/s, fixed 60 Hz tick). Game speed log live: every 5 s in `EnshroudedVR\logs\game_speed.log` and the jsonl, paused / partly paused without a warning, VSync change in the game's menu logged. Real headset not done; time scale not found; VSync not turned back off mid-session | S |
| A | Alternate eye, Rift Apart depth based | Built; mode 3 measured, no win over momotori's mode 2 | Same-moment check, 4 runs (RE_NOTES 'Mode 3, third block'): mode 2 best on mean and pixels off in every run; bright pixels change lead within the spread. Stereo row offers mode 2 (momotori's depth rebuild with own-history colour). Mode 3 lab-only (`EyeWarp=3`). For Steve: whether mode 2 counts, or a look at both in a headset | L |
| R7 | OpenXR start failures handled (new in the standard after this table was made) | Mostly (0.1.4) | Runtime path logged at start; 0.1.2 logs implicit OpenXR and Vulkan layers. Missing: manifest and layer DLL checks, extensions, VR DID NOT START message, -32 retry (todo S2 to S5) | M |
| B1 | Tests on the virtual display above 60 Hz | Done | Virtual Display Driver 1920x1080 at 144 Hz, primary, null driver 144 Hz. 31.8 fps, median 30.5 ms at 100% (GPU limited). Re-used for later tests | S |
| B2 | Launch through lab.py, respect the claim | Done | All 2026-11-07 launches took the claim | none |

Status 2026-11-11 (after 01:45 RigB): Done with evidence: 1, 2, 3, 4 (RigB part), 5, 6, 7, 9, 10, 11, 12, C1, C3, K, R1, R3, R4, R5, R6, B1, B2; R2 done on RigB. Open: 8 (tones not heard: Steve), C2 (game side of PlayStation pads: Steve's DualSense test), A (Steve: momotori's best mode or mode 3 first), and the headset looks of 4 (Follows head) and R2 (Steady). N/A: none.

## Standards v2.1 actions (2026-11-12)

Every action that follows from `C:\VRLab\reference\standards\` v2.1 for this mod, beyond the lessons table below. Cost: S = under one RigB block, M = about one, L = several. "Code" items are listed, not built, until Steve says go. The RigA black screen stays first.

| # | Action | Source (file, heading) | Status | Waits on | Cost |
|---|---|---|---|---|---|
| S1 | Baseline row R7 "OpenXR start failures handled" added to the table (new since the table's v1.5 rows) | STANDARDS.md "Build 1 baseline", Rendering and runtime | Done (row added, status Partly) | | |
| S2 | Log at VR start: runtime manifest loadable (exists, names a DLL, 64-bit), each implicit layer with DLL path and bitness, instance extensions, blend modes. 0.1.2 already logs the layer list and on/off | STANDARDS.md "Build 1 baseline"; TECHNIQUES.md "OpenXR start failures" | Done 0.1.4 (RigB log) | Steve's go | S |
| S3 | "VR DID NOT START" with the error and a plain step. The menu lives in the headset, so it must also show on the monitor (a flat message on the game window) | STANDARDS.md "Build 1 baseline"; LESSONS_LEARNED.md "VR fails and the player sees nothing" | Done 0.1.4 (missing runtime on RigB: message box and log) | Steve's go | M |
| S4 | On -32, retry once with every implicit layer's off switch set; name the layers if it still fails | TECHNIQUES.md "OpenXR start failures" item 4 | Built 0.1.4, logic tested off-line; live test blocked (registry permission) | Steve's go | S |
| S5 | RigB start-failure tests: `XR_RUNTIME_JSON` at a missing manifest; result in the baseline table. Layer tests need a temporary HKCU layer: only with Steve's OK | TESTING.md "The lab loop", Testing OpenXR start failures | Missing runtime done 0.1.4; layer tests need the registry step run by Steve or a permission rule | S2 to S4; Steve's OK for the registry part | S |
| S6 | Menu rows the standard lists that are missing: Reset to defaults, Close | STANDARDS.md "Mod menu standard", Behaviour | Done 0.1.4 (RigB test) | Steve's go | S |
| S7 | Snapshot tools in the menu: both eyes at once, and a series (close, 3 s, 5 shots 1 s apart), saved as .jpg so `riga_snaps` can fetch them | STANDARDS.md "Mod menu standard", Behaviour; TECHNIQUES.md "Stability, reverse engineering and logging" | Done 0.1.4 (6 JPEGs on RigB) | Steve's go | M |
| S8 | Opening the menu while facing well away recenters it and the HUD | STANDARDS.md "Mod menu standard", Layout and look | Built 0.1.4, not verified (fake head cannot turn) | Steve's go | S |
| S9 | Developer tab (hidden by default) for test switches; per-element HUD Lock; HUD elements collapsed on a fresh install | STANDARDS.md "Mod menu standard", Layout and look, Behaviour | Done 0.1.4: Developer tab ([Fork] Developer=1), HUD Lock (RigB test); HUD parts: the Adjust row shows one part at a time, starting at Whole HUD | Steve | S |
| S10 | Menu draws on top of the world and HUD in a real SteamVR headset (null driver does not sort by depth) | STANDARDS.md "Mod menu standard", Layout and look | Test list item | Steve's headset | none |
| S11 | Runtime recenter (SteamVR, Virtual Desktop) moves the HUD and menu too. momotori handles the event for the view (`openxr_client.hpp` REFERENCE_SPACE_CHANGE_PENDING); HUD and menu not verified, the fake head cannot recenter | STANDARDS.md "Mod menu standard", Behaviour | Test list item | Steve's headset | none |
| S12 | Written menu spec and "how to add a row" recipe, for the freeze rule | STANDARDS.md "Freeze rule" | Done (`docs/MENU_DESIGN.md`) | Steve's sign-off freezes it | |
| S13 | Player README in the release layout: download, support link, what you need (now with free space on C:), install, settings, game settings, performance tips (SteamVR throttling first), good to know, building, credits, fan mod line | RELEASE.md "Repo and README" | Done (`fork/install/README.txt`) | Steve reviews before release | |
| S14 | Pictures of every menu tab in the README | STANDARDS.md "Mod menu standard"; RELEASE.md | Lab step (menu snapshots on RigB) | Menu sign-off | S |
| S15 | GitHub README.md for the fork (momotori's is still the repo README) | RELEASE.md "Repo and README" | Docs, at release | Steve says ship | S |
| S16 | Installer: remove downloaded-file marks, warn when no OpenXR runtime is set and when Smart App Control is on (refusing while the game runs is done) | RELEASE.md "Repo and README", Installer bat; RULES.md "Approvals" | Built 0.1.4, installer run not tested yet | Steve's go | S |
| S17 | Package a THIRD-PARTY-NOTICES.txt (source has `THIRD_PARTY_NOTICES.md`; package has only the licence files) | RELEASE.md "Repo and README", Licences | Done 0.1.4 (in the package) | Steve's go | S |
| S18 | Clean-install and awkward-path install tests, release zip, history scan for private data | RELEASE.md "Before release" | Lab steps at release | Steve says ship | M |
| S19 | Whole-session status lines every 5 s (PERF, CPU, MEM, XRSTAT), not only the first 5 minutes in startup.log; a launch history index for `riga_history`; a log collection bat | TECHNIQUES.md "Stability, reverse engineering and logging"; TESTING.md "Hand-offs to RigA and fpsVR" | Done 0.1.4: status.log, vrlab_logs history, Collect logs.bat (bat not run yet) | Steve's go (MEM part may come with the black screen fix) | S |
| S20 | Log Windows HDR and the game's swapchain format at VR start; catch an HDR switch during VR | LESSONS_LEARNED.md "Game's HDR setting on" | Done 0.1.4 (Windows HDR and screen format logged); HDR switch during VR logged as a warning, not provoked | Steve's go | S |
| S21 | Before any performance comparison: RigB null driver at Steve's eye size and his game settings from his log (`TESTING.md` recipe) | TESTING.md "Making RigB measure like Steve's headset" | Lab step | His first working RigA run (eye size in his log) | S |
| S22 | VDXR's runtime name logged from a Quest 3 run (Auto picks Steady on it) | MOD_HISTORY.md "Open items carried forward"; TECHNIQUES.md "Flat panels" | Test list item | Steve's Quest 3 run | none |
| S23 | Real DualSense on USB and Bluetooth, Steam Input off | STANDARDS.md "Build 1 baseline", Controllers | Test list item | Steve | none |
| S24 | Navigation tones heard and judged | STANDARDS.md "Build 1 baseline" item 8 | Test list item | Steve | none |
| S25 | Alternate eye: mode 2 or mode 3 for players | STANDARDS.md "Alternate eye as the second rendering mode" | Decision | Steve | |
| S26 | Lean test: fake 20 cm head offset, world and HUD hold | LESSONS_LEARNED.md "Head moved away from the recenter point" | Lab step | RigB free | S |
| S27 | Evidence cleanup at the end of each work block, logged in CLEANUP_LOG.md | RULES.md "Cleaning up evidence" | Done 2026-11-12 (1317 MB); ongoing | | |
| S28 | Keyboard key: Insert, checked against the game's default bindings (Preset A) | STANDARDS.md "Build 1 baseline", Controllers | Done (row K); key choice still to confirm with Steve | Steve | |

Headset test list for Steve (once the black screen is fixed): S10, S11, S22, S23, S24, plus the 0.1.1 list (menu tabs, Picture Auto / Steady / Panel on both headsets, HUD Fixed and Follows head, Stereo Alternate eye).

## Lessons learned check (`LESSONS_LEARNED.md` v1.5, 2026-11-12)

Checked against every entry of `C:\VRLab\reference\standards\LESSONS_LEARNED.md` (v1.5, 11 entries), from the code and
RigB logs only, no new launch. Nothing added to that file: the fork is not public and has no player reports.

**HDR in detail.** Enshrouded has an HDR option (`hdrSettings.enableHdr` in `Saved Games\keen games\Enshrouded\local_settings.json`;
the game's own default is `true`).
- What each copy accepts: the eyes are taken from the game's final picture only when it is 8-bit RGBA (VkFormat 37); any
  other format throws `unsupported calibration target` and VR stops (momotori, `hooks/view_resource_probe.cpp` about line 1828,
  from a player report of his on 2026-10-23, Apple Vision Pro, HDR on). The HUD and menu capture (`layer/ui_draw_capture.hpp`)
  only follows UI passes drawn into an R8G8B8A8_UNORM view of the game's swapchain, so with a 10-bit or 16-bit swapchain
  it would silently find no HUD or menus. The title screen plate (`layer/screen_xr.hpp`) accepts R8G8B8A8 UNORM or SRGB
  only and otherwise logs `screen_xr_off ... format N`. No copy converts 10-bit or 16-bit float to SDR.
- The fork's own panels do not depend on it: the mod menu quad is its own R8G8B8A8_SRGB swapchain, and Steady draws from
  momotori's R8G8B8A8_SRGB UI swapchain into the eyes (format 43).
- Forced off: yes, at every VR start, not only the first. momotori's loader (`applyRenderSettings`, `auto_start.hpp`
  `applyVr`) writes `enableHdr false` before the game reads the file and puts the player's value back at the next start
  without VR. So an existing `enableHdr true` does not survive into a VR session. The fork's first-run seed
  (`fork_game_settings.hpp`) writes the game's own defaults, which have `enableHdr true`, and the same VR start then turns
  it off (unit test `fork_game_settings_tests.cpp`; momotori's `auto_start_tests.cpp` covers an existing `true`). Live on
  RigB: `render settings: already as VR wants them ( ... enableHdr true->false vsync true->false )`
  (`C:\VRLab\evidence\EnshroudedVR\2026-11-12\black\C1_after_app\loader.log`). "Load VR baseline settings" also sets HDR off.
- Logged: the game's HDR only through that loader line. Windows HDR is not logged, and neither is the game's swapchain
  format except when the title plate refuses it.
- Gaps: turning HDR on in the game's options during VR is not handled (what the game does then is not verified); no HDR
  display on RigB, so the HDR case itself is not verified here.

| Entry | Enshrouded VR | Result | What a fix would take |
|---|---|---|---|
| Game's HDR on: black splash and menus | Forced off at every VR start, logged by the loader; capture is 8-bit only (details above) | Fine (evidence: loader log, unit tests); mid-session switch and Windows HDR log open | Log Windows HDR and the game's swapchain format at VR start; catch a mid-session HDR switch (new swapchain format) and log it in plain words |
| 32-bit game: -51 | 64-bit game | Does not apply | None |
| 32-bit game: -32 from a 64-bit add-on | 64-bit game | Does not apply | None |
| Add-on refuses to load (-32), any game | `xrCreateInstance` failure is not retried; implicit API layers are not listed in the log | Problem (not built) | List every implicit layer at VR start; on -32 retry once with each layer's `disable_environment` set; small, in a fork file next to the loader |
| VR fails, player sees nothing | Error goes to the logs (`startup.log` shows where a start stopped); no message in the game or headset | Problem (not built) | A desktop message or flat overlay "VR DID NOT START" with the error and a plain step; the mod menu cannot show it because it lives in the headset |
| Head away from the recenter point | Eyes are real 3D cameras from the head pose, HUD and menu are fixed in the room; nothing shifts layers by the head offset | Not verified (no lean test) | A lab test with a fake 20 cm head offset: check the world and HUD hold, nothing cut |
| Flat panels shear on Virtual Desktop | Picture Auto picks Steady on names with `virtualdesktop` or `vdxr` (unit tests); Steady HUD and menu proven in both eye pictures on RigB with Steady forced | Fine for HUD and menu; VDXR's real name and the title screen plate (still a quad) not verified | Log the runtime name from Steve's first Quest 3 run; move the title plate into Steady if it shears |
| DualSense without Steam Input | Fork's own HID reader for the menu, logs pads to `mod_menu.log`; DS4 on USB proven on RigB | DS4 USB fine; DualSense and Bluetooth not verified | Steve's DualSense test (C2), USB and Bluetooth |
| Game speed changes with refresh rate | 24 of 24 runs at 72, 90, 120 Hz in VR, game defaults and mod settings, every stereo mode: 1.0000 (`RE_NOTES.md`) | Fine | None |
| Headset slower than reported | The game's clock follows real time; the speed log has XR frames per second next to the headset rate, so a gap shows | Not verified (no slow headset test; RigB's fake headset did not drop) | Read Steve's game speed lines; add a plain-words line when frames run steadily below the reported rate |
| Game's VSync or frame cap back on during VR | A new FIFO swapchain becomes IMMEDIATE, logged (`fork_present_mode asked "fifo (VSync)" used "immediate"`); the game has no frame cap in its options | Fine (evidence: vsync_hold, 2026-11-10) | None |

## Next work block on RigB (plan)

1. When Steve reports back on any build: `lab.py EnshroudedVR riga_logs` and `riga_fpsvr`, read his session before answering.
2. Before the first build Steve tests (all of `STANDARDS.md` "Build 1 baseline", table above): the in-headset mod menu with rows 1 to 11,
   controller rows C1 to C3, picture layer by runtime (R2, item 3 below), eye-mismatch effects found and off (R3), VSync
   and frame limits off on first run (R4), automatic recenter (R5), the alternate eye (A), all tested on the virtual
   display (B1). Every row Done with evidence or N/A agreed with Steve before the hand-off. The seated camera and the
   rest of ENSHROUDED_BRIEF.md section 3 follow Steve's first test. Build 1 on RigA is not a tested build.
3. Picture setting for flat panels (new standard for every mod, Steve 2026-11-08; see `TECHNIQUES.md` "Flat panels: quad or projection layer" and
   `C:\VRLab\games\OriVR\Proposal_Layer_Choice_For_All_Mods.md` on RigB). `[Picture] Panels=Auto|Steady|Panel`:
   Auto = projection (Steady) on Virtual Desktop, quad (Panel) on everything else. Where 0.9.22 sends flat content as quads
   (static read, `include/evr/openxr_client.hpp`): the HUD and in-world menus (one quad, or up to 12 part quads,
   about lines 1495 to 1520 in the refresh thread and 1650 to 1670 in the game-thread end frame), and the title screen /
   main menu plate (`layer/screen_xr.hpp` line 395, an opaque quad 3 m wide at 2 m). The 3D world is already a projection
   layer. Plan: a new file that draws each quad's image into both eye images at its room pose before release (Steady),
   chosen in the two quad blocks, plus runtime-name detection next to the FitView Auto check (`openxr_client.hpp` about
   line 631, same pattern). Build it together with the per-element HUD panels, not before. Virtual Desktop runtime name:
   not logged in this project yet; log it from the first Quest 3 run (the mod already logs `runtime` name at start).

## Test build 0.1.22 on RigA (2026-11-14)

- Alternate eye on RigA ran at 37 against 72 XR fps without the rebuild (0.1.20, 0.1.21): each rebuild waited on the CPU
  for the last frame's, which sat behind the game's next frame (about 14 ms a frame there). 0.1.22 rotates the rebuild's
  command slots as momotori's refresh pairs do. Also in since 0.1.16: gpu_timing.log, the world-scale rebuild fix (0.1.18),
  the rebuild on/off phases in Alternate eye (0.1.20), the completion and CPU wait lines (0.1.21).
- For Steve: 1 min 30 s Alternate eye (the rebuild switches off and on every 20 s, the picture changes), then 1 min Native.

## Test build 0.1.15 on RigA (2026-11-14)

- Cause of VR not starting since 0.1.12 on RigA: his world's View has no detail-scattering owner (0.1.14 await_world.log);
  momotori's world detection required one. 0.1.15 accepts the world without it. Also logs\game_settings.log (the game's
  settings at each start).
- For Steve: start, load the world, check VR takes over; then 1 minute Alternate eye, 1 minute Native.

## Test build 0.1.14 on RigA (2026-11-13)

- 0.1.12 and 0.1.13 found no world on RigA (four starts); not reproduced on RigB with his ini and game settings. 0.1.14
  logs what the game's render call hands the world detection (EnshroudedVR\logswait_world.log, fetched by riga_logs).
- For Steve: start, load a world, wait a minute in it even if VR does not take over, then quit; tell me.

## Test build 0.1.13 on RigA (2026-11-13)

- Handed off after Steve's 0.1.12 start did not start VR (no world found; RE_NOTES "RigA 0.1.12: VR did not start").
  0.1.13 = 0.1.12 with the function cache off by default. RigB with his ini: VR runs, Alternate eye and Native.
- For Steve: start, load a world, check VR starts; his Stereo is set to Alternate eye. Then the 1 minute Alternate eye /
  1 minute Native test.

## Test build 0.1.12 on RigA (2026-11-13)

- Handed off 15:00 RigA time. 0.1.11 plus: the layer's function look-ups cached without its global lock (render thread
  -0.8 ms a frame on RigB; Alternate eye +9 % when CPU bound), mode 3 standing fix (lab only), eye_warp pose fields.
  Performance evaluation in RE_NOTES "Performance evaluation".
- For Steve: Stereo set to Alternate eye before starting, stand still 1 minute, then Native for 1 minute (game_speed.log
  gives both rates).

## Test build 0.1.11 on RigA (2026-11-13)

- Handed off 06:02 RigA time, receipt `deployed`. 0.1.10 plus: Alternate eye mode 2 takes no own-picture history where
  anything within a texel moves by itself (the character), shader switch `EVR_FORK_MOVING_NO_HISTORY` (pixels a frame,
  default 1.5, 0 off). RE_NOTES "Alternate eye block 9".
- For Steve: Stereo on Alternate eye, run and turn the camera around the character. Outlines and doubled arms around the
  character should be gone; standing flicker should match 0.1.10.

## Test build 0.1.10 on RigA (2026-11-13)

- Handed off 23:59 RigB time (2026-11-12), receipt `deployed`. 0.1.9 plus: momotori's pause-menu View (third / first person) and View tilt on "momotori's mods"; the Alternate eye GI change is opt-in again ([Fork] AltEyeGi=Performance), its gain did not repeat (RE_NOTES block 6).

## Test build 0.1.9 on RigA (2026-11-13)

- Handed off 23:03 RigB time, receipt `deployed`. 0.1.8 plus: a start in Alternate eye sets the game's GI to Performance (the main flicker source in alternation, RE_NOTES block 4), put back at the next native start.
- For Steve: set Stereo to Alternate eye, restart the game, compare flicker with 0.1.6; and say if GI Performance looks worse.

## Test build 0.1.8 on RigA (2026-11-13)

- Handed off 22:49 RigB time, receipt `deployed`. 0.1.7 plus: momotori's alternate eye pacing parked (always off; the row on
  "momotori's mods" is hidden; [Fork] MomotoriPacing=1 brings it back for the lab).
- Alternate eye work in progress (RE_NOTES blocks 1 to 3): the drawn eye itself is about twice as unstable in alternation;
  which game effect causes it is not settled yet.

## Test build 0.1.7 on RigA (2026-11-12)

- Handed off 21:25 RigB time, receipt `deployed`. From 0.1.7 the hand-off no longer carries EnshroudedVR.ini, so Steve's
  settings stay (his saved world scale is turned over once to the new meaning).
- New: Stereo switches during play; World scale 300% = miniature; Performance > Eye size now; momotori's mods tab; the menu's
  tab strip scrolls. Fixed in 0.1.6 and proven on RigA: the black screen (lock-order deadlock).
- Draft report for momotori: `docs/momotori_deadlock_report_draft.md` (not posted).
- Next: the alternate eye after Rift Apart's guide (Steve's 0.1.6 test: heavy flicker and ghosting, small gain).

## Test build 0.1.4 on RigA (2026-11-12)

- Handed off 14:28 RigB time, receipt `deployed`, watcher 5. Code at the commit after this note; player defaults (Developer tab hidden).
- 0.1.4 = 0.1.3 (hang stacks, memory and disk lines, previous_start.log) plus the standards items: VR status row, VR DID
  NOT START message, -32 retry, Reset to defaults, Close, HUD Lock, Developer tab with snapshots, status.log, launch
  history, Collect logs.bat, installer warnings, THIRD-PARTY-NOTICES.txt. RE_NOTES "0.1.4: standards items".
- The RigA black screen is still first: after Steve's next start read riga_logs (startup.log hang stacks and memory,
  loader.log runtime and add-ons, previous_start.log).

## Test build 0.1.2 on RigA (2026-11-12): hang diagnostics

- 0.1.1 hung on RigA (presents stop at 31 before xrCreateSession; RE_NOTES "RigA hang on 0.1.1"). 0.1.2 = 0.1.1 plus
  previous_start.log, the layer list and hang stacks. Handed off 11:20 RigB time, receipt `deployed`, 70 files.
- Next: after Steve's next start, `lab.py EnshroudedVR riga_logs` (now includes previous_start.log), read the hang stacks
  (map evr_diagnostic.dll offsets with its /MAP file) and the layer list, then fix.

## Test build 0.1.1 on RigA (2026-11-12)

- Handed off 2026-11-12 06:35 RigB time, receipt `deployed`, watcher 5, `G:\SteamLibrary\steamapps\common\Enshrouded`, 70 files.
- Commit aea2a29 (code as of c06c3d1). `evr_hooks.dll` c6450a6e5d3143cca1a8291ac01f0fd32aab27964608b617c11b786cce55edb5, `evr_diagnostic.dll` 68734841648325cbda3a3190815b14a51715462f20d4a2a37dc2e670073fb191.
- Player defaults: VR=1, PadThird, Sync=0, EyeWarp=0 (native), UiAutoHide=1; his old EnshroudedVR.ini is in the watcher's backups. Mode 3 lab only. startup.log in for the black screen.
- Steve's answers still open: alternate eye mode, the RigA desktop during the black screen, menu sounds, UiAutoHide row.

## What Steve should test next in a headset

**Build 1, on RigA since 2026-11-07 10:41 (RigA time), receipt `deployed`, watcher 5, game folder
`G:\SteamLibrary\steamapps\common\Enshrouded`.** Exactly the launch 3 stage: `evr_hooks.dll`
`04459d23f6f2c45e8afdfcd5cb2ccaef8bec51a31d8238e0a0e882cace0a8e66`, `evr_diagnostic.dll`
`132532214f09d57a7dc92f4483f85916223c71bb10510218939f60e44429f11f`, `dinput8.dll`
`b9f3fbae5513a294452f6ce24a75a0579d57f01c0a46eb91bf8fa744a791920b`, 68 files (no settings exe). Note: the hand-off
command was blocked by RigB's permission check for my session and was run by hand on RigB.

What to test: 0.9.22 with only the offline changes, controller
VR TPS. Start SteamVR, close its dashboard, start the game from Steam, Play, Start a session, your world, session mode
Offline, Start. VR begins after the world loads. Write down what you like and dislike: camera, comfort, HUD, menus.
Try both the Pimax (SteamVR) and the Quest 3 (Virtual Desktop).

## Before the repo ever goes public

The planning docs hold notes about Steve's PCs and setup. Remove them or scrub them, and scan the whole history
(`RELEASE.md`).
