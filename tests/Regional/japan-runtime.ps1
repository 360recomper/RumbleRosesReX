param([string]$JpSource = 'out/jp-src', [string]$UsSource = 'out/us-src',
      [string]$Build = 'out/jp-build', [string]$RunLog, [switch]$RequireNative)
$ErrorActionPreference = 'Stop'
if (!(Test-Path "$Build/rumble_roses_xx.exe")) { throw 'Game build missing' }
if (Test-Path "$JpSource/assets/pac/_startup_usa.pac") { throw 'USA contamination' }
if (!(Test-Path "$JpSource/assets/pac/_startup_jpn.pac")) { throw 'Japanese startup pack missing' }
if ((Get-FileHash "$JpSource/assets/default.xex" -Algorithm SHA1).Hash -ne 'f2eaed0952654911835737b87a9d714ebe66329a') { throw 'Wrong Japan executable' }
if ((Get-FileHash "$UsSource/assets/default.xex" -Algorithm SHA1).Hash -ne '78c5df22b3ed4527cc9f8b1f43321a46b62d9ddf') { throw 'Wrong USA executable' }
function Get-GeneratedHashes($source) {
    Get-ChildItem "$source/generated/default" -File | Where-Object Extension -In '.cpp','.h','.inl' |
        ForEach-Object { "$($_.Name):$((Get-FileHash $_.FullName).Hash)" }
}
$jp = @(Get-GeneratedHashes $JpSource)
$us = @(Get-GeneratedHashes $UsSource)
if (!$jp.Count -or (Compare-Object $jp $us)) { throw 'Regional code generation differs' }
if ($RunLog -and !(Select-String -Path $RunLog -Pattern '858C6F4D4DF081F5.*data hooks on' -Quiet)) { throw 'Japanese data hooks disabled' }
if ($RequireNative) {
    if (!$RunLog) { throw 'Native verification needs -RunLog' }
    if (!(Select-String -LiteralPath $RunLog -SimpleMatch 'rrxx native: renderer on (plume D3D12)' -Quiet)) { throw 'Native D3D12 not active' }
    if (!(Select-String -LiteralPath $RunLog -Pattern 'native: shader cache .+ \(317 shaders, [1-9][0-9]* prelinked variants,' -Quiet)) { throw 'Missing native shader load' }
}
"PASS shared game build ($($jp.Count) identical generated files)"
