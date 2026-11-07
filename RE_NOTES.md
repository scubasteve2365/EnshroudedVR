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

- 2026-11-07, build 26430625: RigB install matches momotori's build profile by exe sha256. Verified by hash, not launched.
