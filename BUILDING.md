# Building from source

Windows 10/11 x64. You need your own `default.xex` from your own copy of the game.

## Windows x64 release

Use PowerShell 7.3+ in a Visual Studio x64 developer shell with the v143 toolset and runtime,
Windows SDK, LLVM/Clang, CMake, Ninja, Git, Python and .NET 8 SDK on PATH.
Place your own `default.xex` in the assets directory. From the repo root run

```powershell
pwsh -NoProfile -File build/prepare-graphics.ps1
$lab = "$PWD/out/graphics"
build/build-game-release.bat . "$lab/sdk-install" "$lab/game-OFF" codegen
pwsh -NoProfile -File build/package.ps1 -GameBuild "$lab/game-OFF"
```

Preparation fetches pinned sources, applies the SDK, native, Feeder and OptiScaler patches and
builds the shader tools and helper. Pass -FidelityFX with a local source directory to reuse it.
The folder game-OFF means diagnostics are off. Native graphics support is always built with hooks.
The packager creates the matching graphics archive, embeds it and its SHA-256 in the launcher,
and writes dist/RRXX-Recomp-<date>.zip. Keep the included notices and OptiScaler source archive
with the distribution. Model DLLs are supplied by players. See [setup](dlss5/README-DLSS5.txt).

The graphics manifest pairs each staged native game executable with its SHA-256.
Stage additional game variants in the release's game directory before building the component archive.
Emulated executables receive no graphics entry. After updating the game, run Install or repair
to refresh the hashes. The launcher checks the selected game and the runtime checks its own executable.

For development, the win-amd64-release preset uses the same prepared sources.
The following manual SDK instructions are for developers using a custom SDK path.

## 1. SDK (ReXGlue v0.10.0 + our patch)

```bat
git clone https://github.com/rexglue/rexglue-sdk.git
cd rexglue-sdk
git checkout c94f5eb
git submodule update --init --recursive
git apply ..\RumbleRosesReX\sdk-patch\rexglue-sdk-v0.10-all-fixes.patch
cd ..\RumbleRosesReX
build\build-sdk-release.bat ..\rexglue-sdk ..\sdk-build ..\sdk-install
```

`c94f5eb` is the "Release v0.10.0" commit of the SDK. The patch adds the save/file fixes, the mods overlay, the F4 menu
(settings, pad control, saves buttons, backend pick, sharpening), pause on focus loss and the portable `..\saves` / `..\mods` paths.

Windows note: if your clone checks symlinks out as one-line text files, `thirdparty/libmspack/cabextract/mspack/*`
will fail to compile. Copy the real files over the stubs (they live one folder up under `mspack/`).

## Diagnostics

For a separate timing and transport build, configure the release preset with
`-B out/graphics/game-ON -DRRXX_GRAPHICS_TEST_MODES=ON` after preparation and codegen.
Build that directory, then run `pwsh -File tests/graphics/setup.ps1 -StageTest`.
Never distribute that fixture. See [qualification history](docs/graphics-support.md).

## Files this fork changes relative to upstream

`CMakeLists.txt`, `rumble_roses_xx_manifest.toml`, `src/rumble_roses_xx_app.h`, `src/rumble_roses_xx_flags.cpp`,
`src/title_hooks.cpp`, `generated/rexglue.cmake`. New: `cmake/native_renderer.cmake`, `src/rrxx_native.cpp`, `launcher/`, `sdk-patch/`, `build/`, `licenses/`, `CREDITS.md`, `BUILDING.md`.
The old `patches/rexglue-sdk/0001-...patch` is replaced by `sdk-patch/`.
