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

Put `default.xex` (from your ISO) into `assets\`, then:

```bat
build\build-game-release.bat . ..\sdk-install ..\game-build codegen
```

Result: `..\game-build\rumble_roses_xx.exe`.

Native renderer (what the release ships): clone https://github.com/360recomper/rrxx-native as `..\native` (next to this
folder), run `python ..\native\tools\rr_fetch_third_party.py`, and configure with
`-DRRXX_NATIVE_RENDERER=ON -DRRXX_NATIVE_HOOKS=ON` (cmake/native_renderer.cmake finds `..\native`). Without it the
game builds with the emulated renderer only.

## 3. Launcher and package

For an ordinary build use the commands below. For native graphics testing first follow section 4.

```bat
cd launcher
dotnet publish -c Release -o publish
cd ..
powershell -File build\package.ps1 -GameBuild ..\game-build
```

This creates `dist\RRXX-Recomp-<date>.zip`, the same layout as the GitHub release.

## 4. Optional D3D12 graphics

Use a disposable tree under `out/graphics`. Follow steps 1 and 2 with ReXGlue `c94f5eb` and the full SDK patch, install to `out/graphics/sdk-install`, and use the native checkout below for third-party setup. Keep game data outside distributable packages.

From a developer PowerShell with Clang, Ninja and CMake on PATH, use clean checkouts of [rrxx-native](https://github.com/360recomper/rrxx-native) `ac5495fcc1503d08b31ff09481eed55adf44cbd2` in `native`, [Feeder](https://github.com/jlrouzies-fr/DLSS5-Feeder) `3c09eabcd138a68d144b6cc396a23e6b493eea4d` in `feeder` and [NVIDIA DLSS](https://github.com/NVIDIA/DLSS) `v310.9.16` in `DLSS`, all under `out/graphics`. Apply patches once. Install the SDK headers and x64 import library per Feeder's `external/ngx/README.md`.

```powershell
$lab = "$PWD/out/graphics"
$feed = "$lab/feeder"
git -C "$lab/native" apply --ignore-space-change "$PWD/native-patch/rrxx-sr.patch"
git -C $feed apply "$PWD/dlss5/feeder-rrxx.patch"
& "$feed/host/build-host.bat"
pwsh -NoProfile -File tests/graphics/host-contract.ps1 -FeedRoot $feed
foreach ($test in 'ON','OFF') {
  cmake -S . -B "$lab/game-$test" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ "-DCMAKE_PREFIX_PATH=$lab/sdk-install" "-DRRXX_NATIVE_ROOT=$lab/native" "-DRRXX_FEEDER_ROOT=$feed" -DRRXX_NATIVE_RENDERER=ON -DRRXX_NATIVE_HOOKS=ON -DRRXX_GRAPHICS=ON "-DRRXX_GRAPHICS_TEST_MODES=$test"
  cmake --build "$lab/game-$test" --target rumble_roses_xx rrxx_graphics
}
```

For isolated local testing, `pwsh -NoProfile -File tests/graphics/setup.ps1 -StageTest` creates a fresh test directory with a matching launcher, game and `TEST-ONLY.zip`. Supply your own data in this private copy and follow [setup](dlss5/README-DLSS5.txt). Never ship this fixture. See [qualification](docs/graphics-support.md).

To verify a local release candidate use fresh output paths. The archive pin comes from the launcher build. Without a pin, setup is disabled. Release has no approved modes yet and hides the setup tab. Before any distribution, review the linked SDK terms and bundled notices.

```powershell
$zip = "$lab/components.zip"
pwsh -NoProfile -File dlss5/package-dlss5.ps1 -Client "$lab/game-OFF/rrxx_graphics.addon64" -HostExe "$feed/host/dlss5-feed-host64.exe" -Output $zip
$digest = (Get-FileHash -LiteralPath $zip).Hash
dotnet publish launcher/RRXXLauncher.csproj -c Release -o launcher/publish "-p:GraphicsPackageSha256=$digest"
```

## Files this fork changes relative to upstream

`CMakeLists.txt`, `rumble_roses_xx_manifest.toml`, `src/rumble_roses_xx_app.h`, `src/rumble_roses_xx_flags.cpp`,
`src/title_hooks.cpp`, `generated/rexglue.cmake`. New: `cmake/native_renderer.cmake`, `src/rrxx_native.cpp`, `launcher/`, `sdk-patch/`, `build/`, `licenses/`, `CREDITS.md`, `BUILDING.md`.
The old `patches/rexglue-sdk/0001-...patch` is replaced by `sdk-patch/`.
