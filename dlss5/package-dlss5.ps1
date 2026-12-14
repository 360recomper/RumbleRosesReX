param([Parameter(Mandatory)][string]$Client,
      [Parameter(Mandatory)][string]$GameDirectory,
      [Parameter(Mandatory)][string]$HostExe,
      [Parameter(Mandatory)][string]$Output,
      [Parameter(Mandatory)][string]$OptiScaler,
      [string]$Lab="$PSScriptRoot/../out/graphics",
      [string]$SdkLicense="$Lab/DLSS/LICENSE.txt")
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem
$Client=(Resolve-Path -LiteralPath $Client).Path
$HostExe=(Resolve-Path -LiteralPath $HostExe).Path
$feedRoot=Split-Path (Split-Path $HostExe)
function Check-Binary($file,$tag,[switch]$Peer,[switch]$Optional) {
    $text=[Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($file))
    if (!$text.StartsWith('MZ') -or $text.Contains('RRXX_GRAPHICS_TEST_ONLY') -or (!$Optional -and !$text.Contains($tag))) {
        throw "Unmatched or test binary $file"
    }
    if ($Optional) {return $text.Contains($tag)}
    if ($Peer -and !$text.Contains([string][char]12+[char]0+'RR')) {throw "Wrong Feeder protocol $file"}
}
# Only inspect executables copied into the fresh release stage. Emulated variants have no graphics marker.
$games=[ordered]@{}
foreach ($exe in Get-ChildItem -LiteralPath $GameDirectory -File -Filter 'rumble_roses_xx*.exe') {
    if ($exe.Name -notmatch '\Arumble_roses_xx(_[a-z0-9_]+)?\.exe\z') {throw "Invalid game name $exe"}
    if (Check-Binary $exe.FullName 'RRXX_GRAPHICS_V1' -Optional) {
        $games[$exe.Name]=(Get-FileHash -LiteralPath $exe.FullName).Hash
    }
}
if (!$games.Contains('rumble_roses_xx.exe')) {throw 'Missing graphics-capable base game'}
Check-Binary $Client 'RRXX graphics' -Peer
Check-Binary $HostExe 'RRXX D3D12' -Peer
Check-Binary $HostExe '--luid'
$OptiScaler=(Resolve-Path -LiteralPath $OptiScaler).Path
$exports = dumpbin /nologo /exports $OptiScaler
if ($LASTEXITCODE -or !($exports -match '\sRRXXTuneV1\s*$')) { throw 'OptiScaler lacks RRXXTuneV1' }
$files=[ordered]@{
  'OptiScaler-RRXX.dll'=$OptiScaler
  'OptiScaler-GPL-3.0.txt'="$Lab/optisrc/LICENSE"
  'rrxx_graphics.addon64'=$Client
  'dlss5-feed-host64.exe'=$HostExe
  'ReShade.template.ini'="$PSScriptRoot/templates/ReShade.template.ini"
  'ReShadePreset.ini'="$PSScriptRoot/templates/ReShadePreset.ini"
  'README-DLSS5.txt'="$PSScriptRoot/README-DLSS5.txt"
  'Feeder-MIT.txt'="$feedRoot/LICENSE"
  'NVIDIA-SDK.txt'=$SdkLicense
}
$manifest=[ordered]@{schema=2; protocol='5252000C'; games=$games; files=@{}}
foreach($key in $files.Keys){$manifest.files[$key]=(Get-FileHash -LiteralPath $files[$key]).Hash}
$notice=[IO.File]::ReadAllText("$feedRoot/LICENSE") -replace '(?s)Copyright .*?Permission is hereby',"Copyright (C) 2021 Patrick Mours`r`n`r`nPermission is hereby"
function Write-Entry($name,$value) {
    $writer=[IO.StreamWriter]::new($zip.CreateEntry($name).Open())
    try {$writer.Write($value)} finally {$writer.Dispose()}
}
$zip=[IO.Compression.ZipFile]::Open([IO.Path]::GetFullPath($Output),'Create')
try {
    foreach($key in $files.Keys){
        [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip,$files[$key],$key,'Optimal')|Out-Null
    }
    Write-Entry 'ReShade-MIT.txt' $notice
    Write-Entry 'manifest.json' ($manifest|ConvertTo-Json)
} finally {$zip.Dispose()}
Get-FileHash -LiteralPath $Output
