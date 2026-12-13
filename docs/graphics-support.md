# Native graphics qualification

13 December 2026. No optional temporal mode has release approval. The release game bypasses the optional loader even with test preferences on disk. Existing stock bilinear, FSR, render scale, supersampling and emulated presentation remain separate.

## D3D12 test runs

### Live F4 controls

The installed test client loads before native device creation, including when Temporal starts Off. Off stops the helper and keeps the client available. DLAA and DLSS 5 use a fresh helper and temporal history on each switch. Check the line below Temporal for actual output. Stock frames remain visible during startup. Initializing and verifying the model can take tens of seconds. Background blur defaults to Off and can be toggled independently.

Private 720p input test (PID 68924) used simulated mouse clicks in F4. The first attempt timed out and fell back. A retry delivered DLAA and then FP16 in the same game process. Feature 18 and a 256-sample GPU window were recorded. Switching Off stopped the helper. Blur saved both true and false. A separate cancellation run (PID 81076) retired both helpers and removed their copied DLLs while keeping the logs. These checks establish live transitions only. The motion and pacing requirements below still apply.

### Private tuning build

F4 shows green LIVE only when the selected mode delivers a frame. Amber indicates startup, verification, warmup or fallback. The patched helper reports the first complete 256-sample neural GPU window as soon as it fills. Later reports keep the original cadence. Check the startup message before comparing slider values. Mode switches discard pending output.

Private 1440p RTX 4090 FP16 run (game PID 124572, helper PID 110044) exercised all 11 F4 controls and reset using simulated mouse input. The model changed from 1280×720 to 640×360 and back. The helper recorded 1,325 delivered frames and 13 timeouts by submission 2,400, including warmup. It stayed active through the final reset. Earlier attempts fell back to DLAA. This verifies settings delivery only. Skin appearance and sustained performance still need review.

The private F4 tuning build uses Feeder protocol `5252000C`. Each frame carries a validated snapshot of the controls. The helper applies it on the NGX thread. Model changes can require a fresh history. F4 commits those sliders on release. Stock frames are shown while the profile warms up. The normal 12 ms limit and three consecutive misses rule still apply to active frames.

