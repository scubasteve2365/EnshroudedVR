# Enshrouded VR mod menu: spec and design note

Standard: `STANDARDS.md` "Build 1 baseline" and "Mod menu standard" (`C:\VRLab\reference\standards\` on RigB). Mock picture: `docs/menu_mockup.png` (made with a script, not from the game).

## Spec as built (0.1.3, 2026-11-12)

Not yet signed off by Steve. Once he signs it off, the freeze rule applies (`STANDARDS.md` "Freeze rule"): how the menu works and looks stays as below, new rows use the existing row kinds only, and a new kind of control needs his OK first.

- Code: model and input `source/vrmod/fork/fork_menu.hpp`, drawing `fork_menu_draw.hpp`, sounds `fork_menu_sound.hpp`, the OpenXR quad, Steady drawing and live changes `fork_menu_layer.hpp`, the two game-settings buttons `fork_menu_game_settings.hpp`.
- Open and close: hold both sticks 0.5 s, or Insert. Close: B, both sticks again, Insert or Esc. The game gets no pad or keyboard input while open, and none until everything is released after closing.
- Navigate: D-pad or left stick, arrows; change with left/right or A; tabs LB/RB, Page Up/Page Down, Q/E. X (Square on PlayStation) held while changing a number gives its big step.
- Row kinds (the only ones): **Number** (min, max, step, big step, unit, saves an ini key), **Choice** (a list of labels and the ini values they save), **Action** (a button; `confirm` asks for a second press), **Info** (read only, filled live).
- Tabs and rows: General (Recenter, World scale, Decoupled pitch, Controller, Automatic recenter); Performance (Resolution, Sharpening, Upscaler, Load VR baseline settings, Load best VR performance, Stereo); HUD (HUD Fixed / Follows head / Hidden, Adjust, Size, Horizontal, Vertical, Distance); Mod Menu (Size, Horizontal, Vertical, Distance, Navigation sound); Experimental (Picture, Picture now).
- Every change saves at once to `EnshroudedVR\EnshroudedVR.ini`; rows that apply at the next start say so in their text.
- Look: dark navy panel, thin gold edge, white text, gold highlight, Georgia headings and Bahnschrift rows (Windows fonts, none shipped), version in the title. Help box under the list explains the highlighted row; footer shows the buttons for the pad in use.
- Sounds: generated tones for move, change, tab, open, close, refused and confirm; volume Off, Low, Medium, High.

## How to add a row

1. Pick the row kind above (no new kinds without Steve's OK) and add it to its tab in `enshroudedTabs()` (`fork_menu.hpp`): id, label, ini section and key, range or choices, default, and a plain-words tip that says what it does and what the current choice does. Add "(next start)" handling (`nextLaunch = true`) if it cannot apply live.
2. Live effect: handle the id in `fork_menu_layer.hpp` (`Event::Changed` for values, the Activated branch for actions). Actions that change many settings take `confirm = true` and log every setting they wrote.
3. Unit test the model in `fork_menu_tests.cpp` (row exists, default, save and load of its ini key).
4. Test on RigB: open the menu, change the row with pad and keyboard, read `mod_menu.log` and the ini, take a menu snapshot and look at it. Note the evidence in `RE_NOTES.md` and the row in this spec.

## Original design note (2026-11-08, before the menu was built)

### Look

- A flat panel in the game's style: dark navy, thin gold edge, white text, gold for the highlighted detail, like its pause and
  settings screens. Headings in Georgia, rows in Bahnschrift, both Windows fonts, so no font files ship.
- Tabs across the top, fixed panel size, a footer with the buttons. The explanation box always shows what the highlighted row does.

### Controls

| Action | Button |
|---|---|
| Open | Hold both sticks 0.5 s, Xbox and DualSense alike |
| Close | B, or both sticks again |
| Move | D-pad or left stick, repeats when held |
| Change | Left / right, or A |
| Tabs | LB / RB, also LT / RT |

The game sees no pad input while the menu is open, and none after closing until every button is released.

### Tabs and rows

| Tab | Rows |
|---|---|
| General | Recenter, World scale, Controller (Auto / Xbox / PlayStation), Automatic recenter |
| Performance | Resolution (100% = OpenXR's size; shows now and next launch), Sharpening, Upscaler status (read only), Load VR baseline settings, Load best VR performance |
| HUD | Mode (Fixed / Follows head / Hidden), Size, Horizontal, Vertical, Distance. One group per HUD element once the HUD is split into panels |
| Mod Menu | Size, Horizontal, Vertical, Distance, Navigation sound (Off / Low / Medium / High) |
| Experimental | Added later: Picture layer (Auto / Steady / Panel), Alternate eye |

- A row that can't be used is grey, and the explanation says why and what to change first.
- Every change saves at once to `EnshroudedVR.ini`.
- The two Load buttons need a second press to confirm, say what they change, and log every setting they write. The game only
  reads its graphics settings at start, so they apply at the next launch, and the row says so.

### How it is built

| Part | Plan |
|---|---|
| Base | Port the structure of Rift Apart's menu (MIT, same author): tabs and items, blocked rows, press and repeat logic, pad blocking, generated WAV tones |
| Picture | Drawn on the CPU with GDI, 1024 x 800, as Rift Apart does and as momotori's overlay does |
| On screen | Its own OpenXR quad and swapchain, fixed in the room, about 1.6 m away and slightly below eye level. Separate from the HUD, so moving one never moves the other. Recenter re-places it |
| Input | Read at the mod's existing XInput hook (`hooks/controller_ui_fixture.hpp`). DualSense support to be proven first: if the game can't take one, Steve is told |
| Code | New files in `source/vrmod/fork/`, small calls from momotori's files, each listed in `FORK_NOTES.md` |

### Risks to prove early

1. **World scale.** momotori's stereo code has a `worldUnitsPerMeter` setting but some paths only accept 1. Plan: scale the eye
   separation and head movement. Needs a test before the row is shown.
2. **Draw order.** A real SteamVR headset can sort quads by depth. Only a headset can check that the menu stays on top.
3. **HUD Fixed / Follows head.** His HUD quads already support both spaces; the per-element split is the larger piece.
