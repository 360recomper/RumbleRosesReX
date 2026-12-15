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
- Optional cheats for unlocks, money and each team (off by default)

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

## Settings

| Setting | What it does |
|---|---|
| Render scale | Internal resolution. 1 = 720p, 3 = 4K-class, 6 = 8K. Higher is sharper but slower. |
| Bloom | 0 = off, 1 = reduced, 2 = original glow |
| Background blur | Off makes the arena sharp; on matches the original |
| Anisotropic filtering | Texture sharpness at angles |
| Unlock everything | Unlocks costumes, items and characters while on. Anything already saved stays unlocked. |
| Infinite money | Keeps money at 9,999,999 |
| Infinite time | Removes the match time limit. Elapsed time keeps running. |

Settings are saved in `game\RumbleRosesReX.toml`. The graphics backend, sharpening and the Mods switch are also in the F4 menu.

### Cheats

Open **Cheats** in launcher Settings or press **F4** in game. Changes save immediately. **Enable cheats** starts on. Turn it off to pause both teams’ cheats while keeping their selections visible and editable.

**Unlock everything**, **Infinite money**, **Infinite time** and **Keep Super Star unlocked** work independently of this switch. Turning Infinite time off after the original time limit can end the match immediately.

Super Star is on by default in launcher Settings. When you enable it and at startup, the launcher backs up valid saves before setting every wrestler’s popularity to 100%.

**Player 1** and **Player 2** each control a whole team, including tag partners and CPU wrestlers.

| Team cheat | What it does |
|---|---|
| Infinite health | Refills overall and body-part health. With both teams protected, neither can win by knockout in Street Fight. |
| Infinite finishing moves | Keeps four charges for Killer, Lethal and H-Moves. Normal move conditions still apply. |
| Infinite submission endurance | Keeps the submission timer from expiring. You can still mash buttons to escape unless your opponent enables Prevent submission escape. |
| Humiliation gain | **Off** keeps normal gain. **x2** and **x4** multiply only the amount added to the opponent’s H-gauge. **Max** fills it on the first move that raises it. |
| Prevent humiliation | Keeps your H-gauge empty, even against Max. With both teams protected, neither can win a Pure Humiliation Match. |
| Prevent KO | Prevents a knockout without restoring health. If both teams use it, neither can win by KO. |
| Prevent pinfall | Lets the referee count one and two, then kicks out if the pin would win. You can still escape earlier. |
| Prevent submission | Escapes when the timer runs out. Infinite submission endurance keeps it from reaching that point. |
| Instant pin escape | Kicks out at the first opportunity, before Prevent pinfall takes effect. |
| Instant submission escape | Escapes at the first hold check, even with the other submission cheats on. |
| Auto reversal | Automatically counters eligible attacks, even against Prevent reversals. |
| Prevent reversals | Stops opponents from reversing your attacks. |
| Prevent grapple escape | Stops standing grapples from timing out. Use a follow-up move as usual. Prevent reversals is separate. |
| Prevent pin escape | Stops opponents from kicking out of your pins. Instant pin escape and Prevent pinfall still work. |
| Prevent submission escape | Stops opponents from struggling free. To hold until you choose to release, enable Infinite submission endurance on the opposing team and leave their Instant submission escape off. |

The old `infinite_special` setting is retired. Select **Infinite finishing moves** for each team you want to use it.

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
