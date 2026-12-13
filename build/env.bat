@echo off
rem Load x64 MSVC once. Use VS's CMake/Ninja ahead of unrelated MinGW installs.
if not defined VSINSTALLDIR (
  for /f "tokens=*" %%i in ('"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath') do set "RRXX_VS=%%i"
)
if not defined VSINSTALLDIR call "%RRXX_VS%\VC\Auxiliary\Build\vcvars64.bat" >nul
if not defined VSINSTALLDIR exit /b 1
if /i not "%VSCMD_ARG_TGT_ARCH%"=="x64" exit /b 1
if not defined RRXX_LLVM_BIN set "RRXX_LLVM_BIN=%ProgramFiles%\LLVM\bin"
set "RRXX_CMAKE=%VSINSTALLDIR%Common7\IDE\CommonExtensions\Microsoft\CMake"
set "PATH=%RRXX_LLVM_BIN%;%RRXX_CMAKE%\CMake\bin;%RRXX_CMAKE%\Ninja;%ProgramFiles%\CMake\bin;%PATH%"
if not defined RRXX_JOBS set "RRXX_JOBS=16"
exit /b 0
