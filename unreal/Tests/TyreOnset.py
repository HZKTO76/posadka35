"""Из unreal — python3 -B Tests/TyreOnset.py > Saved/poses.csv

Берём игровую установку колеса из ReleaseActor и метод передачи плоскости
из PlaneProbe. В этом тесте итоговая трансформация колеса уже содержит
вращение и масштаб. Плоская дорога без расчёта столкновений в Chaos.
"""
import argparse
import os
from pathlib import Path
import subprocess
import sys
import tempfile

from ReleaseActor import extract


def source():
    kit = Path("Tests/ReleaseActor.inl").read_text(encoding="utf-8")
    kit = kit[:kit.index("static void Run(")]
    probe = Path("Tests/PlaneProbe.inl").read_text(encoding="utf-8")
    pose = probe[:probe.index("struct World\n")].replace("FTransform", "FContactPose")
    kit = kit.replace("struct APosadkaCar\n", pose+"struct APosadkaCar\n")
    header = Path("Source/Posadka35/PosadkaCar.h").read_text(encoding="utf-8")
    decl = header[header.index("    FPlane RimFloor["):header.index("    PosadkaDamage::Bodies Bodies;")]
    fields = probe[probe.index("    struct FTornState"):probe.index("    int32 Variant=")]
    method = Path("Source/Posadka35/PosadkaTornWheel.cpp").read_text(encoding="utf-8")
    start = method.index("void APosadkaCar::SetTornContact(")
    body = method[start:method.index("\n}", start)+2].replace("const FTransform& Pose", "const FContactPose& Pose")
    decl += fields+"    bool bInitialized=true,bParked=false;\n"
    decl += next(s for s in header.splitlines() if "void SetTornContact(" in s)
    suite = kit.replace("// DECLARE", decl).replace("// STEP", extract()+"\n"+body)
    return suite + Path(__file__).with_suffix(".inl").read_text(encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sanitize", action="store_true")
    parser.add_argument("--partial", action="store_true", help="1.02 times the fresh sidewall threshold")
    args = parser.parse_args()
    flags = ["-O1", "-g1", "-no-pie", "-fsanitize=address,undefined",
             "-fno-sanitize-recover=all"] if args.sanitize else ["-O3"]
    with tempfile.TemporaryDirectory() as name:
        path = Path(name)/"Onset.cpp"
        exe = path.with_suffix(".exe")
        path.write_text(source(), encoding="utf-8")
        subprocess.run([os.getenv("CXX", "g++"), "-std=c++20", *flags, "-Wall", "-Wextra", "-Wshadow",
                        "-Werror", "-pedantic", "-ITests", "-ISource/Posadka35", "-ISource/PosadkaBake/Private",
                        str(path), "-o", str(exe)], check=True)
        rows = subprocess.check_output([str(exe)]+(["partial"] if args.partial else []), text=True).splitlines()
    print("id,side,wet,camber,tick,wear,height,drop,flange,width,scale,nx,axis,nz,air,loss,shift,angle,arc,weight"+
          (",tear,speed" if args.partial else ""))
    batch = 264+132+66
    if len(rows) != batch*(24 if args.partial else 120):
        raise ValueError("incomplete test")
    for i in range(0, len(rows), batch):
        trace = rows[i:i+264]
        if trace[1::2] != rows[i+264:i+396] or trace[3::4] != rows[i+396:i+batch]:
            raise ValueError(f"frame rate changed a wheel pose at {i}")
        sys.stdout.write("\n".join(trace)+"\n")


if __name__ == "__main__":
    main()
