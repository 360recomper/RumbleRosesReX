# Building from source

Windows 10/11 x64. You need your own `default.xex` from your own copy of the game.

Tools: Visual Studio 2022 Build Tools (C++ workload + Windows SDK), LLVM/Clang, CMake, Ninja, Git, .NET 8 SDK (launcher only).
Edit `build\env.bat` so it points at them.

## Fork build checks

On fork main, GitHub Actions checks the launcher, camera and SDK patch with no game files. Run the full build on a trusted Windows PC with the tools below, Git, Python 3, PowerShell 7.2+ and an SDK that can publish .NET 8. The build uses the current commit. Commit source edits first.

```powershell
# If LLVM isn't in Program Files\LLVM\bin, set $env:RRXX_LLVM_BIN to its bin folder.
$build = ./build/build-fork.ps1 -Assets ../game/assets -WorkRoot "$env:TEMP/RRXX build check"
$build
```

The verified ZIP is at $build.Zip under the private snapshot in source\dist. Compare its SHA-256 with $build.Sha256. A failed invocation returns no package result.

Supply a local assets directory with the base XEX and both TU2 inputs listed below. The script verifies the input hashes before building. It discovers the x64 Visual Studio tools, fetches pinned SDK and renderer sources and builds the shader tools. It runs the two C++ checks locally. Keep the work directory private. It contains game inputs and generated code. Each invocation uses a new output folder. The deps directory is a local cache. Use one job at a time per work directory and a fresh work directory when dependency pins or the SDK patch change. Use `-Jobs 4` (default) to limit compiler parallelism.

### Future fork releases

A push to main or a manual Actions run only performs checks. To prepare a release later, bump both `AppVersion.Launcher` and the project `Version` to the same three-part number above the inherited `1.5.0.3` and any published fork version. Push the reviewed commit to fork main, wait for its push checks to pass, then separately create and push its matching tag. Never tag upstream.

With GitHub CLI authenticated to the fork, set `$tag` to that existing tag (format `vMAJOR.MINOR.PATCH`). From a clean main checkout run this validation command.

```powershell
./build/publish-fork.ps1 -Tag $tag -Assets ../game/assets -WorkRoot "$env:TEMP/RRXX build check"
```

It builds a fresh `RRXX-Recomp-<tag>.zip`, checks the tag, commit, CI, archive and launcher versions, and returns the local result. Only a separate invocation with `-Publish` creates a release. That invocation rebuilds and verifies its own archive. It uploads just the verified ZIP and refuses an existing release.

## 1. SDK (ReXGlue v0.10.0 + our patch)

Rebuild and package `rexruntime.dll` with the SDK patch to include the native
subdivision and wireframe controls in F4.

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

### Title Update 2 variant

The TU2 build uses Media ID `1A6D4362` and the emulated renderer. Put a copy of the base disc's `default.xex` and
the matching `default.xexp` from your TU2 package next to each other under `assets\tu2\`.
ReXGlue applies the sibling patch during codegen. Build it with the same SDK install as the base game.

```bat
build\build-game-release.bat . ..\sdk-install ..\game-build-tu2 codegen tu2
```

The output is `..\game-build-tu2\rumble_roses_xx_tu2.exe`. `rumble_roses_xx_tu2_manifest.toml` holds the TU2 hook
addresses. For local play, use Setup to install the TU2 ZIP in the packaged game folder.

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

Run packaging from a Visual Studio x64 developer prompt for its app-local C++ runtime. For native graphics testing first follow section 4.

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

## Native subdivision tests

Run from the source root with Clang and the Windows SDK on PATH. The tests use
synthetic geometry and require no game files.

```bat
if not exist out mkdir out
clang++ -std=c++23 -O2 -Isrc tests/subdivision/test.cpp src/subdivision/mesh.cpp -o out/subdivision-test.exe
out\subdivision-test.exe
```

## Files this fork changes relative to upstream

`CMakeLists.txt`, `rumble_roses_xx_manifest.toml`, `src/rumble_roses_xx_app.h`, `src/rumble_roses_xx_flags.cpp`,
`src/title_hooks.cpp`, `cmake/rexglue.cmake`. New: `cmake/native_renderer.cmake`, `src/rrxx_native.cpp`, `launcher/`, `sdk-patch/`, `build/`, `licenses/`, `CREDITS.md`, `BUILDING.md`.
The old `patches/rexglue-sdk/0001-...patch` is replaced by `sdk-patch/`.
