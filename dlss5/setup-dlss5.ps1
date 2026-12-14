# The launcher provides the pinned archive digest independently of the package.
param([Parameter(Mandatory)][string]$Package,
      [Parameter(Mandatory)][ValidatePattern('^[A-Fa-f0-9]{64}$')][string]$ExpectedSha256,
      [Parameter(Mandatory)][string]$Destination,
      [string]$Fp16,[string]$Signed,[string]$LocalFiles,[switch]$NoPause)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem
function Say($t, $c = 'Gray') { Write-Host $t -ForegroundColor $c }
# ---- Pinned downloads (the exact versions the 4K60 setup was tested with) ------------------------------------------
$Files = @(
  @{ Name = 'ReShade_Setup_6.8.0_Addon.exe'; Size = 4318424
     Url  = 'https://reshade.me/downloads/ReShade_Setup_6.8.0_Addon.exe'
     Sha  = 'afe4c8f13048306307983b8b3d41d5bf00a86820440b0e57dea10950e1176445' }
  @{ Name = 'DLSS5-Feeder-1.19.0.zip'; Size = 503554
     Url  = 'https://github.com/jlrouzies-fr/DLSS5-Feeder/releases/download/v1.19.0/DLSS5-Feeder-1.19.0.zip'
     Sha  = '9cc19e28f8fb4e216ea61621fdf6443e207e338ec639979ab335503c75f48f36' }
  @{ Name = 'OptiScaler-NR-v0.8.92.zip'; Size = 130482960
     Url  = 'https://github.com/jlrouzies-fr/OptiScaler-DLSSNR-PreSR-Multipass/releases/download/v0.8.92/OptiScaler-NR-v0.8.92.zip'
     Sha  = '9605352af2378eeb5ef96aedf69c648b36152eea40a388cb5413ca6a408bf728' }
  @{ Name = 'nvngx_dlss.dll'; Size = 58956912
     Url  = 'https://github.com/NVIDIA/DLSS/raw/v310.9.16/lib/Windows_x86_64/rel/nvngx_dlss.dll'
     Sha  = 'd00b5b0ab29c3ca101b70c3a5ecb3a01b7ef33766a3383a28a18623083e6123e' }
  @{ Name = 'ReShade.fxh'
     Url  = 'https://raw.githubusercontent.com/crosire/reshade-shaders/fd0022170615ce0d8162d219bff07232fa6dd84f/Shaders/ReShade.fxh'
     Sha  = '6dabfbbaf968c3871905d2ea17f96572ff7b1cec01310b5d0e5252b66b30174f' }
  @{ Name = 'ReShadeUI.fxh'
     Url  = 'https://raw.githubusercontent.com/crosire/reshade-shaders/fd0022170615ce0d8162d219bff07232fa6dd84f/Shaders/ReShadeUI.fxh'
     Sha  = '78adf672df47460297eb9fe6dd238d2aafa24510b52b84feb1a745dff70eb901' }
  @{ Name = 'DrawText.fxh'
     Url  = 'https://raw.githubusercontent.com/crosire/reshade-shaders/fd0022170615ce0d8162d219bff07232fa6dd84f/Shaders/DrawText.fxh'
     Sha  = 'b79cc4dfb3e98bcf4c06193d00ea7631d74f467f73a4deeeee13e71336d3e680' }
  # GitHub builds this zip on request, so its own hash may change; the files taken from it are checked one by one.
  @{ Name = 'LumeniteFX-f80e98d.zip'
     Url  = 'https://codeload.github.com/umar-afzaal/LumeniteFX/zip/f80e98d716ad72e12af6f7baa727bcfeb4be5094'
     Sha  = $null }
)
$LumeniteFiles = @{
  'Shaders/lumenite_Kernel.fx'                       = '869821002c97ead3424740d747af1972f9869adeb75288166f5ffdfa56b6c8ce'
  'Shaders/include/lumenite_ColorManagement.fxh'     = '116d3c41cd48f7787a2ed87eefc65fb2d9083fc1ab609766a3fbcca3e62649a6'
  'Shaders/include/lumenite_Compute.fxh'             = '736e3f39fc0c48a405c4d10b0d158502009db940e2673ff778e6b919d3c1a55f'
  'Shaders/include/lumenite_Helpers.fxh'             = '8826d613944be27e14095982b20098fff6d45e91c7d4028473c2f5b784c80028'
  'Shaders/include/lumenite_Projections.fxh'         = '709ec414649b74e573ca0f12a5ef25998d332238f7cab14a3d91053c8d388cab'
  'Textures/lumenite_bluenoise256.png'               = '2ad9e5b0bd28ddff569dbd756a551fe8e681b67eb72a83bb027434e1be24122b'
}
function Sha256($p) { (Get-FileHash -Algorithm SHA256 -LiteralPath $p).Hash.ToLower() }

