# Prefer the active Visual Studio toolset, with the original Build Tools path as a fallback.
$crtPath = if ($env:VCToolsRedistDir) {
  Join-Path $env:VCToolsRedistDir 'x64\Microsoft.VC*.CRT'
} else {
  'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Redist\MSVC\*\x64\Microsoft.VC143.CRT'
}
$crt = Get-ChildItem -Path $crtPath -Directory -ErrorAction SilentlyContinue |
  Sort-Object FullName -Descending | Select-Object -First 1
if (-not $crt) { throw 'VC++ x64 redistributable not found. Run packaging from a Visual Studio x64 developer prompt.' }
foreach ($dll in 'msvcp140.dll', 'msvcp140_atomic_wait.dll', 'vcruntime140.dll', 'vcruntime140_1.dll') {
  $source = Join-Path $crt.FullName $dll
  if (-not (Test-Path -LiteralPath $source -PathType Leaf)) { throw "VC++ runtime file missing: $source" }
  $source
}
