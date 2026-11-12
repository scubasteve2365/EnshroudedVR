# Enshrouded VR mod menu: design note (not built yet)

Standard: `STANDARDS.md` "Build 1 baseline" and "Mod menu standard" (`C:\VRLab\reference\standards\` on RigB). Mock picture: `docs/menu_mockup.png` (made with a script, not from the game).

## Look

- A flat panel in the game's style: dark navy, thin gold edge, white text, gold for the highlighted detail, like its pause and
  settings screens. Headings in Georgia, rows in Bahnschrift, both Windows fonts, so no font files ship.
- Tabs across the top, fixed panel size, a footer with the buttons. The explanation box always shows what the highlighted row does.

## Controls

| Action | Button |
|---|---|
| Open | Hold both sticks 0.5 s, Xbox and DualSense alike |
| Close | B, or both sticks again |
| Move | D-pad or left stick, repeats when held |
| Change | Left / right, or A |
| Tabs | LB / RB, also LT / RT |

The game sees no pad input while the menu is open, and none after closing until every button is released.

## Tabs and rows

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

## How it is built

| Part | Plan |
|---|---|
| Base | Port the structure of Rift Apart's menu (MIT, same author): tabs and items, blocked rows, press and repeat logic, pad blocking, generated WAV tones |
| Picture | Drawn on the CPU with GDI, 1024 x 800, as Rift Apart does and as momotori's overlay does |
| On screen | Its own OpenXR quad and swapchain, fixed in the room, about 1.6 m away and slightly below eye level. Separate from the HUD, so moving one never moves the other. Recenter re-places it |
| Input | Read at the mod's existing XInput hook (`hooks/controller_ui_fixture.hpp`). DualSense support to be proven first: if the game can't take one, Steve is told |
| Code | New files in `source/vrmod/fork/`, small calls from momotori's files, each listed in `FORK_NOTES.md` |

## Risks to prove early

1. **World scale.** momotori's stereo code has a `worldUnitsPerMeter` setting but some paths only accept 1. Plan: scale the eye
   separation and head movement. Needs a test before the row is shown.
2. **Draw order.** A real SteamVR headset can sort quads by depth. Only a headset can check that the menu stays on top.
3. **HUD Fixed / Follows head.** His HUD quads already support both spaces; the per-element split is the larger piece.
