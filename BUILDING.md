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

Rebuild older SDK installs with this patch. Free camera needs the input driver to report when a controller disconnects or quick settings takes control.

Windows note: if your clone checks symlinks out as one-line text files, `thirdparty/libmspack/cabextract/mspack/*`
will fail to compile. Copy the real files over the stubs (they live one folder up under `mspack/`).

## 2. Game

Put `default.xex` (from your ISO) into `assets\`, then:

```bat
build\build-game-release.bat . ..\sdk-install ..\game-build codegen
```

Result: `..\game-build\rumble_roses_xx.exe`.

Native renderer (what the release ships): clone https://github.com/360recomper/rrxx-native as `..\native` (next to this
folder), run `python ..\native\tools\rr_fetch_third_party.py`, and configure with
`-DRRXX_NATIVE_RENDERER=ON -DRRXX_NATIVE_HOOKS=ON` (cmake/native_renderer.cmake finds `..\native`). Without it the
game builds with the emulated renderer only.

### Free camera tests

After building the game, run these checks from the repository root. The input test uses the patched runtime and a simulated controller.

```bat
call build\env.bat
clang++ -std=c++23 -Isrc tests\free_camera_test.cpp src\free_camera.cpp -o ..\game-build\free_camera_test.exe
..\game-build\free_camera_test.exe
clang++ -std=c++23 -msse4.1 -D_DLL -D_MT -Xclang --dependent-lib=msvcrt -DNOMINMAX -DWIN32_LEAN_AND_MEAN -DSPDLOG_FMT_EXTERNAL -I..\sdk-install\include tests\input_system_test.cpp ..\sdk-install\lib\rexruntime.lib -o ..\game-build\input_system_test.exe
..\game-build\input_system_test.exe
```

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
