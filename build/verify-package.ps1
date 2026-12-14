#requires -Version 7.2
param(
    [Parameter(Mandatory)][string]$Zip,
    [Parameter(Mandatory)][string]$Launcher,
    [Parameter(Mandatory)][string]$GameBuild,
    [Parameter(Mandatory)][string]$Tu2GameBuild
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$expected = @{
    'RRXX Launcher.exe' = $Launcher
    'game/rumble_roses_xx_tu2.exe' = "$Tu2GameBuild\rumble_roses_xx_tu2.exe"
    'README-DLSS5.txt' = "$root/dlss5/README-DLSS5.txt"
    'licenses/OptiScaler-source.zip' = Join-Path (Split-Path (Split-Path $Launcher)) 'OptiScaler-source.zip'
    'README.md' = "$root\README.md"
    'CREDITS.md' = "$root\CREDITS.md"
    'Install-Guide.html' = "$root\guide\index.html"
}
foreach ($name in 'rumble_roses_xx.exe','rexruntime.dll','rexgpu-xenos.dll','rrxx_shader_cache.exe',
    'XenosRecomp.exe','rrxx_prelink.exe','pipelines_seed.bin','dxcompiler.dll','dxil.dll') {
    $expected["game/$name"] = Join-Path $GameBuild $name
}
foreach ($name in 'rexruntime.dll','rexgpu-xenos.dll') {
    if ((Get-FileHash "$Tu2GameBuild\$name").Hash -ne (Get-FileHash "$GameBuild\$name").Hash) {
        throw "Mismatched SDK runtime: $name"
    }
}
foreach ($file in & "$PSScriptRoot\get-vc-runtime.ps1") {
    $expected["game/$([IO.Path]::GetFileName($file))"] = $file
}
foreach ($file in Get-ChildItem "$root\licenses" -File | Where-Object Name -ne 'Tracy-dev-only.txt') {
    $expected["licenses/$($file.Name)"] = $file.FullName
}
foreach ($name in 'rumble_roses_xx.exe','rumble_roses_xx_tu2.exe') {
    $native = [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($expected["game/$name"])).Contains('native: renderer on (')
    if ($native -ne ($name -eq 'rumble_roses_xx.exe')) { throw "Wrong renderer: $name" }
}
$defaults = @'
# Rumble Roses XX Recomp settings.
# Change them in the launcher (Settings tab) or in game (F4).
resolution_scale = 2
'@
$defaults = $defaults.Replace("`r`n","`n")
$prefix = [IO.Path]::GetFileNameWithoutExtension($Zip) + '/'
$archive = [IO.Compression.ZipFile]::OpenRead($Zip)
try {
    $seen = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    foreach ($entry in $archive.Entries) {
        $path = $entry.FullName.Replace('\','/')
        if (!$path.StartsWith($prefix,[StringComparison]::Ordinal) -or !$seen.Add($path)) {
            throw "Wrong root or duplicate: $path"
        }
        $rel = $path.Substring($prefix.Length)
        if ($rel -in 'mods/','saves/' -and !$entry.Length) { continue }
        if ($rel -eq 'game/RumbleRosesReX.toml') {
            $reader = [IO.StreamReader]::new($entry.Open())
            try { $settings = $reader.ReadToEnd() } finally { $reader.Dispose() }
            if ($settings.Replace("`r`n","`n").TrimEnd() -cne $defaults) {
                throw 'Unexpected game settings'
            }
            continue
        }
        if (!$entry.Length -or !$expected.ContainsKey($rel)) { throw "Unexpected package file: $path" }
        $stream = $entry.Open()
        try { $hash = (Get-FileHash -InputStream $stream).Hash } finally { $stream.Dispose() }
        if ($hash -ne (Get-FileHash -LiteralPath $expected[$rel]).Hash) { throw "Hash mismatch: $rel" }
        $expected.Remove($rel)
    }
    if (!$seen.Contains($prefix + 'game/RumbleRosesReX.toml')) { throw 'Missing default settings' }
    if ($expected.Count) { throw "Missing files: $($expected.Keys -join ', ')" }
} finally { $archive.Dispose() }
(Get-FileHash -LiteralPath $Zip).Hash
