# VR Modding Preferences and Lessons Learned

Version 1.1, written 2026-11-06 (open questions answered by Steve the same day). One reference for any agent or project starting a new VR mod for Steve (GitHub: scubasteve2365).

Built from the preferences and lessons write-ups of five mods: **Dark Souls III VR**, **Pragmata VR**, **Ori VR**, **Rift Apart VR** and **Temple of Osiris VR**. Where the files disagree, section 4 says which decision is the latest (with its date) or flags it as open for Steve. Where this file and a game's own handoff disagree about that game, the game's handoff wins for that game.

How to use it: read section 0 and section 4 before anything else. Read the rest when you reach that subsystem.

---

## 0. The short version (read this first)

1. **Native stereo first.** Both eyes from the same game tick, figured out first in development and always available to players. A hard goal for every mod unless Steve allows otherwise. Frame generation, alternate eye, AFW or any warping only as user options on top; which mode is the default is a per-game choice. (Steve, 2026-11-04, clarified 2026-11-06.)
2. **DLSS in both eyes** before a 64-bit mod is called finished, one instance per eye. (2026-11-03.) 32-bit games are exempt (DLSS needs 64-bit).
3. **Third person, gamepad only, seated.** No motion controls unless Steve asks. OpenXR, headset agnostic. Run at the headset's refresh rate.
4. **An in-headset mod menu is the only tuning interface.** No F-key tuning, never the Insert key alone. Menu standard in section 5.
5. **HUD fixed in the room**, not glued to the head, with head-locked as an option. A separate panel per HUD element by default. Section 6.
6. **Evidence or "not verified".** Never claim something works without a log line, a number or a screenshot you actually looked at this session.
7. **Probe read-only, then a zero-difference control, then the change.** Check stereo by script, not by eye.
8. **About three launches with no progress: stop** and check your own capture, the reference mods and existing frameworks.
9. **Know your caps before trusting a number**: SteamVR throttling, game VSync, desktop refresh, an unfocused XR session (state 4 instead of 5).
10. **Match Steve's setup exactly** on RigB (eye size, game settings, his save) before comparing performance. Recipe in section 11.
11. **Read Steve's mod log and his fpsVR session before answering any report.**
12. **Hash every deployed file.** Tool-reported success has been wrong.
13. **Writing for Steve:** plain words, no em dashes, outcome first, short, tables for numbers. He reads on his phone.
14. **Publish only as scubasteve2365**, MIT, never his real name or email. No release zip until he says a build is tested and will be shared.
15. **Anything outside the lab folder** (drivers, Windows settings, accounts, network, registry, visibility of a repo) is Steve's call and usually Steve's hands.

---

## 1. Track record