Use clean checkouts in `out/graphics`. Pin [Feeder](https://github.com/jlrouzies-fr/DLSS5-Feeder) to `3c09eabcd138a68d144b6cc396a23e6b493eea4d` in `feeder` and [OptiScaler NR](https://github.com/jlrouzies-fr/OptiScaler-DLSSNR-PreSR-Multipass) to `57aa64e03c3e6f74903fbd1d550748904cb9fd58` in `optisrc`. Initialize their submodules. From a Visual Studio developer PowerShell with the v143 toolset, run these steps before building the game and add-on.

```powershell
$lab = "$PWD/out/graphics"
git -C "$lab/feeder" apply "$PWD/dlss5/feeder-rrxx.patch"
git -C "$lab/optisrc" apply "$PWD/dlss5/optiscaler-rrxx.patch"
Copy-Item src/graphics/rrxx_tuning.h "$lab/feeder/src/"
Copy-Item src/graphics/rrxx_tuning.h "$lab/optisrc/OptiScaler/"
& "$lab/feeder/host/build-host.bat"
'#define VER_BUILD_COMMIT "57aa64e-rrxx"' | Set-Content -Encoding ascii "$lab/optisrc/OptiScaler/resource_build_commit.h"
('#define VER_BUILD_DATE "' + (Get-Date -Format yyyyMMdd_HHmmss) + '"') | Set-Content -Encoding ascii "$lab/optisrc/OptiScaler/resource_build_date.h"
msbuild "$lab/optisrc/OptiScaler.sln" /p:Configuration=Release /p:Platform=x64 /p:PreBuildEventUseInBuild=false /p:PostBuildEventUseInBuild=false
```

After rebuilding the patched SDK, game and add-on, run `tests/graphics/setup.ps1 -StageTest`. The private archive pins the local OptiScaler build with the `RRXXTuneV1` export. Keep it local. The release packager still excludes third-party DLLs and the release client remains disabled.

To check live changes, compare the `RRXX tuning` and `NR diagnostic creation` entries in the active helper's `OptiScaler.log`. Confirm the same helper PID continues delivering frames in `status.json`. Reset from F4, close and reopen the menu, and check that the temporal mode stays selected.

### Gameplay measurements

RTX 4090, native bilinear 2560×1440 to 2560×1440, private desktop, scripted Singles. Each timing window starts after the first match check and ends before the second. The test build measures intervals at the renderer's native present pass. PresentMon required elevated trace privileges on this machine. These figures do not measure scanout or input latency. Raw artifacts stay local under `out/graphics/runs`.

| Run | Active seconds | FPS | p95 ms | Max ms | Result |
| --- | ---: | ---: | ---: | ---: | --- |
| stock1 | 65.30 | 59.99 | 17.54 | 36.97 | 3,917 stock frames, pacing passed |
| dlaa1 | 65.32 | 59.24 | 17.56 | 519.22 | Three startup misses disabled DLAA. All 3,869 measured frames used stock. |
| fp16a | 65.36 | 59.85 | 17.55 | 39.14 | 3,911 of 3,912 active frames received FP16. One timeout used stock. Qualification failed. |
| dlaa2 | 65.60 | 59.96 | 17.54 | 32.15 | Revised warmup. All 3,933 frames received DLAA. |
| fp16b | 65.37 | 59.96 | 17.52 | 33.79 | Revised warmup. All 3,919 frames received FP16. Two earlier timeouts outside the window. |
| fp16c | 65.33 | 59.92 | 17.46 | 59.88 | After review. 3,914 of 3,915 active frames received FP16. Frame 8,153 used stock and 8,154 exceeded 50 ms. Failed. |

The reviewed build (`04A5682C`, PID 44052) kept stock output until OptiScaler reported feature 18, the expected FP16 digest and a model timing window. Active gameplay had repeated 256-sample reports. One processed-output miss and a 59.88 ms interval prevent approval despite the average FPS. The F4 visibility change followed this test. Full-size diagnostic captures show soft moving edges and processed HUD elements. Temporal stability remains unapproved.

The first three runs share EXE SHA-256 beginning `B7EBF1E9`. The last two use `92F0E3F2`, before final packaging checks. Neither revised run has two matched cold controls. FP16 reported successful feature 18, the expected hash and 256-sample model windows. The guide shader estimates motion and depth from the presented scene including HUD. Full-size visual sequences, reset behavior, resize, controller checks and independent cold repeats remain pending.

### Stall investigation

- The old external probe recorded a 1,922.6 ms startup hitch. In `fp16a` the hidden helper logged feature ready at 13:56:00.983 and first evaluation at 13:56:02.770. Game reporting continued through those seconds at 60.0–60.1 FPS with maxima of 17.5–18.1 ms. The helper warms up asynchronously.
- During `dlaa1` the helper closed at 13:53:20. The game reported the 519.2 ms peak at 13:55:17.811. The next window peaked at 349.5 ms. Game CPU time averaged 14.76 ms in the first window, present 0.78 ms, fence 0.00 ms. No SDL removal appeared. This reproduces a long pause without active inference or capture. The earlier 506.9 ms pause coincided with SDL removal. Neither observation establishes the root cause.
- An early burst of three fast evaluations allowed activation before the helper settled. The updated warmup requires 30 consecutive timely evaluations. The 60 s startup cap, 12 ms deadline and three consecutive miss cutoff remain unchanged.

## Repeat

1. Use an isolated copy and a fresh game process. Set `RRXX_TIMING=1` in the test build's environment. A preexisting `game/rrxx-intervals.bin` prevents recording. Keep each run under 16,384 presents.
2. Save the game PID in `pid.txt` and game EXE SHA-256 in `build.txt`. Record two QPC ticks in `qpc.txt`, one per line, inside the same uninterrupted active match. Keep diagnostic captures outside this interval. Check the match clock, window, adapter, scale and present mode.
3. After verified shutdown of both owned processes, confirm installed hashes, mark `exit.ok` and move `rrxx-intervals.bin` to `timing.bin`. Collect `game.log` plus the matching `status.json`, `ReShade.log`, `dlss5-feed-host.log` and `OptiScaler.log` for temporal runs. Review full-size sequences separately for motion, cuts, HUD and faces. Save boolean fields `motion`, `cuts`, `hud`, `faces` in `review.json` only after review.
4. For temporal runs save the session snapshot just before the window as `status-start.json`. Without it, any logged timeout fails. The recorder aligns host timings to the log timestamp of the first native present. The checker requires a 256-sample neural timing report at least every 15 seconds during active NR and rejects missing returns independently.
5. Run `python -B tests/graphics/record.py DIR stock`, then the same command with `DIR dlaa CONTROL_ID`, `DIR fp16 CONTROL_ID` or `DIR signed CONTROL_ID`. Use the stock `cold` ID from its `run.json`. Evaluate the parent directory with `python -B tests/graphics/acceptance.py DIR_PARENT`. Two cold sessions per combination need distinct stock controls. Keep failed runs. Inspect every diagnostic and verify the actual runtime before changing the release allowlist.

Require 60 continuous seconds, ≥59.5 FPS, nearest-rank p95 ≤18 ms and maximum ≤50 ms, with the requested output on every measured frame. Any fallback, unresolved visual review or missing evidence fails. A 5090 needs independent signed feature-18 evidence. Super Resolution, other temporal providers and Vulkan wait for the D3D12 gate. Frame Generation stays separate.
