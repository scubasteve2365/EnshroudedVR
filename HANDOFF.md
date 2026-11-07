# Handoff

Where Enshrouded VR stands right now. Update at the end of every work block.

Last updated: 2026-11-07, first RigB work block (setup and build, the game was not launched).

## State

| Item | Value |
|---|---|
| Repo | github.com/scubasteve2365/EnshroudedVR (private) |
| RigB clone | `C:\VRLab\games\EnshroudedVR`, remotes `origin` (Steve's fork) and `upstream` (momotori01/ENSHROUDED-VR-MOD) |
| Working branch | `claude/project-thread-9lr82i`: upstream 0.9.22 + docs + offline changes + `lab.json` |
| `upstream` / `main` | Both still at momotori 0.9.22 (`8ce1559`, game build 26430625) |
| Game on RigB | `D:\SteamLibrary\steamapps\common\Enshrouded`, Steam build 26430625, fully installed. `enshrouded.exe` sha256 `5d9ef2f140b8ed49e30dbee655841b89d08baec20f799a1817e171a18a850c77`, same as momotori's `config/profiles/build26430625.json` |
| Last good build | Offline build of 0.9.22, built and unit tested on RigB 2026-11-07. Never launched, never deployed |
| On RigA | Nothing from this repo |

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
- Every `from` points into `stage\` (git ignored), which does not exist yet. **Not deployed.**
- Why a stage folder: `pack_release.ps1` cannot run from the repo. It needs the two replacement shaders from
  `vrmod/output/shadow-receiver-live-20261102-26320373` and `vrmod/output/gi-probe-fallback-20261010`, and writes
  `data/profile` with `run_play_session.ps1`, which needs `test_env` files. None of that is published.
- Plan for the next block: a small fork script (`source/vrmod/fork/stage_package.py`) that fills `stage\` with our
  built binaries plus `data\` (shaders, `shaders.txt`, profile) taken from momotori's 0.9.22 release zip, hash checked
  against his `PACKAGE_MANIFEST.json`, our `EnshroudedVR.defaults.ini`, and an `EnshroudedVR.ini` for lab runs
  (`[Mode] VR=1`, `Style=PadThird`, `[Online] Sync=0`). No `Update-EnshroudedVR.ps1`.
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

## Open questions

1. Answered 2026-11-07: Steve wants the update check off completely (in-game notice and settings exe). Co-op sync off by default.
2. Does the game open a solo world with the RigB firewall rule in place? (not verified)
3. Does each eye get its own DLSS history in 0.9.22? (not verified)
4. Does 0.9.22 work on Quest 3 through Virtual Desktop? momotori says "tested with SteamVR" only (not verified)
5. The earlier Enshrouded lab folder (session 1, cutscene camera anchor) is not on RigB: nothing under
   `C:\VRLab\games` or `C:\VRLab\evidence`, and no lab repo commit mentions Enshrouded. Where are those notes, if anywhere?

## Next work block on RigB (plan)

1. Steve confirms the firewall rule for `enshrouded.exe` exists on RigB (SETUP_GUIDE.md step 4). Steve's call.
2. Write `fork/stage_package.py`, fill `stage\`, record the hashes above.
3. `lab.py EnshroudedVR deploy` (sha256 OK on every file).
4. First launch in controller VR TPS (`[Mode] VR=1`, `Style=PadThird`, `[Online] Sync=0`) on the SteamVR null driver.
   Evidence: `mod_update_check` "off in this fork" and `"online":false` in the logs, both eye snapshots, stereo by
   script, frame time, no network connection from the mod.
5. Read the DLSS observer log for the per-eye history question.
6. Hand off to RigA for Steve's baseline headset test (Pimax and Quest 3).

## What Steve should test next in a headset

Nothing yet. First hand-off will be 0.9.22 in TPS mode with only the offline changes, so he can list what he likes and dislikes.

## Before the repo ever goes public

The planning docs hold notes about Steve's PCs and setup. Remove them or scrub them, and scan the whole history
(reference section 13).
