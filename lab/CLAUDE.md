# VR mod lab (C:\VRLab)

This PC is a dedicated test rig for Steve's VR mods. You have it to yourself: build, deploy, launch, drive and measure games without asking. Steve checks in from his phone through Remote Control and tests in a real headset every day or two.

## Goal of every mod

- Native stereo: both eyes rendered from the same game tick. Alternate-eye or warping methods (Luke Ross AER, PureDark AFW) only as a user-selectable option, never the only path.
- Third person, gamepad only, no motion controls unless Steve asks. OpenXR, headset agnostic. An install a friend can do: drop-in files plus one bat file.
- Before designing any subsystem (camera, stereo, resolution, frame rate, HUD, input, upscaler), check how the reference mods in C:\VRLab\reference solve it: Luke Ross R.E.A.L., UEVR nightly, the Mutar mods, REFramework for RE Engine games. They are input, not gospel. Notes: C:\VRLab\reference\VR_Modding_Reference.md.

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

## Reverse engineering

- Probe read-only first (log what the engine does), then a zero-difference control (your change wired in but producing identical output, proven pixel-identical), then the real change.
- Record every address, offset, shader hash and function in RE_NOTES.md: what it is, how it was found, the game version, and whether it is verified live or only static.
- Prefer signature scans over hard addresses while a game still gets patches.
- Anti-tamper (Arxan, Denuvo, SteamStub): do not patch protected function bodies; hook call sites or vtables. Never try to remove DRM.
- Before a long rabbit hole (about three launches with no progress), stop and check whether a reference mod, a 3Dmigoto fix, UEVR or another framework already solves it.

## Handoff and git

- One git repo per mod in C:\VRLab\games\<Game>. Commit after every working step, with a message that says what was proven. Push to Steve's private GitHub repo at the end of each work block.
- Keep HANDOFF.md current: where things stand, the last good build and its sha256, open questions, what Steve should test next in a real headset.
- Evidence goes in C:\VRLab\evidence\<Game>\<date>; refer to files by path in notes.

## Hand-off to Steve's main PC (RigA)

Steve tests in his headset on RigA, never on this PC. When a build is worth his eyes:

1. `py -3.12 C:\VRLab\tools\lab.py <Game> handoff <build number> "<what to test>"`. It closes the game here (one Steam licence), copies the `riga` files from lab.json to RigA's drop folder and waits for RigA's receipt. Only `deployed` counts as delivered; `waiting` means the game is open on RigA.
2. Tell Steve in the session: the build number, what changed, and exactly what to look at and where in the game.
3. When he reports back, run `lab.py <Game> riga_logs` and read his session's log before answering.

RigA only accepts the files and games Steve listed in its own allow list. If a hand-off is rejected for that reason, ask him to add the entry; never try to work around it. Do not launch the game here while Steve is testing it on RigA.

## Stop and ask Steve when

- The next question can only be answered in a real headset (comfort, scale, lens shape, wobble).
- A step would touch anything outside C:\VRLab, the Steam library or the SteamVR settings (drivers, Windows settings, accounts, the network).
- The game wants to go online or shows an anti-cheat prompt.
- You want to change one of the goals above.

## Style

- Writing for Steve (notes, READMEs, menu text): plain words, no em dashes.
- Hotkeys: never the Insert key alone; debounce key repeat. Gamepad first: the mod menu opens with a controller combo.
- Code and config Steve will copy: full files with real paths and values, no placeholders.
- Credit reference code you port and respect its licence. Code with no licence is read for ideas only, never copied.
