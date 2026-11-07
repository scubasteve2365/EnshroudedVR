# VR Test Rig: Handoff for Claude Code on the spare PC

Written 2026-10-28. For a Claude Code session running directly on Steve's spare PC. You have a shell on this machine.
Read this whole file before doing anything.

## Purpose

Build an automated test harness so Claude can launch Steve's VR mods, drive a fake headset, capture both eye images and
logs, judge the results, and iterate without Steve wearing a headset. Steve only puts the headset on for final checks
of feel (depth, comfort, HUD readability). Idea came from a respected VR modder on Discord (markmon) who set up a spare
PC for a 24/7 Claude test instance.

## The machine

- RTX 4090, Intel i9-13900K, 32 GB+ DDR5, Windows. Spare, mostly idle.
- Should have its own Windows login and no personal data, because this session gets broad control.
- Optional: an HDMI dummy plug so it behaves normally with no monitor attached.

## About Steve (read before writing anything to him)

- Controls and automation engineer; strong technically, but new to git/GitHub: give plain step-by-step instructions.
- Main rig: RTX 5090, Pimax Dream Air on SteamVR, Xbox Elite Series 2 gamepad.
- Writing: no em dashes. Code/config as full files with real paths and values, never placeholders. When commands must
  run separately, put each in its own code block.
- Warn him before any action likely to trigger Windows Defender (injected DLLs, dinput8.dll proxies, unsigned drivers),
  so he knows it is Claude and not malware.
- Publish under GitHub handle scubasteve2365, never his real name.
- Do not package release zips unless he says a build is tested and will be shared.
- Mind usage: run the harness in bursts around specific bugs, not an endless 24/7 loop, unless Steve says otherwise.

## Standing VR modding rules

- Native stereo (both eyes from the same game tick) is the correctness baseline. Alternate-eye/AFW only as user options.
- Third person, gamepad only, no motion controls unless asked. Headset agnostic via OpenXR.
- Before building any subsystem, check how reference mods solve it (see "Reference mods"). Input, not gospel.
- Verify every file you deploy by hash. (On his main PC the remote file tool sometimes reported success on stale
  writes; here you have a real shell, but keep the habit.)
- Question your own approach; look for an existing solution before a long rabbit hole.
- No Insert key for hotkeys; debounce key repeat. Tuning goes through an in-headset mod menu (both thumbsticks open,
  D-pad, A select, B close, invert box per value), not F-keys.
- Single-player/offline games only. Never run injection tooling against an online game with anti-cheat.

## Steve's projects (what the harness will test)

1. **DS3 VR** (shipped, v1.0.x): Dark Souls III, geo-11 + Helifax 3D fix + our OpenXR/head-tracking layer.
   Repo: https://github.com/scubasteve2365/DS3-VR . Open support issue: a Quest 2 double-vision report, possibly the
   Meta OpenXR runtime. A good first real target for multi-headset testing.
2. **Pragmata VR** (active): fork of PureDark's REFramework, https://github.com/scubasteve2365/REFramework branch
   `pragmatavr`, builds by GitHub Actions to branch `pragmatavr-builds`. Native stereo via Two Frame Sequential.
   Current work: room-fixed HUD screen and in-headset menu (Build 8, commit 4a071b2). The mod already saves both-eye
   PNG snapshots to `reframework\data\snapshots`.
3. **Enshrouded VR** (planned): seated third-person gamepad mode on top of momotori01/ENSHROUDED-VR-MOD (native stereo,
   public domain). That mod already ships a virtual SteamVR headset and scripted pose files; reuse them.

Full project notes live in Steve's claude.ai "DS3-VR Modding" project and on his main PC under `D:\Projects\`
(DS3VR, PragmataVR with a `context\` folder). Ask Steve to copy whatever you need onto this machine.

## Reference mods (Steve's GitHub star list)

https://github.com/stars/scubasteve2365/lists/vr-mods . Cloned so far:
- momotori01/ENSHROUDED-VR-MOD: native stereo; has `source/vrmod/driver/virtual_hmd.cpp` (fake SteamVR headset),
  `source/vrmod/runtime/mock_runtime.cpp` (mock OpenXR runtime), and `source/vrmod/config/poses/*.csv` scripted head
  movements (forward, yaw +-90, 180, look up/down, roll, sideways, rapid yaw, IPD sweep, tracking lost, disconnect,
  resolution). Also a built-in "bug report" that captures logs plus both eye images. Study these first.
- ivannikoffm/EnshroudedVR, junglejuz/Sekiro-VR, junglejuz/Batman-Arkham-Asylum-VR (and its tests/ folder),
  farmerarmor/KCD1VR.

## The plan

### Phase 1: base setup (with Steve)
1. Confirm Windows account, Steam login, games installed (DS3, Pragmata, Enshrouded as needed), SteamVR installed.
2. Install: Git, Python 3, Visual Studio Build Tools (C++), CMake, the OpenXR SDK, RenderDoc (optional).
3. Create `C:\VRTest\` as the harness home: `harness\`, `runtimes\`, `results\<game>\<date-time>\`.

### Phase 2: fake headsets, three tiers
- **Tier A, SteamVR null driver** (real runtime, no headset). Enable SteamVR's built-in null HMD driver in
  `steamvr.vrsettings` (keys to verify on the installed SteamVR version: `driver_null.enable`, `steamvr.forcedDriver`,
  `steamvr.activateMultipleDrivers`, `steamvr.requireHmd`). Confirms the mod starts and submits frames through real
  SteamVR. Static pose only.
- **Tier B, scripted SteamVR driver.** Adapt momotori's `virtual_hmd.cpp` so the fake headset plays the pose CSVs.
  Lets us test head turns, HUD fixing, recenter.
- **Tier C, mock OpenXR runtime with headset profiles.** Adapt `mock_runtime.cpp`. Selected per launch with the
  `XR_RUNTIME_JSON` environment variable, so the system default is never touched. Profiles emulate what each headset
  reports: per-eye FOV (including asymmetric Quest 3), canted displays (Pimax), resolution, refresh, IPD. Start with
  Quest 2, Quest 3, Valve Index, Pimax Dream Air. This catches most "works on my headset, double vision on yours" bugs.
- Real-runtime limits: Meta has the Meta XR Simulator (an OpenXR runtime for Windows; check if it accepts injected flat
  games before relying on it). VDXR needs a real headset streaming, so not headless. Runtime-internal quirks only show
  on real hardware: those go to Steve.

### Phase 3: the harness loop
One script per run: pick game + mod build + runtime/profile + pose script -> launch -> wait for VR session -> play
poses -> capture both eye images at set points and the mod log -> quit cleanly -> write a summary.
Automatic checks on the images:
- both eyes non-black and not identical (stereo actually happening)
- vertical alignment between eyes (should be ~0 px)
- horizontal disparity in the expected range for the profile's IPD
- HUD region present and in the same place across head poses when "fixed"
- crash/hang detection from exit code, log and frame timestamps
Claude then reads failures, fixes code, rebuilds, reruns. Keep each run's folder so results can be compared.

### Phase 4: first targets
1. DS3 VR across the four headset profiles, looking for the Quest 2 double vision.
2. Pragmata Build 8: HUD screen stays fixed across the pose script.

## Ground rules for this session
- Ask Steve before installing drivers or changing SteamVR's global settings; back up `steamvr.vrsettings` first.
- Keep everything inside `C:\VRTest\` and the game folders; record every file you add to a game folder so it can be
  removed.
- Report to Steve in plain language: what ran, what passed, what failed, and what needs his eyes in a real headset.
