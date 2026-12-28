"""Из unreal/ — python3 -B Tests/DentOnset.py > Saved/dents.csv

Плоская дорога. Для каждой позы после бокового удара измеряем профиль
замина через RoadHit и Step на копии состояния. Изолируем смену CPD
от перемещения кузова, импульса о препятствие и разгрузки подвески.
"""
import argparse
import os
from pathlib import Path
import subprocess
import sys
import tempfile

from TyreOnset import source


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sanitize", action="store_true")
    parser.add_argument("--rise-mm", type=int, choices=(60,80,140), default=80)
    parser.add_argument("--report", action="store_true", help="снять контроль на прежней версии")
    opt = parser.parse_args()
    flags = ["-O1", "-g1", "-no-pie", "-fsanitize=address,undefined",
             "-fno-sanitize-recover=all"] if opt.sanitize else ["-O3"]
    base = source()
    code = base[:base.index("static void Capture(")] + Path(__file__).with_suffix(".inl").read_text(encoding="utf-8")
    print("id,side,wet,camber,tick,wear,height,drop,flange,width,scale,nx,axis,nz,air,loss,shift,angle,arc,weight,"
          "hit,rise_mm,speed_ms,impulse_ns,work_j,spin,tear,cut,px,py,pz,trail,late,full,travel,support,"
          + ",".join(f"{s}{i}" for i in range(4) for s in ("dent", "site", "span")))
    with tempfile.TemporaryDirectory() as out:
        path = Path(out)/"Dent.cpp"
        exe = path.with_suffix(".exe")
        path.write_text(code, encoding="utf-8")
        subprocess.run([os.getenv("CXX", "g++"), "-std=c++20", *flags, "-Wall", "-Wextra", "-Wshadow",
                        "-Werror", "-pedantic", "-ITests", "-ISource/Posadka35",
                        "-ISource/PosadkaBake/Private", str(path), "-o", str(exe)], check=True)
        with subprocess.Popen([str(exe), str(opt.rise_mm)], stdout=subprocess.PIPE, text=True) as proc:
            for batch in range(144):
                rows = [proc.stdout.readline() for _ in range(462)]
                if not rows[-1] or rows[1:264:2] != rows[264:396] or rows[3:264:4] != rows[396:]:
                    raise ValueError(f"incomplete or frame-dependent trace at {batch}")
                if not opt.report:
                    for line in rows[:264]:
                        cells = line.split(",")
                        if abs(float(cells[19])-float(cells[33]))>1.e-6:
                            raise ValueError(f"lost early projection at {cells[:5]}")
                sys.stdout.writelines(rows[:264])
            if proc.stdout.readline() or proc.wait():
                raise ValueError("unexpected trace end")


if __name__ == "__main__":
    main()
