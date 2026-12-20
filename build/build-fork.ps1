#requires -Version 7.3
# Run in a dedicated pwsh process. All compilers and tests use a private build tree.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Assets,
    [Parameter(Mandatory)][string]$WorkRoot,
    [ValidateRange(1,64)][int]$Jobs = 4,
    [ValidatePattern('\Av[0-9]+\.[0-9]+\.[0-9]+\z')][string]$PackageTag
)
$ErrorActionPreference = 'Stop'
$repo = Split-Path $PSScriptRoot
$Assets = (Resolve-Path -LiteralPath $Assets).Path
$baseHash = '04271F1E60B7A5E5BE028CAA6073F250003E82B055EABF83D65E5496F5699660'
$inputs = @{
    'default.xex' = $baseHash
    'tu2/default.xex' = $baseHash
    'tu2/default.xexp' = 'E95B624196E630E81505062AEF595E4686E759B0855BD19D869787A39FB8083E'
}
foreach ($file in $inputs.Keys | Sort-Object) {
    $path = Join-Path $Assets $file
    if (!(Test-Path -LiteralPath $path -PathType Leaf)) { throw "Missing input: $file" }
    if ((Get-FileHash -LiteralPath $path).Hash -ne $inputs[$file]) {
        throw "Wrong input hash: $file (expected Media ID 1A6D4362)"
    }
}

$sha = git -C $repo rev-parse --verify HEAD
if ($LASTEXITCODE) { throw 'Cannot identify source commit' }
$WorkRoot = (New-Item -ItemType Directory -Force -Path $WorkRoot).FullName
$run = Join-Path $WorkRoot ($sha.Substring(0,12) + '-' + [guid]::NewGuid().ToString('N').Substring(0,8))
$source = "$run\source"
$deps = "$WorkRoot\deps"
$native = "$deps\native"
$install = "$deps\sdk-install"
$base = "$run\base"
$tu2 = "$run\tu2"
$stage = "$run\release"
New-Item -ItemType Directory $run | Out-Null
New-Item -ItemType Directory -Force $deps | Out-Null
$log = "$run\build.log"
Write-Host "Building $sha. Log: $log"

function Invoke-Tool([string]$Program, [string[]]$Arguments) {
    "== $Program $Arguments" | Add-Content -LiteralPath $log
    & $Program @Arguments *>> $log
    $code = $LASTEXITCODE
    if ($code) {
        Get-Content -LiteralPath $log -Tail 12 | Out-Host
        throw "$Program exited $code. See $log"
    }
}

Invoke-Tool git @('-C',$repo,'archive','--format=zip',"-o","$run\source.zip",$sha)
[IO.Compression.ZipFile]::ExtractToDirectory("$run\source.zip", $source)
New-Item -ItemType Directory "$source\assets\tu2" | Out-Null
foreach ($file in $inputs.Keys) {
    Copy-Item -LiteralPath "$Assets\$file" -Destination "$source\assets\$file"
}

$env:RRXX_JOBS = $Jobs
$environment = & $env:ComSpec /d /c "call ""$source\build\env.bat"" >nul && set"
if ($LASTEXITCODE) { throw 'Visual Studio x64 build environment unavailable' }
foreach ($line in $environment) {
    if ($line -match '^(PATH|INCLUDE|LIB|LIBPATH|VSINSTALLDIR|VCToolsRedistDir|VSCMD_ARG_TGT_ARCH|WindowsSdkDir|WindowsSDKVersion|VCINSTALLDIR|VCToolsInstallDir)=(.*)$') {
        Set-Item "Env:$($Matches[1])" $Matches[2]
    }
}
Get-Command clang,clang++,llvm-rc,llvm-readobj,cmake,ninja,python,dotnet | Out-Null
if ([int]((dotnet --version).Split('.')[0]) -lt 8) { throw 'Install .NET SDK 8 or newer' }
if (!$env:VCToolsRedistDir -or !(Test-Path "$env:VCToolsRedistDir\x64\Microsoft.VC*.CRT")) {
    throw 'Missing VC++ x64 redistributable'
}

