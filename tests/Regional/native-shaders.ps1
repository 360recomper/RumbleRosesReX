# Run after tests/Regional stage-real. Keep all extracted shaders private.
param([Parameter(Mandatory)][string]$Tool,
      [string]$Us = 'out/us-src/assets', [string]$Japan = 'out/jp-src/assets')
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $false
$scratch = Join-Path ([IO.Path]::GetTempPath()) "RRXX shaders $([guid]::NewGuid())"
New-Item -ItemType Directory $scratch | Out-Null
function Assert-Extraction($Root, $Pack, $ExpectedExit) {
    $out = Join-Path $scratch ([guid]::NewGuid().ToString())
    $log = & $Tool --extract-only $Root $out 2>&1
    if ($LASTEXITCODE -ne $ExpectedExit) { throw "$Root returned $LASTEXITCODE. $log" }
    $files = @(Get-ChildItem $out -Filter '*.bin' -File -ErrorAction SilentlyContinue | Sort-Object Name)
    if ($ExpectedExit) {
        if ($files.Count) { throw "Unexpected output for $Root" }
        return
    }
    $sources = Get-Content "$out/_sources.txt" -Raw
    $other = if ($Pack -eq '_startup_usa.pac') { '_startup_jpn.pac' } else { '_startup_usa.pac' }
    if (!$files.Count -or !$sources.Contains($Pack) -or $sources.Contains($other)) { throw "Wrong sources for $Pack" }
    Write-Host "$Pack $log"
    foreach ($f in $files) { "$($f.Name) $($f.Length) $((Get-FileHash -LiteralPath $f.FullName).Hash)" }
}
try {
    $a = Assert-Extraction $Us '_startup_usa.pac' 0
    $b = Assert-Extraction $Japan '_startup_jpn.pac' 0
    if (Compare-Object $a $b) { throw 'Regional shader containers differ' }
    foreach ($case in 'wrong-pack','missing-pack','both-packs','unknown-xex','truncated-pack','renamed-usa','renamed-japan') {
        $root = "$scratch/$case"
        New-Item -ItemType Directory "$root/pac" -Force | Out-Null
        Copy-Item "$Japan/default.xex" $root
        if ($case -eq 'renamed-usa') { Copy-Item "$Us/pac/_startup_usa.pac" "$root/pac/_startup_jpn.pac" }
        if ($case -eq 'renamed-japan') {
            Copy-Item "$Us/default.xex" $root -Force
            Copy-Item "$Japan/pac/_startup_jpn.pac" "$root/pac/_startup_usa.pac"
        }
        if ($case -in 'wrong-pack','both-packs') { Copy-Item "$Us/pac/_startup_usa.pac" "$root/pac" }
        if ($case -in 'both-packs','unknown-xex') { Copy-Item "$Japan/pac/_startup_jpn.pac" "$root/pac" }
        if ($case -eq 'unknown-xex') { Add-Content "$root/default.xex" 'changed' }
        if ($case -eq 'truncated-pack') { Set-Content "$root/pac/_startup_jpn.pac" 'PACH' }
        Assert-Extraction $root '' 2
    }
    Write-Host "PASS $($a.Count) identical shader containers and seven invalid inputs"
} finally {
    Remove-Item -LiteralPath $scratch -Recurse -Force
}
