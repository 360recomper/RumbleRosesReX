"""Check the generated calls, not just the manifest addresses."""
from pathlib import Path
import re
import sys


def verify(path, worker, sleep, lr, request, offset, bpe, resume, mesh, part, teardown, loader,
           adjust, texture, texture_lr):
    wanted = {worker, request, bpe, mesh, part, teardown, loader, adjust, texture}
    bodies = {}
    for file in path.glob("*_recomp.*.cpp"):
        for address, body in re.findall(r"DEFINE_REX_FUNC\(sub_(\w+)\) \{(.*?)\n\}", file.read_text(), re.S):
            if address in wanted:
                bodies[address] = body
            if "RRXX_FastBpeDecompress(" in body:
                assert "caller" not in bodies, "Duplicate BPE hook"
                bodies["caller"] = body
            if "RRXX_LoadingWait(" in body:
                assert address == worker, "Unexpected worker hook"

    assert wanted <= bodies.keys(), (path.name, wanted - bodies.keys())
    assert f"lwz r31,{offset}(r19)" in bodies[request]
    assert bodies[worker].count("RRXX_LoadingWait(ctx.r3)") == 1, f"{path.name}: worker hook missing"
    assert re.search(r"ctx.r3.s64 = 16;\s*// bl \w+\s*RRXX_LoadingWait\(ctx.r3\);\s*"
                     rf"ctx.lr = 0x{lr};\s*sub_{sleep}\(ctx, base\);", bodies[worker])
    caller = bodies["caller"]
    assert caller.count("RRXX_FastBpeDecompress(ctx.r3, ctx.r4, ctx.r30, ctx.r31)") == 1
    assert re.search(rf"goto loc_{resume};.*?sub_{bpe}\(ctx, base\);.*?ctx.r3.s64 = 1;\s*"
                     rf"loc_{resume}:\s*// addi r1,r1,128", caller, re.S)
    assert "lbz r9,13(r3)" in bodies[bpe]
    assert "addi r27,r27,13376" in bodies[mesh]
    assert "1096(r31)" in bodies[part] and "RRXX_LambdaDlcPartCode(" in bodies[part]
    assert "1100(r31)" in bodies[teardown]
    assert "8(r21)" in bodies[loader] and "RRXX_LogLockerTick(" in bodies[loader]
    assert re.search(r"addi r6,r31,1116.*?addi r5,r31,1112.*?addi r4,r31,824.*?lwz r3,8\(r9\).*?"
                     rf"ctx.lr = 0x{texture_lr};\s*sub_{texture}\(ctx, base\);", bodies[adjust], re.S)
    assert "mr r30,r5" in bodies[texture] and "mr r28,r6" in bodies[texture]
    print(f"Verified {path.name} loading hooks")


if __name__ == "__main__":
    root = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parents[1] / "generated"
    verify(root / "default", "82065480", "82065F58", "820654F4", "820930C8", -13952,
           "8209D678", "82096D0C", "82279460", "8220AB48", "82209730", "82180920",
           "8220C748", "8220DDB0", "8220C93C")
    verify(root / "tu2", "820655C8", "820660A0", "8206563C", "82093200", -9360,
           "8209D7B0", "82096E54", "82279C98", "8220AFA0", "82209B88", "82180DA0",
           "8220CBC0", "8220E228", "8220CDB4")
