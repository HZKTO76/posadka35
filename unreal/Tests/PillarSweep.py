"""Run the actual MoveSwept and Crash against an analytical face, without UE.
From unreal/: python3 -B Tests/PillarSweep.py > Saved/side.csv
"""
import os
from pathlib import Path
import subprocess
import tempfile

from RoofSlide import ROOT, method, source


def fixture():
    game = (ROOT / "PosadkaCar.cpp").read_text(encoding="utf-8")
    scene, checks = Path(__file__).with_suffix(".inl").read_text(encoding="utf-8").split("// RUN")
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
    with tempfile.TemporaryDirectory() as folder:
        src = Path(folder)/"sweep.cpp"
        src.write_text(fixture(), encoding="utf-8")
        binary = src.with_suffix(".exe")
        subprocess.run([os.environ.get("CXX", "g++"), "-std=c++20", "-O2", "-Wall", "-Wextra",
                        "-Werror", "-Wshadow", "-pedantic", "-ITests", "-ISource/Posadka35",
                        "-ISource/PosadkaBake/Private", str(src), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)
