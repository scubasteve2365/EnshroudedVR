Enshrouded VR (scubasteve2365 fork)
===================================

Play Enshrouded in VR, seated, in third person, with a gamepad. Both eyes are drawn from the same game moment (native
stereo) and DLSS runs in each eye. Offline single player only.

Download: the newest release on github.com/scubasteve2365/EnshroudedVR (Releases).
Support the work: https://buymeacoffee.com/scubasteve2365

This is a fork of momotori's Enshrouded VR MOD (github.com/momotori01/ENSHROUDED-VR-MOD), which did the hard part: the VR
rendering, the stereo, DLSS per eye and the pad modes. momotori's mod is released under the Unlicense; his README is
included as README-momotori.txt. This fork adds a mod menu in the headset, HUD and menu placement, world scale, picture
modes for different headsets, PlayStation pad names, and safer defaults for VR. Fork: MIT licence.

What you need
- Enshrouded from Steam on a Windows PC with an NVIDIA graphics card (DLSS).
- A PC VR headset with an OpenXR runtime: SteamVR, or Virtual Desktop for Quest.
- A gamepad (Xbox, or PlayStation through Steam Input).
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
- General: Recenter, World scale (higher numbers make you bigger, so the world looks like a miniature: 300% is three
  times smaller), Decoupled pitch, Controller
  names, Automatic recenter at start.
- Performance: Resolution (100 % is the size your headset asks for), Sharpening, Load VR baseline settings, Load best
  VR performance, Stereo (Native, or Rebuilt Stereo: one eye drawn each frame and the other rebuilt from it, faster, with small
  errors on moving things and lights; changes at once).
- HUD: Fixed, Follows head or Hidden; size and place of the whole HUD or of each part (health, compass, quest, action bar).
- Mod Menu: size and place of the menu, and its navigation sound (down to Off).
- Experimental: Picture. Auto picks the best way to show the HUD and menus for your headset software: drawn into each
  eye's picture on Virtual Desktop, flat panels everywhere else. You can choose Steady or Panel yourself.

Game settings
- At every VR start the mod sets the game's HDR, V-Sync and frame limit off and DLSS on, and puts your own values back
  the next time you play without VR. HDR must stay off in VR.
- "Load VR baseline settings" puts the game's graphics back to what the mod sets; "Load best VR performance" lowers the
  costly ones (shadows and others). Both ask for a second press and apply at the next start of the game.

Performance tips
- SteamVR: Settings > Video > Per-application video settings > Enshrouded > Throttling Behavior: set it to Fixed at your
  headset's rate, and turn Motion Smoothing off, so the frame rate does not drop by itself.
- Lower Resolution in the mod menu, use "Load best VR performance", or try Stereo: Rebuilt Stereo.

PlayStation pads
- The game reads PlayStation pads through Steam Input. If yours does nothing in the game, turn on Steam Input for
  Enshrouded (Steam: Enshrouded, Manage, Controller settings). The mod menu works with a DualSense or DS4 either way.

Good to know
- Offline single player only. Co-op is not supported by this fork.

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
