"""Run just the worktree game on a private Windows desktop. See AGENTS.md."""
import argparse
import ctypes as c
from ctypes import wintypes as w
import os
from pathlib import Path
import subprocess
import tomllib

parser = argparse.ArgumentParser()
parser.add_argument("action", choices=["start", "view", "close"])
parser.add_argument("install", type=Path, help="Test install containing game/ and saves/")
parser.add_argument("--script", type=Path, default=Path(__file__).with_name("singles.txt"))
args = parser.parse_args()
root = args.install.resolve(strict=True)
game = root / "game"
exe = game / "rumble_roses_xx.exe"
record = root / "probe-session.txt"
if "out" not in root.parts or ".worktrees" not in root.parts or exe.resolve() != exe:
    parser.error("Use an isolated .worktrees/<name>/out/<install> with its own game executable")

user = c.WinDLL("user32", use_last_error=True)
kernel = c.WinDLL("kernel32", use_last_error=True)
user.CreateDesktopW.restype = user.OpenDesktopW.restype = w.HANDLE

if args.action == "start":
    config = tomllib.loads((game / "RumbleRosesReX.toml").read_text(encoding="utf-8-sig"))
    saves = root / "saves"
    if (not saves.is_dir() or saves.resolve() != saves or config.get("user_data_root")
            or config.get("cache_root") or not list(saves.glob("*/4B4E07D1/00000001/Game Play Data/savegame.txt"))):
        parser.error("Copy the saved game into an independent portable saves directory first")
    if record.exists():
        parser.error("Close the previous probe first")
    name = f"RRXX_Probe_{os.getpid()}"
    if not user.CreateDesktopW(name, None, None, 0, 0x1FF, None):
        raise c.WinError(c.get_last_error())

    class StartupInfo(c.Structure):
        _fields_ = [("cb", w.DWORD), ("reserved", w.LPWSTR), ("desktop", w.LPWSTR),
                    ("title", w.LPWSTR), ("geometry_and_flags", w.DWORD * 8),
                    ("show", w.WORD), ("reserved_size", w.WORD), ("data", w.LPVOID),
                    ("std_handles", w.HANDLE * 3)]

    class ProcessInfo(c.Structure):
        _fields_ = [("process", w.HANDLE), ("thread", w.HANDLE), ("pid", w.DWORD), ("tid", w.DWORD)]

    startup = StartupInfo()
    startup.cb = c.sizeof(startup)
    startup.desktop = name
    info = ProcessInfo()
    command = subprocess.list2cmdline([
        str(exe), "--fullscreen=false", "--window_width=800", "--window_height=450",
        "--audio_mute=true", "--pause_on_focus_loss=false", "--resolution_scale=1",
        "--log_music_scenes=true", "--log_moves=true",
        "--input_script=" + str(args.script.resolve(strict=True))])
    if not kernel.CreateProcessW(str(exe), c.create_unicode_buffer(command), None, None, False,
                                 0x08000000, None, str(game), c.byref(startup), c.byref(info)):
        raise c.WinError(c.get_last_error())
    # Keep the private desktop alive until the game has connected to it.
    user.WaitForInputIdle(w.HANDLE(info.process), 6500)
    if kernel.WaitForSingleObject(w.HANDLE(info.process), 1500) == 0:
        raise RuntimeError("Game exited during startup")
    record.write_text(f"{info.pid} {name}")
    print("Probe started", info.pid, name)
else:
    pid, name = record.read_text().split()
    if not name.startswith("RRXX_Probe_") or not pid.isdecimal():
        parser.error("Invalid probe session")
    desktop = w.HANDLE(user.OpenDesktopW(name, 0, 0, 0x1FF))
    if not desktop or not user.SetThreadDesktop(desktop):
        raise c.WinError(c.get_last_error())
    windows = []

    @c.WINFUNCTYPE(w.BOOL, w.HWND, w.LPARAM)
    def find_window(hwnd, _):
        owner = w.DWORD()
        user.GetWindowThreadProcessId(hwnd, c.byref(owner))
        rect = w.RECT()
        if owner.value == int(pid) and user.IsWindowVisible(hwnd) and user.GetClientRect(hwnd, c.byref(rect)):
            windows.append((rect.right * rect.bottom, hwnd, rect.right, rect.bottom))
        return True

    user.EnumDesktopWindows(desktop, find_window, 0)
    if not windows:
        parser.error("No visible window for this probe yet")
    _, hwnd, width, height = max(windows)
    if args.action == "close":
        if not user.PostMessageW(hwnd, 0x10, 0, 0):  # WM_CLOSE
            raise c.WinError(c.get_last_error())
        record.unlink()
        print("Close requested for", pid)
    else:
        from PIL import Image
        gdi = c.windll.gdi32
        dc = user.GetDC(hwnd)
        mem = gdi.CreateCompatibleDC(dc)
        bitmap = gdi.CreateCompatibleBitmap(dc, width, height)
        gdi.SelectObject(mem, bitmap)
        pixels = c.create_string_buffer(width * height * 4)
        if not user.PrintWindow(hwnd, mem, 3) or gdi.GetBitmapBits(bitmap, len(pixels), pixels) != len(pixels):
            raise RuntimeError("Could not capture the game client")
        image = Image.frombytes("RGB", (width, height), pixels.raw, "raw", "BGRX")
        image.save(root / "probe-view.png")
        print(root / "probe-view.png")
