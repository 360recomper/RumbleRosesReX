param($Lab="$PWD/out/graphics")
$ErrorActionPreference='Stop'
$script="$PWD/dlss5/package-dlss5.ps1"
if (!(Get-Command $script).Parameters.ContainsKey('Client')) {throw 'legacy runtime packager'}
$root="$Lab/package-$([guid]::NewGuid())"
$game="$root/game"
New-Item -ItemType Directory $game | Out-Null
$release="$Lab/game-OFF"
$client="$release/rrxx_graphics.addon64"
$helper="$Lab/feeder/host/dlss5-feed-host64.exe"
$zip="$root/components.zip"
function Reject-Package($c,$h) {
  $bad="$root/bad.zip"
  try { & $script -Client $c -HostExe $h -Output $bad } catch { if(!(Test-Path $bad)){return} }
  throw 'accepted wrong components'
}
Reject-Package "$Lab/game-ON/rrxx_graphics.addon64" $helper
Reject-Package $client "$release/rumble_roses_xx.exe"
& $script -Client $client -HostExe $helper -Output $zip
$expected='rrxx_graphics.addon64','dlss5-feed-host64.exe','manifest.json','ReShade.template.ini','ReShadePreset.ini','README-DLSS5.txt','Feeder-MIT.txt','ReShade-MIT.txt','NVIDIA-SDK.txt'
$z=[IO.Compression.ZipFile]::OpenRead($zip)
try {
  if(Compare-Object $expected $z.Entries.FullName){throw 'unsafe contents'}
  if($z.Entries.FullName -match '(?i)\.dll$|\.bat$|\.log$|[/\\:]'){throw 'foreign files'}
}finally{$z.Dispose()}
Copy-Item "$release/*.dll","$release/rumble_roses_xx.exe" $game
'user save'|Set-Content "$root/save"
'user proxy'|Set-Content "$game/dxgi.dll"
function Baseline {
  (Get-ChildItem "$game/*","$root/save" -File|Get-FileHash).Hash -join ','
}
$before=Baseline
$dest="$root/rrxx-graphics"
$argsSetup=@{Package=$zip; ExpectedSha256=(Get-FileHash $zip).Hash; Destination=$dest; LocalFiles="$PWD/out/discovery/packages"}
& ./dlss5/setup-dlss5.ps1 @argsSetup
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
Copy-Item "$Lab/game-ON/rumble_roses_xx.exe" $game -Force
Reject-Setup
Copy-Item "$release/rumble_roses_xx.exe" $game -Force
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
