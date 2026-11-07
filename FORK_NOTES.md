# Fork notes

Steve's fork (scubasteve2365/EnshroudedVR) of momotori01/ENSHROUDED-VR-MOD. This file lists every place where the fork
changes momotori's code, so an upstream merge knows where to look.

## Branches

| Branch | What it holds |
|---|---|
| `upstream` | An exact mirror of momotori01/ENSHROUDED-VR-MOD `main`. Never commit to it. Update it with a fast forward only |
| `main` | Steve's mod: `upstream` plus the fork's changes. Started equal to upstream 0.9.22 (commit `8ce1559`, game build 26430625) |
| feature branches | One per piece of work, merged into `main` when proven |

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