function Get-Verified($f) {
  if (Test-Path -LiteralPath "$PSCommandPath.cancel") {throw 'Cancelled'}
  $p = Join-Path $Dl $f.Name
  if ((Test-Path $p) -and (-not $f.Sha -or (Sha256 $p) -eq $f.Sha)) { Say "  ok (already here)  $($f.Name)"; return $p }
  if ($LocalFiles) {
    Copy-Item -LiteralPath (Join-Path $LocalFiles $f.Name) $p -Force
  } else {
    Say "  downloading        $($f.Name)  ($($f.Url))"
    $curl = Join-Path $env:SystemRoot 'System32\curl.exe'
    if (Test-Path $curl) { & $curl -sSfL --retry 2 -o $p $f.Url; if ($LASTEXITCODE) { throw "download failed: $($f.Url)" } }
    else { Invoke-WebRequest -UseBasicParsing -Uri $f.Url -OutFile $p }
  }
  if ($f.Sha) {
    $h = Sha256 $p
    if ($h -ne $f.Sha) { Remove-Item -LiteralPath $p -Force; throw "$($f.Name): SHA-256 mismatch (got $h, want $($f.Sha)). File deleted." }
    Say "  ok (SHA-256 match) $($f.Name)"
  } else { Say "  ok (downloaded)    $($f.Name) - its files are checked one by one below" }
  return $p
}

