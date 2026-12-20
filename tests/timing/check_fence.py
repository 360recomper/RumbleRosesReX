"""Verify frame fence call sites and register use against local ReXGlue output."""
import argparse
import re
from pathlib import Path


def check(directory, tu2):
    # Swap -> submit fence -> wait for progress -> guest timeout callback.
    if tu2:
        functions = ("82080628", "8206F160", "8206EDE8", "820722A8")
        returns = (["82080BD0"], ["8206F230", "8206F240"], ["8206EE88"])
    else:
        functions = ("820804F0", "8206F020", "8206ECA8", "82072168")
        returns = (["82080A98"], ["8206F0F0", "8206F100"], ["8206ED48"])

    bodies = {}
    for path in directory.glob("*_recomp.*.cpp"):
        text = path.read_text(encoding="utf-8")
        for fn in functions:
            key = f"DEFINE_REX_FUNC(sub_{fn}) {{"
            if key in text:
                assert fn not in bodies, fn
                bodies[fn] = text.split(key, 1)[1].split("\n}", 1)[0]
    assert set(bodies) == set(functions), set(functions) - bodies.keys()
    for caller, callee, expected in zip(functions, functions[1:], returns):
        pattern = rf"ctx\.lr = 0x([0-9A-F]+);\s+sub_{callee}\(ctx, base\);"
        actual = re.findall(pattern, bodies[caller])
        assert actual == expected, (caller, callee, actual, expected)
    assert "ctx.r5.s64 = 15;" in bodies[functions[1]]
    # The retry hook needs the device in r31 and the last progress read in r10.
    retry_pc = int(returns[2][0], 16)
    retry_label = f"loc_{retry_pc - 8:08X}"
    loop_label = f"loc_{retry_pc + 8:08X}"
    retry, loop = bodies[functions[2]].split(retry_label + ":", 1)[1].split(loop_label + ":", 1)
    before_call = retry.split(f"sub_{functions[3]}(", 1)[0]
    assert "ctx.r10." not in before_call and "ctx.r31." not in before_call
    assert f"goto {retry_label};" in loop
    assert re.findall(r"ctx\.r10\.u64 = (.*);", loop.split(f"goto {retry_label};")[0]) == [
        "REX_LOAD_U32(ctx.r31.u32 + 10384)", "REX_LOAD_U32(ctx.r10.u32 + 0)"
    ]
    print("Verified", "TU2" if tu2 else "base", "frame fence call sites")


def check_dll(path):
    """Exercise the SDK wait export without starting the game."""
    import ctypes as ct
    import threading

    gpu = ct.CDLL(str(path.resolve(strict=True)), use_last_error=True)
    wait = gpu.RexWaitForShaderWrite
    wait.argtypes = (ct.c_void_p, ct.c_uint32, ct.c_uint32)
    wait.restype = ct.c_int
    wake = ct.WinDLL("api-ms-win-core-synch-l1-2-0.dll").WakeByAddressSingle
    wake.argtypes = (ct.c_void_p,)
    wake.restype = None
    word = ct.c_uint32(1)
    address = ct.byref(word)

    # A write before the wait cannot be missed. No progress must time out.
    assert wait(address, 0, 0)
    # Like the guest, tolerate spurious wakeups but bound retries in the test.
    for _ in range(5):
        if not wait(address, 1, 20):
            assert ct.get_last_error() == 1460  # ERROR_TIMEOUT
            break
    else:
        raise AssertionError("No timeout on an unchanged word")

    def publish():
        word.value = 2
        wake(address)

    writer = threading.Timer(0.01, publish)
    writer.start()
    try:
        for _ in range(5):
            if not wait(address, 1, 1000):
                raise ct.WinError(ct.get_last_error())
            if word.value == 2:
                break
        else:
            raise AssertionError("No progress after wake")
    finally:
        writer.join()
    print("Verified SDK wait export, timeout and wake")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--tu2", action="store_true")
    parser.add_argument("--gpu-dll", type=Path, help="also test a built Windows rexgpu-xenos.dll")
    args = parser.parse_args()
    check(args.directory, args.tu2)
    if args.gpu_dll:
        check_dll(args.gpu_dll)
