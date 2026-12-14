"""Check TU2 D3D aliases against rrxx-native and local ReXGlue output."""
import re
import sys
from pathlib import Path


def aliases(path):
    pattern = r"^#define\s+(\w+)\s+((?:__imp__)?sub_[0-9A-F]{8})\b"
    entries = re.findall(pattern, path.read_text(encoding="utf-8"), re.MULTILINE)
    assert entries and len(dict(entries)) == len(entries), f"Empty or duplicate map in {path}"
    return dict(entries)


def check(native, generated):
    base = aliases(native / "src/rr_d3d_names.h")
    tu2 = aliases(Path(__file__).resolve().parents[1] / "src/rr_d3d_names_tu2.h")
    assert tu2.keys() == base.keys(), tu2.keys() ^ base.keys()
    originals = set()
    for source in generated.glob("rumble_roses_xx_recomp.*.cpp"):
        originals.update(re.findall(r"^DEFINE_REX_FUNC\((sub_[0-9A-F]{8})\) \{",
                                    source.read_text(encoding="utf-8"), re.MULTILINE))
    for name, target in tu2.items():
        assert target.startswith("__imp__") == name.startswith("__imp__"), name
        assert target.removeprefix("__imp__") in originals, (name, target)
        if name.startswith("__imp__") and name[7:] in tu2:
            assert target == "__imp__" + tu2[name[7:]], name
    print(f"Verified {len(tu2)} TU2 aliases against {len(originals)} generated functions")


if __name__ == "__main__":
    check(Path(sys.argv[1]), Path(sys.argv[2]))
