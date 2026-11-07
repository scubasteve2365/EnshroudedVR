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
| (none yet) | | | | |

## Planned touch points: offline and update check (not yet changed)

Found by reading 0.9.22 on 2026-11-07 (cloud session, not built). These must change before any build leaves RigB.

| File | Line | Now | Fork value |
|---|---|---|---|
| `source/vrmod/tools/pack_release.ps1` | 7 | `-Repository` default `momotori01/ENSHROUDED-VR-MOD` (written into `PACKAGE_MANIFEST.json`) | `scubasteve2365/EnshroudedVR` |
| `source/vrmod/package/Update-EnshroudedVR.ps1` | 13 | `$DefaultRepository = 'momotori01/ENSHROUDED-VR-MOD'` (used when the manifest has no repository) | `scubasteve2365/EnshroudedVR` |
| `source/vrmod/include/evr/mod_update.hpp` | 16 | `defaultRepository="momotori01/ENSHROUDED-VR-MOD"` (the in-game update notice falls back to it) | `scubasteve2365/EnshroudedVR` |
| `source/vrmod/tests/mod_update_tests.cpp` | 15 to 18 | test expects momotori's repository | follow the new default |
| `source/vrmod/config/EnshroudedVR.defaults.ini` | 13 | `[Online] Sync=1` | `Sync=0` |
| `source/vrmod/include/evr/vr_settings.hpp` | 139 | `Values{... online=true ...}` (default when the ini has no `Sync` line) | `online=false` |
| `source/vrmod/tests/vr_settings_tests.cpp` | 23 | expects `read("").online` true | expect false |

Open question for Steve: point the update check at his repo (players get his updates) or switch it off completely
(no network at all). While the repo is private the check fails quietly either way (HTTP 404, the mod shows nothing).

## Offline defaults: what talks to the network in 0.9.22

| What | Where | When | How to stop it |
|---|---|---|---|
| In-game update notice: `GET api.github.com/repos/<repo>/releases/latest` (WinHTTP) | `layer/mod_update_check.hpp` | Once per game start, when the main menu plate is made or the start menu panel asks | Env `EVR_UPDATE_NOTICE=0`, or a repo default change (above) |
| Settings exe update check and "Update now" (PowerShell, downloads and installs the release zip) | `package/Update-EnshroudedVR.ps1`, `settings/vr_setting_app.cpp` | Every start of "Enshrouded VR setting.exe"; install on button press | Repo default change (above); manifest `repository` field |
| Co-op body sync: datagrams mod to mod over Steam (`ISteamNetworkingMessages`) | `hooks/online_sync.hpp`, `hooks/steam_link.hpp`, set by `include/evr/auto_start.hpp` line 156 (`EVR_ONLINE_SYNC`) | Every VR start while `[Online] Sync=1` (the default) | `Sync=0` in the ini; defaults change (above) |
| Steam game language, read only, no network | `hooks/spell_panel.hpp`, `hooks/bug_report.hpp` | Panel drawing | Leave as is |

The game itself still uses Steam and its own online code. On RigB the firewall rule from SETUP_GUIDE.md step 4 blocks
it. Not verified yet that the game opens a solo world with that rule in place.
