#requires -Version 7.2
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Tag,
    [Parameter(Mandatory)][string]$Assets,
    [Parameter(Mandatory)][string]$WorkRoot,
    [switch]$Publish
)
$ErrorActionPreference = 'Stop'
$repo = '360recomper/RumbleRosesReX'
$root = Split-Path $PSScriptRoot
$verify = "$PSScriptRoot\verify-release.ps1"
if ($Tag -cnotmatch '\Av[0-9]+\.[0-9]+\.[0-9]+\z') { throw 'Expected vMAJOR.MINOR.PATCH' }
$sha = git -C $root rev-parse --verify HEAD
if ($LASTEXITCODE) { throw 'Missing HEAD' }

function Get-ReleaseState {
    $branch = git -C $root branch --show-current
    if ($LASTEXITCODE -or $branch -cne 'main') { throw 'Run from main' }
    git -C $root diff --quiet $sha --
    if ($LASTEXITCODE) { throw 'Tracked source differs from the requested commit' }
    $code = Get-Content "$root\launcher\AppVersion.cs" -Raw
    if ($code -notmatch 'const string Launcher = "([\d.]+)"') { throw 'Missing launcher version' }
    $launcher = $Matches[1]
    $project = [xml](Get-Content "$root\launcher\RRXXLauncher.csproj" -Raw)
    $refs = git ls-remote "https://github.com/$repo.git" refs/heads/main "refs/tags/$Tag" "refs/tags/$Tag^{}"
    if ($LASTEXITCODE) { throw 'Cannot check published refs' }
    $ids = @{}
    foreach ($row in $refs) {
        $hash, $ref = $row.Split([char]9)
        $ids[$ref] = $hash
    }
    $releases = gh api --hostname github.com "repos/$repo/releases?per_page=100" --paginate --slurp
    if ($LASTEXITCODE) { throw 'Cannot list fork releases' }
    $latest = [version]'1.5.0.3'
    $existing = $false
    foreach ($page in ($releases | ConvertFrom-Json -NoEnumerate)) {
        foreach ($release in $page) {
            if ($release.tag_name -eq $Tag) { $existing = $true }
            if (!$release.draft) {
                $number = [version]($release.tag_name -replace '^v','')
                if ($number -gt $latest) { $latest = $number }
            }
        }
    }
    $runs = gh api --hostname github.com "repos/$repo/actions/workflows/fork-checks.yml/runs?event=push&branch=main&per_page=1"
    if ($LASTEXITCODE) { throw 'Cannot check fork CI' }
    $run = ($runs | ConvertFrom-Json).workflow_runs[0]
    @{
        Tag = $Tag
        Launcher = $launcher
        Project = $project.Project.PropertyGroup.Version
        Latest = $latest.ToString()
        Head = $sha
        Main = $ids['refs/heads/main']
        Tagged = $ids["refs/tags/$Tag^{}"] ?? $ids["refs/tags/$Tag"]
        RunSha = $run.head_sha
        Conclusion = if ($run.status -eq 'completed') { $run.conclusion } else { 'pending' }
        Existing = $existing
    }
}

$state = Get-ReleaseState
$null = & $verify @state -Preflight
$build = & "$PSScriptRoot\build-fork.ps1" -Assets $Assets -WorkRoot $WorkRoot -PackageTag $Tag
if ($build.Commit -ne $sha) { throw 'Commit changed during build' }
$state = Get-ReleaseState
$state.FileVersion = (Get-Item -LiteralPath $build.Launcher).VersionInfo.FileVersion
$state.ExpectedHash = $build.Sha256
$state.ActualHash = (Get-FileHash -LiteralPath $build.Zip).Hash
$null = & $verify @state
if ($Publish) {
    gh release create $Tag $build.Zip --repo "github.com/$repo" --verify-tag --generate-notes
    if ($LASTEXITCODE) { throw 'Release creation failed. Check GitHub before retrying.' }
}
$build