$env:CMAKE_BUILD_PARALLEL_LEVEL = $Jobs
$prepare = @('-NoProfile','-File',"$source\build\prepare-graphics.ps1",'-Lab',$deps)
if ($env:RRXX_FIDELITYFX) {
    if ((git -C $env:RRXX_FIDELITYFX rev-parse HEAD) -ne 'eee08db1688ac3d1275a70b728f4a8ba22914213') {
        throw 'Unexpected FidelityFX checkout'
    }
    $prepare += @('-FidelityFX',$env:RRXX_FIDELITYFX)
}
Invoke-Tool pwsh $prepare
$tools = "$deps\native-tools"
# A second configure can pick up xxHash's shared-library default and make fmt.dll mandatory.
$imports = & llvm-readobj --coff-imports "$tools\XenosRecomp.exe"
if ($LASTEXITCODE -or $imports -match 'Name: fmt\.dll') { throw 'Expected XenosRecomp with static fmt' }

$env:RRXX_NATIVE_ROOT = $native
$env:RRXX_FEEDER_ROOT = "$deps\feeder"
Invoke-Tool "$source\build\build-game-release.bat" @($source,$install,$base,'codegen')
Invoke-Tool "$source\build\build-game-release.bat" @($source,$install,$tu2,'codegen','tu2')
Invoke-Tool python @("$source\tests\tu2_cheats.py")
Invoke-Tool python @("$source\tests\tu2_loading.py")
foreach ($test in 'fast_loading', 'bpe') {
    Invoke-Tool clang++ @('-std=c++23',"-I$source\src","$source\tests\${test}_test.cpp",'-o',"$base\${test}_test.exe")
    Invoke-Tool "$base\${test}_test.exe"
}
Copy-Item -LiteralPath "$tools\XenosRecomp.exe","$tools\rrxx_shader_cache.exe" -Destination $base
Invoke-Tool clang++ @('-std=c++23',"-I$source\src","$source\tests\free_camera_test.cpp",
    "$source\src\free_camera.cpp",'-o',"$base\free_camera_test.exe")
Invoke-Tool "$base\free_camera_test.exe"
Invoke-Tool clang++ @('-std=c++23','-D_CRT_SECURE_NO_WARNINGS',"-I$source\src","$source\tests\voice_merge_test.cpp",'-o',"$base\voice_merge_test.exe")
Invoke-Tool "$base\voice_merge_test.exe"
Invoke-Tool clang++ @('-std=c++23','-msse4.1','-D_DLL','-D_MT','-Xclang','--dependent-lib=msvcrt',
    '-DNOMINMAX','-DWIN32_LEAN_AND_MEAN','-DSPDLOG_FMT_EXTERNAL',"-I$install\include",
    "$source\tests\input_system_test.cpp","$install\lib\rexruntime.lib",'-o',"$base\input_system_test.exe")
Invoke-Tool "$base\input_system_test.exe"
$name = if ($PackageTag) { "RRXX-Recomp-$PackageTag" } else { "RRXX-Recomp-check-$($sha.Substring(0,12))" }
$package = @{ GameBuild = $base; Tu2GameBuild = $tu2 }
& "$source\build\package.ps1" @package -OutputName $name -Lab $deps -Stage $stage -SourceRevisionId $sha *>> $log
$launcher = "$stage/launcher/RRXX Launcher.exe"
if ((Get-Item $launcher).VersionInfo.ProductVersion -notlike "*$sha*") { throw 'Launcher source mismatch' }
$zip = "$source\dist\$name.zip"
$digest = & "$source\build\verify-package.ps1" @package -Zip $zip -Launcher $launcher
[pscustomobject]@{
    Commit = $sha
    Source = $source
    BaseBuild = $base
    Tu2Build = $tu2
    Launcher = $launcher
    Zip = $zip
    Sha256 = $digest
}
