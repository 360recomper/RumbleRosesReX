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
current patch.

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

Build the native shader extractor in a clean checkout of rrxx-native. The patch
selects the startup pack from the disc executable. Leave both filenames intact.
From the game repository in a Visual Studio x64 developer shell, run

```powershell
git -C ../native checkout --detach ac5495fcc1503d08b31ff09481eed55adf44cbd2
$patch = (Resolve-Path native-patch/japanese-shaders.patch).Path
git -C ../native apply --ignore-space-change --check $patch
git -C ../native apply --ignore-space-change $patch
python ../native/tools/rr_fetch_third_party.py
cmake -S ../native/tools/native/shader_extract -B out/native-tools -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build out/native-tools --target rrxx_shader_cache
cmake -S ../native/third_party/XenosRecomp -B out/xenos -G Ninja -DCMAKE_BUILD_TYPE= -DBUILD_SHARED_LIBS:BOOL=OFF -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_RC_COMPILER=llvm-rc -DCMAKE_C_FLAGS=-O2 "-DCMAKE_CXX_FLAGS=-O2 -g -DREBLUE_RECOMP"
cmake --build out/xenos --target XenosRecomp
Copy-Item out/xenos/XenosRecomp/XenosRecomp.exe out/native-tools
# After stage-real, compare both sets of raw shaders without running the translator.
pwsh -File tests/Regional/native-shaders.ps1 -Tool out/native-tools/rrxx_shader_cache.exe
```

## 3. Launcher and package

```bat
cd launcher
dotnet publish -c Release -o publish
cd ..
powershell -File build\package.ps1 -GameBuild ..\game-build -ShaderTools out\native-tools
```

This creates `dist\RRXX-Recomp-<date>.zip`, the same layout as the GitHub release.
Omit -ShaderTools for an Emulated-only game. With both regional exports staged,
check a native package from the repository root in the same developer shell.

```powershell
pwsh -File tests/Regional/native-package.ps1 -GameBuild out/jp-build -ShaderTools out/native-tools
```

In a test install with a verified disc, run the launcher with --shader-cache
twice. Check launcher-native.log for a successful build followed by reuse.
Use --force with --shader-cache to rebuild. The stamp must name only the
installed edition's startup pack. After a Japanese match, pass the fresh
game log to tests/Regional/japan-runtime.ps1 with -RunLog and -RequireNative.

## Files this fork changes relative to upstream

`CMakeLists.txt`, `rumble_roses_xx_manifest.toml`, `src/rumble_roses_xx_app.h`, `src/rumble_roses_xx_flags.cpp`,
`src/title_hooks.cpp`, `generated/rexglue.cmake`. New: `cmake/native_renderer.cmake`, `src/rrxx_native.cpp`, `launcher/`, `sdk-patch/`, `build/`, `licenses/`, `CREDITS.md`, `BUILDING.md`.
The old `patches/rexglue-sdk/0001-...patch` is replaced by `sdk-patch/`.
