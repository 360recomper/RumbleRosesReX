param([Parameter(Mandatory)][string]$Sdk)
$ErrorActionPreference = 'Stop'
$Sdk = (Resolve-Path -LiteralPath $Sdk).Path
$work = New-Item -ItemType Directory -Path (Join-Path $env:TEMP ("rrxx-vfs-" + [guid]::NewGuid().ToString('N')))
Push-Location $work.FullName
try {
    Copy-Item "$Sdk/bin/rexruntime.dll" .
    clang++ -std=c++23 -march=x86-64-v2 -DNDEBUG -D_DLL -D_MT -Xclang --dependent-lib=msvcrt -DREX_PLATFORM_WINDOWS=1 -DSPDLOG_COMPILED_LIB -DSPDLOG_FMT_EXTERNAL -DNOMINMAX -DWIN32_LEAN_AND_MEAN -fno-char8_t "-I$Sdk/include" "$PSScriptRoot/media-vfs.cpp" "$Sdk/lib/rexruntime.lib" "$Sdk/lib/spdlog.lib" "$Sdk/lib/fmt.lib" -o check.exe
    if ($LASTEXITCODE) { throw "VFS test compile failed" }
    & .\check.exe
    if ($LASTEXITCODE) { throw "VFS assertions failed" }
} finally {
    Pop-Location
    Remove-Item -LiteralPath $work.FullName -Recurse -Force
}
