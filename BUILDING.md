# Building from source

Windows 10/11 x64. You need your own `default.xex` from your own copy of the game.

Tools: Visual Studio 2022 Build Tools (C++ workload + Windows SDK), LLVM/Clang, CMake, Ninja, Git, .NET 8 SDK (launcher only).
Edit `build\env.bat` so it points at them.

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

## 2. Game

Put the original USA or Japanese `default.xex` from your ISO into `assets\`. Both
verified releases generate the same guest code. To check a release, export two
clean source trees into `out/us-src` and `out/jp-src`. Set `RRXX_US_ISO` and
`RRXX_JP_ISO` locally, then run `dotnet run --project tests/Regional -- stage-real`.
Run codegen in each copy with the same SDK and manifest. After building, run
`pwsh -File tests/Regional/japan-runtime.ps1 -Build <build dir>` to compare the
generated sources and check the original game files. Add `-RunLog <game log>` to
verify the Japanese executable passed the runtime hook check.

With both ISO variables set, run the regional checks from the repo root.
The VFS test needs a Visual Studio developer shell and a rebuilt SDK with the
current patch. The Japanese edition uses the emulated renderer because native
shader extraction depends on the USA startup pack.

```powershell
dotnet run --project tests/Regional -- disc discs-real base media media-real selection
pwsh -File launcher/tests/regional-test.ps1 -Suite Media
pwsh -File tests/run-media-vfs.ps1 -Sdk ..\sdk-install
```

Build the shared executable:

```bat
build\build-game-release.bat . ..\sdk-install ..\game-build codegen
```

Result: `..\game-build\rumble_roses_xx.exe`.

Native renderer (what the release ships): clone https://github.com/360recomper/rrxx-native as `..\native` (next to this
folder), run `python ..\native\tools\rr_fetch_third_party.py`, and configure with
`-DRRXX_NATIVE_RENDERER=ON -DRRXX_NATIVE_HOOKS=ON` (cmake/native_renderer.cmake finds `..\native`). Without it the
game builds with the emulated renderer only.

## 3. Launcher and package

```bat
cd launcher
dotnet publish -c Release -o publish
cd ..
powershell -File build\package.ps1 -GameBuild ..\game-build
```

This creates `dist\RRXX-Recomp-<date>.zip`, the same layout as the GitHub release.

## Files this fork changes relative to upstream

`CMakeLists.txt`, `rumble_roses_xx_manifest.toml`, `src/rumble_roses_xx_app.h`, `src/rumble_roses_xx_flags.cpp`,
`src/title_hooks.cpp`, `generated/rexglue.cmake`. New: `cmake/native_renderer.cmake`, `src/rrxx_native.cpp`, `launcher/`, `sdk-patch/`, `build/`, `licenses/`, `CREDITS.md`, `BUILDING.md`.
The old `patches/rexglue-sdk/0001-...patch` is replaced by `sdk-patch/`.
