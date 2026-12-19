param($Lab="$PWD/out/graphics", $LocalFiles="$PWD/out/discovery/packages")
$ErrorActionPreference='Stop'
$script="$PWD/dlss5/package-dlss5.ps1"
if (!(Get-Command $script).Parameters.ContainsKey('Client')) {throw 'legacy runtime packager'}
if (!(Get-Command $script).Parameters.ContainsKey('OptiScaler')) {throw 'missing tuning runtime parameter'}
$opti="$Lab/optisrc/x64/Release/OptiScaler.dll"
$root="$Lab/package-$([guid]::NewGuid())"
$game="$root/game"
New-Item -ItemType Directory $game | Out-Null
$release="$Lab/game-OFF"
$client="$release/rrxx_graphics.addon64"
$helper="$Lab/feeder/host/dlss5-feed-host64.exe"
$zip="$root/components.zip"
Copy-Item "$release/rumble_roses_xx.exe" $game
$alt="$game/rumble_roses_xx_alt.exe"
Copy-Item "$Lab/game-ON/rumble_roses_xx.exe" $alt
function Reject-Package($c,$h,$runtime=$opti) {
  $bad="$root/bad.zip"
  try { & $script -GameDirectory $game -Client $c -HostExe $h -OptiScaler $runtime -Output $bad } catch { if(!(Test-Path $bad)){return} }
  throw 'accepted wrong components'
}
Reject-Package $client $helper
'MZ RRXX_GRAPHICS_V1 variant' | Set-Content $alt -Encoding ascii
'MZ emulated' | Set-Content "$game/rumble_roses_xx_emu.exe" -Encoding ascii
Reject-Package "$Lab/game-ON/rrxx_graphics.addon64" $helper
Reject-Package $client "$release/rumble_roses_xx.exe"
Reject-Package $client $helper "$root/missing.dll"
$stock=[IO.Compression.ZipFile]::OpenRead("$LocalFiles/OptiScaler-NR-v0.8.92.zip")
try {
  [IO.Compression.ZipFileExtensions]::ExtractToFile($stock.GetEntry('OptiScaler.dll'),"$root/stock.dll")
} finally { $stock.Dispose() }
Reject-Package $client $helper "$root/stock.dll"

# A release cannot depend on the player already having a native shader cache.
New-Item -ItemType Directory "$root/build","$root/out/graphics/native-tools" | Out-Null
Copy-Item ./build/package.ps1 "$root/build"
try {
  & "$root/build/package.ps1" -GameBuild $release -Tu2GameBuild $root
  throw 'accepted missing shader tools'
} catch {
  if ($_.Exception.Message -notmatch 'rrxx_shader_cache\.exe') { throw }
}
& $script -GameDirectory $game -Client $client -HostExe $helper -OptiScaler $opti -Output $zip
$expected='OptiScaler-RRXX.dll','OptiScaler-GPL-3.0.txt','rrxx_graphics.addon64','dlss5-feed-host64.exe','manifest.json','ReShade.template.ini','ReShadePreset.ini','README-DLSS5.txt','Feeder-MIT.txt','ReShade-MIT.txt','NVIDIA-SDK.txt'
$z=[IO.Compression.ZipFile]::OpenRead($zip)
try {
  if(Compare-Object $expected $z.Entries.FullName){throw 'unsafe contents'}
  if(($z.Entries.FullName -cne 'OptiScaler-RRXX.dll') -match '(?i)\.dll$|\.bat$|\.log$|[/\\:]'){throw 'foreign files'}
}finally{$z.Dispose()}
Copy-Item "$release/*.dll" $game
foreach ($crt in 'msvcp140.dll','msvcp140_atomic_wait.dll','vcruntime140.dll','vcruntime140_1.dll') {
  if (!(Test-Path "$game/$crt")) { $crt | Set-Content "$game/$crt" }
}
'user save'|Set-Content "$root/save"
'user proxy'|Set-Content "$game/dxgi.dll"
function Baseline {
  (Get-ChildItem "$game/*","$root/save" -File|Get-FileHash).Hash -join ','
}
$before=Baseline
$dest="$root/rrxx-graphics"
$argsSetup=@{Package=$zip; ExpectedSha256=(Get-FileHash $zip).Hash; Destination=$dest; LocalFiles=$LocalFiles}
& ./dlss5/setup-dlss5.ps1 @argsSetup
foreach ($name in 'rumble_roses_xx.exe','rumble_roses_xx_alt.exe') {
  if ([IO.File]::ReadAllText("$dest/games/$name.sha256") -cne (Get-FileHash "$game/$name").Hash) { throw "Wrong pin $name" }
}
if (Test-Path "$dest/games/rumble_roses_xx_emu.exe.sha256") { throw 'emulated game listed' }
if ((Get-FileHash "$dest/host/winmm.dll").Hash -ne (Get-FileHash $opti).Hash) { throw 'wrong tuning DLL' }
if (!(dumpbin /exports "$dest/host/winmm.dll" | Select-String -SimpleMatch 'RRXXTuneV1')) { throw 'missing tuning export' }
$installed=(Get-FileHash "$dest/manifest.txt").Hash
Copy-Item -LiteralPath $dest -Destination "$dest.previous" -Recurse
& ./dlss5/setup-dlss5.ps1 @argsSetup
if(Test-Path "$dest.previous"){throw 'post-swap recovery blocked'}
[IO.Directory]::Move($dest,"$dest.previous")
& ./dlss5/setup-dlss5.ps1 @argsSetup
if((Get-FileHash "$dest/manifest.txt").Hash -ne $installed){throw 'repair mismatch'}
function Reject-Setup {
  $failed=$false
  try { & ./dlss5/setup-dlss5.ps1 @argsSetup } catch { $failed=$true }
  if(!$failed -or (Get-FileHash "$dest/manifest.txt").Hash -ne $installed){throw 'setup accepted mismatched pair'}
}
Copy-Item "$release/rumble_roses_xx.exe" $alt -Force
Reject-Setup
'MZ RRXX_GRAPHICS_V1 variant' | Set-Content $alt -Encoding ascii
Copy-Item "$Lab/game-ON/rumble_roses_xx.exe" $game -Force
Reject-Setup
Copy-Item "$release/rumble_roses_xx.exe" $game -Force
foreach ($change in 'missing','modified','duplicate') {
  $copy="$root/$change.zip"
  Copy-Item $zip $copy
  $archive=[IO.Compression.ZipFile]::Open($copy,'Update')
  try {
    if ($change -ne 'duplicate') { $archive.GetEntry('OptiScaler-RRXX.dll').Delete() }
    if ($change -ne 'missing') { $archive.CreateEntry('OptiScaler-RRXX.dll') | Out-Null }
  } finally { $archive.Dispose() }
  $argsSetup.Package=$copy
  $argsSetup.ExpectedSha256=(Get-FileHash $copy).Hash
  Reject-Setup
}
$argsSetup.Package=$zip
$z=[IO.Compression.ZipFile]::Open($zip,'Update')
try {
  $z.GetEntry('rrxx_graphics.addon64').Delete()
  $z.CreateEntry('rrxx_graphics.addon64')|Out-Null
}finally{$z.Dispose()}
$argsSetup.ExpectedSha256=(Get-FileHash $zip).Hash
Reject-Setup
[IO.Directory]::Move($dest,"$dest.disabled")
if((Baseline) -ne $before){throw 'base files changed'}
'package tests OK'
