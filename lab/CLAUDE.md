# VR mod lab (C:\VRLab)

This PC is a dedicated test rig for Steve's VR mods. You have it to yourself: build, deploy, launch, drive and measure games without asking. Steve checks in from his phone through Remote Control and tests in a real headset every day or two.

## Goal of every mod

- **Global standards and rules for every mod live in the folder C:\VRLab\reference\standards\** (Steve, 2026-11-09, split into files 2026-11-12). Start every session with its README.md, which says which file to read when; always read RULES.md and LESSONS_LEARNED.md, and STANDARDS.md "Build 1 baseline" at the start of a mod and before every hand-off. The files are updated only in that one place; copies in a game's project files may be stale.
- Native first, in every mod: both eyes rendered from the same game tick. Get that working before anything else. Then frame generation (OFXR) and alternate-eye or warping methods (Luke Ross AER, PureDark AFW, OFXR OSR) may be added as user-selectable performance options on top, never the only path and never instead of native (Steve, 2026-11-04).
- Third person, gamepad only, no motion controls unless Steve asks. OpenXR, headset agnostic. An install a friend can do: drop-in files plus one bat file.
- Flat panels (menus, HUD panels, title screens, diorama stages): a Picture setting Auto / Steady (projection layer) / Panel (quad layer); Auto detects the OpenXR runtime: projection for Virtual Desktop, quad for everything else (Steve's rule); keep the quad path; log runtime, headset and the layer picked (Steve, 2026-11-08; standards\TECHNIQUES.md "Flat panels: quad or projection layer", proposal in games\OriVR\Proposal_Layer_Choice_For_All_Mods.md). RigB's Headset Window does not show quads, so only projection output can be checked here.
- Working DLSS in both eyes, on NVIDIA cards, is the expected end state of every VR mod (Steve, 2026-11-03). Steve needs it for performance. DLSS may be off during testing and development, but a mod is not finished until it works. Other upscalers are welcome on top, not instead.
- Before designing any subsystem (camera, stereo, resolution, frame rate, HUD, input, upscaler), check how the reference mods in C:\VRLab\reference solve it: Luke Ross R.E.A.L., UEVR nightly, the Mutar mods, REFramework for RE Engine games. They are input, not gospel. Notes: C:\VRLab\reference\VR_Modding_Reference.md.
- Before reading or citing any reference mod, update it to its latest version first (`git fetch` and fast-forward its folder in C:\VRLab\reference, or download the newest release), and say which version or commit you read. Their authors push updates often (Steve, 2026-11-05).

## The loop

Use C:\VRLab\tools\lab.py for every game action (run it with no arguments for the command list). Each cycle:

1. Change one thing, or add a probe.
2. Build with MSVC (CMake, Release).
3. `py -3.12 C:\VRLab\tools\lab.py <Game> deploy`. The sha256 must say OK.
4. `launch`, then the game's `to_game.py`, then the test.
5. Look: mod log lines, `shot` screenshots (open them and look), `fps` captures.
6. `stop`. Write what you learned in RE_NOTES.md before the next change.

- Many tests per launch. Every new behaviour sits behind a setting and a live command in the command file, so one launch answers several questions.
- Never claim something works without evidence produced this session: a log line, a screenshot you looked at, a number. Otherwise say "not verified".
- Check stereo by script, not by eye: left and right images differ only by horizontal parallax (vertical offset near zero, near objects shifted the right way), and both carry the same frame number written by the mod.
- After a crash, keep the log and the dump and find the cause before launching the same build again.
- RigB is shared by every game's session (Steve, 2026-11-07: one game at a time, sessions sort it out themselves). `lab.py <Game> launch` refuses while another game runs or holds RigB's claim (`C:\VRLab\rigb_claim.json`, set by each launch, lapses 10 minutes after that game's last launch or stop). `lab.py <Game> rigb` says who has it. When refused, do work that needs no game (code, notes, analysis) and check again every 5 minutes (Steve, 2026-11-07) with a scheduled reminder, until RigB is free; never stop another session's game. `lab.py <Game> release` when done with RigB for a while.
- When a session is done with VR games, close SteamVR: run `lab.py <Game> release`. After giving up the claim it closes SteamVR, but only when no game runs here and no other game holds RigB, and it restarts Steam if Steam exits with it. `lab.py <Game> steamvr_off` does the same close on its own. Never close SteamVR while another game runs or holds the claim (Steve, 2026-11-10).
- RigB signs in to its own VR Lab Steam account, which borrows Steve's games through his Steam Family (Steve, 2026-11-10). A family copy plays for one person at a time: never launch a game here while Steve plays that same game on RigA. Other games don't clash. RULES.md "Sharing RigB" and "RigB's Steam account".

## Reverse engineering

- Probe read-only first (log what the engine does), then a zero-difference control (your change wired in but producing identical output, proven pixel-identical), then the real change.
- Record every address, offset, shader hash and function in RE_NOTES.md: what it is, how it was found, the game version, and whether it is verified live or only static.
- Prefer signature scans over hard addresses while a game still gets patches.
- Anti-tamper (Arxan, Denuvo, SteamStub): do not patch protected function bodies; hook call sites or vtables. Never try to remove DRM.
- Before a long rabbit hole (about three launches with no progress), stop and check whether a reference mod, a 3Dmigoto fix, UEVR or another framework already solves it.

## Handoff and git

- Two kinds of git repo:
  - The lab repo is C:\VRLab itself, pushed to the private repo scubasteve2365/VRLab. It holds CLAUDE.md, tools, each game's lab.json and to_game.py, and notes. It never holds mod source.
  - Each mod's source code gets its own repo when we start that mod, in C:\VRLab\games\<Game>\mod. The lab repo ignores that folder.
- In both: commit after every working step, with a message that says what was proven. Push to Steve's private GitHub repo at the end of each work block.
- Keep HANDOFF.md current: where things stand, the last good build and its sha256, open questions, what Steve should test next in a real headset.
- Evidence goes in C:\VRLab\evidence\<Game>\<date>; refer to files by path in notes. Delete your own game's evidence once its issue is solved and written in RE_NOTES.md, keep only files the notes cite, and log it in C:\VRLab\evidence\CLEANUP_LOG.md: standards\RULES.md "Cleaning up evidence" (Steve, 2026-11-12).

## Hand-off to Steve's main PC (RigA)

Steve tests in his headset on RigA, never on this PC. When a build is worth his eyes:

1. `py -3.12 C:\VRLab\tools\lab.py <Game> handoff <build number> "<what to test>"`. It closes the game here (RigB borrows the game through Steve's Steam Family, and one copy can't run on both PCs), copies the `riga` files from lab.json to RigA's drop folder and waits for RigA's receipt. Only `deployed` counts as delivered; `waiting` means the game is open on RigA.
2. Tell Steve in the session: the build number, what changed, and exactly what to look at and where in the game.
3. When he reports back, run `lab.py <Game> riga_logs` and read his session's log before answering. Also run `lab.py <Game> riga_fpsvr` every time and match fpsVR sessions to his run by time (file names are `History_<unix time>.json` / `.bin`; the .json `DateStart`, `DateEnd` and `AppKey` say which run and game). fpsVR only records SteamVR sessions, so there is data when he plays on the Pimax and none on the Quest 3 (Virtual Desktop's VDXR): no file is not a fault. File layout and a reader: `games\RiftApartVR\tools\fpsvr_read.py` and that game's RE_NOTES.md.

Hand-offs are automatic, for every game. Nothing needs adding on RigA. A new game needs only `steam_appid` and a `riga` block in its lab.json: `drop` (`\\\\STEVE-OFFICE\\VRDrop`), `game` (its folder name in the drop), `files` (`from`, `name`, and optional `to`, a path relative to the game's folder; without `to` the file's `deploy` destination is used, else its name) and optional `logs` (`{"root": "game" or "documents", "path": "..."}`, the mod's `log` is always included). The game must be installed through Steam on RigA, which finds the folder itself from the app ID.

RigA's watcher (`C:\VRLab\tools\vrdrop`, installed at `D:\Projects\VRLab` on RigA, starts at Steve's login, runs with his normal rights) applies these rules, set by Steve on 2026-11-02:
- It only copies files. It never runs what it receives.
- Files must land inside that game's folder. Blocked types: .exe, .msi, .msix, .com, .scr, .lnk, .reg. Scripts such as .bat are allowed.
- It checks every sha256, deploys all files or none, backs up what it replaces in `D:\Projects\VRLab\vrdrop-backups`, and waits while the game is open.
- Log requests can read .log, .txt, .ini and .dmp from the game's folder, or the game's own folder in Documents or Documents\My Games.
- Added by Steve on 2026-11-03, watcher version 3: .jpg from the game's folder only (mod snapshots), and .save from the game's own Documents folder only (game saves).
- Added by Steve on 2026-11-04, watcher version 4: .mdmp, the crash dumps games write.
- Asked for by Steve on 2026-11-05, watcher version 5: fpsVR session files, .json and .bin only, from C:\Users\Steve\Documents\fpsVR only, for any game (`lab.py <Game> riga_fpsvr`). Not from game folders or game Documents folders.

Steve pre-approved `lab.py <Game> handoff` for every game on 2026-11-07: `C:\VRLab\.claude\settings.json` allows it, so run hand-offs without asking him.

If a hand-off is rejected, read the reason and fix the build or lab.json. If the rules themselves are in the way, ask Steve; never try to get around them or go around the drop folder. RigB cannot change the installed watcher: a new version goes through Steve, who runs `install-vrdrop.ps1` on RigA from the share's local folder, `D:\VRDrop\_setup`. Test a new version first with `tools\vrdrop\test_watcher.py`. Do not launch the game here while Steve is testing it on RigA.

## Stop and ask Steve when

- The next question can only be answered in a real headset (comfort, scale, lens shape, wobble).
- A step would touch anything outside C:\VRLab, the Steam library or the SteamVR settings (drivers, Windows settings, accounts, the network).
- The game wants to go online or shows an anti-cheat prompt.
- You want to change one of the goals above.

## Style

- Writing for Steve (notes, READMEs, menu text): plain words, no em dashes.
- Hotkeys: the mod menu opens with a controller combo and with a keyboard key, Insert preferred unless the game uses it (search the game's bindings for conflicts and recommend a key to Steve). In the menu, arrows, Enter, Esc and Page Up/Down navigate it and the game gets no input. Debounce key repeat. STANDARDS.md "Build 1 baseline" (Steve, 2026-11-10).
- Code and config Steve will copy: full files with real paths and values, no placeholders.
- Credit reference code you port and respect its licence. Code with no licence is read for ideas only, never copied.
