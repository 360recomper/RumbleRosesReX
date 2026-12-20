"""Compare emitted cheat, camera and game option calls, registers and control flow across both game builds."""
from collections import Counter
from pathlib import Path
import re

HOOKS = {
    "ApplyCheats", "SelfTestAct", "InfiniteTime", "HumiliationGain", "PreventKO",
    "Reversal", "PreventGrappleEscape", "InstantPinEscape", "PinKickoutLatch",
    "PreventPinEscape", "PreventPinfall", "SubmissionCheats", "PreventSubmissionEscape",
    "PreventSubmission",
    "FreeCamPad", "FreeCamFrame", "FreeCamFreeze", "FreeCamView", "FreeCamRestore",
    "FreeCamRoomRedraw", "FreeCamRoomView", "FreeCamDraw",
    "SkipEntrances", "SwapEntrances", "FantasiaEntrance", "SelectNonNon", "SelectSebastian",
    "SliderStats", "SliderBegin", "SliderUnlocked", "SliderBounds", "SliderStep", "SliderHeight",
    "SliderHeightLayout", "SliderModel", "SliderMusclePreview", "SliderBodyPreview",
    "SliderMuscleSource", "SliderBodySource", "SliderMuscleCapture", "SliderMuscleRestore",
    "SliderBodyCapture", "SliderBodyRestore", "SliderBodyRemap", "SliderBake", "SliderBakeSource",
}


def calls(directory):
    result = Counter()
    for source in directory.glob("*_recomp.*.cpp"):
        lines = source.read_text(encoding="utf-8").splitlines()
        for i, line in enumerate(lines):
            if "RRXX_" not in line:
                continue
            match = re.match(r"\s*(if \()?RRXX_(\w+)\(([^)]*)\)", line)
            if not match or match[2] not in HOOKS:
                continue
            action = lines[i + 1].strip().split()[0] if match[1] else "call"
            # Guest branch addresses move between builds. Compare instructions at both ends.
            site = re.sub(r"0x[0-9a-fA-F]+", "address", lines[i - 1].strip())
            if action == "goto":
                label = lines[i + 1].split()[1].rstrip(";")
                action = lines[lines.index(label + ":") + 1].strip()
            result[match[2], match[3], site, action] += 1
    return result


if __name__ == "__main__":
    generated = Path(__file__).resolve().parents[1] / "generated"
    base = calls(generated / "default")
    tu2 = calls(generated / "tu2")
    missing = HOOKS - {key[0] for key in base}
    if missing or base != tu2:
        raise SystemExit(f"Missing base hooks {sorted(missing)}, missing TU2 calls {base-tu2}, extra TU2 calls {tu2-base}")
    print(f"Verified {sum(base.values())} cheat, camera and game option calls in each game build")
