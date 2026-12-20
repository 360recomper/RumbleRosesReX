# Rumble Roses XX Recomp changelog

Changes after [v1.5c, `d43dfce`](https://github.com/360recomper/RumbleRosesReX/commit/d43dfcef3e9890d94c5022b4b0f350b15a6f556d).

## v1.8.1

2026-12-20

- **Free camera in the Locker Room:** R3 hid the menu but the view didn't move, with or without Title Update 2. The camera now turns, flies and orbits the wrestler, also while frozen. The room behind her is a flat picture and stays still.
- **Free camera works with Title Update 2.** R3, freeze, frame step, orbit and snapshots now run in both game versions. In v1.8.0 they did nothing with the update installed.
- **Game options work with Title Update 2:** skip or swap entrances, Fantasia entrance, Non-Non, Sebastian and the Customize slider options.
- **Japanese voices work with mods.** A mod that changes the voice bank, such as our mod pack's extra entrance songs, no longer turns off the Japanese voices. The game combines both.

## v1.8.0

2026-12-19

### Merged from Vholf's fork

Everything in the v1.7.0 and v1.6.0 sections below was built by **Vholf** and first released in the fork
[fjdiazt/RumbleRosesReX](https://github.com/fjdiazt/RumbleRosesReX), including pull requests #9 to #18 of this repository.
It is merged here unchanged, except that the launcher's update check, CI and release script point at this repository.
The version numbers below are the fork's own releases.

## v1.7.0 (Vholf's fork)

2026-12-17 · [Download](https://github.com/fjdiazt/RumbleRosesReX/releases/tag/v1.7.0) · [All changes since v1.6.0](https://github.com/fjdiazt/RumbleRosesReX/compare/v1.6.0...v1.7.0)

### New features

- **Infinite time** removes the match time limit in the base game and Title Update 2 (TU2). Elapsed time keeps running. Restoring the limit after it expires can end the match immediately.
- **Team cheats in TU2** now cover health, finishing moves, submission endurance, humiliation, knockouts, pins, reversals and escapes. Each side includes CPU wrestlers and tag partners. [Cheats PR #15](https://github.com/360recomper/RumbleRosesReX/pull/15)

### Improvements

- **Faster loading** runs automatically on supported base and TU2 images. File reads wait less between requests, character and costume loading runs in batches, and the game decompresses supported assets natively. Based on [shengsi0928’s research](https://github.com/shengsi0928/RumbleRosesReX/commit/c4a10924a5a130538d4a0cd0807ff366c26a8662). [Fork PR #1](https://github.com/fjdiazt/RumbleRosesReX/pull/1) · [#2](https://github.com/fjdiazt/RumbleRosesReX/pull/2) · [#3](https://github.com/fjdiazt/RumbleRosesReX/pull/3)
- **Side-by-side team settings** show both players in the launcher and F4. In F4, move left or right to change teams and press **A** to cycle Humiliation gain.
- **Wrestler subdivision** now identifies body and clothing meshes from each model’s materials and skeleton in both game versions. The native renderer reuses geometry, texture coordinates and colors. Unsupported parts keep their original triangles. [Subdivision PR #18](https://github.com/360recomper/RumbleRosesReX/pull/18)

### Build and testing

- Added checks for loading hooks and 18 cheat calls in each generated game build. Extended tests for file loading, decompression and wrestler mesh selection.

## v1.6.0 (Vholf's fork)

2026-12-14 · [Download](https://github.com/fjdiazt/RumbleRosesReX/releases/tag/v1.6.0) · [All changes since the fork split](https://github.com/fjdiazt/RumbleRosesReX/compare/d43dfcef3e9890d94c5022b4b0f350b15a6f556d...v1.6.0)

**Replacement ZIP.** The download changed on release day without a version bump. The replacement adds Japanese native D3D12 support and replaces the shader compiler that Microsoft Defender quarantined in the first ZIP. A local Defender scan found no threats in the replacement. To stay on v1.6.0, download the replacement manually.

### New features

- **Title Update 2** installs from loose files or ZIPs. Setup selects the correct USA or Japanese package, including from multi-region archives. Either renderer can run TU2. Emulated fallback keeps the update active. Remove it in Setup to return to the base game. [PR #9](https://github.com/360recomper/RumbleRosesReX/pull/9)
- **Japanese discs and voices.** Japanese installations default to English menus and Japanese voices. USA installations can import the Japanese voice bank, opening and credits, then switch offline. Native D3D12 builds shaders from the installed disc. Voice changes preserve the cache. [PR #16](https://github.com/360recomper/RumbleRosesReX/pull/16)
- **Free camera and photography** in the base game. Press **R3** in a match, Locker Room or Photo Shoot to orbit, fly, zoom, freeze gameplay or advance one tick. **A** saves a HUD-free Game Snapshot and an optional full-resolution PNG. TU2 uses the Digital Camera from the Shop for match photos. [PR #14](https://github.com/360recomper/RumbleRosesReX/pull/14) · [Demo](https://raw.githubusercontent.com/fjdiazt/RumbleRosesReX/54da9b293ccbb25dd02aa8513dda5ebea360d09f/free-camera.mp4)
- **Game options** in the base game. Skip or swap entrances, use the Fantasia entrance in Queen’s Match, or select Non-Non and Sebastian in Exhibition. Unlock Customize tabs, edit height, extend slider ranges and show extended values on the model. Extreme edits can affect abilities and persist in saves. [PR #13](https://github.com/360recomper/RumbleRosesReX/pull/13)
- **Team cheats** in the base game. Set health, finishing moves, endurance, humiliation, knockout, reversal and escape rules independently for each team. The master switch preserves selections. Per-team finishing moves replace `infinite_special`. Keep Super Star unlocked moved from Saves to Cheats and remains independent of team settings, as do Unlock everything and Infinite money. [PR #15](https://github.com/360recomper/RumbleRosesReX/pull/15)
- **Wrestler subdivision** in Native D3D12. Press **F5** to toggle smoothing and **F4** to select layers, 2×–4× edge divisions, wireframe, FPS or triangle counts. Subdivision starts off. [PR #18](https://github.com/360recomper/RumbleRosesReX/pull/18)
- **Experimental DLAA and DLSS 5** in Native D3D12 on both discs, with or without TU2. Install matching components from the launcher, then switch modes in Settings or F4. Temporal starts off. DLAA works without a model. DLSS 5 requires a separate model DLL. [PR #17](https://github.com/360recomper/RumbleRosesReX/pull/17) · [Graphics support](https://github.com/fjdiazt/RumbleRosesReX/blob/v1.6.0/docs/graphics-support.md)

### Improvements

- **Quick settings** scale automatically with the window and display. Manual scaling ranges from 100% to 300%. **Back + Start** opens and closes F4 in controller mode. [PR #10](https://github.com/360recomper/RumbleRosesReX/pull/10) · [PR #11](https://github.com/360recomper/RumbleRosesReX/pull/11)
- **Launcher updates** now follow this fork. Background blur defaults to off.

### Fixes

- Reset settings survive restarts and later edits. The launcher and F4 agree on 720p and 4× filtering when settings are missing and preserve a saved 8× choice. [PR #12](https://github.com/360recomper/RumbleRosesReX/pull/12)
- F4 retains controller focus when values change. Releasing **Back** first no longer sends **Start** to the game. Switching windows preserves free camera and freeze state.

### Build and testing

- Fixed launcher compilation and smoke tests. Added fork CI checks for the launcher, update feed, camera and SDK patch.
- Added a verified Windows build for the launcher, both game variants, shared runtime, shader tools and matching graphics components. Fixed repeat builds of the standalone shader compiler and FidelityFX paths containing spaces.
- Added isolated match probes for Singles, Tag, Street Fight and Pure Humiliation Match, plus a virtual controller helper for F4.
