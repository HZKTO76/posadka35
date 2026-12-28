"""Из unreal/ — python Tests/PlaneProbe.py > Saved/Contact.csv.
Извлекаем SetTornContact из игрового кода без изменения тела метода.
Подменены компоненты и геометрический луч UE. Плоскость и векторы в см.
"""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile

def extract():
    root = Path("Source/Posadka35")
    source = (root/"PosadkaTornWheel.cpp").read_text(encoding="utf-8")
    start = source.index("void APosadkaCar::SetTornContact(")
    method = source[start:source.index("\n}", start)+2]
    header = (root/"PosadkaCar.h").read_text(encoding="utf-8")
    declaration = next(s for s in header.splitlines() if "void SetTornContact(" in s)
    kit = Path("Tests/ReleaseActor.inl").read_text(encoding="utf-8")
    vectors = kit[:kit.index("struct FTransform")]
    vectors += kit[kit.index("struct FPlane :"):kit.index("struct World\n")]
    harness = Path(__file__).with_suffix(".inl").read_text(encoding="utf-8")
    return vectors + harness.replace("// DECLARATION", declaration).replace("// METHOD",method)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sanitize", action="store_true")
    args = parser.parse_args()
    flags = ["-O1","-fsanitize=address,undefined","-fno-sanitize-recover=all",
             "-fno-omit-frame-pointer","-no-pie"] if args.sanitize else ["-O3"]
    with tempfile.TemporaryDirectory() as name:
        src = Path(name)/"PlaneProbe.cpp"
        src.write_text(extract(),encoding="utf-8")
        exe = src.with_suffix(".exe")
        subprocess.run([os.getenv("CXX","g++"),"-std=c++20",*flags,"-Wall","-Wextra",
                        "-Wshadow","-Werror","-pedantic","-ITests","-ISource/Posadka35",
                        "-ISource/PosadkaBake/Private",str(src),"-o",str(exe)],check=True)
        subprocess.run([str(exe)],check=True)

if __name__=="__main__":
    main()
