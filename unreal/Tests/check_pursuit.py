"""Run the standalone UE pursuit tests with a C++20 compiler. No editor required."""
from concurrent.futures import ThreadPoolExecutor
import argparse
import json
import math
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "Saved/PursuitQA"
DATA = ROOT / "Content/PosadkaData/runtime"
TESTS = ("Pursuit", "Roadblock", "SpikeRun", "TyreDamage", "Traffic",
         "PursuitTeam", "PursuitVisibility", "PursuitCity", "BlockSafety", "PatrolTraffic", "SpikeScenarios", "TrafficEnds")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", default="c++", help="GCC or Clang driver")
    parser.add_argument("--jobs", type=int, default=2)
    args = parser.parse_args()
    OUT.mkdir(parents=True, exist_ok=True)
    roads = DATA / "traffic.bin"
    cities = json.loads((DATA / "world.json").read_text(encoding="utf-8"))["starts"]
    assert len(cities) == 5
    starts = "".join(f"{c['position'][0]*.01} {c['position'][1]*.01} {math.radians(c['yaw'])}\n"
                     for c in cities)

    def build(name):
        subprocess.run([args.compiler, "-std=c++20", "-O2", "-Wall", "-Wextra", "-pedantic",
                        ROOT / f"Tests/{name}.cpp", "-o", OUT / name], check=True)

    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        list(pool.map(build, TESTS))

    def run(test, *arguments, stdin=None, csv=None):
        print(test, flush=True)
        command = [OUT / test, *arguments]
        if csv:
            with (OUT / csv).open("wb") as dst:
                subprocess.run(command, stdout=dst, check=True)
        else:
            subprocess.run(command, input=stdin, text=True, check=True)

    run("Pursuit", roads)
    run("Roadblock", roads)
    run("SpikeRun", csv="spike.csv")
    assert len((OUT / "spike.csv").read_text().splitlines()) == 2280
    run("TyreDamage")
    run("Traffic", roads, OUT / "traffic.json", stdin=starts)
    trace = json.loads((OUT / "traffic.json").read_bytes())
    assert len(trace["posts"]) == 4 and len(trace["runs"]) == 6
    for i, recording in enumerate(trace["runs"]):
        assert len(recording["frames"]) == (960 if i == 5 else 160)
        for n, frame in enumerate(recording["frames"]):
            assert len(frame["cars"]) == 9 and abs(frame["t"] - n/20) < 1e-6
            assert any(light != 4 for light in frame["lights"])
    run("PursuitCity", roads, stdin=starts)
    run("PatrolTraffic")
    run("TrafficEnds", roads, csv="TrafficEnds.csv")
    run("PursuitTeam", roads, OUT / "Intercept.csv", csv="PursuitTeam.csv")
    run("PursuitVisibility", OUT / "Search.csv")
    run("BlockSafety", csv="BlockSafety.csv")
    run("SpikeScenarios", csv="SpikeRuns.csv")
    for name in ("Intercept", "Search", "SpikeRuns", "BlockSafety", "PursuitTeam"):
        sample = f"{name}.csv"
        if (OUT / sample).read_bytes() != (ROOT / "Docs" / sample).read_bytes():
            raise RuntimeError(f"Telemetry differs from Docs/{sample}. Inspect {OUT / sample}")
    print(f"{len(TESTS)} tests OK. Five CSV files match Docs.")


if __name__ == "__main__":
    main()
