@echo off
rem Release build of RumbleRosesReX against a Release SDK install.
rem Usage: build-game-release.bat <game source> <sdk install dir> <build dir> [codegen] [tu2]
rem "codegen" runs rexglue codegen first (needs <game source>\assets\default.xex).
setlocal
call "%~dp0env.bat" || exit /b 1
set "SRC=%~f1"
set "SDK=%~2"
set "BLD=%~3"
set "TU2=OFF"
if not defined RRXX_NATIVE_ROOT set "RRXX_NATIVE_ROOT=%SRC%\out\graphics\native"
if not defined RRXX_FEEDER_ROOT set "RRXX_FEEDER_ROOT=%SRC%\out\graphics\feeder"
set NATIVE=-DRRXX_NATIVE_RENDERER=ON -DRRXX_NATIVE_HOOKS=ON -DRRXX_GRAPHICS_TEST_MODES=OFF "-DRRXX_NATIVE_ROOT=%RRXX_NATIVE_ROOT%" "-DRRXX_FEEDER_ROOT=%RRXX_FEEDER_ROOT%"
set "MANIFEST=rumble_roses_xx_manifest.toml"
set "EXE=rumble_roses_xx.exe"
if /i "%~5"=="tu2" (
  if not exist "%SRC%\assets\tu2\default.xexp" (
    echo Missing TU2 input: assets\tu2\default.xexp
    exit /b 1
  )
  set "TU2=ON"
  set "NATIVE=-DRRXX_NATIVE_RENDERER=OFF -DRRXX_NATIVE_HOOKS=OFF"
  set "MANIFEST=rumble_roses_xx_tu2_manifest.toml"
  set "EXE=rumble_roses_xx_tu2.exe"
) else if exist "%SRC%\assets\default.xexp" (
  echo Move the sibling XEX patch out of assets before building the base game.
  exit /b 1
)
rem Strip local folder names from __FILE__ strings baked into the exe.
set "MAP=\"-ffile-prefix-map=%SRC:\=/%=game\" \"-ffile-prefix-map=%SRC%=game\" \"-ffile-prefix-map=%SDK:\=/%=rexglue-sdk\" \"-ffile-prefix-map=%SDK%=rexglue-sdk\" \"-ffile-prefix-map=%BLD:\=/%=build\" \"-ffile-prefix-map=%BLD%=build\""
if /i "%~4"=="codegen" (
  pushd "%SRC%" || exit /b 1
  "%SDK%\bin\rexglue.exe" codegen %MANIFEST% --ignore-stamp || exit /b 1
  popd
)
cmake -S "%SRC%" -B "%BLD%" -G Ninja -DCMAKE_BUILD_TYPE=Release ^
  -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ "-DCMAKE_CXX_FLAGS=%MAP%" ^
  "-DCMAKE_PREFIX_PATH=%SDK%" -DRRXX_TU2=%TU2% %NATIVE% || exit /b 1
cmake --build "%BLD%" -j %RRXX_JOBS% || exit /b 1
echo GAME RELEASE OK: %BLD%\%EXE%
