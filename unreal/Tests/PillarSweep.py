"""Run the actual MoveSwept and Crash against an analytical face, without UE.
From unreal/: python3 -B Tests/PillarSweep.py > Saved/side.csv
Add --tyres to check the contact from MoveSwept through Crash to the rotating tyre.
"""
import argparse
import os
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


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--tyres", action="store_true")
    group.add_argument("--hood", type=Path, help="Path to the torp coachwork export")
    poses = parser.add_mutually_exclusive_group()
    poses.add_argument("--timeline", action="store_true", help="Record the raised hood at each of the next twelve physics ticks")
    poses.add_argument("--slide", action="store_true", help="Sustained contact against a finite raised post")
    poses.add_argument("--retry", action="store_true", help="Second-pass contacts at 86 to 89 degrees")
    poses.add_argument("--glance", action="store_true", help="Run thin posts at 81 to 88 degrees")
    poses.add_argument("--ridge", action="store_true", help="Run narrow posts at oblique angles")
    parser.add_argument("--baseline", action="store_true", help="Record pre-fix hood contact")
    parser.add_argument("--export", type=Path, help="Output directory for hood comparison")
    options = parser.parse_args()
    if (options.baseline or options.export or options.ridge or options.glance or options.retry or options.slide or options.timeline) and not options.hood:
        parser.error("--baseline, --ridge, --glance, --retry, --timeline, --slide and --export require --hood")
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
            if options.retry:
                args.append("--retry")
            if options.glance:
                args.append("--glance")
            if options.export:
                args.append(str(options.export))
        subprocess.run([str(binary), *args], check=True)
