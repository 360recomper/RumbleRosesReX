# Rumble Roses XX Recomp

A native Windows PC port of **Rumble Roses XX** (Xbox 360), made by static recompilation.
It runs the original game code natively. It is not an emulator.

**This download contains no game files.** You need your own legally obtained copy of the game
(a disc image `.iso`). DLC is optional and also comes from your own copy.

## Features

- Runs natively at any resolution (up to 8K internal render scale)
- **Native renderer (v1.5c, default):** a native D3D12/Vulkan renderer, steady 60 fps in matches even on integrated GPUs
  like the Radeon 760M; the original emulated renderer stays as an automatic fallback. Source (GPL-3):
  https://github.com/360recomper/rrxx-native
- Bloom setting (off / reduced / original) and an option to turn off the background blur
- **F4 in game:** quick settings menu and Quit
- Fixed saving ("Failed saving data" no longer happens)
- Working DLC costumes (they appear under Others > Locker Room)
- **Mods folder:** drop in replacement files without touching your game files
- **Custom costume slots:** add community costumes as *new* costumes instead of replacing official ones
- Optional cheats: unlock everything, infinite money (off by default)

## Install

1. Unzip anywhere, for example `C:\Games\Rumble Roses XX Recomp\`.
2. Run **RRXX Launcher.exe**.
3. First-time setup (the **Setup** tab opens by itself):
   - **Game:** choose your `Rumble Roses XX.iso`. The launcher checks it's the right version and copies the game files (about 3.6 GB).
   - **DLC (optional):** choose the folder with your Xbox 360 DLC packages.
4. Pick your settings in the **Settings** tab (press **Save settings**), then press **Play**.

Tick **"Skip the launcher next time"** to go straight into the game from then on. To get the launcher back,
hold **Shift** while starting, or double-click **Launcher Settings.bat** (created next to the launcher when you tick the box).

## Controls

An Xbox controller is recommended. Press **F4** at any time for quick settings and Quit.

### Free camera

Click **R3** to take control of a live 3D view in a match, Locker Room or Photo Shoot. Player one's controller drives the camera. Gameplay keeps running until you freeze it. Movies and loading screens have no controllable camera.

| Controller | Action |
|---|---|
| R3 | Toggle camera control without changing freeze |
| Back | Freeze or resume gameplay, with either camera |
| L3 | Toggle the HUD in the current camera mode |
| A | Save a HUD-free Game Snapshot, even while frozen, with an optional PNG copy |
| Y / B | Hold to zoom in / out by changing the field of view |
| X | Reset to the game's current shot and return to free flight |
| Left stick | Fly in free flight. In orbit, move closer or farther and frame left or right |
| Right stick | Look around in free flight or rotate around the selected wrestler |
| LT / RT | Lower / raise the camera or orbit center |
| LB / RB | Hold for slow / fast movement |
| D-pad Left / Right | Orbit the previous / next wrestler |
| D-pad Down | While frozen, tap to advance one game tick or hold to repeat |
| D-pad Up | Leave orbit and keep the current view |

Free camera starts with the HUD hidden. Press **L3** to show it while framing a shot. Press **R3** to exit and restore the HUD setting you had before entering.

**A** always saves a 1280×720 photo to **Game Snapshot**. By default, it also saves a lossless PNG in `screenshots\` beside `saves\` at the internal render resolution. For example, 3× rendering produces a 3840×2160 PNG even in a smaller window. To keep only the in-game photo, uncheck **Save PNG screenshots** in **F4**. Both copies exclude the HUD.

A, B, X and Y control the camera only while it is active. Orbit follows the selected wrestler and keeps the same distance and angle when switching targets. Press Up to stop tracking without moving the camera. Press X to reset or R3 to return to gameplay. Release held controls before resuming play.

Back keeps its normal function in the game's pause menu. Back + Start still opens quick settings. Switching windows preserves the camera and freeze settings. Opening quick settings or disconnecting the controller releases both.

## Settings

| Setting | What it does |
|---|---|
| Render scale | Internal resolution. 1 = 720p, 3 = 4K-class, 6 = 8K. Higher is sharper but slower. |
| Bloom | 0 = off, 1 = reduced, 2 = original glow |
| Background blur | Off makes the arena sharp; on matches the original |
| Anisotropic filtering | Texture sharpness at angles |
| Unlock all | Unlocks costumes, items and characters while on. Anything already saved stays unlocked. |
| Infinite money | Keeps money at 9,999,999 |

Settings are saved in `game\RumbleRosesReX.toml`. The graphics backend, sharpening and the Mods switch are also in the F4 menu.

## Mods

### Replacement files
Put files in `mods\` using the same path they have inside the game files.
Example: `mods\pac\ed\ex00.pac` replaces the game's `pac\ed\ex00.pac`. Your original files are never changed.
You can turn all mods off with the switch at the top of the **Mods** tab (or in the F4 menu).

### Costumes
Put each costume folder (an extracted DLC-style costume with `cos.dat`) into `mods\costumes\`.
The launcher gives every costume its own free slot, so it shows up as an extra costume and doesn't
replace or clash with official DLC. You can switch each costume on or off in the **Mods** tab; press **Apply** to install or remove them.

### Mod packs
A mod pack (`.rrxxpack`) only holds changes. In the **Mod packs** tab press **Install a pack...** and pick the file:
the launcher checks that your game files come from the right ISO version, rebuilds the pack's files from them into
`mods\` and `saves\`, and records everything it changed. **Uninstall selected** puts it all back (your save progress stays).
If a pack edits save slots and you have not played yet, start the game once, quit, and open the launcher again.

## Files and folders

```
RRXX Launcher.exe     launcher / setup
launcher.json         launcher's own settings
game\                 the game program and your copied game files
mods\                 your mods
modpacks\             installed mod packs (what they changed, for Uninstall)
saves\                saves, installed DLC and the shader cache
screenshots\          full-resolution PNGs from free camera
save-backups\         backups made by the launcher or F4
```

The **Saves** tab opens the folder and makes a one-click backup (`save-backups\`). Back up `saves\` to keep your progress. The whole folder can be moved; all paths are relative.

## Troubleshooting

- **Game won't start:** open the launcher and run setup again. The logs are in `game\logs\`.
- **Wrong game version:** the recomp is built for one specific release. A different disc version won't work.
- **A costume doesn't show:** check the Mods tab. Costumes must contain a `cos.dat` file.

## For developers

This repository is a fork of [wowjinxy/RumbleRosesReX](https://github.com/wowjinxy/RumbleRosesReX) (the ReXGlue
recompilation project for Rumble Roses XX). It contains the project, the title hooks, the launcher source and an
SDK patch. It does not contain game files, generated recompiled code or build products.
Build instructions: [BUILDING.md](BUILDING.md).

## Credits

See [CREDITS.md](CREDITS.md). Third-party licences are in [licenses](licenses).

The optional DLSS 5 add-on (setup and launch scripts, no DLLs) is in [dlss5/](dlss5/README-DLSS5.txt).

## Legal

Rumble Roses XX is © Konami. This project is not affiliated with or endorsed by Konami or Microsoft.
No game code, assets or DLC are distributed. Please support official releases.
