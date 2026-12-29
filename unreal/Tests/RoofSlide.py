"""Niva 21214 rollover in actual Step/Crash, with UE line queries replaced by a plane.
Run in unreal/: python3 -B Tests/RoofSlide.py --sparks Saved/particles.csv > Saved/roof.csv
Use --report for a checkout before ScrapeBody, --compare Saved/base.csv for a matched run.
"""
import argparse
import csv
import io
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path("Tests").resolve()))
from ReleaseActor import extract

ROOT = Path("Source/Posadka35")


def method(source, signature):
    start = source.index(signature)
    return source[start:source.index("\n}", start)+2]


def source(mirrors=False):
    actor = (ROOT/"PosadkaCar.cpp").read_text(encoding="utf-8")
    header = (ROOT/"PosadkaCar.h").read_text(encoding="utf-8")
    damage = (ROOT/"PosadkaDamage.cpp").read_text(encoding="utf-8")
    debris = (ROOT/"PosadkaDebrisWorld.h").read_text(encoding="utf-8")
    kit = Path("Tests/ReleaseActor.inl").read_text(encoding="utf-8").split("// Проверяем восстановление")[0]
    test = Path(__file__).with_suffix(".inl").read_text(encoding="utf-8")
    world, cases = test.split("// REPLAY")
    kit = kit[:kit.index("struct FMaterial {")] + kit[kit.index('#include "PosadkaTyreSound.h"'):]
    kit = kit[:kit.index("struct FHitResult")] + world + kit[kit.index("struct APosadkaCar"):]
    kit = kit.replace("struct FMath\n{", "struct FMath\n{\n    static double Clamp(double x,double a,double b){return std::clamp(x,a,b);}")
    kit = kit[:kit.index("    struct Parts")] + kit[kit.index("    struct Fragments"):]
    start = kit.index("    void Crash(")
    fields = """
    bool bParked=false,bInitialized=true,CrashField=true;
    struct Audio { int Hits=0; void Hit(double,double){ ++Hits; } } ImpactAudio;
    PosadkaStance::Fit ClearanceMap;
    bool IsDamaged() const { return Bodies.Damaged(); }
    void AlignMounts(bool bIntermediate=false);
"""
    fields += next(line for line in header.splitlines() if "void Crash(" in line) + "\n"
    setup = '#include "PosadkaBodies.h"\n#include "PosadkaFit.h"\n#include <fstream>\n'
    sig = "void APosadkaCar::ScrapeBody("
    if sig in actor:
        setup += '#include "PosadkaSlideTrace.h"\n'
        tick = method(actor, "void APosadkaCar::Tick(")
        query = "ScrapeBody(Position);"
        if tick.count(query) != 1 or not (tick.index("Step(Position, Input);") <
                tick.index(query) < tick.index("Bodies.Panels().Step(")):
            raise ValueError("ScrapeBody must run once per physics step before the panels")
        scrape = method(actor, sig)
        if "else Bodies.Panels().StepBodySparks(PosadkaDrive::StepTime);" not in tick:
            raise ValueError("idle spark update missing")
        cases = cases.replace("            int Live=", "            else Parts.StepBodySparks(Dt);\n            int Live=")
    else:
        fields += "    void ScrapeBody(const FVector&) {}\n"
        scrape = ""
    mirror_step = ""
    if mirrors:
        hook = "if (Variant==PosadkaNiva::Model) StepMirrors(Position,Streets);"
        if tick.count(hook) != 1 or not (tick.index("Bodies.Panels().Step(") < tick.index(hook)
                < tick.index("Accumulator -= PosadkaDrive::StepTime;")):
            raise ValueError("StepMirrors must follow the panels inside the fixed step")
        setup = '#define TRACK_MIRRORS 1\n#include "PosadkaMirror.h"\n' + setup
        fields += "    PosadkaMirror::Pair MirrorRig;\n"
        fields += "    void StepMirrors(const FVector&,const PosadkaPanels::Scene&);\n"
        mirror_step = method((ROOT/"PosadkaMirror.cpp").read_text(encoding="utf-8"),
                             "void APosadkaCar::StepMirrors(")
        mirror_step = mirror_step.replace("PosadkaPanels::StaticScene::Basis(", "Basis(")
    kit = kit[:start]+fields+kit[kit.index("    void FitTyre", start):]
    decl = header[header.index("    FPlane RimFloor["):header.index("    PosadkaDamage::Wheelhouse Arches;")]
    kit = kit.replace("// DECLARE", decl).replace("// STEP", extract())
    basis = debris[debris.index("    static Pose Basis("):debris.index("    bool Flat()")].replace("static Pose Basis", "static PosadkaPanels::Pose Basis")
    return "\n".join((setup, kit, method(damage, "void APosadkaCar::Crash("),
                      method(damage, "void APosadkaCar::AlignMounts("), scrape,
                      "using namespace PosadkaPanels;", basis, mirror_step, cases))


