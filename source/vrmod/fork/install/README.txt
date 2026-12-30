Enshrouded VR (scubasteve2365 fork)
===================================

Play Enshrouded in VR, seated, in third person, with a gamepad. Both eyes are drawn from the same game moment (native
stereo) and DLSS runs in each eye. Made and tested in single player.

Download: the newest release on github.com/scubasteve2365/EnshroudedVR (Releases).
Support the work: https://buymeacoffee.com/scubasteve2365

This is a fork of momotori's Enshrouded VR MOD (github.com/momotori01/ENSHROUDED-VR-MOD), released under the Unlicense; the
original README is included as README-momotori.txt. This fork adds Rebuilt Stereo (a faster way to draw both eyes), fixes
for lights that differed between the eyes, a mod menu in the headset, HUD and menu placement, world scale, picture modes
for different headsets, PlayStation pad names, and safer defaults for VR. Fork: MIT licence.

What you need
- Enshrouded from Steam on a Windows PC with an NVIDIA graphics card (DLSS).
- A PC VR headset with an OpenXR runtime: SteamVR, or Virtual Desktop for Quest.
- A gamepad. Xbox pads work.
- PS5 DualSense: support added, but not tested with a real controller. If the mod menu doesn't open, press Insert on the
  keyboard, and please open an issue with your mod log and whether you use USB or Bluetooth.
- Upscalers: the mod is made for DLSS and turns it on at the VR start. With the game's other Anti-Aliasing choices VR keeps
  working, but Rebuilt Stereo needs DLSS: without it both eyes are drawn. XeSS, AMD and Intel cards are not tested.
- Free space on the C: drive. In VR the game uses a lot of memory, and Windows grows its page file on C: to make room.
  Keep at least 30 GB free there.

Install
1. Start Enshrouded once without the mod, then close it.
2. Unzip this folder anywhere.
3. Double-click "Install Enshrouded VR.bat" and type 1.
   It finds the game through Steam, copies the mod into the game's folder, checks every file, and keeps your settings
   if you install over an earlier version. If it cannot find the game, run it from a command prompt with the game's
   folder in double quotes after its name.
4. Start your headset and its runtime (SteamVR or Virtual Desktop), then start Enshrouded from Steam.
Windows may warn about the bat file because it is downloaded and runs PowerShell. It only copies files into the game's
folder; you can read it in Notepad first.

Settings (the mod menu)
- Open it: hold both thumbsticks (click them in) for half a second, or press Insert on the keyboard. While it is open
  the game gets no input. LB / RB (or Page Up / Page Down) change tabs, the D-pad or arrows move, A or Enter chooses,
  B or Esc closes. Every change is saved at once; the help box explains each row.
- General: Recenter, Automatic recenter, World scale (higher numbers make you bigger, so the world looks like a miniature:
  300% is three times smaller), Decoupled pitch, View tilt.
- Performance: Render Mode (Native, or Rebuilt Stereo: one eye drawn each frame and the other rebuilt from it, faster, with
  small errors on moving things and lights; changes at once), Resolution (100 % is the size your headset asks for),
  Sharpening, Load standard VR settings.
- HUD: Fixed, Follows head or Hidden; the aiming dot; size and place of the whole HUD or of each part (health, compass,
  quest, action bar). HUD picture: Auto picks the best way to show the HUD and menus for your headset software (drawn into
  each eye's picture on Virtual Desktop, flat panels everywhere else). You can choose Steady or Panel yourself.
- Mod Menu: size and place of the menu, its navigation sound (down to Off), and Controller Button Prompts (Xbox or
  PlayStation names in this menu).

Game settings
- At every VR start the mod sets the game's HDR, V-Sync, frame limit and bloom off and DLSS on, and shows the game in a
  1920 x 1080 window on the monitor (smaller if yours can't fit it). SSAO goes off too if your graphics preset is Custom.
  Your own values come back the next time you play without VR, or when you uninstall. HDR, V-Sync,
  the frame limit and DLSS are set again at every VR start, even if you change them in the game's options. If you change
  the window, bloom or SSAO yourself, the mod leaves them as you set them.
- "Load standard VR settings" (mod menu, Performance) loads the settings the mod is tuned with: Rebuilt Stereo, Resolution and
  Sharpening 100 %, DLSS Ultra Performance and low graphics settings in the game. It asks for a second press. The game's part
  applies at its next start and stays when you play without VR. Your camera, world scale, HUD and brightness are not touched.

Performance tips
- SteamVR: Settings > Video > Per-application video settings > Enshrouded > Throttling Behavior: set it to Fixed at your
  headset's rate, and turn Motion Smoothing off, so the frame rate does not drop by itself.
- Lower Resolution in the mod menu, or use "Load standard VR settings".

PlayStation pads
- The game reads PlayStation pads through Steam Input. If yours does nothing in the game, turn on Steam Input for
  Enshrouded (Steam: Enshrouded, Manage, Controller settings). The mod menu works with a DualSense or DS4 either way.

Other mods
- If another mod already has a dinput8.dll in the game's folder (ReShade, an ASI loader), the installer renames it to
  dinput8_chain.dll. This mod loads it, so both work. Uninstalling puts the old name back.

Good to know
- Co-op has not been tested. The mod does nothing to stop you joining or hosting. Showing other VR players' body
  movements is off by default. Sync=1 under [Online] in EnshroudedVR\EnshroudedVR.ini turns it on, also not tested.
- Seated play with a gamepad. There are no motion controls in this fork.
- A game update can stop the mod until a new version is out. The game then starts without VR.
- Rebuilt Stereo: for a few seconds after a fast travel, light can differ a little between the eyes while the area loads.
  Things moving fast close to you can show a soft edge. Native has neither.
- The HUD is drawn at 1920 x 1080. For a sharper HUD on a bigger monitor, put VrWindow=0 under [Fork] in
  EnshroudedVR\EnshroudedVR.ini and play in full screen.

Uninstall
- Double-click "Install Enshrouded VR.bat" and type 2. Your settings file (EnshroudedVR\EnshroudedVR.ini) and the
  logs are left in place; delete the EnshroudedVR folder if you want them gone.

Problems
- Logs are in the game's folder, EnshroudedVR\logs: loader.log, startup.log (where a start got to), mod_menu.log,
  previous_start.log. Include them when you report a problem.
- To play on the monitor without VR, set VR=0 in EnshroudedVR\EnshroudedVR.ini, or uninstall.

Building from source
- See source\BUILD.md in the repository (Visual Studio 2022 Build Tools, CMake).

Credits
- momotori (momotori01): the Enshrouded VR MOD this fork is built on (Unlicense).
- OpenXR SDK (Apache 2.0) and MinHook (BSD 2-clause): licences in EnshroudedVR\licenses.
- Fork by scubasteve2365, MIT licence.

This is a fan mod. It is not made or approved by Keen Games.
