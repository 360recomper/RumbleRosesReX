param($LocalFiles="$PWD/out/discovery/packages", $Model="$PWD/out/dlss-probe/dx-bridge/game/host64/nvngx_dlssnr.dll",
      [switch]$StageTest)
$ErrorActionPreference = 'Stop'
$root = Join-Path $PWD "out/graphics/check-$([guid]::NewGuid())"
$dest = "$root/rrxx-graphics"
New-Item -ItemType Directory "$root/pkg" -Force | Out-Null
Copy-Item dlss5/templates/ReShade*.ini "$root/pkg"
'client-test' | Set-Content "$root/pkg/rrxx_graphics.addon64"
$opti="$PWD/out/graphics/optisrc/x64/Release/OptiScaler.dll"
Copy-Item $opti "$root/pkg/OptiScaler-RRXX.dll"
'host-test' | Set-Content "$root/pkg/dlss5-feed-host64.exe"
New-Item -ItemType Directory "$root/game" | Out-Null
$crt='msvcp140.dll','msvcp140_atomic_wait.dll','vcruntime140.dll','vcruntime140_1.dll'
if (!$StageTest) { foreach ($file in $crt) { $file | Set-Content "$root/game/$file" } }
'game-test' | Set-Content "$root/game/rumble_roses_xx.exe"
if ($StageTest) {
  $build="$PWD/out/graphics/game-ON"
  if (!(Select-String -Quiet -LiteralPath "$build/CMakeCache.txt" -Pattern '^RRXX_GRAPHICS_TEST_MODES:BOOL=ON$')) {
    throw 'Expected isolated graphics test build'
  }
  Copy-Item "$build/rumble_roses_xx.exe","$build/*.dll" "$root/game" -Force
  Copy-Item "$build/rrxx_graphics.addon64","$PWD/out/graphics/feeder/host/dlss5-feed-host64.exe" "$root/pkg" -Force
  if (![Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($opti)).Contains('RRXXTuneV1')) {
    throw 'Build OptiScaler with dlss5/optiscaler-rrxx.patch first'
  }
}
$manifest=@{schema=2;protocol='5252000C';games=@{'rumble_roses_xx.exe'=(Get-FileHash "$root/game/rumble_roses_xx.exe").Hash};files=@{}}
foreach($f in Get-ChildItem "$root/pkg" -File){$manifest.files[$f.Name]=(Get-FileHash $f.FullName).Hash}
$manifest|ConvertTo-Json|Set-Content "$root/pkg/manifest.json"
Compress-Archive "$root/pkg/*" "$root/check.zip"
$hash = (Get-FileHash "$root/check.zip").Hash
if ($StageTest) {
  dotnet publish launcher/RRXXLauncher.csproj -c Release -o "$root/test-launcher" "-p:GraphicsPackageSha256=$hash"
  if ($LASTEXITCODE) {throw 'publish failed'}
  Copy-Item "$root/test-launcher/RRXX Launcher.exe" $root
  Rename-Item -LiteralPath "$root/check.zip" -NewName 'TEST-ONLY.zip'
  Write-Output "Private test fixture only. Never distribute $root"
  return
}
$argsSetup = @{Package="$root/check.zip"; ExpectedSha256=$hash; Destination=$dest; LocalFiles=$LocalFiles; NoPause=$true}
function Install-Test { & ./dlss5/setup-dlss5.ps1 @argsSetup @args }
function Reject-Test {
  param([string]$ExpectedMessage)
  $failed=$false
  try { Install-Test @args } catch {
    if ($ExpectedMessage -and $_.Exception.Message -ne $ExpectedMessage) { throw }
    $failed=$true
  }
  if ((Get-FileHash "$dest/models/fp16/nvngx_dlssnr.dll").Hash -ne $priorModel) {throw 'lost model'}
  if (!$failed) { throw "unexpected setup success" }
  if ((Get-FileHash "$dest/manifest.txt").Hash -ne $script:prior) { throw "lost old install" }
}
Install-Test
if (!(Test-Path "$dest/host/OptiScaler/dlssnr/README.md")) { throw 'missing component tree' }
if (!(Test-Path "$dest/host/nvngx_dlss.dll") -or (Test-Path "$dest/host/nvngx_dlssnr.dll")) {throw 'AA install'}
Install-Test -Fp16 $Model
foreach ($file in $crt) {
  if ((Get-Content "$dest/host/$file") -ne $file) { throw "helper missing $file" }
}
'bad retained model' | Set-Content "$dest/models/nvngx_dlssnr.dll"
Install-Test
if (Test-Path "$dest/models/nvngx_dlssnr.dll") {throw 'corrupt retained model installed'}
$priorModel=(Get-FileHash "$dest/models/fp16/nvngx_dlssnr.dll").Hash
$prior=(Get-FileHash "$dest/manifest.txt").Hash
Copy-Item ./dlss5/setup-dlss5.ps1 "$root/setup.ps1"
New-Item "$root/setup.ps1.cancel" -ItemType File | Out-Null
$cancelled=$false
try { & "$root/setup.ps1" @argsSetup } catch { $cancelled=$_.Exception.Message -eq 'Cancelled' }
if (!$cancelled -or (Get-FileHash "$dest/manifest.txt").Hash -ne $prior) {throw 'cancel failed'}
Reject-Test -ExpectedMessage "FP16 DLL rejected." -Fp16 "$root/check.zip"
Reject-Test -ExpectedMessage "NVIDIA-signed 310.9.16 DLL required." -Signed $Model
[IO.Directory]::Move($dest,"$dest.previous")
Reject-Test -ExpectedMessage "FP16 DLL rejected." -Fp16 "$root/check.zip"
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
