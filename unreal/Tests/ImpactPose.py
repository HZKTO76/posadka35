"""Из unreal/ — python3 -B Tests/ImpactPose.py. Сопоставляет положение
разрыва из Crash и точку приложения силы к колесу из Tick. Без Chaos.
С --band проверяет попадания краями балки при разных позах ступицы.
С --floor проверяет повторный удар по спущенному колесу у дороги.
"""
import argparse
from pathlib import Path
import os
import subprocess
import tempfile

from ReleaseActor import extract


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--band", action="store_true")
    group.add_argument("--floor", action="store_true")
    args = parser.parse_args()
    root = Path("Source/Posadka35")
    header = (root / "PosadkaCar.h").read_text(encoding="utf-8")
    damage = (root / "PosadkaDamage.cpp").read_text(encoding="utf-8")
    start = damage.index("void APosadkaCar::Crash(")
    end = damage.index("    if (!CrashField)", start)
    # До передачи удара оболочке и панелям исполняем игровой код целиком.
    method = damage[start:end] + "    (void)Slip; (void)HalfHeight;\n}\n"
    kit = Path(__file__).with_name("ReleaseActor.inl").read_text(encoding="utf-8")
    setup = kit[:kit.index("// Проверяем восстановление")]
    setup = setup.replace('void Crash(FVector,FVector,double,double,double){throw std::runtime_error("rollover");}',
                          'bool bParked=false; ' + next(line for line in header.splitlines() if "void Crash(" in line))
    decl = header[header.index("    FPlane RimFloor["):header.index("    PosadkaDamage::Bodies Bodies;")]
    setup = setup.replace("// DECLARE", decl).replace("// STEP", extract())
    name = "FloorPose.inl" if args.floor else "BandPose.inl" if args.band else "ImpactPose.inl"
    probe = Path(__file__).with_name(name).read_text(encoding="utf-8")
    with tempfile.TemporaryDirectory() as directory:
        file = Path(directory) / "Impact.cpp"
        file.write_text(setup+method+probe, encoding="utf-8")
        exe = file.with_suffix(".exe")
        subprocess.run([os.getenv("CXX", "g++"), "-std=c++20", "-O2", "-Wall", "-Wextra", "-Werror",
                        "-Wshadow", "-pedantic", "-ITests", "-ISource/Posadka35", "-ISource/PosadkaBake/Private",
                        str(file), "-o", str(exe)], check=True)
        subprocess.run([str(exe)], check=True)

if __name__ == "__main__":
    main()
