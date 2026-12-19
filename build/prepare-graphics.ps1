#Requires -Version 7.3
# Run from a VS x64 developer shell with Clang and Ninja on PATH.
param([string]$Lab="$PSScriptRoot/../out/graphics", [string]$FidelityFX)
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
$root = (Resolve-Path "$PSScriptRoot/..").Path
$Lab = (New-Item -ItemType Directory -Force $Lab).FullName

function Prepare-Source($Name, $Repository, $Commit, $Patch) {
    $dir = Join-Path $Lab $Name
    if (!(Test-Path -LiteralPath $dir)) {
        git init -q $dir
        git -C $dir config core.longpaths true
        git -C $dir remote add origin "https://github.com/$Repository.git"
        git -C $dir fetch --depth 1 origin $Commit
        git -C $dir checkout -q --detach FETCH_HEAD
        if ($Patch -and (Test-Path "$dir/.gitmodules")) {
            git -C $dir -c core.longpaths=true submodule update --init --recursive
        }
    }
    if (!(Test-Path "$dir/.git") -or (git -C $dir rev-parse HEAD) -ne $Commit) {
        throw "Wrong checkout at $dir. Use a fresh graphics directory."
    }
    if (!$Patch) {
        # Only the tracked DLSS SDK headers and library are used.
        git -C $dir diff --exit-code --stat HEAD
        return
    }
    if (Test-Path "$dir/.gitmodules") {
        if (git -C $dir -c core.longpaths=true submodule status --recursive | Where-Object { $_ -match '^[-+U]' }) {
            throw "Missing or mismatched submodule in $dir"
        }
        # Windows checkouts may have materialized cabextract's tracked symlinks.
        $mspack = "$dir/thirdparty/libmspack"
        if ($Name -eq 'rexglue-sdk') {
            foreach ($path in git -C $mspack diff --name-only HEAD) {
                if ($path -notmatch '^cabextract/mspack/([\w.]+)$' -or
                    (git -C $mspack show "HEAD:$path") -ne "../../libmspack/mspack/$($Matches[1])" -or
                    (Get-FileHash "$mspack/$path").Hash -ne (Get-FileHash "$mspack/libmspack/mspack/$($Matches[1])").Hash) {
                    throw "Modified libmspack file $path"
                }
            }
        }
        git -C $dir -c core.longpaths=true diff --exit-code --stat --ignore-submodules=untracked HEAD -- `
            thirdparty external ':(exclude)thirdparty/libmspack'
    }
    $file = Join-Path $root $Patch
    if ($Name -eq 'native') { $file = @($file, (Join-Path $root 'native-patch/japanese-shaders.patch')) }
    # Compare against the expected patched tree without changing the checkout index.
    if (!(git -C $dir status --porcelain --untracked-files=no --ignore-submodules=all)) {
        git -C $dir apply --ignore-space-change $file
    }
    $priorIndex = $env:GIT_INDEX_FILE
    $index = Join-Path $Lab "check-$([guid]::NewGuid()).index"
    try {
        $env:GIT_INDEX_FILE = $index
        git -C $dir read-tree HEAD
        git -C $dir apply --cached --ignore-space-change $file
        git -C $dir diff --exit-code --ignore-cr-at-eol --stat --ignore-submodules=all
    } finally {
        $env:GIT_INDEX_FILE = $priorIndex
        Remove-Item -LiteralPath $index -ErrorAction SilentlyContinue
    }
}

Prepare-Source rexglue-sdk rexglue/rexglue-sdk c94f5ebdcb3c9d1a460ca48e04f9758448f8d518 sdk-patch/rexglue-sdk-v0.10-all-fixes.patch
Prepare-Source native 360recomper/rrxx-native ac5495fcc1503d08b31ff09481eed55adf44cbd2 native-patch/rrxx-sr.patch
Prepare-Source feeder jlrouzies-fr/DLSS5-Feeder 3c09eabcd138a68d144b6cc396a23e6b493eea4d dlss5/feeder-rrxx.patch
Prepare-Source optisrc jlrouzies-fr/OptiScaler-DLSSNR-PreSR-Multipass 57aa64e03c3e6f74903fbd1d550748904cb9fd58 dlss5/optiscaler-rrxx.patch
Prepare-Source DLSS NVIDIA/DLSS 9981c6350dc58c0ce21f024fd65e31e851c31689

$native = "$Lab/native"
$third = "$native/third_party"
if (!(Test-Path "$third/plume") -and !(Test-Path "$third/XenosRecomp")) {
    python -I "$native/tools/rr_fetch_third_party.py"
}
python -I "$native/tools/rr_fetch_third_party.py" --check

# Git for Windows can check out the cabextract symlinks as text files.
$mspack = "$Lab/rexglue-sdk/thirdparty/libmspack"
foreach ($stub in Get-ChildItem "$mspack/cabextract/mspack" -File | Where-Object Length -lt 100) {
    if (!$stub.LinkType -and (Get-Content $stub.FullName -Raw) -match '^\.\./\.\./libmspack/mspack/([\w.]+)$') {
        Copy-Item "$mspack/libmspack/mspack/$($Matches[1])" $stub.FullName
    }
}
& "$PSScriptRoot/build-sdk-release.bat" "$Lab/rexglue-sdk" "$Lab/sdk-build" "$Lab/sdk-install" $FidelityFX

$tools = "$Lab/native-tools"
cmake -S "$third/XenosRecomp" -B "$tools/xenos" -G Ninja -DCMAKE_BUILD_TYPE= -DBUILD_SHARED_LIBS:BOOL=OFF -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_RC_COMPILER=llvm-rc -DCMAKE_C_FLAGS=-O2 "-DCMAKE_CXX_FLAGS=-O2 -g -DREBLUE_RECOMP"
cmake --build "$tools/xenos" --target XenosRecomp
cmake -S "$native/tools/native/shader_extract" -B "$tools/extract" -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_CXX_COMPILER=clang++ "-DRRXX_SC_THIRD_PARTY=$third"
cmake --build "$tools/extract"
Copy-Item "$tools/xenos/XenosRecomp/XenosRecomp.exe","$tools/extract/rrxx_shader_cache.exe" $tools -Force

$feed = "$Lab/feeder"
$ngx = "$feed/external/ngx"
New-Item -ItemType Directory -Force "$ngx/libs" | Out-Null
Copy-Item "$Lab/DLSS/include/*.h" $ngx -Force
Copy-Item "$Lab/DLSS/lib/Windows_x86_64/x64/nvsdk_ngx_d.lib" "$ngx/libs" -Force
Copy-Item "$root/src/graphics/rrxx_tuning.h" "$feed/src" -Force
Copy-Item "$root/src/graphics/rrxx_tuning.h" "$Lab/optisrc/OptiScaler" -Force
& "$feed/host/build-host.bat"
& "$root/tests/graphics/host-contract.ps1" -FeedRoot $feed
'#define VER_BUILD_COMMIT "57aa64e-rrxx"' | Set-Content -Encoding ascii "$lab/optisrc/OptiScaler/resource_build_commit.h"
('#define VER_BUILD_DATE "' + (Get-Date -Format yyyyMMdd_HHmmss) + '"') | Set-Content -Encoding ascii "$lab/optisrc/OptiScaler/resource_build_date.h"
msbuild "$lab/optisrc/OptiScaler.sln" /p:Configuration=Release /p:Platform=x64 /p:PreBuildEventUseInBuild=false /p:PostBuildEventUseInBuild=false /verbosity:minimal
