"""Из unreal/ — python3 Tests/ReleaseActor.py > Saved/release.csv
Фактический Step и установка колёс из Tick, плоскость Z=0 вместо Chaos.
Путь к текущим исходникам определяем от каталога запуска. --report для базы.
"""
import argparse
import csv
import io
import math
import os
from pathlib import Path
import subprocess
import sys
import tempfile


def extract():
    root = Path("Source/Posadka35")
    cpp = (root / "PosadkaCar.cpp").read_text(encoding="utf-8")

    def method(signature):
        start = cpp.index(signature)
        return cpp[start:cpp.index("\n}", start) + 2]

    out = [method(sig + "(") for sig in (
        "FVector APosadkaCar::WheelBase", "FQuat APosadkaCar::HubAngle", "void APosadkaCar::SetArchContact",
        "FRotator APosadkaCar::RoadRotation", "FTransform APosadkaCar::ChassisMount",
        "double APosadkaCar::DrawRimStroke", "void APosadkaCar::Step")]
    tick = method("void APosadkaCar::Tick(")
    start = tick.index("    FQuat Tip;", tick.index("if (IsDamaged()) AlignMounts();"))
    view = tick[start:tick.index("    SyncPanels();", start)]
    if "Drive.Advance(" not in out[-1] or "Wheels[I]->SetRelativeLocationAndRotation(" not in view:
        raise ValueError("Проверить границы извлечения методов актора")
    out.append("void APosadkaCar::Present(const FVector& Position)\n{\n" + view + "}")
    return "\n".join(out)


def run():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--report", action="store_true", help="снять исходное состояние")
    parser.add_argument("--sanitize", action="store_true")
    sample = parser.add_mutually_exclusive_group()
    sample.add_argument("--poses", action="store_true", help="фазы для проверки материала порванного колеса")
    sample.add_argument("--dense", type=int, choices=range(24), metavar="ID",
                        help="каждый шаг позднего разрушения выбранной машины")
    args = parser.parse_args()
    options = ["-O1", "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
               "-fno-omit-frame-pointer", "-no-pie"] if args.sanitize else ["-O3"]
    with tempfile.TemporaryDirectory() as name:
        temp = Path(name)
        source = temp / "Release.cpp"
        harness = Path(__file__).with_suffix(".inl").read_text(encoding="utf-8")
        header = Path("Source/Posadka35/PosadkaCar.h").read_text(encoding="utf-8")
        decl = header[header.index("    FPlane RimFloor["):header.index("    PosadkaDamage::Bodies Bodies;")]
        harness = harness.replace("// DECLARE", decl)
        source.write_text(harness.replace("// STEP", extract()), encoding="utf-8")
        exe = temp / "Release.exe"
        subprocess.run([os.getenv("CXX", "g++"), "-std=c++20", *options, "-Wall", "-Wextra", "-Wshadow",
                        "-Werror", "-pedantic", "-ITests", "-ISource/Posadka35",
                        "-ISource/PosadkaBake/Private", str(source), "-o", str(exe)], check=True)
        flags = ["--poses"] if args.poses else []
        if args.dense is not None:
            flags = ["--poses", str(args.dense)]
        table = subprocess.check_output([str(exe)] + flags, text=True)
    sys.stdout.write(table)
    if flags:
        return
    trials = {}
    for row in csv.DictReader(io.StringIO(table)):
        v = {k: float(s) for k, s in row.items()}
        key = (v["id"], v["side"], v["wet"], v["camber"])
        fixed = tuple(v[k] for k in ("release", "hub_step", "stroke_step", "peak"))
        if trials.setdefault(key, fixed) != fixed or not all(map(math.isfinite, v.values())):
            raise ValueError(row)
        if not 0 < v["wear_tick"] < v["share_tick"] < v["release"] or not v["supported"]:
            raise ValueError(row)
        if args.report:
            continue
        # Этап после резкого удара и выхода воздуха. Допуски в мм.
        if v["mid_repair"] > 1.e-7 or v["end_repair"] > 1.e-7 or v["samples"] < 2:
            raise ValueError(row)
        if (max(abs(v[k]) for k in ("wear_step", "share_step", "hub_step", "stroke_step",
                                     "vis_step", "gap_before", "gap_after")) > .01 or
                abs(v["peak"]) > .05 or v["max_draw"] > .12 or v["worst_gap"] < -.01):
            raise ValueError(row)
    if len(trials) != 288 or len(table.splitlines()) != 865:
        raise ValueError("Неполная выборка")


if __name__ == "__main__":
    run()
