RRXX optional native graphics

DLAA and DLAA + DLSS 5 are experimental. Temporal starts Off.
Use native D3D12 and Auto or Bilinear with matching render and output
sizes (for example scale 2 at 2560x1440). FSR disables Temporal.

Close the game. Open DLSS in the launcher. Choose your model below for
DLSS 5 or skip that step for DLAA. Select Install or repair. The launcher
includes the matching helper and downloads verified dependencies unless
you choose an offline folder. Repair keeps valid models. Windows PowerShell
script restrictions can prevent setup. The launcher reports this inline.

Launcher settings apply at launch. Use F4
to switch live between Off, DLAA and DLAA + DLSS 5. The optional client
loads at native startup when installed, including when Temporal is Off.
The helper starts only when needed. Switching uses stock frames while a
fresh helper warms up. Choose Auto or Bilinear and leave Temporal on
DLAA + DLSS 5 until the green LIVE label appears. Switching Temporal
restarts warmup. FSR turns Temporal off. During startup F4 saves changes
but the game still shows stock graphics. Compare Strength at 0% and 100%
while LIVE stays green to see just the neural rendering change.
With DLAA enabled, F4 offers a model preset and RCAS sharpness. With
DLSS 5 also enabled, adjust Strength to mix the model's changes into the
image. 100% applies the full change. Higher values amplify it. Colour
controls hue transfer. Skin protection halves the lighting and colour
changes on skin-like colours. It can also affect warm scenery.

Intensity, Tone, Detail and Skin detail tune the model itself. Release the
slider to apply. The picture may briefly revert to stock while the model
warms up. Model resolution affects neural rendering only. Higher values
cost more GPU time. If the helper times out, reduce model resolution and
cycle Temporal through Off to retry. Reset restores the visible tuning
controls and keeps Temporal enabled.
Render resolution changes still need a restart. Background blur changes
live and defaults to Off unless explicitly enabled. Direct game launches
use the same TOML. Temporal defaults to Off.
Do not install legacy launch scripts or swap rexruntime.dll.

Model files are user supplied. DLAA needs no neural runtime.
  RTX 4090   models/fp16/nvngx_dlssnr.dll   validated FP16 hash only
  RTX 5090   models/nvngx_dlssnr.dll        NVIDIA signed 310.9.16 candidate
The 5090 has no hardware validation here. The renderer selects by device.
A missing model leaves DLAA available. Missing or incompatible components,
unsupported dimensions and host failures can leave the stock frame visible.

The optional install lives beside game in rrxx-graphics. It contains
client (ReShade, add-on, presets, shaders), host (patched helper, ReShade,
OptiScaler and DLSS), models, manifest.txt, games/*.sha256, .lock and sessions.
Each session has a PID, status.json, logs and private copies. Inspect
client/ReShade.log, aa/host64 or nr/host64/OptiScaler.log and
dlss5-feed-host.log. Status describes the last recorded session snapshot.
Recreated hosts use numbered aa or nr directories. When switching, the old
helper's private DLL copies are discarded after shutdown. A hard game exit
can leave session files in place. Setup checks cancellation
between downloads and before the swap. A swap in progress finishes first.
Keep room for per-run copies, including the model. With all processes closed,
old session directories may be removed. Repair can retain the previous
installation in rrxx-stage-*/prior. The sibling .install file is a lock.
Keep a .previous directory for interrupted repair recovery.

Turn temporal processing off from F4. To unload the client, close the game and
launcher and move rrxx-graphics aside. Preserve models and personal files.
Restore by moving the folder back with its matching game build. Updates
retain this folder. Run Install or repair in the launcher after a build change.
The legacy dlss5 folder is independent. No changes to saves, mods or runtime
DLLs are needed. Never publish private sessions, game data or models.
