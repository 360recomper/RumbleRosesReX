param([Parameter(Mandatory)][string]$GameBuild, [Parameter(Mandatory)][string]$ShaderTools)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot/../..").Path
$id = "test-$([guid]::NewGuid())"
$zip = "$root/dist/RRXX-Recomp-$id.zip"
$extract = "$root/out/$id"
$package = "$root/build/package.ps1"
dotnet publish "$root/launcher/RRXXLauncher.csproj" -c Release -o "$root/launcher/publish" -v quiet
if ($LASTEXITCODE) { throw 'Launcher publish failed' }
& $package -GameBuild $GameBuild -ShaderTools $ShaderTools -Date $id | Out-Null
$hash = (Get-FileHash $zip).Hash
$failed = $false
try { & $package -GameBuild $GameBuild -ShaderTools "$extract/missing" -Date $id | Out-Null }
catch { $failed = $_.Exception.Message -match 'rrxx_shader_cache' }
if (!$failed -or (Get-FileHash $zip).Hash -ne $hash) { throw 'Missing tools must preserve the ZIP' }
[IO.Compression.ZipFile]::ExtractToDirectory($zip, $extract)
$install = "$extract/RRXX-Recomp-$id"
$game = "$install/game"
foreach ($name in 'rumble_roses_xx.exe','rrxx_prelink.exe','pipelines_seed.bin','dxcompiler.dll','dxil.dll','rrxx_shader_cache.exe','XenosRecomp.exe') {
    $src = if ($name -in 'rrxx_shader_cache.exe','XenosRecomp.exe') { $ShaderTools } else { $GameBuild }
    if ((Get-FileHash "$src/$name").Hash -ne (Get-FileHash "$game/$name").Hash) { throw "Changed $name" }
}
foreach ($file in Get-ChildItem $install -File -Recurse) {
    $path = [IO.Path]::GetRelativePath($install, $file.FullName).Replace('\','/')
    if ($path -match '\.(xex|xexp|pac|iso|wmv)$|^saves/|shader_cache.*\.(bin|stamp)$') { throw "Private file $path" }
    if ($file.Extension -eq '.toml' -and ($path -ne 'game/RumbleRosesReX.toml' -or
        ((Get-Content $file.FullName | Where-Object { $_ -notmatch '^\s*(#|$)' }) -join '') -ne 'resolution_scale = 2')) {
        throw "Non-stock settings in $path"
    }
}
& "$PSScriptRoot/native-shaders.ps1" -Tool "$game/rrxx_shader_cache.exe"
"PASS native package $install"