# Extracts zip entries whose path ends with $suffix (forward slashes) to $dest. Returns the count.
function Expand-Entries($zipPath, $suffix, $dest, [switch]$Tree, [string]$TreeRoot) {
  $z = [IO.Compression.ZipFile]::OpenRead($zipPath); $n = 0
  try {
    foreach ($e in $z.Entries) {
      $name = $e.FullName -replace '\\', '/'
      if (-not $e.Name) { continue }
      if ($name -match '(^/|:|(^|/)\.\.(/|$))') { throw "Invalid archive path" }
      if ($Tree) {
        $i = $name.IndexOf($TreeRoot); if ($i -lt 0 -or ($i -gt 0 -and $name[$i - 1] -ne '/')) { continue }
        $rel = $name.Substring($i + $TreeRoot.Length); $t = Join-Path $dest ($rel -replace '/', '\')
      } elseif ($name -eq $suffix -or $name.EndsWith('/' + $suffix)) { $t = $dest } else { continue }
      New-Item -ItemType Directory -Force (Split-Path $t) | Out-Null
      [IO.Compression.ZipFileExtensions]::ExtractToFile($e, $t, $true); $n++
    }
  } finally { $z.Dispose() }
  return $n
}

# The ReShade setup exe carries its files as a zip appended to the program. Cut that zip out (find the end-of-
# central-directory record, then where the zip really starts) so .NET can read it.
function Get-AppendedZip($exe, $out) {
  $b = [IO.File]::ReadAllBytes($exe)
  for ($i = $b.Length - 22; $i -ge [Math]::Max(0, $b.Length - 65557); $i--) {
    if ($b[$i] -eq 0x50 -and $b[$i+1] -eq 0x4B -and $b[$i+2] -eq 5 -and $b[$i+3] -eq 6) { break } }
  if ($i -lt 0) { throw 'ReShade setup: no zip found inside' }
  $cdSize = [BitConverter]::ToUInt32($b, $i + 12); $cdOff = [BitConverter]::ToUInt32($b, $i + 16)
  $start = ($i - $cdSize) - $cdOff
  if ($start -lt 0) { throw 'ReShade setup: zip layout not understood' }
  # The zip's own offsets count from its first byte, so the cut-out part is a normal zip.
  $fs = [IO.File]::Create($out); try { $fs.Write($b, [int]$start, $b.Length - [int]$start) } finally { $fs.Dispose() }
}

function Set-IniKey($lines, $section, $key, $value) {
  $in = $false
  for ($i = 0; $i -lt $lines.Count; $i++) {
    if ($lines[$i] -match '^\s*\[(.+)\]') { $in = ($Matches[1] -eq $section); continue }
    if ($in -and $lines[$i] -match "^\s*$([regex]::Escape($key))\s*=") { $lines[$i] = "$key=$value"; return }
  }
  throw "OptiScaler.ini: [$section] $key not found"
}

function Move-GraphicsTree($from,$to) {
  # Windows may briefly hold an extracted executable open during a directory swap.
  for ($i=0; ; $i++) {
    try { [IO.Directory]::Move($from,$to); return }
    catch [UnauthorizedAccessException],[IO.IOException] {
      if ($i -ge 20 -or (Test-Path -LiteralPath $to)) {throw}
      Start-Sleep -Milliseconds 100
    }
  }
}
$Destination=[IO.Path]::GetFullPath($Destination)
if ((Split-Path $Destination -Leaf) -ne 'rrxx-graphics') { throw 'Invalid destination' }
if ((Sha256 $Package) -ne $ExpectedSha256) { throw 'Package hash mismatch' }
$parent=Split-Path $Destination
$previous="$Destination.previous"
$work=$null
$guard=[IO.File]::Open("$Destination.install",'OpenOrCreate','ReadWrite','None')
try {
  foreach ($path in @($Destination,$previous)) {
    if ((Test-Path -LiteralPath $path) -and
        (((Get-Item -LiteralPath $path).Attributes -band [IO.FileAttributes]::ReparsePoint) -or
         [IO.File]::ReadAllText("$path/.lock") -ne 'RRXX graphics v1')) {throw "Unmanaged directory $path"}
  }
  if (!(Test-Path -LiteralPath $Destination) -and (Test-Path -LiteralPath $previous)) {
    Move-GraphicsTree $previous $Destination
  }
  if (Test-Path -LiteralPath $Destination) {
    [IO.File]::Open("$Destination/.lock",'Open','ReadWrite','None').Dispose()
  }
  $work=Join-Path $parent ("rrxx-stage-"+[guid]::NewGuid())
  if (Test-Path -LiteralPath $previous) {
    # A completed swap may have been interrupted before archiving the old tree.
    New-Item -ItemType Directory -Path $work | Out-Null
    Move-GraphicsTree $previous "$work/recovered"
  }
  $payload="$work/payload"
  $D="$payload/client"
  $Host64="$payload/host"
  $Dl="$work/downloads"
  New-Item -ItemType Directory -Path $D,$Host64,"$payload/models/fp16" -Force | Out-Null
  if ((Expand-Entries $Package 'manifest.json' "$work/manifest.json") -ne 1) {throw 'Missing or duplicate manifest'}
  $manifest=Get-Content -LiteralPath "$work/manifest.json" -Raw | ConvertFrom-Json
  if ($manifest.schema -ne 2 -or $manifest.protocol -ne '5252000C' -or
      !$manifest.games.'rumble_roses_xx.exe') {throw 'Incompatible game build'}
  New-Item -ItemType Directory "$payload/games" | Out-Null
  foreach ($entry in $manifest.games.PSObject.Properties) {
    $name=$entry.Name
    if ($name -notmatch '\Arumble_roses_xx(_[a-z0-9_]+)?\.exe\z' -or
        $entry.Value -isnot [string] -or $entry.Value -ne (Sha256 "$parent/game/$name")) {
      throw "Incompatible game build $name"
    }
    [IO.File]::WriteAllText("$payload/games/$name.sha256",$entry.Value.ToUpperInvariant())
  }
  foreach ($file in 'rrxx_graphics.addon64','ReShade.template.ini','ReShadePreset.ini','dlss5-feed-host64.exe') {
    $target=if ($file.EndsWith('.exe')) {$Host64} else {$D}
    if ((Expand-Entries $Package $file "$target/$file") -ne 1) {throw "Missing or duplicate $file"}
    if ($manifest.files.$file -ne (Sha256 "$target/$file")) {throw "Component mismatch $file"}
  }
  # The helper runs outside game/ and cannot resolve its app-local VC runtime there.
  foreach ($dll in 'msvcp140.dll','msvcp140_atomic_wait.dll','vcruntime140.dll','vcruntime140_1.dll') {
    if (Test-Path -LiteralPath "$parent/game/$dll") { Copy-Item -LiteralPath "$parent/game/$dll" $Host64 }
  }
  foreach ($item in @(@('fp16/nvngx_dlssnr.dll',$Fp16),@('nvngx_dlssnr.dll',$Signed))) {
    $name,$source=$item
    $retained = !$source
    if ($retained) {
      $source="$Destination/models/$name"
      if (!(Test-Path -LiteralPath $source)) {continue}
    }
    $file="$work/$([guid]::NewGuid()).dll"
    Copy-Item -LiteralPath $source -Destination $file
    $rejection=$null
    if ($name.StartsWith('fp16/')) {
      if ((Sha256 $file) -ne 'CDFA6C1EC784867182164C7836F324F087B5C9F374D0C9FE46F54999FEABF3ED') { $rejection='FP16 DLL rejected.' }
    } else {
      $sig=Get-AuthenticodeSignature -LiteralPath $file
      $vi=[Diagnostics.FileVersionInfo]::GetVersionInfo($file)
      if ($sig.Status -ne 'Valid' -or $sig.SignerCertificate.GetNameInfo('SimpleName',$false) -ne 'NVIDIA Corporation' -or
          $vi.FileMajorPart -ne 310 -or $vi.FileMinorPart -ne 9 -or $vi.FileBuildPart -ne 16 -or
          $vi.ProductName -ne 'NVIDIA DLSSNR') { $rejection='NVIDIA-signed 310.9.16 DLL required.' }
    }
    if ($rejection) {
      if (!$retained) { throw $rejection }
      Say "Skipped existing $name. $rejection"
      continue
    }
    [IO.File]::Move($file,"$payload/models/$name")
  }
New-Item -ItemType Directory -Force $Dl | Out-Null
$P = @{}; foreach ($f in $Files) { $P[$f.Name] = Get-Verified $f }

# ---- 4. Fill the dlss5 folder ---------------------------------------------------------------------------------------
Say "`nStep 3/3: installing into $D" White
$tmp = Join-Path $Dl 'reshade-files.zip'
Get-AppendedZip $P['ReShade_Setup_6.8.0_Addon.exe'] $tmp
foreach ($n in 'ReShade64.dll', 'ReShade64.json') { if ((Expand-Entries $tmp $n (Join-Path $D $n)) -ne 1) { throw "ReShade setup: $n missing" } }
Remove-Item $tmp
New-Item -ItemType Directory -Force $Host64 | Out-Null
Copy-Item (Join-Path $D 'ReShade64.dll') (Join-Path $Host64 'dxgi.dll') -Force

$feed = $P['DLSS5-Feeder-1.19.0.zip']
$sh = Join-Path $D 'shaders\Shaders'; $tx = Join-Path $D 'shaders\Textures'

$opti = $P['OptiScaler-NR-v0.8.92.zip']
$runtime = Join-Path $Host64 'winmm.dll'
# The Feeder host requires the RRXXTuneV1 export, even for DLAA.
if ((Expand-Entries $Package 'OptiScaler-RRXX.dll' $runtime) -ne 1 -or
      (Sha256 $runtime) -ne $manifest.files.'OptiScaler-RRXX.dll') {throw 'Tuning runtime mismatch'}
if ((Expand-Entries $opti 'OptiScaler.ini' (Join-Path $Host64 'OptiScaler.ini')) -ne 1) { throw 'OptiScaler zip: OptiScaler.ini missing' }
$od = Join-Path $Host64 'OptiScaler'
if ((Expand-Entries $opti '' $od -Tree -TreeRoot 'OptiScaler/') -lt 1) { throw 'OptiScaler folder missing' }
New-Item -ItemType Directory -Force (Join-Path $D 'licenses') | Out-Null
Expand-Entries $opti 'LICENSE' (Join-Path $D 'licenses\OptiScaler-GPL-3.0.txt') | Out-Null
# Tested OptiScaler settings (DLSS-UP-6): DLSS 5 model at half working size, one pass, standard style.
$ini = [Collections.Generic.List[string]](Get-Content (Join-Path $Host64 'OptiScaler.ini'))
foreach ($k in @(@('Upscalers','Dx12Upscaler','dlss'), @('Menu','Scale','1.0'), @('FrameGen','Enabled','false'), @('FrameGen','FGInput','nofg'), @('Log','LogToFile','true'), @('Log','LogLevel','2'),
                 @('DlssNr','Enabled','false'), @('DlssNr','RunBeforeSR','true'), @('DlssNr','Passes','1'),
                 @('DlssNr','TransferStrength','0.8'), @('DlssNr','WorkingScale','0.5'))) { Set-IniKey $ini $k[0] $k[1] $k[2] }
Set-Content -Encoding ascii (Join-Path $Host64 'OptiScaler.ini') $ini

Copy-Item $P['nvngx_dlss.dll'] (Join-Path $Host64 'nvngx_dlss.dll') -Force
New-Item -ItemType Directory -Force $sh,$tx | Out-Null
foreach ($n in 'ReShade.fxh', 'ReShadeUI.fxh', 'DrawText.fxh') { Copy-Item $P[$n] (Join-Path $sh $n) -Force }
foreach ($k in $LumeniteFiles.Keys) {
  $dest = if ($k -like 'Textures/*') { Join-Path $tx (Split-Path $k -Leaf) } else { Join-Path $sh ($k.Substring(8) -replace '/', '\') }
  if ((Expand-Entries $P['LumeniteFX-f80e98d.zip'] $k $dest) -ne 1) { throw "LumeniteFX zip: $k missing" }
  if ((Sha256 $dest) -ne $LumeniteFiles[$k]) { Remove-Item $dest; throw "LumeniteFX $k`: SHA-256 mismatch" }
}
  if ((Expand-Entries $feed 'reshade-shaders/Shaders/DLSS5_Feed.fx' "$sh/DLSS5_Feed.fx") -ne 1) {throw 'Missing feed shader'}
  [IO.File]::Move("$D/ReShade.template.ini","$D/ReShade.ini")
  $rows=foreach ($file in Get-ChildItem "$payload/client","$payload/host" -File -Recurse) {
    (Sha256 $file.FullName).ToUpperInvariant()+' '+$file.FullName.Substring($payload.Length+1).Replace('\','/')
  }
  [IO.File]::WriteAllLines("$payload/manifest.txt",[string[]]$rows)
  [IO.File]::WriteAllText("$payload/.lock",'RRXX graphics v1')
  if (Test-Path -LiteralPath "$PSCommandPath.cancel") {throw 'Cancelled'}
  if (Test-Path -LiteralPath $previous) {throw 'Recovery already present'}
  if (Test-Path -LiteralPath $Destination) {Move-GraphicsTree $Destination $previous}
  try { Move-GraphicsTree $payload $Destination }
  catch {
    if (Test-Path -LiteralPath $previous) {Move-GraphicsTree $previous $Destination}
    throw
  }
  if (Test-Path -LiteralPath $previous) {Move-GraphicsTree $previous "$work/prior"}
  Say 'Graphics setup complete'
} finally {
  $guard.Dispose()
  if ($work -and (Split-Path $work) -eq $parent -and (Split-Path $work -Leaf) -match '^rrxx-stage-[a-f0-9-]{36}$') {
    if (Test-Path -LiteralPath $Dl) { Get-ChildItem -LiteralPath $Dl -File | Remove-Item -ErrorAction SilentlyContinue }
  }
}
