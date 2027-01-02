"""Check the FirstTake and Encore branches of DrawHUD with C++ Canvas substitutes.

From unreal/ run python3 -B Tests/FirstHud.py --check with a C++20 compiler.
The assertions cover label bounds and cue timing, not Unreal font rasterization.
"""
import argparse
import os
from pathlib import Path
import re
import subprocess
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="run the layout checks (default)")
    parser.parse_args()
    tests = Path(__file__).resolve().parent
    code = tests.parent / "Source/Posadka35"
    hud = (code / "PosadkaHud.cpp").read_text(encoding="utf-8")
    # Use the indentation of the outer braces, ignoring nested if blocks.
    blocks = list(re.finditer(
        r"^([ \t]+)if \(Mode->(?:Debut|Remix)\.Open\(\)\)\n\1\{\n.*?^\1\}$",
        hud, re.MULTILINE | re.DOTALL))
    if len(blocks) != 2:
        raise RuntimeError("Expected Debut.Open() and Remix.Open() blocks in PosadkaHud.cpp")
    garage = (code / "PosadkaGarageTakeHud.cpp").read_text(encoding="utf-8")
    encore = re.search(r"^void APosadkaHud::DrawEncore\(const APosadkaMode& Mode,float W,float H\)\n\{\n.*?^\}$",
                       garage, re.MULTILINE | re.DOTALL)
    if not encore or "DrawEncore(*Mode,W,H);" not in blocks[0].group():
        raise RuntimeError("Expected Remix to dispatch to DrawEncore in PosadkaGarageTakeHud.cpp")
    with tempfile.TemporaryDirectory(prefix="p35-first-hud-") as tmp:
        work = Path(tmp)
        (work / "DrawEncore.inl").write_text(encore.group() + "\n", encoding="utf-8")
        (work / "TakeHud.inl").write_text("\n".join(b.group() for b in blocks) + "\n", encoding="utf-8")
        exe = work / ("hud.exe" if os.name == "nt" else "hud")
        subprocess.run([os.environ.get("CXX", "c++"), "-std=c++20", "-Wall", "-Wextra",
                        "-Wshadow", "-Werror", "-pedantic", "-UNDEBUG", "-I", code,
                        "-I", work, tests / "FirstHud/Layout.cpp", "-o", exe], check=True)
        subprocess.run([exe], cwd=work, check=True)


if __name__ == "__main__":
    main()
