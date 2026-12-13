# Builds release\dist\RRXX-Recomp-<date>\ + .zip from a Release game build and the launcher publish.
# Usage: package.ps1 -GameBuild <base build dir> -Tu2GameBuild <TU2 build dir> [-Date yyyy-MM-dd]
# Ships no game assets, ISO data or mod content.
param(
  [Parameter(Mandatory = $true)][string]$GameBuild,
  [Parameter(Mandatory = $true)][string]$Tu2GameBuild,
  [string]$Date = (Get-Date -Format 'yyyy-MM-dd'),
  [string]$OutputName
)
$ErrorActionPreference = 'Stop'
$rel = Split-Path -Parent $PSScriptRoot
$name = if ($OutputName) { $OutputName } else { "RRXX-Recomp-$Date" }
if ($name -cnotmatch '\ARRXX-Recomp-[A-Za-z0-9._-]+\z' -or $name.EndsWith('.')) { throw 'Invalid package name' }
$out = Join-Path $rel "dist\$name"
$zip = Join-Path $rel "dist\$name.zip"
$baseExe = Join-Path $GameBuild 'rumble_roses_xx.exe'
$tu2Exe = Join-Path $Tu2GameBuild 'rumble_roses_xx_tu2.exe'
foreach ($exe in $baseExe, $tu2Exe) {
  if (-not (Test-Path -LiteralPath $exe -PathType Leaf)) { throw "Game executable missing: $exe" }
}
foreach ($dll in 'rexruntime.dll', 'rexgpu-xenos.dll') {
  $baseHash = (Get-FileHash -LiteralPath (Join-Path $GameBuild $dll)).Hash
  $tu2Hash = (Get-FileHash -LiteralPath (Join-Path $Tu2GameBuild $dll)).Hash
  if ($baseHash -ne $tu2Hash) { throw "Build both executables against the same SDK install ($dll differs)." }
}

$nativeFiles = 'rrxx_shader_cache.exe', 'XenosRecomp.exe', 'rrxx_prelink.exe', 'pipelines_seed.bin'
# Use the same executable marker as the launcher.
$native = [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes((Resolve-Path -LiteralPath $baseExe).Path)).Contains('native: renderer on (')
if ($native) {
  foreach ($file in $nativeFiles + @('dxcompiler.dll', 'dxil.dll')) {
    if (-not (Test-Path -LiteralPath (Join-Path $GameBuild $file) -PathType Leaf)) {
      throw "Native game build is missing $file. Stage the native shader tools before packaging."
    }
  }
}

# Prefer the active Visual Studio toolset, with the original Build Tools path as a fallback.
$crtPath = if ($env:VCToolsRedistDir) {
  Join-Path $env:VCToolsRedistDir 'x64\Microsoft.VC*.CRT'
} else {
  'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Redist\MSVC\*\x64\Microsoft.VC143.CRT'
}
$crt = Get-ChildItem -Path $crtPath -Directory -ErrorAction SilentlyContinue |
  Sort-Object FullName -Descending | Select-Object -First 1
if (-not $crt) { throw 'VC++ x64 redistributable not found. Run packaging from a Visual Studio x64 developer prompt.' }
$runtimeFiles = foreach ($dll in 'msvcp140.dll', 'msvcp140_atomic_wait.dll', 'vcruntime140.dll', 'vcruntime140_1.dll') {
  $source = Join-Path $crt.FullName $dll
  if (-not (Test-Path -LiteralPath $source -PathType Leaf)) { throw "VC++ runtime file missing: $source" }
  $source
}

if (Test-Path $out) { Remove-Item -Recurse -Force $out }
if (Test-Path $zip) { Remove-Item -Force $zip }
New-Item -ItemType Directory -Force "$out\game", "$out\mods", "$out\saves" | Out-Null

# Launcher (self-contained single exe from `dotnet publish -c Release -o publish`)
Copy-Item (Join-Path $rel 'launcher\publish\RRXX Launcher.exe') $out

# Game exe + its runtime DLLs. Refuse dev-build leftovers.
Copy-Item -LiteralPath $baseExe, $tu2Exe -Destination "$out\game"
$files = @('rexruntime.dll','rexgpu-xenos.dll')
if ($native) { $files += $nativeFiles + @('dxcompiler.dll','dxil.dll') }
foreach ($file in $files) {
  Copy-Item -LiteralPath (Join-Path $GameBuild $file) -Destination "$out\game"
}
# App-local VC++ runtime (redistributable), so players don't need the VC++ installer.
Copy-Item -LiteralPath $runtimeFiles -Destination "$out\game"
$bad = Get-ChildItem "$out\game" | Where-Object { $_.Name -match 'rd\.dll$|Tracy' }
if ($bad) { throw "dev DLLs in package: $($bad.Name -join ', ')" }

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
$tracyLicense = Join-Path $out 'licenses\Tracy-dev-only.txt'
if (Test-Path -LiteralPath $tracyLicense) { Remove-Item -LiteralPath $tracyLicense }

Add-Type -AssemblyName System.IO.Compression.FileSystem
[IO.Compression.ZipFile]::CreateFromDirectory($out, $zip, [IO.Compression.CompressionLevel]::Optimal, $true)
Get-ChildItem -Recurse $out | Where-Object { -not $_.PSIsContainer } |
  Select-Object @{n = 'File'; e = { $_.FullName.Substring($out.Length + 1) } }, Length | Format-Table -AutoSize
"ZIP: $zip  ($([math]::Round((Get-Item $zip).Length / 1MB, 1)) MB)"