def checks(result, previous, report):
    data = list(csv.DictReader(io.StringIO(result)))
    if previous:
        with previous.open(encoding="utf-8") as stream:
            for a, b in zip(csv.DictReader(stream), data, strict=True):
                for key in list(b)[:list(b).index("rays")]:
                    if key == "body_z" and a["overturned"] == "1" and abs(float(a["angle"])) >= 1.20:
                        if not -1.e-8 <= float(b[key])-float(a[key]) <= .167:
                            raise ValueError(("body support outside range", a, b))
                        continue
                    if a[key] != b[key]:
                        raise ValueError(("physics changed", key, a, b))
    by_step, counts = {}, {}
    for row in data:
        key = row["trial"], row["side"], row["tick"]
        state = {k: v for k, v in row.items() if k != "hz"}
        if by_step.setdefault(key, state) != state:
            raise ValueError(("frame rate changed trace", key))
        if row["hz"] != "120":
            continue
        t = row["trial"], row["side"]
        counts[t] = counts.get(t, 0)+int(row["new"])
        if row["overturned"] == "0" and row["rays"] != "0":
            raise ValueError(("road queried without rollover", row))
        if row["tick"] == "540" and int(row["live"]):
            raise ValueError(("particles did not expire", row))
        if int(row["new"]) and (row["ground"] != "asphalt" or row["overturned"] != "1"):
            raise ValueError(("unexpected body sparks", row))
    if len(data) != 36*540 or len(by_step) != 12*540:
        raise ValueError("incomplete runs")
    print(len(data), "steps, 120 Hz new body sparks", counts, file=sys.stderr)
    if not report:
        for trial in ("asphalt", "rack"):
            for side in ("-1", "1"):
                phases = {abs(float(row["angle"])) > 2.35 for row in data if row["trial"] == trial
                          and row["side"] == side and int(row["new"])}
                if phases != {False, True}:
                    raise ValueError(("missing side or roof sparks", trial, side))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--report", action="store_true")
    parser.add_argument("--compare", type=Path)
    parser.add_argument("--sparks", type=Path, help="world space particles at 120 Hz, asphalt and rack")
    parser.add_argument("--wheels", type=Path, help="world space wheel poses at 120 Hz, asphalt and rack")
    parser.add_argument("--panels", type=Path, help="stock Niva 17 directory from Coachwork")
    parser.add_argument("--out", type=Path, help="output directory for deformed P35M panels")
    parser.add_argument("--tick", type=int, help="physics step of asphalt, side=-1, 120 Hz")
    parser.add_argument("--mirrors", type=Path, help="both Niva wing mirrors, world poses at every step")
    args = parser.parse_args()
    if args.panels or args.out or args.tick is not None:
        if not (args.panels and args.out and args.tick and 1 <= args.tick <= 540):
            parser.error("panel export needs --panels, --out and --tick 1..540")
        if args.sparks or args.wheels or args.mirrors or args.compare or args.report:
            parser.error("run panel export separately from telemetry")
        model = json.loads((args.panels/"lineup.json").read_text(encoding="utf-8"))
        if model["variant"] != 17 or model.get("expedition"):
            parser.error("expected stock Niva 17 without expedition rack")
        if args.out.resolve() == args.panels.resolve():
            parser.error("output cannot replace the input meshes")
    with tempfile.TemporaryDirectory() as tmp:
        cpp = Path(tmp)/"RoofSlide.cpp"
        cpp.write_text(source(bool(args.mirrors)), encoding="utf-8")
        exe = cpp.with_suffix(".exe")
        subprocess.run([os.getenv("CXX","g++"), "-std=c++20", "-O2", "-Wall", "-Werror",
                        "-Wextra", "-Wshadow", "-pedantic", "-ITests", "-ISource/Posadka35",
                        "-ISource/PosadkaBake/Private", str(cpp), "-o", str(exe)], check=True)
        if args.panels:
            args.out.mkdir(parents=True, exist_ok=True)
            subprocess.run([str(exe), str(args.panels), str(args.out), str(args.tick)], check=True)
            return
        cmd = [str(exe), str(args.sparks or ""), str(args.wheels or "")]
        if args.mirrors:
            cmd.extend(["--mirrors", str(args.mirrors)])
        result = subprocess.check_output(cmd, text=True)
    sys.stdout.write(result)
    checks(result, args.compare, args.report)


if __name__ == "__main__":
    main()
