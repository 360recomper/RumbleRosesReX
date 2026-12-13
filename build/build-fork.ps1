#requires -Version 7.2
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
$sdk = "$deps\sdk"
$native = "$deps\native"
$install = "$deps\install"
$base = "$run\base"
$tu2 = "$run\tu2"
$pub = "$source\launcher\publish"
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

function Initialize-Checkout($Dir, $RepoName, $Commit) {
    if (!(Test-Path "$Dir\.git")) {
        Invoke-Tool git @('clone','--no-checkout',"https://github.com/$RepoName.git",$Dir)
        Invoke-Tool git @('-C',$Dir,'checkout','--detach',$Commit)
    }
    if ((git -C $Dir rev-parse HEAD) -ne $Commit) { throw "Unexpected dependency at $Dir. Use a fresh WorkRoot." }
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

Initialize-Checkout $sdk 'rexglue/rexglue-sdk' 'c94f5ebdcb3c9d1a460ca48e04f9758448f8d518'
Invoke-Tool git @('-C',$sdk,'submodule','update','--init','--recursive','--jobs',$Jobs)
$patch = "$source\sdk-patch\rexglue-sdk-v0.10-all-fixes.patch"
git -C $sdk apply --reverse --check $patch 2>> $log
if ($LASTEXITCODE) { Invoke-Tool git @('-C',$sdk,'apply',$patch) }
# Git for Windows may check out libmspack symlinks as short text files.
$mspack = "$sdk\thirdparty\libmspack"
foreach ($stub in Get-ChildItem "$mspack\cabextract\mspack" -File) {
    $real = "$mspack\libmspack\mspack\$($stub.Name)"
    if (!$stub.LinkType -and $stub.Length -lt 100 -and (Test-Path $real)) {
        Copy-Item -LiteralPath $real -Destination $stub.FullName -Force
    }
}
$sdkArgs = @($sdk,"$deps\sdk-build",$install)
if ($env:RRXX_FIDELITYFX) {
    if ((git -C $env:RRXX_FIDELITYFX rev-parse HEAD) -ne 'eee08db1688ac3d1275a70b728f4a8ba22914213') {
        throw 'Unexpected FidelityFX checkout'
    }
    $sdkArgs += $env:RRXX_FIDELITYFX
}
Invoke-Tool "$source\build\build-sdk-release.bat" $sdkArgs

Initialize-Checkout $native '360recomper/rrxx-native' 'ac5495fcc1503d08b31ff09481eed55adf44cbd2'
$fetch = @('-I',"$native\tools\rr_fetch_third_party.py")
$tp = "$native\third_party"
if (!(Test-Path "$tp\plume\.git") -or !(Test-Path "$tp\XenosRecomp\.git")) {
    Invoke-Tool python $fetch
}
Invoke-Tool python ($fetch + '--check')
$xenos = "$deps\xenos"
$extract = "$deps\extract"
Invoke-Tool cmake @('-S',"$tp\XenosRecomp",'-B',$xenos,'-G','Ninja','-DCMAKE_BUILD_TYPE=','-DBUILD_SHARED_LIBS:BOOL=OFF',
    '-DCMAKE_C_COMPILER=clang','-DCMAKE_CXX_COMPILER=clang++','-DCMAKE_RC_COMPILER=llvm-rc',
    '-DCMAKE_C_FLAGS=-O2','-DCMAKE_CXX_FLAGS=-O2 -g -DREBLUE_RECOMP')
Invoke-Tool cmake @('--build',$xenos,'--target','XenosRecomp','-j',$Jobs)
Invoke-Tool cmake @('-S',"$native\tools\native\shader_extract",'-B',$extract,'-G','Ninja',
    '-DCMAKE_BUILD_TYPE=RelWithDebInfo','-DCMAKE_CXX_COMPILER=clang++',"-DRRXX_SC_THIRD_PARTY=$tp")
Invoke-Tool cmake @('--build',$extract,'-j',$Jobs)

# A second configure can pick up xxHash's shared-library default and make fmt.dll mandatory.
$imports = & llvm-readobj --coff-imports "$xenos\XenosRecomp\XenosRecomp.exe"
if ($LASTEXITCODE -or $imports -match 'Name: fmt\.dll') { throw 'Expected XenosRecomp with static fmt' }

$env:RRXX_NATIVE_ROOT = $native
Invoke-Tool "$source\build\build-game-release.bat" @($source,$install,$base,'codegen')
Invoke-Tool "$source\build\build-game-release.bat" @($source,$install,$tu2,'codegen','tu2')
Copy-Item -LiteralPath "$xenos\XenosRecomp\XenosRecomp.exe","$extract\rrxx_shader_cache.exe" -Destination $base
Invoke-Tool dotnet @('publish',"$source\launcher\RRXXLauncher.csproj",'-c','Release','-o',$pub,"-p:SourceRevisionId=$sha")
$launcher = "$pub\RRXX Launcher.exe"
if ((Get-Item $launcher).VersionInfo.ProductVersion -notlike "*$sha*") { throw 'Launcher source mismatch' }

Invoke-Tool clang++ @('-std=c++23',"-I$source\src","$source\tests\free_camera_test.cpp",
    "$source\src\free_camera.cpp",'-o',"$base\free_camera_test.exe")
Invoke-Tool "$base\free_camera_test.exe"
Invoke-Tool clang++ @('-std=c++23','-msse4.1','-D_DLL','-D_MT','-Xclang','--dependent-lib=msvcrt',
    '-DNOMINMAX','-DWIN32_LEAN_AND_MEAN','-DSPDLOG_FMT_EXTERNAL',"-I$install\include",
    "$source\tests\input_system_test.cpp","$install\lib\rexruntime.lib",'-o',"$base\input_system_test.exe")
Invoke-Tool "$base\input_system_test.exe"
$name = if ($PackageTag) { "RRXX-Recomp-$PackageTag" } else { "RRXX-Recomp-check-$($sha.Substring(0,12))" }
$package = @{ GameBuild = $base; Tu2GameBuild = $tu2 }
& "$source\build\package.ps1" @package -OutputName $name *>> $log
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
