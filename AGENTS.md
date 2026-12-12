# Windows worktrees with shared game assets and separate saves

Keep this file on the fork. Start upstream PR branches from upstream main so fork-only changes stay out of the diff.

Run PowerShell from the primary checkout (`src`, beside `game`). Keep `/.worktrees/` in the local Git exclude file (`.git/info/exclude`). Choose a fresh name and check the remote URLs with `git remote -v`. Local `origin` may point to upstream.

```powershell
$ErrorActionPreference = 'Stop'
$name = 'rrxx-example'
$tree = Join-Path $PWD.Path ".worktrees\$name"
$shared = (Resolve-Path -LiteralPath '..\game\assets').Path
if (Test-Path -LiteralPath $tree) { throw "Already exists: $tree" }

# For an upstream PR, use 360recomper instead of fjdiazt.
git fetch https://github.com/fjdiazt/RumbleRosesReX.git main
if ($LASTEXITCODE -ne 0) { throw 'Fetch failed' }
git worktree add -b "feat/$name" $tree FETCH_HEAD
if ($LASTEXITCODE -ne 0) { throw 'Worktree creation failed' }

$assets = Join-Path $tree 'assets'
foreach ($folder in 'movies', 'music', 'pac', 'tu2') {
    $source = Join-Path $shared $folder
    if ($folder -eq 'tu2' -and !(Test-Path -LiteralPath $source)) { continue }
    New-Item -ItemType Junction -Path (Join-Path $assets $folder) -Target $source
}
New-Item -ItemType HardLink -Path "$assets\default.xex" -Target "$shared\default.xex"

# Seed a private save folder once. Never link saves or overwrite test progress.
$saves = Join-Path $tree 'out\saves'
New-Item -ItemType Directory -Path $saves | Out-Null
if (Test-Path -LiteralPath '..\saves') {
    Get-ChildItem -LiteralPath '..\saves' -Force | Where-Object Name -ne 'cache' |
        Copy-Item -Destination $saves -Recurse -Force
}

Get-ChildItem -LiteralPath $assets | Select-Object Name, LinkType, Target
git -C $tree status --short
```

- Keep the tracked `assets/README.md` in place. Link individual entries only. The hard link requires both paths on the same volume.
- Verify the junction targets, the `default.xex` hard link and a clean Git status. TU2 builds also need `tu2/default.xex` and `tu2/default.xexp` in the installed assets.
- Treat linked assets as read-only. Writes affect the main install. Keep generated code and build output separate for each worktree.
- Verify copied saves match the installed files before first launch. Pass `"--user_data_root=$saves" "--cache_root=$saves\cache"` to the game to keep saves and cache in the worktree. Keep saves out of Git and packages.
- Before cleanup, check for local work and verify each junction target. Unlink the junctions themselves without recursion. Never delete their contents. Then use `git worktree remove` on the clean worktree.
