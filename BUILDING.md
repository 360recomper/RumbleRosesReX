# Building from source

Windows 10/11 x64. You need your own `default.xex` from your own copy of the game.

Use Visual Studio with the v143 x64 C++ toolset and runtime, Windows SDK, LLVM/Clang, CMake, Ninja, Git, Python 3, PowerShell 7.3+ and .NET 8 SDK.

## Build checks

On main, GitHub Actions checks the launcher, camera and SDK patch with no game files. Run the full build on a trusted Windows PC with the tools below, Git, Python 3, PowerShell 7.3+ and an SDK that can publish .NET 8. The build uses the current commit. Commit source edits first.

```powershell
# If LLVM isn't in Program Files\LLVM\bin, set $env:RRXX_LLVM_BIN to its bin folder.
$build = ./build/build-fork.ps1 -Assets ../game/assets -WorkRoot "$env:TEMP/RRXX build check"
$build
```

The verified ZIP is at $build.Zip under the private snapshot in source\dist. Compare its SHA-256 with $build.Sha256. A failed invocation returns no package result.

For the automated build, supply a local assets directory with the USA base XEX and both TU2 inputs listed below. The script verifies the input hashes before building. It discovers the x64 Visual Studio tools, prepares pinned graphics sources and builds the SDK, native shader tools, Feeder and OptiScaler. It embeds the matching graphics package in the launcher. Temporal starts off. It compares the generated cheat hooks for both games and runs the camera and input tests locally. Keep the work directory private. It contains game inputs and generated code. Each invocation uses a new output folder. The deps directory is a local cache. Use one job at a time per work directory and a fresh work directory when dependency pins or SDK or native patches change. Use `-Jobs 4` (default) to limit compiler parallelism.

### Releases

In [CHANGELOG.md](CHANGELOG.md), move shipped entries from Unreleased to a heading such as `## v1.7.0`. Put the release date and comparison link below the heading so its anchor stays stable. Keep pending work under Unreleased. Group changes by category and omit empty sections.

