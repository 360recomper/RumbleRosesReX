#requires -Version 7.2
# Pure validation shared by the pre-build check and the final upload gate.
param(
    [string]$Tag, [string]$Launcher, [string]$Project, [string]$Latest,
    [string]$Head, [string]$Main, [string]$Tagged, [string]$RunSha,
    [string]$Conclusion, [bool]$Existing,
    [string]$FileVersion, [string]$ExpectedHash, [string]$ActualHash,
    [switch]$Preflight
)
$ErrorActionPreference = 'Stop'
function ConvertTo-FileVersion([version]$Number) {
    [version]::new($Number.Major, $Number.Minor, [Math]::Max(0, $Number.Build), [Math]::Max(0, $Number.Revision))
}

if ($Tag -cnotmatch '\Av((?:0|[1-9][0-9]*)(?:\.(?:0|[1-9][0-9]*)){2})\z') {
    throw 'Expected vMAJOR.MINOR.PATCH'
}
$version = ConvertTo-FileVersion $Matches[1]
if ($version -le [version]'1.5.0.3' -or !$Latest -or $version -le (ConvertTo-FileVersion $Latest)) {
    throw 'Version must be newer than v1.5.0.3 and all published fork versions'
}
if (!$Launcher -or !$Project -or (ConvertTo-FileVersion $Launcher) -ne $version -or
    (ConvertTo-FileVersion $Project) -ne $version) { throw 'Launcher and project versions must match the tag' }
if ($Existing) { throw 'A release already exists for this tag' }
if ($Head -notmatch '\A[a-f0-9]{40}\z' -or $Head -ne $Main -or $Head -ne $Tagged) {
    throw 'Tag and fork main must point to this commit'
}
if ($Head -ne $RunSha -or $Conclusion -cne 'success') { throw 'Latest fork main push checks must pass on this commit' }
if (!$Preflight) {
    if (!$FileVersion -or (ConvertTo-FileVersion $FileVersion) -ne $version) { throw 'Launcher binary version mismatch' }
    if ($ExpectedHash -notmatch '\A[a-f0-9]{64}\z' -or $ExpectedHash -ne $ActualHash) { throw 'ZIP hash mismatch' }
}
$true
