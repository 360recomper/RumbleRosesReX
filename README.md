# Rumble Roses XX Recomp

## Fork changelog · 2026-12-14

This fork adds the following changes to [Rumble Roses XX Recomp v1.5c](https://github.com/360recomper/RumbleRosesReX/tree/d43dfcef3e9890d94c5022b4b0f350b15a6f556d).

- **Wrestler subdivision** ([PR #18](https://github.com/360recomper/RumbleRosesReX/pull/18), merged locally, pending upstream review). F5 toggles smoothing for supported body and clothing meshes. F4 lets you select layers, choose 2× to 4× edge divisions, inspect wireframes and display FPS or triangle counts. Subdivision defaults to off.
- **Experimental D3D12 graphics** ([PR #17](https://github.com/360recomper/RumbleRosesReX/pull/17), merged into this fork, pending upstream review). Test builds support live DLAA and DLSS 5 controls in F4. The RTX 4090 FP16 path has been tested. RTX 5090 support remains unverified. Release builds keep stock rendering. Background blur defaults to off.
- **Japanese discs and voices** ([PR #16](https://github.com/360recomper/RumbleRosesReX/pull/16), merged into this fork, pending upstream review). The Japanese edition uses English menus and Japanese voices. USA installations can import Japanese voices, opening and credits from a Japanese ISO or extracted folder and switch back offline.
- **Match testing.** The match probe now includes input scripts for Tag, Street Fight and PHM. A virtual controller script supports live F4 tests. See [AGENTS.md](AGENTS.md) for setup.
- **Fork updates.** The launcher checks this fork for game releases. GitHub Actions checks the launcher, free camera and SDK patch on main.
- **Local build.** One command builds the native-capable base game, Title Update 2 and launcher from the same commit, then verifies one ZIP and checks every DLL against its source. Repeat builds keep the shader tool self-contained and support FidelityFX paths with spaces. Publishing requires a separate command, a matching version tag and passing checks. See [BUILDING.md](BUILDING.md).
- **Cheats in F4 and launcher Settings** ([PR #15](https://github.com/360recomper/RumbleRosesReX/pull/15), merged into this fork, pending upstream review). Unlock everything, Infinite money and Keep Super Star unlocked work independently. Team cheats apply to the selected team, including CPU wrestlers and tag partners. Team cheats require the base game. Defensive cheats take priority when settings conflict.
  - **Unlock everything**. Unlocks costumes, items and characters for both teams.
  - **Infinite money**. Keeps the balance at 9,999,999.
  - **Keep Super Star unlocked**. Moved from Saves to launcher Settings → Cheats. Existing preferences and save backups stay in place.
  - **Enable cheats**. Switch Player 1 and Player 2 cheats on or off together without losing selections. Defaults to on.
  - **Infinite health**. Restores overall and body-part health.
  - **Infinite finishing moves**. Keeps four charges for Killer, Lethal and H-Moves. Normal move conditions still apply. Replaces the old human-only `infinite_special` setting.
  - **Infinite submission endurance**. Keeps the submission timer from expiring. The wrestler can still struggle free.
  - **Humiliation gain**. Sets how much your moves add to the opponent’s H-gauge. Choose Off, x2, x4 or Max. Max fills it on the first move that raises it.
  - **Prevent humiliation**. Keeps your H-gauge empty, even against Max.
  - **Prevent KO**. Lets you take damage without losing by knockout.
  - **Prevent pinfall**. Kicks out at the deciding count if you haven’t already escaped.
  - **Prevent submission**. Escapes the hold when the submission timer runs out.
  - **Instant pin escape**. Kicks out at the first opportunity.
  - **Instant submission escape**. Breaks free as soon as the game checks the hold.
  - **Auto reversal**. Automatically counters eligible attacks, even against Prevent reversals.
  - **Prevent reversals**. Stops opponents from reversing your attacks.
  - **Prevent grapple escape**. Stops standing grapples from timing out. Follow-up moves still work.
  - **Prevent pin escape**. Stops opponents from kicking out of your pins.
  - **Prevent submission escape**. Stops opponents from struggling out of your holds. To hold until you release, enable Infinite submission endurance for the opponent and leave their Instant submission escape off.
- **Optional Xbox 360 game update for USA discs** ([PR #9](https://github.com/360recomper/RumbleRosesReX/pull/9)). In **Setup → Choose update folder**, select a folder containing your Title Update 2 files or ZIPs. The launcher scans subfolders and verifies the package for Media ID `1A6D4362`. **Play** automatically launches the updated game using the emulated renderer. **Remove update** restores the base game and your previous renderer setting.
- **Save match photos.** With the update installed, buy the Digital Camera in the Shop. Pause a match, press **Back**, then **A** to save a photo.
- **Free camera in the base game** ([PR #14](https://github.com/360recomper/RumbleRosesReX/pull/14)). [Free camera demo (30 s, 720p MP4)](https://raw.githubusercontent.com/fjdiazt/RumbleRosesReX/54da9b293ccbb25dd02aa8513dda5ebea360d09f/free-camera.mp4). Press **R3** to fly the camera in a match, Locker Room or Photo Shoot. Use **D-pad Left/Right** to orbit wrestlers, **Up** to detach without moving the camera, **Y/B** to zoom and **X** to reset.
- **Frame stepping and photos.** Press **Back** to freeze or resume and tap **D-pad Down** to advance one tick. Hold to repeat. Free camera hides the HUD on entry. **L3** toggles it while framing a shot. **R3** restores the previous HUD setting on exit. With free camera active, **A** saves a HUD-free photo to **Game Snapshot**, even while frozen. These controls work without Title Update 2.
- **Free camera screenshots** ([PR #14](https://github.com/360recomper/RumbleRosesReX/pull/14)). In the base game, press **A** in free camera to save a 1280×720 photo to **Game Snapshot** and a HUD-free PNG at the internal render resolution in `screenshots/` beside `saves/`. At 2×, the PNG is 2560×1440. **F4 → Save PNG screenshots** is on by default. Turn it off to keep only the in-game photo.
- **Larger F4 menu on high-resolution displays** ([PR #10](https://github.com/360recomper/RumbleRosesReX/pull/10)). **Auto** follows window height and Windows display scaling, typically doubling the menu size at 4K. Choose **100%–300%** in F4 or **Settings → F4 menu scale** in the launcher. Both share your saved choice.
- **F4 controller navigation** ([PR #11](https://github.com/360recomper/RumbleRosesReX/pull/11)). **Back + Start** opens Quick settings in controller mode. Press it again to close, or select **Close menu** beside **Quit game**. Releasing Back first no longer sends Start to the game. **F4** opens the menu with mouse dropdowns. Press **A** or **D-pad Left/Right** to switch between D3D12 and Vulkan. Quick settings keep focus when values change, even with the mouse pointer over the menu.
- **Settings persistence** ([PR #12](https://github.com/360recomper/RumbleRosesReX/pull/12)). Reset settings stay saved after a restart and later edits. When settings are missing, the launcher shows the same 720p and 4× defaults as F4. It also preserves 8× filtering.
- **F4 → Game options** ([PR #13](https://github.com/360recomper/RumbleRosesReX/pull/13)). In the base game, skip or swap entrances, use the Fantasia entrance in Queen’s Match, or select Non-Non (Black Belt Demon) and Sebastian (Mistress) in Exhibition. All five shortcuts start off, save independently and show the gamepad shortcut. Unlock the corresponding wrestler first or enable **Unlock everything**.
  - **Customize sliders** ([PR #13](https://github.com/360recomper/RumbleRosesReX/pull/13), merged into this fork, pending upstream review). In the base game, **Unlock sliders** opens locked tabs and lets you edit wrestler height. **Unlock range** lets body and muscle sliders go below 0% and above 100% and extends height to 155–190 cm. **Unlock visual clamping** shows extended values on the next model load. Reopen Customize after changing access or range. Extreme edits can distort models, affect abilities and persist in saves.
- **Launcher build.** Fixed two build errors in the optional DLSS 5 add-on code and updated the existing launcher smoke tests.
- **Changelog maintenance.** [Contributor instructions](AGENTS.md) now require a changelog update for every change to main and every PR push, including follow-up commits. The instructions also cover running parallel tests without interrupting desktop work.

---

A native Windows PC port of **Rumble Roses XX** (Xbox 360), made by static recompilation.
It runs the original game code natively. It is not an emulator.

**This download contains no game files.** You need your own legally obtained copy of the game
(a disc image `.iso`). DLC is optional and also comes from your own copy.

## Features

- Runs natively at any resolution (up to 8K internal render scale)
- **Native renderer (v1.5c, default):** a native D3D12/Vulkan renderer, steady 60 fps in matches even on integrated GPUs
  like the Radeon 760M; the original emulated renderer stays as an automatic fallback. Source (GPL-3):
  https://github.com/360recomper/rrxx-native
- Bloom setting (off / reduced / original) and live background blur control in F4
- **F5** toggles wrestler subdivision (off by default). Rebind it under
  **Input → Keybinds → System**. In **F4**, choose Body, Clothing or both.
  Both start selected. Toggling subdivision preserves your choices.
  **Edge divisions** applies to both layers. At 2× (recommended), 3× or 4×,
  each triangle becomes 4, 9 or 16 triangles. Higher levels can slow gameplay.
- **F4 → Wireframe** shows edges alone or over textures. Choose Wrestlers or
  Entire scene. White marks original edges and green marks new interior edges.
  **Turn wireframe off before taking photos.** The game saves the scene lines.
- **F4 → Statistics** defaults to Off. FPS shows the game frame rate in the
  lower-right corner. Full adds original and drawn triangle counts for each
  layer, excluding shadows. “No matching mesh” means no verified geometry for
  that layer in this frame.
- Experimental, native D3D12 only. Verified pieces include Reiko's red and
  Superstar outfits and Dixie's cowprint outfit. Other meshes stay stock.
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
   - **Game** — Choose your USA or Japanese ISO. Setup checks the disc version and copies the game files (about 3.6 GB). Use a separate installation for each base.
   - **Game update (USA only, optional):** choose the folder with your Xbox 360 Title Update 2 files or ZIPs. Setup scans subfolders and installs the matching Media ID `1A6D4362` package.
   - **Use Japanese voices** — On USA, check this box and choose your Japanese ISO or its extracted folder containing `pac` and `movies`. Setup keeps the voice bank, opening and credits locally (about 327 MB). You can switch back and forth offline. Clearing the box restores the USA voices and movies.
   - **Japanese base** — English menus and Japanese voices are the default. Clear the box for English voices. Both choices keep the Japanese opening and credits. This edition uses the emulated renderer.
   - **DLC (optional):** choose the folder with your Xbox 360 DLC packages.
4. Pick your settings in the **Settings** tab (press **Save settings**), then press **Play**.

Tick **"Skip the launcher next time"** to go straight into the game from then on. To get the launcher back,
hold **Shift** while starting, or double-click **Launcher Settings.bat** (created next to the launcher when you tick the box).

With the game update installed, **Play** uses the emulated renderer. **Remove update** in Setup returns Play to the base game
with its saved renderer preference.

## Controls

An Xbox controller is recommended. Press **F4** at any time for quick settings and Quit.
With the game update and the Digital Camera, pause a match and press **Back**, then **A** to save a photo.

**Menu scale** defaults to **Auto**, which fits the F4 menu to your game window and Windows display scale.
At 4K it normally uses 200%. Try 250% or 300% for a TV. The menu shrinks to fit smaller windows without
forgetting your choice. Changes in F4 take effect immediately. You can also restore **Auto** under
**Settings → F4 menu scale** in the launcher before starting the game.

### Free camera (base game)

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
| Background blur | Off by default for a sharper arena. Turn on in F4 or the launcher for the original look. |
| Anisotropic filtering | Texture sharpness at angles |
| Unlock everything | Unlocks costumes, items and characters while on. Anything already saved stays unlocked. |
| Infinite money | Keeps money at 9,999,999 |

Settings are saved in `game\RumbleRosesReX.toml`. The graphics backend, sharpening and the Mods switch are also in the F4 menu.

### Cheats

Open **Cheats** in launcher Settings or press **F4** in game. Changes save immediately. **Enable cheats** starts on. Turn it off to pause both teams’ cheats while keeping their selections visible and editable.

**Unlock everything**, **Infinite money** and **Keep Super Star unlocked** work independently of this switch. Super Star is on by default in launcher Settings. When you enable it and at startup, the launcher backs up valid saves before setting every wrestler’s popularity to 100%.

Team cheats require the base game without Title Update 2. **Player 1** and **Player 2** each control a whole team, including tag partners and CPU wrestlers.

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
screenshots\          full-resolution PNGs from free camera
save-backups\         backups made by the launcher or F4
```

The **Saves** tab opens the folder and makes a one-click backup (`save-backups\`). Back up `saves\` to keep your progress. The whole folder can be moved; all paths are relative.

## Troubleshooting

- **Game won't start:** open the launcher and run setup again. The logs are in `game\logs\`.
- **Wrong game version** — Use an original supported USA or Japanese disc. Repair with the original region.
- **Japanese voices** — Changes apply on the next launch. A mod replacing the English voice bank or either redirected movie takes priority and skips the whole override. Disable the conflicting mod to restore Japanese media. If Setup reports damaged media, clear and recheck the box to import again. Original files, mods and saves stay in place.
- **A costume doesn't show:** check the Mods tab. Costumes must contain a `cos.dat` file.

## For developers

This repository is a fork of [wowjinxy/RumbleRosesReX](https://github.com/wowjinxy/RumbleRosesReX) (the ReXGlue
recompilation project for Rumble Roses XX). It contains the project, the title hooks, the launcher source and an
SDK patch. It does not contain game files, generated recompiled code or build products.
Build instructions: [BUILDING.md](BUILDING.md).

## Credits

See [CREDITS.md](CREDITS.md). Third-party licences are in [licenses](licenses).

Native D3D12 DLAA and DLSS 5 are [experimental](docs/graphics-support.md).
Release builds keep stock graphics. See [optional setup](dlss5/README-DLSS5.txt) for test builds.

## Legal

Rumble Roses XX is © Konami. This project is not affiliated with or endorsed by Konami or Microsoft.
No game code, assets or DLC are distributed. Please support official releases.
