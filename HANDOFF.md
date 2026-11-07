# Handoff

Where Enshrouded VR stands right now. Update at the end of every work block.

Last updated: 2026-11-07, cloud prep session (no game PC used).

## State

| Item | Value |
|---|---|
| Repo | github.com/scubasteve2365/EnshroudedVR (private) |
| `upstream` branch | Mirrors momotori01/ENSHROUDED-VR-MOD `main` at `8ce1559` (0.9.22, game build 26430625) |
| `main` branch | Same as `upstream`, no fork changes yet |
| Last good build | None yet. Nothing built or launched from this repo |
| Last good build sha256 | None yet |
| On RigA | Nothing from this repo |

## Docs in this repo

| File | What |
|---|---|
| `ENSHROUDED_BRIEF.md` | Why we forked, how momotori's mod works, gaps, risks, first steps |
| `reference/VR_Modding_Preferences_and_Lessons.md` | Steve's goals and lessons from earlier mods. Master copy lives in the VR Mod Exploration project |
| `reference/VR_TEST_RIG_HANDOFF.md` | RigB background, fake headsets, momotori's test tools |
| `lab/CLAUDE.md` | Copy of `C:\VRLab\CLAUDE.md` on RigB. RigB's copy is the live one. Its RigA allow list part is stale (rules since 2026-11-02) |
| `FORK_NOTES.md` | Every change to momotori's files, the merge recipe, and the network calls to turn off |
| `RE_NOTES.md` | Addresses, builds and findings |

Before the repo ever goes public: the planning docs above hold notes about Steve's PCs and setup. Remove them or scrub them,
and scan the whole history (reference section 13).

## Done

- 2026-11-07 (cloud): repo access confirmed, `upstream` and `main` pushed from momotori 0.9.22, code read for network
  calls (see `FORK_NOTES.md`), these docs written.

## Open questions

1. Answered 2026-11-07: Steve wants the update check off completely (in-game notice and settings exe). Co-op sync off by default.
2. Does the game open a solo world with the RigB firewall rule in place? (not verified)
3. Does each eye get its own DLSS history in 0.9.22? (not verified)
4. Does 0.9.22 work on Quest 3 through Virtual Desktop? momotori says "tested with SteamVR" only (not verified)

## Next work block on RigB (plan)

1. Confirm with Steve the firewall rule for `enshrouded.exe` exists (SETUP_GUIDE.md step 4).
2. Read the old Enshrouded lab folder notes under `C:\VRLab\games`, change nothing there.
3. Clone this repo to `C:\VRLab\games\EnshroudedVR`, add remote `upstream` = momotori01/ENSHROUDED-VR-MOD.
4. Check the RigB `enshrouded.exe` hash against build 26430625 (`5d9ef2f140b8...`).
5. Dev layout: momotori builds with `vrmod` and `references` inside the game folder (`CMakeLists.txt` line 6 takes
   `../references`). Plan: SDKs in `C:\VRLab\games\EnshroudedVR\source\references` (git ignored), build from the repo,
   deploy with `lab.py`. Fall back to a junction in the game folder only if his scripts need it.
6. Build 0.9.22 unchanged, run `ctest`, write `lab.json` (deploy list and `riga` files), deploy, hash check.
7. Launch in controller VR TPS (`[Mode] VR=1`, `Style=PadThird`, `[Online] Sync=0`, env `EVR_UPDATE_NOTICE=0`) on the
   SteamVR null driver. Evidence: mod log, both eye snapshots, stereo by script, frame time.
8. Read the DLSS observer log to answer the per-eye history question.
9. Make the offline changes from `FORK_NOTES.md` (update check off, sync off, no momotori repo anywhere), rebuild, run the tests, prove from the log that there is no update look-up and no sync.
10. Write the RigA watcher entry and hand off 0.9.22 TPS with only the offline changes for Steve's baseline headset test (Pimax and Quest 3). Never hand off a build that still has the update check or sync on.

## What Steve should test next in a headset

Nothing yet. First hand-off will be 0.9.22 in TPS mode with only the offline changes, so he can list what he likes and dislikes.
