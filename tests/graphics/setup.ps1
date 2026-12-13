param($LocalFiles="$PWD/out/discovery/packages", $Model="$PWD/out/dlss-probe/dx-bridge/game/host64/nvngx_dlssnr.dll")
$ErrorActionPreference = 'Stop'
$root = Join-Path $PWD "out/graphics/check-$([guid]::NewGuid())"
$dest = "$root/rrxx-graphics"
New-Item -ItemType Directory "$root/pkg" -Force | Out-Null
Copy-Item dlss5/templates/ReShade*.ini "$root/pkg"
'client-test' | Set-Content "$root/pkg/rrxx_graphics.addon64"
'host-test' | Set-Content "$root/pkg/dlss5-feed-host64.exe"
Compress-Archive "$root/pkg/*" "$root/check.zip"
$hash = (Get-FileHash "$root/check.zip").Hash
$argsSetup = @{Package="$root/check.zip"; ExpectedSha256=$hash; Destination=$dest; LocalFiles=$LocalFiles; NoPause=$true}
function Install-Test { & ./dlss5/setup-dlss5.ps1 @argsSetup @args }
function Reject-Test {
  $failed=$false
  try { Install-Test @args } catch { $failed=$true }
  if (!$failed) { throw "unexpected setup success" }
  if ((Get-FileHash "$dest/manifest.txt").Hash -ne $script:prior) { throw "lost old install" }
}
Install-Test
if (!(Test-Path "$dest/host/OptiScaler/dlssnr/README.md")) { throw 'missing component tree' }
if (!(Test-Path "$dest/host/nvngx_dlss.dll") -or (Test-Path "$dest/host/nvngx_dlssnr.dll")) {throw 'AA install'}
Install-Test -Fp16 $Model
$prior=(Get-FileHash "$dest/manifest.txt").Hash
Reject-Test -Fp16 "$root/check.zip"
Reject-Test -Signed $Model
[IO.Directory]::Move($dest,"$dest.previous")
Reject-Test -Fp16 "$root/check.zip"
$zip=[IO.Compression.ZipFile]::Open("$root/check.zip",'Update')
try { $zip.CreateEntry('../foreign.exe') | Out-Null } finally { $zip.Dispose() }
$argsSetup.ExpectedSha256=(Get-FileHash "$root/check.zip").Hash
Reject-Test
$argsSetup.ExpectedSha256='0'*64
Reject-Test
$argsSetup.ExpectedSha256=(Get-FileHash "$root/check.zip").Hash
$lock=[IO.File]::Open("$dest/.lock",'Open','Read','Read')
try { Reject-Test } finally { $lock.Dispose() }
if ((Get-FileHash "$dest/models/fp16/nvngx_dlssnr.dll").Hash -ne (Get-FileHash $Model).Hash) {throw 'model'}
$env:TEST_GRAPHICS_ROOT=$dest
& ./out/graphics/tests/policy.exe
if ($LASTEXITCODE) { throw "inventory" }
"offline setup OK"
