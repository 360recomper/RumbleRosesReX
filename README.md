# Rumble Roses XX Recomp

## Fork changelog · 2026-12-17

**v1.7.0** speeds up loading, adds Infinite time and puts both teams’ cheats side by side. Title Update 2 now supports all team cheats and automatic wrestler mesh selection for subdivision.

This fork adds the following changes to [Rumble Roses XX Recomp v1.5c](https://github.com/360recomper/RumbleRosesReX/tree/d43dfcef3e9890d94c5022b4b0f350b15a6f556d).

- **Faster loading** ([fork PR #1](https://github.com/fjdiazt/RumbleRosesReX/pull/1), [#2](https://github.com/fjdiazt/RumbleRosesReX/pull/2), [#3](https://github.com/fjdiazt/RumbleRosesReX/pull/3)). The base game and Title Update 2 now read files faster, batch character and costume loading, and decompress assets natively on supported game images. All three run automatically without launcher or F4 settings. Adapted from [shengsi0928’s loading research](https://github.com/shengsi0928/RumbleRosesReX/commit/c4a10924a5a130538d4a0cd0807ff366c26a8662).
- **Wrestler subdivision** ([PR #18](https://github.com/360recomper/RumbleRosesReX/pull/18), merged into this fork, pending upstream review). The native renderer now finds supported body and clothing meshes for each wrestler in the base game and Title Update 2. It reuses texture coordinates and colors across frames. F5 toggles subdivision, which defaults to off. In F4, choose layers and 2× to 4× edge divisions, inspect wireframes and display FPS or triangle counts.
- **Experimental D3D12 graphics** ([PR #17](https://github.com/360recomper/RumbleRosesReX/pull/17), merged into this fork, pending upstream review). Native D3D12 offers DLAA and DLSS 5 for both discs, with or without TU2. Temporal starts off. Each native executable has its own SHA-256 in the graphics manifest. Install matching components in the launcher and switch modes in Settings or F4.
- **Japanese discs and voices** ([PR #16](https://github.com/360recomper/RumbleRosesReX/pull/16), merged into this fork, pending upstream review). Japanese discs use English menus and Japanese voices by default. USA installations can import Japanese voices, opening and credits from a Japanese ISO or extracted folder and switch back offline. Native D3D12 builds shaders from the installed disc’s own startup pack. Changing voices keeps the cache intact.
- **Match testing.** The match probe now includes input scripts for Tag, Street Fight and PHM. A virtual controller script supports live F4 tests. See [AGENTS.md](AGENTS.md) for setup.
- **Fork updates.** The launcher checks this fork for game releases. GitHub Actions checks the launcher, free camera and SDK patch on main.
- **Local build.** One command builds the native-capable base game, Title Update 2 and launcher from the same commit, then verifies one ZIP and checks every DLL against its source. Repeat builds keep the shader tool self-contained and support FidelityFX paths with spaces. Publishing requires a separate command, a matching version tag and passing checks. See [BUILDING.md](BUILDING.md).
- **Cheats in F4 and launcher Settings** ([PR #15](https://github.com/360recomper/RumbleRosesReX/pull/15), merged into this fork, pending upstream review). Open Cheats to compare Player 1 and Player 2 side by side. On a controller, use left and right to switch teams and A to cycle Humiliation gain. Unlock everything, Infinite money, Infinite time and Keep Super Star unlocked work independently. Team cheats apply to the selected team, including CPU wrestlers and tag partners. This fork adds full Title Update 2 support for team cheats, including submissions, pins, knockouts, reversals, grapple escapes and humiliation gain. Defensive cheats take priority when settings conflict.
  - **Unlock everything**. Unlocks costumes, items and characters for both teams.
  - **Infinite money**. Keeps the balance at 9,999,999.
  - **Infinite time**. Removes the match time limit in the base game and TU2. Turning it off restores the original limit.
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
- **Title Update 2 for USA and Japanese discs** ([PR #9](https://github.com/360recomper/RumbleRosesReX/pull/9), merged into this fork, pending upstream review). Setup finds the matching package in loose files or ZIPs, including multi-region archives. Both editions follow your renderer choice, default to Native and keep TU2 active during Emulated fallback. Remove the update in Setup to return to the original game.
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
- [Quick settings](#quick-settings) with mouse and controller support
- [Free camera and HUD-free snapshots](#free-camera-base-game) in the base game
- [Game options](#game-options-base-game) for customization, entrances and Exhibition
- [Wrestler subdivision and render statistics](#wrestler-subdivision) in builds with subdivision support
- Fixed saving ("Failed saving data" no longer happens)
- Working DLC costumes (they appear under Others > Locker Room)
- **Mods folder:** drop in replacement files without touching your game files
- **Custom costume slots:** add community costumes as *new* costumes instead of replacing official ones
- Optional [cheats](#cheats) for unlocks, money and each team

## Install

1. Unzip anywhere, for example `C:\Games\Rumble Roses XX Recomp\`.
2. Run **RRXX Launcher.exe**.
3. First-time setup (the **Setup** tab opens by itself):
   - **Game** — Choose your USA or Japanese ISO. Setup checks the disc version and copies the game files (about 3.6 GB). Use a separate installation for each base.
   - **Game update (optional):** choose the folder with your Xbox 360 Title Update 2 files or ZIPs. One ZIP can contain several regions. Setup scans subfolders and installs only the package matching your disc (USA `1A6D4362`, Japan `638D2D9F`).
   - **Use Japanese voices** — On USA, check this box and choose your Japanese ISO or its extracted folder containing `pac` and `movies`. Setup keeps the voice bank, opening and credits locally (about 327 MB). You can switch back and forth offline. Clearing the box restores the USA voices and movies.
   - **Japanese base** — English menus and Japanese voices are the default. Clear the box for English voices. Both choices keep the Japanese opening and credits.
   - **Renderer** — Native D3D12 builds use your own disc's startup pack. Keep the Japanese and USA installations separate. Changing voices leaves the shader cache intact. If the cache build fails, Play falls back to Emulated. Install the matching game, launcher and shader tools together before selecting Native again.
   - **DLC (optional):** choose the folder with your Xbox 360 DLC packages.
4. Pick your settings in the **Settings** tab (press **Save settings**), then press **Play**.

Tick **"Skip the launcher next time"** to go straight into the game from then on. To get the launcher back,
hold **Shift** while starting, or double-click **Launcher Settings.bat** (created next to the launcher when you tick the box).

On both discs, **Play** uses the renderer selected in **Settings** with or without Title Update 2.
Native D3D12 is the default
on supported builds. If shader preparation or device startup fails, the launcher keeps TU2 active and falls back
to Emulated. Older emulated-only TU2 builds keep your saved preference. **Remove update** in Setup returns Play
to the base game with the current renderer setting.

### Launcher updates

Use **Play → Check now** to look for a new game release from this fork. Enable automatic update checks on the Play tab to check when the launcher opens.

## Controls

An Xbox controller is recommended. With Title Update 2 installed, buy the **Digital Camera** in the Shop. Pause a match, then press **Back** and **A** to save a photo.

### Quick settings

Press **F4** to open Quick settings with mouse dropdowns. Press **Back + Start** to open it in controller mode. Press the chord again or select **Close menu** next to **Quit game** to return. Use **A** or **D-pad Left/Right** to switch between D3D12 and Vulkan in controller mode. Focus stays in the menu when a setting changes, even with the mouse pointer over it.

**Menu scale** defaults to **Auto**, which fits the F4 menu to your game window and Windows display scale.
At 4K it normally uses 200%. Try 250% or 300% for a TV. The menu shrinks to fit smaller windows without
forgetting your choice. Changes in F4 take effect immediately. You can also restore **Auto** under
**Settings → F4 menu scale** in the launcher before starting the game.

### Free camera (base game)

[![Free camera controls in a match, including vertical orbit, zoom, frame stepping and a HUD-free snapshot](https://raw.githubusercontent.com/fjdiazt/RumbleRosesReX/54da9b293ccbb25dd02aa8513dda5ebea360d09f/free-camera.webp)](https://raw.githubusercontent.com/fjdiazt/RumbleRosesReX/54da9b293ccbb25dd02aa8513dda5ebea360d09f/free-camera.mp4)

[Watch the 30-second free camera demo (720p MP4)](https://raw.githubusercontent.com/fjdiazt/RumbleRosesReX/54da9b293ccbb25dd02aa8513dda5ebea360d09f/free-camera.mp4)

Press **R3** to take control of a live 3D view in a match, Locker Room or Photo Shoot. Player one's controller drives the camera. Gameplay keeps running until you freeze it. Movies and loading screens have no controllable camera.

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
| Infinite time | Removes the match time limit. Elapsed time keeps running. |

Settings are saved in `game\RumbleRosesReX.toml`. The graphics backend, sharpening and the Mods switch are also in the F4 menu. Reset settings stay saved across restarts and later edits. When graphics settings are missing, the launcher and F4 both show 720p and 4× anisotropic filtering. Both preserve a saved 8× filtering setting.

### Game options (base game)

Open **F4 → Game options** for customization and offline match shortcuts. Each option starts off and saves independently.

| Option | Effect |
|---|---|
| Unlock sliders | Opens locked Customize tabs and lets you edit height. |
| Unlock range | Extends body and muscle sliders below 0% and above 100%. Height runs from 155 to 190 cm. |
| Unlock visual clamping | Shows extended values, including saved values, the next time the wrestler model loads. |
| Skip entrances | Skips the match entrance while preserving the saved match rule. |
| Swap entrances | Requests the LT entrance shortcut. With both switches on, Skip takes priority. |
| Fantasia entrance | Requests the RT entrance shortcut in Queen’s Match. |
| Non-Non / Sebastian | Requests the LT shortcut when confirming Black Belt Demon or Mistress in Exhibition. Unlock the corresponding wrestler first or enable **Unlock everything**. |

Reopen Customize after changing slider access or range. Extreme edits can distort models, affect abilities and persist in saves. The match shortcuts show their controller inputs in F4.

### Wrestler subdivision

In builds with subdivision support, press **F5** to toggle smoothing for supported wrestler meshes in the native D3D12 renderer. Subdivision starts off. Rebind the shortcut under **Input → Keybinds → System**.

- **Layers and edge divisions.** Select Body, Clothing or both in F4. Both layers start selected and keep their selection when you toggle subdivision. Choose 2×, 3× or 4× to split each triangle into 4, 9 or 16. Start at 2× for gameplay.
- **Wireframe.** Show edges alone or over textures for Wrestlers or the Entire scene. White marks original edges. Green marks new interior edges. Turn wireframe off before taking photos because the lines appear in saved pictures.
- **Statistics.** Choose Off, FPS or Full. Full adds original and drawn triangle counts for each layer, excluding shadows. “No matching mesh” means the current frame has no supported geometry for that layer.

The renderer checks each wrestler’s model materials and skeleton regardless of player slot. Unknown materials, rigid accessories and unsupported geometry keep their original triangles. Custom outfits need compatible material names, bones and skinning. Higher levels can slow gameplay.

#### Subdivision showcase

Reiko Hinomoto’s entrance with both layers enabled at 4×. The selected meshes go from 15,834 to 253,344 triangles. Captures use the same entrance cues across separate runs, with slight animation differences. Select any preview to open the original 4K PNG.

| 4× body and clothing | Original geometry | 4× wireframe over textures |
|:---:|:---:|:---:|
| [![Reiko Hinomoto, entrance 2460, 4× subdivision](https://raw.githubusercontent.com/fjdiazt/RumbleRosesReX/1af0854a67541f9efa2ad141d2c16351219ab48d/reiko-2460-4x.jpg)](https://raw.githubusercontent.com/fjdiazt/RumbleRosesReX/1af0854a67541f9efa2ad141d2c16351219ab48d/reiko-2460-4x.png) | [![Reiko Hinomoto, entrance 2460, original geometry](https://raw.githubusercontent.com/fjdiazt/RumbleRosesReX/1af0854a67541f9efa2ad141d2c16351219ab48d/reiko-2460-off.jpg)](https://raw.githubusercontent.com/fjdiazt/RumbleRosesReX/1af0854a67541f9efa2ad141d2c16351219ab48d/reiko-2460-off.png) | [![Reiko Hinomoto, entrance 2460, 4× wireframe overlay](https://raw.githubusercontent.com/fjdiazt/RumbleRosesReX/1af0854a67541f9efa2ad141d2c16351219ab48d/reiko-2460-wireframe.jpg)](https://raw.githubusercontent.com/fjdiazt/RumbleRosesReX/1af0854a67541f9efa2ad141d2c16351219ab48d/reiko-2460-wireframe.png) |
| [![Reiko Hinomoto, entrance 1768, 4× subdivision](https://raw.githubusercontent.com/fjdiazt/RumbleRosesReX/1af0854a67541f9efa2ad141d2c16351219ab48d/reiko-1768-4x.jpg)](https://raw.githubusercontent.com/fjdiazt/RumbleRosesReX/1af0854a67541f9efa2ad141d2c16351219ab48d/reiko-1768-4x.png) | [![Reiko Hinomoto, entrance 1768, original geometry](https://raw.githubusercontent.com/fjdiazt/RumbleRosesReX/1af0854a67541f9efa2ad141d2c16351219ab48d/reiko-1768-off.jpg)](https://raw.githubusercontent.com/fjdiazt/RumbleRosesReX/1af0854a67541f9efa2ad141d2c16351219ab48d/reiko-1768-off.png) | [![Reiko Hinomoto, entrance 1768, 4× wireframe overlay](https://raw.githubusercontent.com/fjdiazt/RumbleRosesReX/1af0854a67541f9efa2ad141d2c16351219ab48d/reiko-1768-wireframe.jpg)](https://raw.githubusercontent.com/fjdiazt/RumbleRosesReX/1af0854a67541f9efa2ad141d2c16351219ab48d/reiko-1768-wireframe.png) |
| [![Reiko Hinomoto, entrance 1914, 4× subdivision](https://raw.githubusercontent.com/fjdiazt/RumbleRosesReX/1af0854a67541f9efa2ad141d2c16351219ab48d/reiko-1914-4x.jpg)](https://raw.githubusercontent.com/fjdiazt/RumbleRosesReX/1af0854a67541f9efa2ad141d2c16351219ab48d/reiko-1914-4x.png) | [![Reiko Hinomoto, entrance 1914, original geometry](https://raw.githubusercontent.com/fjdiazt/RumbleRosesReX/1af0854a67541f9efa2ad141d2c16351219ab48d/reiko-1914-off.jpg)](https://raw.githubusercontent.com/fjdiazt/RumbleRosesReX/1af0854a67541f9efa2ad141d2c16351219ab48d/reiko-1914-off.png) | [![Reiko Hinomoto, entrance 1914, 4× wireframe overlay](https://raw.githubusercontent.com/fjdiazt/RumbleRosesReX/1af0854a67541f9efa2ad141d2c16351219ab48d/reiko-1914-wireframe.jpg)](https://raw.githubusercontent.com/fjdiazt/RumbleRosesReX/1af0854a67541f9efa2ad141d2c16351219ab48d/reiko-1914-wireframe.png) |
| [![Reiko Hinomoto, entrance 2226, 4× subdivision](https://raw.githubusercontent.com/fjdiazt/RumbleRosesReX/1af0854a67541f9efa2ad141d2c16351219ab48d/reiko-2226-4x.jpg)](https://raw.githubusercontent.com/fjdiazt/RumbleRosesReX/1af0854a67541f9efa2ad141d2c16351219ab48d/reiko-2226-4x.png) | [![Reiko Hinomoto, entrance 2226, original geometry](https://raw.githubusercontent.com/fjdiazt/RumbleRosesReX/1af0854a67541f9efa2ad141d2c16351219ab48d/reiko-2226-off.jpg)](https://raw.githubusercontent.com/fjdiazt/RumbleRosesReX/1af0854a67541f9efa2ad141d2c16351219ab48d/reiko-2226-off.png) | [![Reiko Hinomoto, entrance 2226, 4× wireframe overlay](https://raw.githubusercontent.com/fjdiazt/RumbleRosesReX/1af0854a67541f9efa2ad141d2c16351219ab48d/reiko-2226-wireframe.jpg)](https://raw.githubusercontent.com/fjdiazt/RumbleRosesReX/1af0854a67541f9efa2ad141d2c16351219ab48d/reiko-2226-wireframe.png) |

### Experimental D3D12 graphics

For either disc with or without Title Update 2, choose Native and open **DLSS → Install or repair**. Temporal starts **Off**. Select DLAA or DLAA + DLSS 5 in Settings or F4. Use Auto or Bilinear with matching render and output sizes.

DLAA works without a model. For DLSS 5, supply the RTX 4090 FP16 DLL or the NVIDIA-signed 310.9.16 DLL for RTX 5090. The 4090 path has been tested. RTX 5090 remains unverified. See [graphics support](docs/graphics-support.md) and [setup and fallback](dlss5/README-DLSS5.txt).

### Cheats

Open **Cheats** in launcher Settings or press **F4** in game. Changes save immediately. **Enable cheats** starts on. Turn it off to pause both teams’ cheats while keeping their selections visible and editable.

**Unlock everything**, **Infinite money**, **Infinite time** and **Keep Super Star unlocked** work independently of this switch. Turning Infinite time off after the original time limit can end the match immediately.

Super Star is on by default in launcher Settings. When you enable it and at startup, the launcher backs up valid saves before setting every wrestler’s popularity to 100%.

All cheats work with or without Title Update 2. **Player 1** and **Player 2** each control a whole team, including tag partners and CPU wrestlers.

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
[Build instructions](BUILDING.md) cover the local build command that packages the base game, Title Update 2 and launcher from one commit and verifies the ZIP and DLLs. Publishing uses a separate command, a matching version tag and passing checks. GitHub Actions checks the launcher, free camera and SDK patch on fork main.

The local match probe has input scripts for Tag, Street Fight and Pure Humiliation Match. The virtual controller helper supports live F4 checks. See [contributor instructions](AGENTS.md) for setup and isolated gameplay probes.

## Credits

See [CREDITS.md](CREDITS.md). Third-party licences are in [licenses](licenses).

## Legal

Rumble Roses XX is © Konami. This project is not affiliated with or endorsed by Konami or Microsoft.
No game code, assets or DLC are distributed. Please support official releases.