A push to main or a manual Actions run only performs checks. To prepare a release later, bump both `AppVersion.Launcher` and the project `Version` to the same three-part number above the last published release (and above Vholf's fork releases v1.6.0 and v1.7.0, so the numbers never collide). Push the reviewed commit to main, wait for its push checks to pass, then separately create and push its matching tag.

With GitHub CLI authenticated to the repository, set `$tag` to that existing tag (format `vMAJOR.MINOR.PATCH`). From a clean main checkout run this validation command.

```powershell
./build/publish-fork.ps1 -Tag $tag -Assets ../game/assets -WorkRoot "$env:TEMP/RRXX build check"
```

It builds a fresh `RRXX-Recomp-<tag>.zip`, checks the tag, commit, CI, archive and launcher versions, and returns the local result. Only a separate invocation with `-Publish` creates a release. That invocation rebuilds and verifies its own archive. It uploads just the verified ZIP and refuses an existing release.

Replace the generated GitHub notes with a player-facing summary of that version’s changelog entry. Start with **Install or update** and any upgrade warnings. Follow with **New features**, **Improvements**, **Fixes** and **Known issues** where applicable. Omit earlier changes and empty sections. Link **Full changelog** to the version's heading in CHANGELOG.md on main. Include the published ZIP’s SHA-256. Verify the rendered notes, links and asset digest on GitHub.

## 1. Manual build preparation

Run these steps from the repo root in an x64 Visual Studio developer shell. The automated build above already runs them in its own dependency cache.

```powershell
pwsh -NoProfile -File build/prepare-graphics.ps1
```

Use the resulting SDK for both executables. The patched runtime supplies free camera, subdivision and the F4 graphics controls.

The graphics manifest pairs each staged native game executable with its SHA-256.
Stage additional game variants in the release's game directory before building the component archive.
Emulated executables receive no graphics entry. After updating the game, run Install or repair
to refresh the hashes. The launcher checks the selected game and the runtime checks its own executable.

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
current patch. Native shader extraction uses the verified disc executable to select
the matching startup pack. After staging both discs, set `$Install` to the extracted
release folder and run the checks below.

```powershell
pwsh -File tests/Regional/native-shaders.ps1 -Tool "$Install/game/rrxx_shader_cache.exe"
dotnet run --project tests/Regional -- disc discs-real base media media-real selection
pwsh -File launcher/tests/regional-test.ps1 -Suite Media
pwsh -File tests/run-media-vfs.ps1 -Sdk out\graphics\sdk-install
```

Build the shared executable:

```bat
build\build-game-release.bat . out\graphics\sdk-install ..\game-build codegen
```

Result: `..\game-build\rumble_roses_xx.exe`.

Both release builds include the native D3D12 renderer and graphics client. No separate graphics flag is required.

### Title Update 2 variant

The verified USA (`1A6D4362`, TU2 `0.0.2.3`) and Japan (`638D2D9F`, TU2 `0.0.2.1`) pairs produce identical code. Both use one TU2 executable.
Put a copy of the base disc's `default.xex` and
the matching `default.xexp` from your TU2 package next to each other under `assets\tu2\`.
ReXGlue applies the sibling patch during codegen. Build it with the same SDK install as the base game.

```bat
build\build-game-release.bat . out\graphics\sdk-install ..\game-build-tu2 codegen tu2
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

### Free camera tests

After building the game, run these checks from the repository root. The input test uses the patched runtime and a simulated controller.

```bat
call build\env.bat
clang++ -std=c++23 -Isrc tests\free_camera_test.cpp src\free_camera.cpp -o ..\game-build\free_camera_test.exe
..\game-build\free_camera_test.exe
clang++ -std=c++23 -D_CRT_SECURE_NO_WARNINGS -Isrc tests\voice_merge_test.cpp -o ..\game-build\voice_merge_test.exe
..\game-build\voice_merge_test.exe
clang++ -std=c++23 -msse4.1 -D_DLL -D_MT -Xclang --dependent-lib=msvcrt -DNOMINMAX -DWIN32_LEAN_AND_MEAN -DSPDLOG_FMT_EXTERNAL -Iout\graphics\sdk-install\include tests\input_system_test.cpp out\graphics\sdk-install\lib\rexruntime.lib -o ..\game-build\input_system_test.exe
..\game-build\input_system_test.exe
```

## 3. Launcher and package

From the same developer shell, run

```powershell
pwsh -NoProfile -File build/package.ps1 -GameBuild ..\game-build -Tu2GameBuild ..\game-build-tu2
```

The packager publishes the launcher with the matching graphics components and SHA-256. The archive in `dist` includes the base and TU2 executables, shared runtime, native shader tools, notices and OptiScaler source archive. Game assets and neural models stay local. See [graphics setup](dlss5/README-DLSS5.txt). Diagnostic builds cannot ship.

## Native subdivision tests

Run from the source root with Clang and the Windows SDK on PATH. The tests use
synthetic geometry and require no game files.

```bat
if not exist out mkdir out
clang++ -std=c++23 -O2 -Isrc tests/subdivision/test.cpp src/subdivision/mesh.cpp -o out/subdivision-test.exe
out\subdivision-test.exe
```

For a native D3D12 smoke test, put Reiko and Dixie in their Superstar
outfits at Skyscraper. In F4 select both layers, 2× edge divisions, the
wrestler wireframe overlay and Full statistics. Toggle F5 during play.
Check each wrestler for green interior edges. Each selected layer should
show four times the original triangles on supported pieces. Turn off one
layer at a time and swap the wrestlers. Check that the ring, hair and
rigid accessories keep their original geometry. Repeat with Normal outfits
and a four-wrestler tag match. The HUD combines wrestlers, so use the
overlay to check each one.

## Files this fork changes relative to upstream

`CMakeLists.txt`, `rumble_roses_xx_manifest.toml`, `src/rumble_roses_xx_app.h`, `src/rumble_roses_xx_flags.cpp`,
`src/title_hooks.cpp`, `cmake/rexglue.cmake`. New: `cmake/native_renderer.cmake`, `src/rrxx_native.cpp`, `launcher/`, `sdk-patch/`, `build/`, `licenses/`, `CREDITS.md`, `BUILDING.md`.
The old `patches/rexglue-sdk/0001-...patch` is replaced by `sdk-patch/`.
