"""Run the actual MoveSwept and Crash against an analytical face, without UE.
From unreal/: python3 -B Tests/PillarSweep.py > Saved/side.csv
Add --tyres to check the contact from MoveSwept through Crash to the rotating tyre.
"""
import argparse
import csv
import os
import sys
from pathlib import Path
import subprocess
import tempfile

from RoofSlide import ROOT, method, source


def fixture(tyres=False, hood=False):
    game = (ROOT / "PosadkaCar.cpp").read_text(encoding="utf-8")
    scene, checks = Path(__file__).with_suffix(".inl").read_text(encoding="utf-8").split("// RUN")
    if tyres:
        checks = Path(__file__).with_name("BandSweep.inl").read_text(encoding="utf-8")
    if hood:
        checks = Path(__file__).with_name("HoodSweep.inl").read_text(encoding="utf-8")
        # Run the actual static surface adapter against the analytic World.
        world = (ROOT/"PosadkaDebrisWorld.h").read_text(encoding="utf-8")
        start = world.find("    bool TraceHood(")
        if start>=0:
            method_body = world[start:world.index("\n    }",start)+6]
            scene += """
struct SurfaceProbe : PosadkaPanels::Scene
{
    using Vec=PosadkaSoft::Vec;
    using Plane=PosadkaPanels::Plane;
    const ::World* World=nullptr;
    const void* Owner=nullptr;
    bool Trace(Vec,Vec,Plane&) const override {return false;}
""" + method_body + "\n};\n"
        else:
            scene += """
struct SurfaceProbe
{
    const ::World* World=nullptr;
    bool TraceHood(PosadkaSoft::Vec,PosadkaSoft::Vec,unsigned,PosadkaPanels::Plane&) const {return false;}
};
"""
    setup = source().split("using namespace PosadkaPanels;\n    static PosadkaPanels::Pose Basis")[0]
    material = setup[setup.index("struct FMaterial\n"):setup.index("struct FPrimitive")]
    setup = setup[:setup.index("struct FCollisionQueryParams")] + material + scene + setup[setup.index("struct APosadkaCar"):]
    setup = setup.replace("    void MoveSwept(FVector& position,const FVector& delta){position=position+delta;}", """
    PosadkaImpact::History ImpactContacts;
    void StrikeTraffic(APosadkaCivilCar&,int32,const PosadkaPair::Contact&){throw std::runtime_error("traffic");}
    void MoveSwept(FVector&,const FVector&);
    FVector Measured;
    double Half=-1.,MeasuredWidth=0.;
""")
    crash = setup.index("{", setup.index("void APosadkaCar::Crash(")) + 1
    setup = setup[:crash] + "Measured=Contact; Half=HalfHeight; MeasuredWidth=Radius;\n" + setup[crash:]
    return setup + method(game, "void APosadkaCar::MoveSwept(") + checks


def compare_reach(reference, actual):
    """Keep the controls and all existing responses. Report remaining misses explicitly."""
    def rows(lines):
        records = list(csv.DictReader(lines))
        keyed = {(r["angle_deg"], r["post_cm"], r["width_cm"], r["side"]): r for r in records}
        if len(records) != 56 or len(keyed) != len(records):
            raise ValueError("expected 56 unique far-post trials")
        return keyed

    before = rows(reference.read_text(encoding="utf-8").splitlines())
    after = rows(actual.splitlines())
    if before.keys() != after.keys():
        raise ValueError("different far-post conditions")
    fixed = missed = 0
    for key, old in before.items():
        new = after[key]
        if new["hit"] not in ("0", "1"):
            raise ValueError(f"invalid hit flag {key}")
        for field in ("vertices_inside", "gap_mm", "control_27", "control_36"):
            if old[field] != new[field]:
                raise ValueError(f"changed reference geometry or control {key}, {field}")
        if old["hit"] == "1":
            for field in ("hit", "pitch_27", "mask_27", "pitch_36", "mask_36", "fold_mm", "inside_36", "gap_36_mm"):
                if old[field] != new[field]:
                    raise ValueError(f"changed previous impact {key}, {field}")
        elif old["hit"] == "0":
            fixed += new["hit"] == "1"
        else:
            raise ValueError("invalid baseline hit flag")
        missed += new["hit"] == "0"
    print(f"Recovered {fixed} far contacts, {missed} still missed, no previous contact lost", file=sys.stderr)
    if fixed == 0:
        raise ValueError("no improvement on the far-post fixture")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--tyres", action="store_true")
    group.add_argument("--hood", type=Path, help="Path to the torp coachwork export")
    poses = parser.add_mutually_exclusive_group()
    poses.add_argument("--timeline", action="store_true", help="Record the raised hood at each of the next twelve physics ticks")
    poses.add_argument("--slide", action="store_true", help="Sustained contact against a finite raised post")
    poses.add_argument("--reach", action="store_true", help="Check posts near the far end of the raised hood")
    poses.add_argument("--retry", action="store_true", help="Second-pass contacts at 86 to 89 degrees")
    poses.add_argument("--glance", action="store_true", help="Run thin posts at 81 to 88 degrees")
    poses.add_argument("--ridge", action="store_true", help="Run narrow posts at oblique angles")
    parser.add_argument("--baseline", action="store_true", help="Record pre-fix hood contact")
    parser.add_argument("--reference", type=Path, help="Compare --reach to the original --baseline CSV")
    parser.add_argument("--export", type=Path, help="Output directory for hood comparison")
    options = parser.parse_args()
    if (options.baseline or options.export or options.ridge or options.glance or options.retry or options.reach or options.slide or options.timeline) and not options.hood:
        parser.error("--baseline, --ridge, --glance, --retry, --reach, --timeline, --slide and --export require --hood")
    if options.reference and (not options.reach or options.baseline):
        parser.error("--reference requires --reach without --baseline")
    with tempfile.TemporaryDirectory() as folder:
        src = Path(folder)/"sweep.cpp"
        src.write_text(fixture(options.tyres, options.hood), encoding="utf-8")
        binary = src.with_suffix(".exe")
        subprocess.run([os.environ.get("CXX", "g++"), "-std=c++20", "-O2", "-Wall", "-Wextra",
                        "-Werror", "-Wshadow", "-pedantic", "-ITests", "-ISource/Posadka35",
                        "-ISource/PosadkaBake/Private", str(src), "-o", str(binary)], check=True)
        args = []
        if options.hood:
            args = [str(options.hood), "baseline" if options.baseline else "check"]
            if options.ridge:
                args.append("--ridge")
            if options.timeline:
                if options.baseline:
                    parser.error("--timeline does not take --baseline")
                args[1] = "timeline"
            if options.slide or options.timeline:
                args.append("--slide")
            if options.reach:
                args.append("--reach")
            if options.retry:
                args.append("--retry")
            if options.glance:
                args.append("--glance")
            if options.export:
                args.append(str(options.export))
        if options.reference:
            result = subprocess.run([str(binary), *args], stdout=subprocess.PIPE, text=True, check=True)
            sys.stdout.write(result.stdout)
            compare_reach(options.reference, result.stdout)
        else:
            subprocess.run([str(binary), *args], check=True)
