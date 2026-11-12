# Enshrouded VR: brief for the new project

Written 2026-11-07 from a read of both community mods' source (cloned that day). Steve decided on 2026-11-07 to fork momotori01's mod and add a seated, third person, gamepad mode that meets his standards. Read the standards in `C:\VRLab\reference\standards\` on RigB first: `README.md` "The short version" and `MOD_HISTORY.md` "Decisions settled between mods" (`reference/STANDARDS_POINTER.md` in this repo).

## 1. The decision

- **Base**: a fork of https://github.com/momotori01/ENSHROUDED-VR-MOD (Unlicense, public domain). Steve's repo: `scubasteve2365/EnshroudedVR` (name to confirm with Steve).
- **Not** a third mod from scratch: momotori already solved native stereo, the Vulkan layer, OpenXR, DLSS and the per-patch address work.
- **Not** contributing upstream: the author says "This mod was made with AI. I cannot read code" and "There will be no long-term support". Every commit is co-authored by Claude. Upstream patches are welcome to flow into the fork, but do not plan on Steve's work being merged there.
- **ivannikoffm/EnshroudedVR** (MIT) is a reference only. It is alternate eye, so it fails the native-first goal as a base.

## 2. momotori01/ENSHROUDED-VR-MOD, state on 2026-11-07

| Item | Value |
|---|---|
| Latest | 0.9.22 (2026-11-05), for game build 26430625 |
| History | 56 commits since 2026-10-19 (the public history starts at a squashed "1.0.0"; profiles and notes show work since about June 2026) |
| Patch speed | New build within 0 to 1 day of each game update (21 Oct, 2 to 3 Nov, 5 Nov) |
| Licence | Unlicense |
| Size | About 112k lines of its own code (hooks 31k, include 24k, layer 8k, tools 35k, tests 12k) |
| Issues | 1 open (#1 "Input not working when low fps", 20 Oct, no reply) |
| Build | Windows, Visual Studio 2019, CMake 3.20+, x64. SDKs in `<game>\references` (OpenXR SDK, Vulkan headers, MinHook, RenderDoc 1.46). See `source/BUILD.md` |
| Dev layout | The source folder `vrmod` sits inside the Enshrouded game folder next to `enshrouded.exe` |

### How it works
- `dinput8.dll` loader next to `enshrouded.exe` loads `EnshroudedVR\bin\evr_hooks.dll` (game hooks, MinHook) and a Vulkan layer `evr_diagnostic.dll` with `evr_layer.json` (rendering, OpenXR). Ships its own `openxr_loader.dll`.
- **Native stereo**: both eyes every frame through the game's renderer ("Frame mode: Both eyes every frame (normal)"). A one-eye-a-frame mode exists as a test. Per-eye DLSS: the game's DLSS evaluate is observed (`hooks/dlss_eval_observer.hpp`); whether each eye has its own DLSS history is **not verified**.
- Fits each eye's picture to the lens area the headset reports (15 to 25 percent fewer pixels).
- **Hooks use fixed addresses per game build**, each checked against a byte pattern, plus a profile per build in `config/profiles/build<id>.json` with the exe sha256. On an unknown build the mod switches itself off. Re-matching tools: `tools/match_functions.py`, `apply_rematch.py`, `shift_rematch.py` (Python, pefile, capstone).
- Test assets worth reusing: `driver/virtual_hmd.cpp` (fake SteamVR headset), `runtime/mock_runtime.cpp` (mock OpenXR runtime), `config/poses/*.csv` (17 scripted head moves plus `suite.csv`), a built-in bug report that records logs and both eye images. Logs in `EnshroudedVR\logs`, one folder per start.
- Settings: `Enshrouded VR setting.exe` (game closed) plus `EnshroudedVR.ini`, and a small panel over the game's start menu.
- Online: co-op body sync on by default (`[Online] Sync=1`). The update check calls `api.github.com/repos/momotori01/ENSHROUDED-VR-MOD/releases/latest` every start, and the update button installs that repo's latest release.

### Its gamepad third person mode (added 0.9.15, 2026-10-25)
- Play modes: motion VR, controller VR FPS, controller VR TPS, desktop.
- **TPS**: the headset view is anchored at the game's own third person camera (`hooks/root_camera_bridge.hpp` `renderAnchor`, `include/evr/camera_mode.hpp` `padStyle == 2`). Optional pitch lock keeps the view level (camera heading only). View tilt 0 to 90 degrees for lying down. LT resets the view. The HUD is one plate in front of the game camera. Aim with the right stick.
- So the starting point is "head look around a moving game camera", not yet a stable world.

## 3. Gaps against Steve's standards (the work list)

| Standard (standards file and heading) | momotori TPS today | Work |
|---|---|---|
| World level and stable around the player, Astro Bot style, smaller world scale option (`STANDARDS.md` "Goals of every mod") | View rides the game camera | New camera mode: a room-fixed anchor that follows the player smoothly, no camera roll or pitch forced on the head, world scale control |
| In-headset mod menu, hold both sticks 0.5 s, own OpenXR quad, saves at once (`STANDARDS.md` "Mod menu standard") | Settings exe plus a start menu panel | Build the menu as its own files, port the layout from Rift Apart or Pragmata |
| HUD room-fixed, a separate panel per element, head-locked option (`STANDARDS.md` "HUD standard") | One plate in front of the game camera | Per-element capture and panels |
| Offline single player only (`STANDARDS.md` "Goals of every mod") | Co-op sync on, GitHub update check every start | Default `Sync=0` in Steve's build, update check pointed at Steve's repo or off |
| DLSS in both eyes, one instance per eye (`README.md` "The short version") | DLSS used, per-eye history not verified | Verify first, fix if shared |
| Splash screens and full screen menus on a flat screen straight ahead (`STANDARDS.md` "Goals of every mod") | Menus on a panel | Probably close already, check in the headset |
| Install: one zip, one bat installer (`RELEASE.md`) | Zip plus settings exe with an update button | Keep the exe if it helps, add the bat; the update button must point at Steve's repo |
| Native first, other modes as options (`STANDARDS.md` "Goals of every mod") | Native default, one-eye-a-frame test option | Already fine |
| Quest 3 (VDXR) and Pimax (SteamVR) out of the box (`TECHNIQUES.md` "OpenXR, runtimes and headsets") | "Tested with SteamVR"; ALVR fit option | Test both early |

## 4. How to fork without drowning in merges

- Keep a branch `upstream` that mirrors momotori's `main`; merge it into Steve's `main` when a game patch lands. That way momotori's per-patch address updates arrive for free while they last.
- Put Steve's camera, menu and HUD code in **new files**. Touch momotori's big files (`hooks/view_resource_probe.cpp` is 5,035 lines) only with small calls into the new code. Record each touch point in `FORK_NOTES.md`.
- Change the package's `-Repository` (in `tools/pack_release.ps1` and the update script) before any build leaves RigB, so a player's update button never pulls momotori's release over Steve's.
- Credit momotori in the README and THIRD-PARTY-NOTICES even though the Unlicense does not require it.
- Steve's mod stays MIT; Unlicense code can be relicensed freely. ivannikoffm's MIT code can be ported with its notice.

## 5. ivannikoffm/EnshroudedVR (reference only)

| Item | Value |
|---|---|
| Latest | v1.2.0 (2026-10-24), 2 commits total (18 and 24 Oct, code dumps) |
| Licence | MIT |
| Size | About 2.5k lines: `dinput8.dll` proxy plus `vulkan-1` proxy, `xr.cpp` 1,550 lines |
| Stereo | Alternate eye, frames paired so both eyes of a pair share one head pose |
| Camera | Hooks the game's render camera builder, head rotation on the final view matrix, eye offset along the view's right axis, adjustable camera distance |
| Input | Keyboard and mouse hotkeys (numpad), head-locked HUD panel |
| Worth reading | `mvfix.cpp` / `mvfix_comp.h` (per-eye DLSS history with recomputed motion vectors), `camhook.cpp` (a small readable map of the camera path) |

## 6. Risks

1. **Upstream stops.** The author promises no long-term support. Then every game patch means re-matching addresses with their tools. Plan to learn `shift_rematch.py` early, on a patch that momotori has already done, so the method is proven.
2. **Game patches are frequent** (three in two weeks). The mod switches itself off on an unknown build, so a patch never crashes players, but it means downtime.
3. **Readability.** 112k lines written by AI for one person, long single-line functions, comments full of dated user quotes. Budget reading time; the tests and tools folders help.
4. **Vulkan** is new to Steve's mods (all earlier ones were DX11 or DX12).
5. **Online game.** Enshrouded is built for co-op. Firewall it on RigB and keep `Sync=0`; stop and ask if anything asks to go online. No anti-cheat is known for Enshrouded (not verified).
6. **Merge conflicts** if Steve's changes spread into momotori's big files (see section 4).
7. **Earlier lab work** (session 1 found the seated camera path in the cutscene camera anchor) predates 0.9.15 and may be redundant now.

## 7. First steps for the new project

1. Steve forks the repo on GitHub (see SETUP_GUIDE.md).
2. On RigB: clone Steve's fork into `C:\VRLab\games\EnshroudedVR`, add the `upstream` remote, set up the dev layout and SDKs, build 0.9.22 unchanged, deploy, confirm it starts on the current game build. Commit a `lab.json` for the game.
3. Baseline in the lab: TPS mode with the pad, the null driver headset, both eye snapshots, stereo by script, frame time, check the DLSS per-eye question.
4. Baseline in the headset (Steve on RigA): unchanged 0.9.22 TPS on Pimax and Quest 3. Steve writes down what he likes and dislikes. That list and section 3 become the plan.
5. Only then: the camera mode, then the menu, then the HUD panels.