| Mod | Engine / API | How stereo was solved | Status |
|---|---|---|---|
| Dark Souls III VR | FromSoftware, DX11 | geo-11 plus Helifax's DS3 fix; our `dinput8.dll` proxy adds OpenXR, head tracking, HUD panel, menu | Public. 1.0.0, 1.0.1, 2.0.0 (DLAA/DLSS, tabbed menu, Decoupled pitch, VDXR fix), 2.0.1. github.com/scubasteve2365/DS3-VR |
| Pragmata VR | Capcom RE Engine, DX12 | Fork of PureDark's REFramework (PRAGMATA AFW beta.1), Two Frame Sequential as native baseline, AFW as option | Public 1.0 (2026-11-02, 70 builds). Source fork github.com/scubasteve2365/REFramework branch `pragmatavr`, release repo Pragmata-VR |
| Ori VR | Unity 5.3, 32-bit, Mono, DX11 | From scratch on RigB: BepInEx plugin plus own native DLL, per-eye quad layers forming a diorama "stage" | Public 1.1 (2026-11-05). github.com/scubasteve2365/OriVR. No DLSS (32-bit, Steve's exception) |
| Rift Apart VR | Insomniac engine (Nixxes port), D3D12 | From scratch on RigB: two extra eye views through the engine's own view manager and scene submit each tick; DLSS per eye through Streamline | Public 1.0 (2026-11-06). github.com/scubasteve2365/RiftApartVR |
| Temple of Osiris VR | Crystal Dynamics (Nixxes port), 32-bit DX11 | From scratch on RigB: re-enabled the engine's leftover NVIDIA 3D Vision path, which replays the draw list per eye; camera moved per eye | Not released. Build 29 on RigA, not yet seen in a headset. Steve held it back because of how the game itself works, not because of the mod's results |

Also explored: **Enshrouded VR** (fork of momotori01's native first-person mod into a seated third-person gamepad mode; session 1 found the camera path, waiting on a baseline play test). Candidates Steve has named before: Spider-Man 2, No Rest for the Wicked, Hades 1 and 2, Cuphead.

The big shift: DS3 and Pragmata relied on stereo solved by someone else. Ori, Temple of Osiris and Rift Apart found native stereo from scratch on RigB, a dedicated lab PC with a shell. That is now the default way to work on a new title.

---

## 2. Goals of every mod (non-negotiable unless Steve changes them)

- **Native stereo**: both eyes from the same game tick. Alternate-eye (Luke Ross AER style) causes depth swimming on camera turns and Steve dislikes it. PureDark AFW judders far less and is an acceptable option. Low-rate runtime reprojection (36 at 72 Hz) is terrible: aim for native refresh.
- **What "native first" means** (Steve, 2026-11-06): the mod must be capable of native stereo, and native is solved first during development. Some other modders' mods (Luke Ross) give no native option at all, and Steve does not want that. It does not dictate the default mode: Pragmata defaults to AFW for a better first impression on Quest 3, and that is fine.
- **Performance options are extras on top of native**: frame generation and alternate eye stay unloaded unless chosen, can never be on together, and are greyed out with a reason when blocked (Rift Apart, 2026-11-06, where new users start with both off). A restart to turn one on is fine if loading it idle costs anything (idle OFXR cost about 0.6 ms GPU per frame).
- **DLSS in both eyes** (64-bit games), the game's own DLSS menu as the control where it has one.
- **Third person, gamepad, seated.** First person only when it fits the game and Steve asks (DS3 tried it and removed it; Pragmata and Rift Apart said no).
- **Camera style per game**: a diorama stage in front of the player for 2D or fixed-camera games (Ori, Temple of Osiris); a solid world that stays level around the player, Astro Bot style, for free-camera games (Rift Apart). A smaller world scale (more 3D pop) is often preferred in third person.
- **OpenXR, headset agnostic.** Works on Quest 3 (Virtual Desktop VDXR) and SteamVR headsets out of the box. A fix for one headset must never break another.
- **The world fills the view**: no SteamVR home or grid showing around a stage (black surround or fill).
- **Splash screens and full-screen menus on a flat screen** straight ahead at eye height, upright. Gameplay and cutscenes in 3D (cutscenes in full 3D by choice in Rift Apart).
- **Install a friend can do**: one zip, files laid out like the game folder, one bat installer.
- **Offline, single player only.** Firewall rule on RigB for the game, telemetry blocked in the mod too. If a game wants to go online or shows anti-cheat, stop and ask. Never try to remove DRM; with anti-tamper, hook call sites or vtables, never protected function bodies.
- **Ray tracing off**, no work to support it in VR (Rift Apart).

---

## 3. Working with Steve

### Who he is
- Controls and automation engineer. Strong technically, new to git and GitHub: give plain step-by-step git instructions.
- Main PC (RigA): RTX 5090, Core Ultra 9 285K, 32 GB RAM, Pimax Dream Air on SteamVR (main headset, 72 Hz, per-eye 3432x2984), Meta Quest 3 through Virtual Desktop, Xbox Elite Series 2 pad. Starts SteamVR first from a Stream Deck button, watches performance with fpsVR.
- Lab PC (RigB): RTX 4090, i9-13900K, 32 GB DDR5, Claude Code with a shell in `C:\VRLab`. He checks in from his phone through Remote Control.

### Talking to him
- **Outcome first.** Answer the question he asked first, then the rest. He often sends short follow-ups mid-task; answer them in the same turn.
- **Plain words, no em dashes, short.** Tables for numbers and status. This applies to everything: replies, notes, READMEs, menu text.
- **Say "not verified"** when there is no evidence from this session. Do not dress a theory up as a finding. Correct earlier wrong statements openly, and mark withdrawn conclusions in the notes.
- **When a message ends, the work has stopped.** Never say "I'll carry on" and then stop. He noticed.
- **Windows folders**: a `file:///` link plus the bare path alone in a code block, and say which PC it is on. (Replaces the older `computer:///` link style from the DS3 Cowork days.)
- **When he must do something**: numbered at the end, with the exact command, where to run it, and what he should see. Each command in its own code block, PowerShell syntax.
- **Code and config he will copy**: full files with real paths and values, never placeholders or partial diffs.
- **Warn before anything that may trigger Windows Defender** (new DLLs in a game folder, proxies, unsigned drivers).
- **Estimates with the method behind them** (how many launches, which steps need headset time).
- He wants honest pushback and alternatives, but decisions about his machines and security are his.
- Do not bring up dollar costs or other operational details unprompted.

### How he works
- Tests in a real headset on RigA every day or two, sometimes several runs an evening. Hand-offs go only through `lab.py handoff`. When a build is worth his eyes, say exactly what to look at and where in the game.
- Describes what he felt (smoothness, flicker, HUD, lag) and expects you to back it with his log and fpsVR data before answering.
- Likes live toggles where safe, but never at a performance or stability cost.
- Chases performance past "good enough": headroom means higher resolution for him and lower-end GPUs for others.
- Can't touch the desktop with the headset on: testing relies on the in-headset menu, snapshot tools and logs read afterwards.
- Brings in other agents and references: Fable for a second opinion on hard problems, his own earlier mods as templates. **Update a reference mod to its latest version before reading it** (2026-11-05).
- Check how reference mods solve a subsystem before designing it (Luke Ross R.E.A.L., UEVR nightly, the Mutar mods, REFramework, PureDark's forks, game-specific mods, the star list at github.com/stars/scubasteve2365/lists/vr-mods). Input, not gospel. Use it to save time, not as a ritual: he pushed back when it became a reflex that led to costly trial and error.
- Starting tests from an existing save is preferred, to skip intros. Old lab saves are not precious; back up his saves before using them.
- When builds cost his time (15-minute CI builds, his PC), talk through the plan before the build and wait for "go". On RigB, iterate freely and report results.

### Approvals
- Anything outside `C:\VRLab`, the Steam library or SteamVR settings needs his OK: installs, drivers, Windows settings, firewall, accounts, the network. He usually does admin steps himself (Developer Mode, virtual display driver, firewall rules, GitHub repo visibility).
- Temporary HKCU registry entries for tests need his OK and must be removed afterwards (including parent keys that did not exist before).
- Smart App Control is off on both rigs by his choice. Never work around it; warn players about it.
- Ask before overwriting his tuned ini values.
- Releases only when he says ship, after he has tested the build and reviewed the README himself.
- Changes on RigB (lab tools, SteamVR lab settings) reach every game's session. Tell him so he can tell the others. Never change another game's folder.

---

## 4. Conflicts between the source files, resolved

| Topic | What the files say | Resolution | Status |
|---|---|---|---|
| **Menu open: click or hold both sticks** | Ori (after build 5) and Temple (2026-11-02): click both sticks once, no chords. DS3: click both. Pragmata (v0.9.x) and Rift Apart (2026-11-06): hold both sticks about 0.5 to 0.6 s | **Hold both sticks 0.5 s is the default for every new mod** (Steve, 2026-11-06), so it never clashes with a game's own double stick click (learned in Pragmata, where it is Overdrive). A quick press always reaches the game. Never a chord with a third button. Shipped click-to-open menus (DS3, Ori) can stay | Settled 2026-11-06 |
| **Tab buttons** | Pragmata: LT/RT only, LB/RB dropped because RB is the big-step modifier. DS3 2.0: LT/RT plus LB/RB plus Page Up/Down. Rift Apart: LB/RB and LT/RT | **LT/RT always; LB/RB as well unless the menu uses a bumper as a modifier** (latest, Rift Apart 2026-11-06) | Settled |
| **Insert key** | Lab rules, Pragmata, Temple: never Insert alone. DS3 VR's menu opens with Insert on the keyboard | **DS3 keeps Insert** (Steve, 2026-11-06: not a big deal, some players use keyboards and no gamepad). A keyboard path to the menu is worth having. New mods: avoid Insert alone for hotkeys, debounce key repeat | Settled 2026-11-06 |
| **HUD layout** | Pragmata (2026-10-25): HUD fixed in the room, element by element, whole-screen panel rejected. Rift Apart 1.0: the whole UI composite on one room-fixed quad. Ori and Temple: HUD inside the diorama stage | **Room-fixed, and a separate panel per HUD element by default** (Steve, 2026-11-06). When a game has very few HUD elements or tuning variables, separate panels may not make sense: ask Steve in that case. Diorama games keep the HUD on the stage | Settled 2026-11-06 |
| **Default render mode** | Pragmata (2026-10-30): AFW default for a better first impression on Quest 3. Rift Apart (2026-11-06): options off for new users | **Per game.** "Native first" means native is solved first and always available, not that it must be the default (Steve, 2026-11-06). Pragmata keeps AFW as its default | Settled 2026-11-06 |
| **Invert toggles** | Rig handoff (2026-10-28): invert box per value. DS3: invert option where direction is ambiguous. Pragmata (2026-10-26): fix inverted directions in code, no INV toggles | **No invert toggles**; fix the direction in code (latest, Pragmata 2026-10-26, applied in all later mods) | Settled |
| **Resolution control** | DS3/Pragmata: set only in SteamVR per-app, mod scale 1.0. Ori/Temple: size from OpenXR's recommended size, plus a menu Resolution row (default 100%, next launch) | **The runtime's recommended size is the source of truth; any mod Resolution row defaults to 100%.** Ori and Temple shipped one; the lab also uses it to match a tester's eye size | Settled |
| **Menu placement** | DS3: ImGui composited into each eye. Ori: on the HUD layer at stage distance. Pragmata: own OpenXR quad, room-fixed where opened. Temple: in front of the stage, moved closer to clear it. Rift Apart: room-fixed in front of the head | **Own OpenXR quad layer, room-fixed where it opens.** Never a flat sprite pasted into each eye (bends with head turns). In diorama games it must clear the stage by real depth | Settled |
| **When settings save** | Temple build 29: on close. Everyone else: at once | **Every change saves at once** | Settled |
| **Game input after closing the menu** | Pragmata: idle pad for 400 ms after closing. Ori and Rift Apart: nothing until every button is released | **Nothing until every button is released** (stronger, latest) | Settled |
| **Timing on RigB** | Ori and Temple: null-driver timing means nothing | **Superseded by Rift Apart (2026-11-05/06)**: with a virtual display, matched eye size, matched game settings, Steve's save and session state 5, RigB reproduced his numbers closely. Without those, it still means nothing | Settled |
| **RigA accepts what** | Lab CLAUDE.md: RigA only accepts files and games in its allow list | **Superseded (2026-11-02)**: rules, not an allow list (section 12). The lab CLAUDE.md is stale on this point | Settled; update CLAUDE.md |
| **Install style** | DS3: extract plus bat. Pragmata: unzip, bat only if needed. Ori and Rift Apart: one bat installer that finds the game through Steam, verifies files, offers uninstall | **One bat installer** (latest; Steve kept it on 2026-11-06 even after being told cautious users may find it suspicious) | Settled |
| **Version numbers** | Pragmata: 0.9.x pre-releases then 1.0. Ori: straight to 1.0 (Steve: "1.0, not 0.8"). Rift Apart: scheme below | **First public release 1.0; test builds after it 1.01, 1.02; public update 1.1; a heavy feature 2.0.** Steve decides when a fix keeps the number (latest, Rift Apart) | Settled |
| **DLSS for Temple of Osiris** | Temple: DLSS in both eyes added as a goal. Ori: 32-bit games can't use DLSS (Steve's exception) | Same 32-bit block applies to Temple | **Open for Steve** if Temple resumes |

---

## 5. Mod menu standard

### Controls
- **Open**: hold both thumbsticks 0.5 s (default for every new mod, Steve 2026-11-06), so a game's own double stick click is never taken. Give keyboard players a way in too (F1 in Pragmata, Insert in DS3); avoid Insert alone for new hotkeys. Debounce key repeat.
- **Close**: B, or both sticks again.
- **Navigate**: D-pad up/down (or left stick). **Change**: left/right or A. Key repeat after a short hold.
- **Tabs**: LT/RT, plus LB/RB unless a bumper is a modifier.
- Optional edit mode (Pragmata): A enters edit mode on a value, left/right change it, RB held for 10x steps, A or B ends editing. Use it when values need big ranges.
- **The game sees no pad input while the menu is open**, and none until every button is released after closing, so the closing press never leaks (hook `XInputGetState` and feed an idle pad). Ori also pauses the game while open.
- Footer: a one-line hint for the selected row plus which buttons do what.

### Layout and look
- **Its own OpenXR quad layer in stage space**, fixed in the room where it opens, slightly below eye level, about 2.5 m (Pragmata) or closer. Recenter re-places it. Opening it while facing well away recenters it (and the HUD). Fall back to pasting into the eyes only if the runtime rejects the layer.
- **Must draw on top of the game world**, never cut by it. SteamVR on a real headset sorts layers by real depth, the null driver does not, so verify in Steve's headset.
- **Tabs instead of a growing panel**, fixed panel size. Scroll instead of clipping, title and footer fixed. Collapsible sections where there are many rows (HUD elements start collapsed on a fresh install).
- **Typical tabs**: General (recenter, world scale, decoupled pitch, HUD mode and distance), Performance or Graphics (upscaler, frame generation, stereo mode, sharpening, resolution readout), HUD (per element: lock, size, position, eye gap, reset), Options, Mod Menu (placement, text size, click volume), Developer (snapshots, test switches that must remain), Experimental (work in progress, each with a NEW/ORIGINAL toggle defaulting to ORIGINAL).
- **Styled like the game's own menus**, then locked. Use an embeddable font with a licence that allows it (SIL OFL fonts such as EB Garamond, Barlow Semi Condensed; Bahnschrift is built into Windows). Never bundle the game's own font files. Restyling must not change layout, text, controls or behaviour.
- Version number shown (title or corner).

### Behaviour
- **A short plain-words explanation of the selected row** at the bottom (what it does, what the current choice does).
- **Click sounds** generated as WAV tones (not `Beep()`) for move, change, tab, open, close, and a low "refused" tone at limits or blocked rows. Volume setting Off, Low, Medium, High.
- **Blocked options are greyed out**, refuse changes, and the explanation says why and what to change first.
- **Every change saves at once** to the mod's ini, applied live where possible; "next launch" stated in the value or explanation when not.
- **Recenter follows the runtime's recenter** (SteamVR, Virtual Desktop) through OpenXR's reference-space-change event, as well as the menu's own button.
- Rows: Recenter, Reset to defaults, Close. Per-element Lock where accidental bumps would hurt.
- Plain labels: HUD **Fixed**, **Follows head**, **Hidden**. Not jargon.
- Diagnostic readouts players can report (resolution: game now, runtime asks for, next launch; upscaler status).
- Value steps: a sensible base step with a 10x big step.
- **Snapshot tools**: both eyes at once, and a series (close menu, 3 s delay, 5 snapshots 1 s apart) so testing needs no desktop.
- **Remove rows that do nothing**, test rows once a test is over, and unfinished options. Hide developer options by default; defaults must work for most people.
- **The menu must never start expensive work while the game runs** (DS3's menu spawned a second OpenXR app on every open and cost about 10 fps until exit).
- Pictures of every tab in the README.

### Freeze rule (Pragmata, applies to every mod)
Once Steve signs a menu off, how it works and how it looks are frozen. New rows for new features use existing row kinds only. A new kind of control (slider, text entry, sub-page) needs his OK first. Keep a written spec plus a "how to add an entry" recipe so sessions don't drift.

### Menu gotchas met
- Ori's text system read `<` and `>` as tags and blanked the line.
- A game's pad system may not exist during boot: wait for it.
- REFramework's own menu is invisible in the headset under OpenXR: draw your own.

---

## 6. HUD

- **Fixed in the room** by default, **Follows head** as an option, **Hidden** as a third. Getting a playable glued HUD first is a valid step.
- **A separate panel per HUD element** by default (Steve, 2026-11-06). If a game has very few HUD elements or tuning variables, ask Steve whether separate panels are worth it (Rift Apart 1.0 shipped one room-fixed panel).
- **Get the HUD out of the eye images and onto its own compositor layer.** AFW, frame generation and any warping move everything drawn into the eyes; only separate OpenXR layers stay solid. HUD, subtitles, reticle and menus belong on their own layers.
- **Look for the game's own flat or hidden HUD path** before re-projecting a 3D HUD (Pragmata's hidden monitor HUD was the breakthrough; Rift Apart uses the game's own UI composite).
- **Keep the game's own view running every frame** if the HUD comes from it. Rift Apart: thinning it to 1 frame in N made the engine drop whole frames; running every frame with a reduced pass mask (0x401: tone map plus HUD pieces only) cost almost nothing.
- **The winning element-by-element pipeline (Pragmata)**: let the game draw its flat HUD at full size into its UI buffer, move each element to a capture spot outside the lens view, copy it out at the buffer hand-off, erase it from the eyes, show it on its own room-fixed OpenXR quad.
- **Pick captured frames by content, not by order.** About half of the UI buffer hand-offs were blank and which pass held the HUD varied. Probe pixel alpha, keep the newest full capture.
- Only cut out an element's box while that element is drawing, or pause menus get holes.
- **World-anchored markers** (enemy bars, prompts, hacking circle, lock-on) stay in the eyes and use each eye's real projection. On off-centre headsets (Quest 3) the flat monitor projection squeezes and misplaces them.
- Game HUDs can be split across systems (a 3D panel plus a screen-space companion). Find all halves before tuning.
- Scale elements around a fixed pivot per element, never one recomputed from visible pieces (it bounces).
- A flat image pasted into each eye cannot show perspective and bends with head turns. A rotation-only "fixed" HUD still tilts and orbits; a true fixed HUD needs a real plane in tracking space with the full head pose.
- **Fix doubled HUDs** (HUD drawn into the eyes and on the layer).
- **The game window sets the HUD's resolution** (Rift Apart). Force a window size that fits the player's monitor.
- Keep tuning knobs in the release so players can adjust. Extra VRAM for a fixed HUD is acceptable; low-VRAM users can pick head-locked.
- Force any framework options the HUD capture depends on (Pragmata's fresh-install bug: REFramework's ultrawide and constrain-UI options were off in a fresh config).

---

## 7. Stereo and rendering lessons

### Finding stereo from scratch
- **Hook what the engine already does** (its view manager, scene submit, tone map, model queue, frame kick) rather than replacing it. Rift Apart submitted two extra views through the engine's own scene submit each tick.
- **Look for leftover stereo code.** Temple of Osiris still had NVIDIA 3D Vision code that replays the draw list per eye; switching it on gave native stereo cheaply.
- **Check whether a code path for what you want already exists** (Enshrouded's cutscene camera anchor was already a seated third-person camera).
- **Short feasibility check first** for a new game: camera control, a second view in the same frame, separate HUD capture, what reference mods show. A dead end should cost an evening, not two weeks.
- **Building on an existing stereo solution is fastest** when one exists (geo-11, REFramework, momotori). Test every base candidate on the current game build first (Pragmata: mainline black world, fix pack crashed, PureDark's fork worked). Plan on owning a fork; community mods stop being maintained.

### Correctness
- **Zero-difference control**: wire your change in with matrices set to the game's own values and require 0 differing pixels (Ori: 0 of 2,073,600).
- **Eye check**: hold both eyes at one position for a few frames and require identical images. Catches second-eye bugs anywhere. One frame is not enough (buffers left from the previous frame give false differences).
- **Stereo by script** on real submitted images: vertical offset near zero, parallax sign right, the same mod-stamped frame number in both eyes.
- **Check your own capture before chasing the engine.** Temple of Osiris lost 25+ launches to "eye differences" that were the mod reading the back buffer, which only gets the picture at the end of the frame. The game drew each eye into an internal R11G11B10 target; capturing that fixed it.
- **Rendering one tick twice breaks state that assumes one render per frame** (Ori): sway that advances per render (advance once per frame), effects reading the previous render's buffer (per-eye buffers), queues cleared by the first render (copy for the second eye), velocity from last render's position (same start for both eyes), cross fades alternating per frame (per-eye buffers).
- **Move the camera per eye, not just the projection.** Shifting the projection broke Temple's light culling (dark patches, cut light rings). Off-centre per-eye tricks can break shaders that assume positive convergence (DS3).
- **Watch for checks that assume the old view.** Temple's "is this the main camera" test assumed a narrow lens, so stereo silently switched off past about 67 degrees.
- **Find where the game builds its field of view** and widen it there for the main camera only; culling and lighting stay consistent. Never state a limit (like "it only renders what the camera sees") without testing it.
- Off-axis projection through a fixed rectangle at the gameplay plane keeps culling and streaming valid (diorama games).
- In a diorama, world scale and depth are the same control; "pop-out" (moving the zero-parallax plane) is a separate, useful one. Know where far layers need the eyes to point outward.
- Do not disable the game camera to replace its render (code using `Camera.main` breaks). Keep it enabled with culling mask 0.
- Reverse-Z projections are common in modern engines (Rift Apart).
- **Use both eyes' poses for "where the head faces"**; canted displays exist.
- Read stereo values from their source at runtime (DS3: geo-11's StereoParams at slot t125); values measured from screenshots were about 11% off.
- Canted or off-centre FOVs cost extra pixels to cover; that is not a bug.
- Screen-space effects (AO, SSR, contact shadows, SSS, bloom, volumetrics) can shade each eye differently. Recommend turning them off.

### Upscalers and sharpness
- **One upscaler instance per eye** so each has its own history. Camera motion vectors must undo any per-eye shift. Jitter can be injected through the game's camera constants. Rift Apart used Streamline viewports.
- DLSS picks texture detail for the pre-upscale resolution: recommend DLSS Quality and top texture quality for sharpness (but see Texture Quality Ultra in section 9). Wide FOV may push LOD down.
- On a CPU-bound game DLSS mainly helps weaker GPUs. Measure GPU load before promising a gain.
- A contrast adaptive sharpen pass (after AMD CAS, MIT) helped more than resolution (Ori, Temple). Keep its strength below the point where its divisor reaches zero.
- Measure where the game's art stops adding detail before chasing more pixels.

### Windows, aspect and game settings
- **Control the game window size explicitly**, never let it follow the desktop. Per game: DS3 freezes it (resizing under geo-11 crashes); Rift Apart forces 2560x1440, 1920x1080 or 1280x720 to fit the monitor; Temple uses a 16:9 window at the OpenXR size (widths in multiples of 16, or the game's hidden aspect fit adds bars); Pragmata uses Windowed smaller than the desktop.
- **Ultrawide monitors can stretch the internal picture** (Temple: 16:9 drawn into a 32:9 target, squeezed only in the last pass). Use a fixed 16:9 stage. Fake an ultrawide in the lab to test (`FakeMonitor=5120x1440`).
- **The game's VSync and refresh settings pace the game even when nobody sees the flat window.** Tell the game VSync is off in VR (Rift Apart: this capped RigB at 60 for days).
- **Never trust saved settings to exist.** On a first run the game reads nothing. Hook the game's own settings check, not its registry reads, and drop its writes of those values so uninstall leaves nothing.
- Game speed must not change with frame rate. Ori ran one game tick per headset frame (fixed step = OpenXR's period) and measured run speed and jump height at 60, 72, 90 and 120.

---

## 8. OpenXR, runtimes and headsets

- **Test at least SteamVR (Pimax) and Virtual Desktop VDXR (Quest 3).** Runtime-specific bugs only show on that runtime. Quest players use Virtual Desktop; other headsets SteamVR OpenXR. Not chasing SteamVR over Quest Link.
- **Quest 3 defaults out of the box** (most common headset); settings saved per headset so tuning one never overwrites another. Key profiles by runtime plus FOV and match the nearest (reported FOV varies by about a degree).
- **Log every headset's FOV, eye size and projection** at startup to a persistent file.
- **Handle OpenXR's reference-space-change event**; it is how a runtime recenter reaches the mod. Ignoring it put menus off centre after a SteamVR recenter.
- **Third-party OpenXR API layers load into every OpenXR app.** Rule them out early (Virtual Desktop layer, OFXR Bridge). A layer with only a 64-bit DLL makes a 32-bit game fail with -32 (`XR_ERROR_FILE_ACCESS_ERROR`) on every runtime. Ori 1.1's fix: before loading the loader, check each implicit layer's DLL and set its `disable_environment` variable in the game process only; log every layer seen. Other codes from the 32-bit loader: -51 broken or missing runtime, -36 missing layer DLL.
- **32-bit games**: SteamVR 2.17+ has a 32-bit runtime (`HKLM\SOFTWARE\WOW6432Node\Khronos\OpenXR\1\ActiveRuntime`). VDXR also worked. Prove it with a 32-bit probe before committing.
- **geo-11's `d3d11.dll` exports fewer functions than Windows'.** Virtual Desktop's driver imports `D3D11On12CreateDevice` and failed with "server not running". DS3 patches the missing exports in memory, pointing at Windows' own `d3d11.dll`.
- SteamVR reports the size it had when an app connected. A fresh check needs a separate process and only before the game's graphics start. Starting a second OpenXR app mid-game is very expensive.
- Some runtimes report an adapter ID (LUID) of zero; do not treat it as fatal.
- The runtime's frame period can drop briefly (72 to 36) when frames are late.
- **Handing frames to the runtime (`xrEndFrame`) can block the render thread** for many milliseconds with frame generation; doing it on the XR thread frees the game (Rift Apart, kept as a Developer option).
- Unity specifics: Mono would not `DllImport` from the plugin folder (use `LoadLibrary`/`GetProcAddress`); pass fresh native texture pointers every frame (a stale one crashed the driver); Unity's D3D11 device was single-threaded; swap pipeline state around native passes; gamma-space images can be copied raw into an sRGB swapchain of the same typeless family; on old Unity try BepInEx `[Preloader.Entrypoint] Type = Camera` if the default gives a black screen.
- **Focus**: games can pause or mute on focus loss and SteamVR takes focus. Patch the focus handler while VR is on. Temple also needed: ignore Steam's "overlay open" event with VR on (a cold SteamVR start sends "open" and never "closed", killing input).
- Old games miscount modern CPUs (Temple counted 580 CPUs on a 32-thread i9 and crashed). Tell it a sane number (8).

---

## 9. Performance and measurement

### First checks, before any comparison
1. **SteamVR per-app Throttling Behavior.** On Auto it dropped Rift Apart to half rate (36 at 72 Hz) and held it, making every comparison meaningless. Set it to Limit at the headset's refresh rate. A README tip and the first thing to check on any report.
2. **The game's own VSync and refresh setting** (see section 7).
3. **XR session state 5 (focused)**, not 4 (section 11).
4. **Render resolution.** A "slow" DS3 v2 was rendering 2.8x the pixels after the runtime asked for more.

### What mattered in Rift Apart (in order of size)
1. SteamVR throttling (above).
2. Keeping the game's own flat view running every frame with a reduced pass mask.
3. **Texture Quality Ultra**: made the game create D3D12 heaps on its game thread every frame while streaming (5 to 8 per frame, about 1.2 GB/s, 1.5 to 2.6 ms CPU per frame). High or Medium went from about 60 fps to a steady 72 on the 5090. Not a VRAM problem. Found by counting `CreateHeap` calls (Fable's idea), then comparing Steve's game settings line by line with RigB's.

### What did not matter, though it looked like it should
- 20 percent fewer pixels per eye: nothing, while the CPU side was the limit.
- Removing the render thread's spin on GPU queries, the per-view occlusion wait, deferred queries: each just moved the wait. Main and render threads hand each frame back and forth; shortening one side only helps if it was the critical path.
- Frame overlap (an XR pacing change): no measurable difference.
- Sharing shadow work between eyes: 2 to 3 percent.

### Measurement rules
- **Know whether the measurement is capped** (VSync, throttling, a 60 Hz desktop, an unfocused session). Several conclusions were wrong because a cap hid the result.
- **Use the game's own tick time and GPU busy time per tick**, not "images per second", when the display rate quantises results.
- **fpsVR's GPU frame time includes GPU waiting.** It is not pure GPU work. PresentMon's GPUBusy and a PIX replay are.
- **Stack-sample the game's threads** (suspend, unwind, aggregate by caller). Count the mod's own module too (a case-sensitive name filter once hid the mod's own wait).
- **Repeat each setting at least twice in the same run.** Noise was about plus or minus 0.7 ms per tick.
- **A cheap per-frame counter** (heaps, queries, submits) often tells more than a timer.
- **Lab tools can quietly lie**: a bench script assumed a time span and reported 56 fps when the game ran 60. Check every figure against the mod's own log.
- **Test each feature with it switched off before stacking the next.** When builds regress, bisect builds rather than reasoning (DS3: ten-build bisect found the menu's helper process and the first-person port). Go back to the last good build and add features back one at a time.
- Reboot between comparison runs when results look odd (one bad DS3 run was PC state).
- Install hooks only when a feature is in use. Diagnostic probes should sample briefly, then poll rarely without blocking.
- Lua callbacks in REFramework cost 5 to 9 ms per frame; porting to C++ was a big win.

---

## 10. Stability, reverse engineering and logging

- **Probe read-only, then a zero-difference control, then the change.**
- **Prefer signature scans over fixed addresses.** Fixed addresses plus a byte check worked for one Steam build of Rift Apart but break on a patch or another store's build. Temple of Osiris used signature scans with MinHook.
- Record every address, offset, shader hash and function in `RE_NOTES.md` with how it was found, the game version, and whether verified live or static. Mark withdrawn conclusions instead of deleting them.
- **Never write to game GUI objects from draw callbacks or render threads**, not even hide-and-restore. Do it once per frame on the main thread (Pragmata Build 36 caused two days of random worker-thread crashes). Never create managed objects per frame from render threads.
- Cached GPU handles by address crash when the engine reuses addresses. Validate the resource, make fresh descriptors.
- Bisect crashes by build and with VR off (flat), and against the upstream original DLL.
- After a crash, keep the log and dump and find the cause before launching the same build again.
- Unexplained GPU hangs happen: Rift Apart's scripted-ride DEVICE_HUNG was avoided with a setting ("Cutscenes on a screen: Zoomed shots"), a driver update removed the reboots, and the cause was never found. Document as known.
- **Log what support needs**: a SETTINGS line at start, the game's own settings, and cheap PERF, CPU, MEM and XRSTAT lines every 5 seconds. Heavy probes off by default for players. Keep a launch history (Rift Apart's `vrlab_logs` index) because a single log is replaced each launch.
- Build snapshot and recording tools into every mod from the start, with log markers to find the moment. Video shows symptoms; both-eye snapshots and draw logs show causes.
- Ship a log collection bat or clear log paths so users can attach logs to issues.
- When a reported fix doesn't solve a player's problem, read their log before writing more code.

---

## 11. RigB: the lab PC

### The loop (from `C:\VRLab\CLAUDE.md`)
Change one thing or add a probe, build (MSVC, CMake, Release), `lab.py <Game> deploy` (sha256 must say OK), `launch`, the game's `to_game.py`, test, look at log lines and screenshots you open, `stop`, write what you learned in `RE_NOTES.md`. One git repo per mod in `C:\VRLab\games\<Game>`, commit after every proven step, keep `HANDOFF.md` current, evidence in `C:\VRLab\evidence\<Game>\<date>`.

- **Many tests per launch**: every behaviour behind a setting and a live command in the command file (`probe`, `compare`, `eyecheck`, `xrshot`, `set`, `dump`, `fov`, `menu`, `sameeyes`, `goto`, `rate`, `speed`...).
- **A native "dump" of the exact pixels sent to the headset** made sharpening measurable.
- **`to_game.py` must read state from the mod's log**, not count button presses (Ori remembered the last save slot). Retry when the first press is too early.
- **Teleport through the game's own debug route** where one exists (Ori `goto <scene>`).
- **Fake the hardware you do not have** (`FakeMonitor`, `ForceWidth` larger than the desktop).
- **Look at SteamVR's Headset Window**: it can be screenshotted and proves what reaches the headset.
- **Keep lab config separate from release defaults**: RigB has test commands on and autostart off; public builds the opposite.

### 11a. Making RigB measure like Steve's headset (Rift Apart, the big improvement)

Before Rift Apart, the rule was "null-driver timing means nothing". Rift Apart turned RigB into a usable performance bench. Once eye size, game settings and save all matched, RigB reproduced Steve's numbers closely enough to find the Texture Quality problem in about an hour, after days of chasing the wrong things.

**Why the null driver was misleading**
- The null headset draws into an ordinary window, so it is **bound to the desktop's refresh** (60 Hz).
- **RigB sat at 60 for days** without anyone knowing why. The real cause was the game's own VSync with a 60 Hz RefreshRate, not the null driver. Forcing the game's VSync off (now the mod's default) lifted it.
- **The SteamVR dashboard opens over the game on the first SteamVR start** after a reboot or Steam restart. The XR session is then unfocused (state 4) and the game throttled. Timings in that state look valid but are not.

**Recipe: a fake headset faster than 60 Hz**
1. **Install a virtual display.** Steve installed Virtual Display Driver 25.7.23 (VirtualDrivers/Virtual-Display-Driver on GitHub, MIT, signed) by running its `VDD Control.exe` as administrator and installing the display driver only. It shows up as a second monitor (`\\.\DISPLAY9` on RigB) offering 60 to 244 Hz. This is an admin step: Steve does it.
2. **Set that display's mode from a script** with `ChangeDisplaySettingsEx` (1920x1080 at 144 Hz). No admin needed.
3. **Close SteamVR first** (it rewrites its settings file while running), then edit `C:\Program Files (x86)\Steam\config\steamvr.vrsettings`:
   - `driver_null`: `displayFrequency` 144, `secondsFromVsyncToPhotons` 1/144, `renderWidth`/`renderHeight` = the tester's per-eye size (3432x2984 for Steve's Pimax). `windowX`/`windowY` were ignored by this SteamVR version.
   - Per-app section `steam.app.<appid>`: `throttling` 1 and `prediction` 1 gives 72 Hz on the 144 Hz display (Steve's "Limit 72"). `throttling` 0 gives an uncapped 144 for benchmarks.
4. **Restart Steam if it exited**, wait for "Logged On" in `Steam\logs\connection_log.txt`, launch, then run `vrcmd --hidedashboard` until the mod logs **XR session state 5**.
5. **Confirm** the compositor log (`Steam\logs\vrcompositor.txt`) says `Updated HMD Prop_DisplayFrequency_Float to 144`, and that the game's own VSync is off, or it still paces to the 60 Hz monitor.
6. SteamVR's recommended size is the render size times its own scaling: **set the mod's Resolution percent so the log's `XR eye size` matches the tester's.**

**Match Steve's setup exactly before comparing**
- **His eye size**: null driver `renderWidth`/`renderHeight`, then the mod's Resolution to undo SteamVR's scaling (step 6).
- **His game settings**: forced through the mod's `[Force]` ini section. Get them from the GAMESET line in his log.
- **His save in his test spot**: fetch his `.save` through the watcher (`riga_files documents ...`) and install it as RigB's slot. Back up RigB's own save first.

**Session state 5 is the gate.** Close the dashboard with `vrcmd --hidedashboard` (or `py -3.12 C:\VRLab\tools\steamvr_lab_settings.py on` for no dashboard on app launch and no standby) and check the mod's log for XR session state 5 before trusting any picture or number. Players close the dashboard themselves; that is normal and not something the mod should fight.

**What the null driver still can't tell you**: head tracking and recenter (the fake head never moves), comfort, scale, lens shape, wobble, and layer depth sorting (the null driver drew the menu on top of the stage while Steve's real SteamVR cut it by depth). Those need Steve's headset.

### 11b. PIX on RigB without admin
Unpack the PIX installer's MSI into `C:\VRLab\bin`, have the mod load PIX's capture DLL before the device is created (a lab ini switch), and trigger `CaptureNextFrame` from a lab command. Replay needs Windows Developer Mode (Steve turned it on).

### 11c. Machine traps
- **Closing SteamVR on RigB makes Steam exit** (killing it or closing its window). Restart Steam (with `Start-Process` so it doesn't die with the shell) and wait for "Logged On" before launching. Otherwise the game refuses to start, and old dumps can be mistaken for new ones (delete old dumps or check their time).
- **One Steam licence**: never launch on RigB while Steve plays on RigA. A hand-off waits while his game is open.
- **Keep the HDMI display connection alive**: with the AV receiver off, RigB lost a proper display.
- **Smart App Control** refused unsigned builds (error 4551) and the game then wrongly blamed the graphics card. Off on both rigs; only Steve changes it.
- **Firewall**: check the game's rule before every launch. Changes need admin; Steve does them.
- **`cmake` is not on the shell's path.** Call it by full path (from `build\cmake\CMakeCache.txt`). A build step that silently does nothing deploys the old DLL.
- **Shell quoting breaks things**: heredocs with apostrophes or backslashes, PowerShell `$` inside bash, `cmd /c` quoting, Python backslash strings. Write C++ patches and path-heavy scripts to files. Check notes for control characters after scripted edits.
- **Python edit scripts with exact-match asserts** are a safe way to make many related edits at once.
- `head` on a command's output can cut a deploy short; `tail` can hide early error lines.
- Bat files edited from Git Bash get Unix line endings; force Windows line endings in the packager. A bat reading its own text needs its path from an environment variable, or apostrophes in folder names break it.
- The virtual pad takes about a second to connect; shorter measurement windows record nothing. It sometimes did not move a title menu where keyboard keys did. Blind keypresses in menus can do real things (loading a save, exiting the game).
- A game twice sat on its logo for over a minute (Ori); an 18 s wait before relaunching helped.
- Background apps (RustDesk's idle service) did not matter.
- **The GitHub token on RigB** can push and create releases but not change repo visibility or description (403). Steve does those; new repos need adding to the token. GitHub's raw file URLs lag a few minutes; check through the API.
- **Never pass tokens through the drop share** (one was left readable during setup and deleted 2026-11-01).

---

## 12. RigA: hand-offs, the watcher and fpsVR

**How files move.** RigB never writes to RigA directly. RigA runs a watcher (`tools\vrdrop`, installed by Steve at `D:\Projects\VRLab`, starts at his login) on a shared drop folder (`\\STEVE-OFFICE\VRDrop`). No mapped drive into RigA. RigB puts builds and requests there through `lab.py`, and the watcher acts under Steve's rules (decided 2026-11-02, no per-game allow list):
- It only copies files and never runs anything it receives.
- Builds land only inside that game's Steam folder. Blocked types: .exe, .msi, .msix, .com, .scr, .lnk, .reg. Scripts such as .bat are allowed because mods ship with them.
- Every file's sha256 is checked, all or nothing, replaced files backed up, and it waits while the game is open. It cannot delete, so stale files pile up in the drop folder.
- It returns on request: .log, .txt, .ini, .dmp, .mdmp from the game folder or its Documents folder; .jpg snapshots from the game folder; .save from the game's Documents folder; fpsVR .json and .bin from `Documents\fpsVR` only.
- New rules mean a new watcher version: test with `tools\vrdrop\test_watcher.py` (82 tests at version 5, including every path trick and blocked type, on a fake Steam library), copy to the share's `_setup` folder, Steve installs with `install-vrdrop.ps1`. Versions: 2 (rules instead of allow list, login start), 3 (snapshots, saves), 4 (crash dumps), 5 (fpsVR sessions).

**lab.py commands for RigA** (`py -3.12 C:\VRLab\tools\lab.py <Game> <command>`)

| Command | What it does |
|---|---|
| `handoff <build> "<note>"` | Closes the game on RigB, copies lab.json's `riga` files to the drop folder, waits for RigA's receipt. Only `deployed` counts; `waiting` means his game is open |
| `receipt` | RigA's last receipt |
| `riga_logs` | The mod's log and any logs listed in lab.json, into today's evidence folder |
| `riga_history` | Past launches' logs and crash dumps, from the index the mod writes in `vrlab_logs` |
| `riga_files <root> <path> ...` | Named files, root `game` or `documents` (forward slashes) |
| `riga_snaps` | The mod's in-headset snapshots (.jpg) |
| `riga_fpsvr [n]` | fpsVR's n newest session files |

**fpsVR.** Steve runs fpsVR on RigA. It records every SteamVR session to `Documents\fpsVR` as `History_<unix time>.json` and `.bin`. After every report, fetch them with `riga_fpsvr` and match his run by `DateStart`, `DateEnd` and `AppKey` in the .json.
- The .json: session summary (frames, reprojected frames, GPU and CPU time histograms in 0.1 ms bins, temperatures).
- The .bin: one record per second: a u32 second, four floats (GPU average and max, CPU average and max, in ms) and ten bytes (byte 1 GPU percent, byte 7 fps, byte 9 a reprojection-related rate).
- Readers: `games\RiftApartVR\tools\fpsvr_read.py` and `third_read.py`, against the mod's own log.
- fpsVR only sees SteamVR sessions. Quest 3 runs through Virtual Desktop have none; that is not a fault.
- Its GPU time includes waiting, so it reads higher than real GPU work.

**Other notes**
- Read his mod log and fpsVR session before answering any report.
- Clearing the game folder for a clean install also removes `vrlab_logs`; fetch anything wanted first.
- RigA's log request has not always returned the game's own log, so game-side errors on RigA can't always be checked.

---

## 13. Release and community

**Before release**
- Steve plays it himself and tests on Quest 3 (VDXR) and his Pimax.
- Clean-install test like a player: wipe the game folder (keep large files), verify in Steam, launch flat once, install from the actual release zip. A tuned setup hides fresh-install bugs.
- Awkward-path test (Ori): unzip to a path with spaces, an apostrophe, brackets and an ampersand, with files marked as downloaded; uninstall, install, first launch, a broken OpenXR runtime (game must stay flat, no crash), and a soak in gameplay.
- Test commands off by default in public builds; remove lab probes.
- Scan the zip and the whole git history for real names, emails, tokens and private paths before a repo goes public.

**Release flow (Rift Apart, latest)**: publish privately first, Steve wipes and verifies, installs from the GitHub download like a user, then says "make it public". After publishing, check the release page and download with no login and compare the sha256.

**Repo and README**
- Public GitHub repo with source, MIT, credited to scubasteve2365. Commits authored with his GitHub noreply address, Claude as co-author. A separate release repo when the source is a big fork (Pragmata).
- README layout: one-line pitch, Download, Support (Buy Me a Coffee: https://buymeacoffee.com/scubasteve2365, also near the top), What you need, Install, Settings (with pictures of each menu tab), Game settings, Performance tips (SteamVR throttling first), Good to know (known issues), Building from source, Credits, and a "fan mod, not made or approved by..." line.
- Release zip: one top folder with the install bat, README.txt, THIRD-PARTY-NOTICES.txt, a `files` folder laid out like the game folder, and a `licences` folder.
- **Installer bat**: install or uninstall, finds the game through Steam's library file, refuses while the game runs, verifies every copied file, removes downloaded-file marks, offers the VC++ runtime, warns if no matching OpenXR runtime is set or Smart App Control is on, explains in plain words. Uninstall puts the game back exactly. No game files changed.
- **Licences**: credit all ported code and keep THIRD-PARTY-NOTICES. No licence means ideas only, never code. GPL parts (OFXR-BRIDGE frame generation) ship as a separate program in their own folder with the licence, the exact upstream commit and our patch; the mod stays MIT. Closed-source plugins that are required (Pragmata's PDAFWPlugin.dll) ship with notices.
- **Store support**: Steam. Epic gets manual instructions only.
- Cloud sessions may be blocked from creating releases and tags; let GitHub Actions publish from a version plus release-notes file, or pre-fill the release page for Steve.
- Claude does not draw or edit a game's characters or key art for cover images; Steve makes those.

**Notes and posts**
- Release notes: what's in it, what you need, install, please read (tested headsets, known issues, how to report).
- Discord: one thread per mod, the top post edited as the full overview, each release a new post at the end, under 2,000 characters. Draft support replies for Steve to post; no code changes in a support session until he approves.
- Accept good community PRs (hookmanuk's depth-based reticle went into Pragmata 1.0).

---

## 14. Process lessons

- **Verify with evidence, not tool success.** Hash every file after deploying; use a fresh file or folder name each build (a cached copy was reused once). Open every image before reporting on it (a crop once came out black with the old size).
- **Don't package release zips or spend effort on packaging** until Steve says a build is tested and will be shared.
- **Stable and development on separate branches**; Steve must be able to switch mid-playthrough and stable must never be broken.
- **Make the more resilient change** even before testing the current one.
- **Keep handoffs current** in the project and mirrored to disk (`HANDOFF.md`, phase handoffs, a project instructions file with reading order). Chats get deleted; Pragmata was rebuilt from docs.
- **Audit stale developer ini settings** that silently override new work; retire developer rows into fixed values once settled.
- **When Claude cannot delete files** on Steve's PC, give an exact delete list or a bat.
- **Ask for folder access with a permission request** rather than asking Steve to add folders by hand.
- **Know which mode is actually active** (Pragmata once assumed AFW when the config said Native).
- **Never claim before looking**, never state a limit you haven't tested, keep notes honest.

---

## 15. Open items carried forward

**Across mods**
- Update `C:\VRLab\CLAUDE.md`: watcher rules replaced the allow list; null-driver timing is usable with the section 11a recipe.
- Per-headset world scale calibration (DS3: "1.0 = life size" was calibrated to one headset).

**Rift Apart**: fixed foveated rendering with variable rate shading (about 3.3 ms per eye at Steve's size on a 4090), then dynamic foveated rendering if Pimax eye tracking reaches OpenXR, as 2.0; Depth Based alternate eye light flicker (rebuild each eye from its own last frame, AFW style); 3.9 ms on the render thread with OFXR on; signature scans instead of fixed addresses; scripted-ride GPU hang (cause unknown); optional public OFXR fork.

**Pragmata**: soft textures in places (mip, LOD bias); prompts caught in HUD capture spots; hacking circle on its own layer; SSR and AO off on first launch; later areas less tested.

**DS3**: DLSS object motion and reactive mask; which junglejuz ideas to adopt (keep focus in background, offline block, VR-only launch, AFW option, world-space markers, a geo-11-free v3); Quest 2 Meta-runtime double vision case (moot for Quest users on Virtual Desktop).

**Ori**: Quest 3 -32 user has not confirmed 1.1; all-users layer fix and other headsets and GPUs not tested.

**Temple of Osiris** (not released): Steve's test of build 29; Wide view vs head-tracked full rendering; DLSS blocked by 32-bit; game-styled menu, installer, probe removal.

**Enshrouded**: baseline play test, then seated-mode build 1.

---

## Glossary

- **Native stereo**: both eyes rendered from the same game tick.
- **AER / alternate eye**: one eye per frame (Luke Ross style). **AFW**: PureDark's alternate frame warping.
- **OFXR / OFXR-BRIDGE**: GPL frame generation bridge shipped as a separate program with Rift Apart.
- **VDXR**: Virtual Desktop's OpenXR runtime (Quest headsets).
- **Null driver**: SteamVR's fake headset, used on RigB.
- **Session state 5**: OpenXR `XR_SESSION_STATE_FOCUSED`. State 4 is visible but unfocused (throttled).
- **Stage**: the quad in the room that a diorama mod draws the game onto.
- **RigA**: Steve's main PC with the headsets. **RigB**: the lab PC where Claude builds and tests.
