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

Put `default.xex` from your ISO into `assets\`. For native D3D12, prepare
[rrxx-native](https://github.com/360recomper/rrxx-native) once in a sibling directory.

```bat
git clone https://github.com/360recomper/rrxx-native ..\native
git -C ..\native checkout ac5495fcc1503d08b31ff09481eed55adf44cbd2
python ..\native\tools\rr_fetch_third_party.py
set "RRXX_NATIVE_ROOT=%CD%\..\native"
```

Keep `RRXX_NATIVE_ROOT` set for both builds. Clear it with `set "RRXX_NATIVE_ROOT="`
for emulated-only builds. Use separate output directories for each variant.

```bat
build\build-game-release.bat . ..\sdk-install ..\game-build codegen
```

Result: `..\game-build\rumble_roses_xx.exe`.

### Title Update 2 variant

The verified USA (`1A6D4362`, TU2 `0.0.2.3`) and Japan (`638D2D9F`, TU2 `0.0.2.1`) pairs produce identical code. Both use one TU2 executable.
Put a copy of the base disc's `default.xex` and
the matching `default.xexp` from your TU2 package next to each other under `assets\tu2\`.
ReXGlue applies the sibling patch during codegen. Build it with the same SDK install as the base game.

```bat
build\build-game-release.bat . ..\sdk-install ..\game-build-tu2 codegen tu2
```

The output is `..\game-build-tu2\rumble_roses_xx_tu2.exe`. `rumble_roses_xx_tu2_manifest.toml` holds the TU2 hook
addresses. Native builds use `src/rr_d3d_names_tu2.h` for D3D calls. Check the map after codegen
with `python tests/tu2_native_map.py "%RRXX_NATIVE_ROOT%" generated/tu2` (Python 3.9+).
For local play, use Setup to install the TU2 ZIP in the packaged game folder.

To test update selection, pass both original disc executables and a ZIP containing the two TU2 packages.
Keep the Media IDs in the ZIP entry paths for the negative tests.

```bat
dotnet run --project tests/Tu2/Tu2.csproj -c Release -- "USA\default.xex" "Japan\default.xex" "TU2.zip"
```

## 3. Launcher and package

Run packaging from a Visual Studio x64 developer prompt for its app-local C++ runtime.

```bat
cd launcher
dotnet publish -c Release -o publish
cd ..
powershell -File build\package.ps1 -GameBuild ..\game-build -Tu2GameBuild ..\game-build-tu2
```

This creates `dist\RRXX-Recomp-<date>.zip` with both PC executables and shared runtime files. Game inputs stay local.
For native-renderer releases, stage `rrxx_shader_cache.exe` and `XenosRecomp.exe` from
`..\native\tools\build-shader-tools.bat` in the base build directory. The native build stages `rrxx_prelink.exe`,
`pipelines_seed.bin` and the DXC DLLs there.

## Files this fork changes relative to upstream

`CMakeLists.txt`, `rumble_roses_xx_manifest.toml`, `src/rumble_roses_xx_app.h`, `src/rumble_roses_xx_flags.cpp`,
`src/title_hooks.cpp`, `cmake/rexglue.cmake`. New: `cmake/native_renderer.cmake`, `src/rrxx_native.cpp`, `launcher/`, `sdk-patch/`, `build/`, `licenses/`, `CREDITS.md`, `BUILDING.md`.
The old `patches/rexglue-sdk/0001-...patch` is replaced by `sdk-patch/`.
