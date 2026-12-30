# Enshrouded VR

<p align="center"><img src="docs/readme/cover.jpg" alt="Enshrouded VR Mod" width="600"></p>

**An unofficial VR mod for Enshrouded: seated, third person, played with a gamepad.** Both eyes are drawn from the same game moment, DLSS runs in each eye, and you change everything in a menu inside the headset. Made and tested in single player.

**[Download the newest release](https://github.com/scubasteve2365/EnshroudedVR/releases/latest)** · **[Buy me a coffee](https://buymeacoffee.com/scubasteve2365)**

This is a fork of [momotori's Enshrouded VR MOD](https://github.com/momotori01/ENSHROUDED-VR-MOD). It adds Rebuilt Stereo, a faster way to draw both eyes, fixes for lights that differed between the eyes, and a mod menu in the headset. If you want motion controls, use momotori's mod.

## What you need

- Enshrouded from Steam, on a Windows PC with an NVIDIA graphics card that runs DLSS.
- A PC VR headset with an OpenXR runtime: SteamVR, or Virtual Desktop for Quest.
- A gamepad. Xbox pads work.
- **PS5 DualSense: support added, but not tested with a real controller.** If the mod menu doesn't open, press Insert on the keyboard, and please open an issue with your mod log and whether you use USB or Bluetooth.
- At least 30 GB free on the C: drive. In VR the game uses a lot of memory, and Windows grows its page file there.

**Upscalers:** the mod is made for DLSS and turns it on at the VR start. With the game's other Anti-Aliasing choices VR keeps working, but Rebuilt Stereo needs DLSS: without it both eyes are drawn. XeSS, AMD and Intel cards are not tested.

## Install

1. Start Enshrouded once without the mod, then close it.
2. Download **EnshroudedVR-x.y.z.zip** from [Releases](https://github.com/scubasteve2365/EnshroudedVR/releases/latest) (not the source code archives) and unzip it anywhere.
3. Double-click **Install Enshrouded VR.bat** and type 1. It finds the game through Steam, copies the mod into the game's folder and checks every file. Installing over an earlier version keeps your settings.
4. Start your headset and its runtime (SteamVR or Virtual Desktop), then start Enshrouded from Steam.

Windows may warn about the bat file because it is downloaded and runs PowerShell. You can read it in Notepad first.

**Uninstall:** run the same bat and type 2. The game's own settings come back. Your mod settings and logs stay in the `EnshroudedVR` folder; delete it if you want them gone.

**Other mods:** if another mod already has a `dinput8.dll` in the game's folder (ReShade, an ASI loader), the installer renames it to `dinput8_chain.dll` and this mod loads it, so both work.

## Settings

Hold both thumbsticks in for half a second to open the mod menu, or press Insert. LB and RB change tabs, the D-pad moves, A chooses and B closes. The game gets no input while the menu is open, and every change is saved at once.

| General | Performance |
|---|---|
| ![General tab](docs/readme/menu-general.png) | ![Performance tab](docs/readme/menu-performance.png) |
| **HUD** | **Mod Menu** |
| ![HUD tab](docs/readme/menu-hud.png) | ![Mod Menu tab](docs/readme/menu-mod-menu.png) |

- **Render Mode:** Native draws both eyes every frame and looks best. Rebuilt Stereo draws one eye each frame and rebuilds the other from it, which is much faster, with small errors on moving things and lights.
- **World scale:** higher numbers make you bigger, so the world looks like a miniature.
- **HUD:** fixed in the room, following your head, or hidden. Each part (health, compass, quest, action bar) can be moved and sized.
- **Load standard VR settings:** loads the settings the mod is tuned with: Rebuilt Stereo, DLSS Ultra Performance and low graphics settings in the game. The game's part applies at its next start and stays when you play without VR.

## Game settings

At every VR start the mod turns the game's HDR, V-Sync, frame limit and bloom off and DLSS on, and shows the game in a 1920 x 1080 window on the monitor. Your own values come back the next time you play without VR, or when you uninstall. HDR, V-Sync, the frame limit and DLSS are set again at every VR start, even if you change them in the game's options. If you change the window or bloom yourself, the mod leaves them as you set them.

## Performance tips

1. **SteamVR:** in Settings > Video > Per-application video settings > Enshrouded, set Throttling Behavior to Fixed at your headset's rate and turn Motion Smoothing off.
2. Switch Render Mode to Rebuilt Stereo, or use Load standard VR settings.
3. Lower Resolution in the mod menu.

## Good to know

- Co-op has not been tested. The mod does nothing to stop you joining or hosting. One part of momotori's mod is off by default: showing other VR players' body movements. `Sync=1` under `[Online]` in `EnshroudedVR\EnshroudedVR.ini` turns it on, also not tested here.
- A game update can stop the mod until a new version is out. The game then starts without VR.
- In Rebuilt Stereo, light can differ a little between the eyes for a few seconds after a fast travel, while the area loads. Native doesn't have this.
- The HUD is drawn at 1920 x 1080. For a sharper HUD on a bigger monitor, put `VrWindow=0` under `[Fork]` in `EnshroudedVR\EnshroudedVR.ini` and play in full screen.
- PlayStation pads reach the game through Steam Input. If yours does nothing in the game, turn on Steam Input for Enshrouded in Steam's controller settings.
- To play without VR, set `VR=0` in `EnshroudedVR\EnshroudedVR.ini`, or uninstall.

**Reporting a problem:** run `Collect logs.bat` in the game's `EnshroudedVR` folder. It puts the logs in a zip on your desktop. Open an [issue](https://github.com/scubasteve2365/EnshroudedVR/issues), attach the zip, and say which headset and graphics card you have.

## Building from source

See [source/BUILD.md](source/BUILD.md) (Visual Studio Build Tools and CMake).

## Credits

- **momotori** ([momotori01](https://github.com/momotori01)): the [Enshrouded VR MOD](https://github.com/momotori01/ENSHROUDED-VR-MOD) this fork is built on ([Unlicense](LICENSE-momotori.txt)).
- OpenXR SDK (Apache 2.0) and MinHook (BSD 2-clause).
- Fork by scubasteve2365, [MIT licence](LICENSE).

This is a fan mod. It is not made or approved by Keen Games.
