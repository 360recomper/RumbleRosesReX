#Requires -Version 7.3
# Publish a launcher with exactly the components for this game build.
# Usage: package.ps1 -GameBuild <base build dir> -Tu2GameBuild <TU2 build dir> [-Date yyyy-MM-dd]
# Ships no game assets, ISO data or mod content.
param(
  [Parameter(Mandatory = $true)][string]$GameBuild,
  [Parameter(Mandatory = $true)][string]$Tu2GameBuild,
  [string]$Lab = "$PSScriptRoot/../out/graphics",
  [string]$Stage = "$Lab/release-$([guid]::NewGuid())",
  [string]$SourceRevisionId,
  [string]$OutputName,
  [string]$Date = (Get-Date -Format 'yyyy-MM-dd')
)
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
$GameBuild = (Resolve-Path -LiteralPath $GameBuild).Path
if ($Date -notmatch '^\d{4}-\d{2}-\d{2}$') {throw 'Expected yyyy-MM-dd'}
$exe=(Resolve-Path -LiteralPath (Join-Path $GameBuild 'rumble_roses_xx.exe')).Path
if ([Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($exe)).Contains('RRXX_GRAPHICS_TEST_ONLY')) {
  throw 'Test graphics builds cannot ship'
}
if (Get-ChildItem -LiteralPath $GameBuild -File | Where-Object Name -Match '^(dxgi|winmm|d3d12|ReShade.*|nvngx.*|OptiScaler.*)\.dll$') {
  throw 'Remove optional graphics files from the game build'
}
$rel = Split-Path -Parent $PSScriptRoot
$name = if ($OutputName) { $OutputName } else { "RRXX-Recomp-$Date" }
if ($name -cnotmatch '\ARRXX-Recomp-[A-Za-z0-9._-]+\z' -or $name.EndsWith('.')) { throw 'Invalid package name' }
$tools = Join-Path $lab 'native-tools'
$programs = 'rumble_roses_xx.exe','rexruntime.dll','rexgpu-xenos.dll','rrxx_prelink.exe','pipelines_seed.bin','dxcompiler.dll','dxil.dll'
$makers = 'rrxx_shader_cache.exe','XenosRecomp.exe'
foreach ($file in $programs) { Get-Item -LiteralPath "$GameBuild/$file" | Out-Null }
foreach ($file in $makers) { Get-Item -LiteralPath "$tools/$file" | Out-Null }
$tu2Exe = (Get-Item -LiteralPath "$Tu2GameBuild/rumble_roses_xx_tu2.exe").FullName
foreach ($binary in $exe, $tu2Exe) {
  if (![Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($binary)).Contains('native: renderer on (')) {
    throw "Native renderer missing from $binary"
  }
}
foreach ($dll in 'rexruntime.dll', 'rexgpu-xenos.dll') {
  if ((Get-FileHash -LiteralPath "$GameBuild/$dll").Hash -ne (Get-FileHash -LiteralPath "$Tu2GameBuild/$dll").Hash) {
    throw "Build both executables against the same SDK install ($dll differs)."
  }
}
$runtimeFiles = & "$PSScriptRoot/get-vc-runtime.ps1"

New-Item -ItemType Directory $stage | Out-Null
$out = Join-Path $stage $name
$zip = Join-Path $rel "dist\$name.zip"
New-Item -ItemType Directory -Force "$rel/dist" | Out-Null
New-Item -ItemType Directory -Force "$out\game", "$out\mods", "$out\saves" | Out-Null
foreach ($file in $programs) { Copy-Item -LiteralPath "$GameBuild/$file" "$out/game" }
foreach ($file in $makers) { Copy-Item -LiteralPath "$tools/$file" "$out/game" }
Copy-Item -LiteralPath $tu2Exe -Destination "$out/game"
Copy-Item -LiteralPath $runtimeFiles -Destination "$out/game"
$bad = Get-ChildItem "$out\game" | Where-Object { $_.Name -match 'rd\.dll$|Tracy' }
if ($bad) { throw "dev DLLs in package: $($bad.Name -join ', ')" }

$components = "$stage/components.zip"
& "$rel/dlss5/package-dlss5.ps1" -Client "$GameBuild/rrxx_graphics.addon64" -Output $components -GameDirectory "$out/game" -Lab $Lab `
    -HostExe "$lab/feeder/host/dlss5-feed-host64.exe" -OptiScaler "$lab/optisrc/x64/Release/OptiScaler.dll"
$pin = (Get-FileHash -LiteralPath $components).Hash
dotnet publish "$rel/launcher/RRXXLauncher.csproj" -c Release -o "$stage/launcher" `
    "-p:SourceRevisionId=$SourceRevisionId" "-p:GraphicsPackagePath=$components" "-p:GraphicsPackageSha256=$pin"
Copy-Item "$stage/launcher/RRXX Launcher.exe" $out

# Default settings: no paths (the exe uses ..\saves and ..\mods when they exist), no gpu_backend (F4 owns it).
@'
# Rumble Roses XX Recomp settings.
# Change them in the launcher (Settings tab) or in game (F4).
resolution_scale = 2
'@ | Set-Content -Encoding ascii "$out\game\RumbleRosesReX.toml"

# Docs + licences
# MODS.md is the internal change log (names imported content): it stays out of the exe release.
foreach ($f in 'README.md', 'CREDITS.md') { Copy-Item (Join-Path $rel $f) $out }
Copy-Item (Join-Path $rel 'guide\index.html') "$out\Install-Guide.html"   # illustrated install guide
Copy-Item -Recurse (Join-Path $rel 'licenses') "$out\licenses"
if (Test-Path "$out\licenses\Tracy-dev-only.txt") { Remove-Item "$out\licenses\Tracy-dev-only.txt" }

# Ship the pinned OptiScaler sources, local changes and build recipe with the binary.
$source = "$stage/OptiScaler"
New-Item -ItemType Directory $source | Out-Null
git -C "$lab/optisrc" archive --format=zip "--output=$source/source.zip" HEAD -- . ':(exclude)*.dll' ':(exclude)*.exe'
Copy-Item "$lab/optisrc/LICENSE","$rel/dlss5/optiscaler-rrxx.patch","$rel/src/graphics/rrxx_tuning.h","$rel/build/prepare-graphics.ps1" $source
Copy-Item "$lab/optisrc/OptiScaler/resource_build_*.h" $source
Copy-Item "$rel/dlss5/README-DLSS5.txt" $out
Add-Type -AssemblyName System.IO.Compression.FileSystem
[IO.Compression.ZipFile]::CreateFromDirectory($source, "$stage/OptiScaler-source.zip")
Copy-Item -LiteralPath "$stage/OptiScaler-source.zip" -Destination "$out/licenses"
[IO.Compression.ZipFile]::CreateFromDirectory($out, "$stage/$name.zip", [IO.Compression.CompressionLevel]::Optimal, $true)
[IO.File]::Move("$stage/$name.zip", $zip, $true)
Get-ChildItem -Recurse $out | Where-Object { -not $_.PSIsContainer } |
  Select-Object @{n = 'File'; e = { $_.FullName.Substring($out.Length + 1) } }, Length | Format-Table -AutoSize
"ZIP: $zip  ($([math]::Round((Get-Item $zip).Length / 1MB, 1)) MB)"
