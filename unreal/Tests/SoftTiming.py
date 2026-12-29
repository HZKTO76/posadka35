"""Check the 24-car telemetry and aggregate the three alternating SoftTrace runs."""
import argparse
import csv
from math import isfinite
from pathlib import Path
from statistics import median


def read(path):
    with path.open(newline="") as stream:
        rows = list(csv.DictReader(stream))
    expected = [(i, s) for i in range(24) for s in ("front_slide", "side_repeat", "roof")]
    if [(int(r["id"]), r["scenario"]) for r in rows] != expected:
        raise ValueError(f"Incomplete scenario set in {path}")
    for row in rows:
        if int(row["steps"]) != 72 or not 0 < int(row["active_steps"]) <= 72:
            raise ValueError(f"Bad step count in {path}")
        p50, p95, p99 = [float(row[key]) for key in CLOCKS]
        if not 0 < p50 <= p95 <= p99 or not isfinite(p99):
            raise ValueError(f"Invalid timings in {path}")
    return rows


CLOCKS = ("p50_us", "p95_us", "p99_us")
VALUES = ("id", "profile", "scenario", "steps", "active_steps", "peak_mm", "final_mm", "broken")


def tails(folder, path):
    rows = []
    reference = None
    for v in ("old", "new"):
        data = []
        for i in range(1, 4):
            with (folder / f"tail-{v}-{i}.csv").open(newline="") as stream:
                part = list(csv.DictReader(stream))
            if len(part) != 576:
                raise ValueError("Incomplete tail series")
            data.extend(part)
        events = [(r["run"], r["step"], r["broken"]) for r in data]
        if reference is not None and reference != events:
            raise ValueError("Change in repeated impact")
        reference = events

        def stats(key):
            values = sorted(float(r[key]) for r in data)
            if not all(isfinite(x) and x >= 0 for x in values):
                raise ValueError("Invalid clock")
            return [values[len(values) * i // 100] for i in (50, 95, 99)] + [values[-1]]

        peak = max(data, key=lambda r: float(r["elapsed_us"]))
        rows.append([v, len(data)] + stats("elapsed_us") + stats("process_us") +
                    [peak["step"], peak["process_us"]])
    with path.open("w", newline="") as stream:
        writer = csv.writer(stream, lineterminator="\n")
        writer.writerow("version samples elapsed_p50_us elapsed_p95_us elapsed_p99_us elapsed_peak_us "
                        "process_p50_us process_p95_us process_p99_us process_peak_us "
                        "peak_step peak_step_process_us".split())
        writer.writerows(rows)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    runs = {v: [read(args.folder / f"{v}-{i}.csv") for i in range(1, 4)] for v in ("old", "new")}
    table = []
    for i, ref in enumerate(runs["old"][0]):
        if not all(run[i][k] == ref[k] for group in runs.values() for run in group for k in VALUES):
            raise ValueError(f"Changed motion or fracture count in row {i + 1}")
        times = [median(float(run[i][k]) for run in group) for group in runs.values() for k in CLOCKS]
        table.append([ref[k] for k in VALUES] + times)
    args.output.mkdir(parents=True, exist_ok=True)
    tails(args.folder, args.output / "Tail.csv")
    with (args.output / "Fleet.csv").open("w", newline="") as out:
        writer = csv.writer(out, lineterminator="\n")
        writer.writerow(list(VALUES) + [f"{v}_{k}" for v in runs for k in CLOCKS])
        writer.writerows(table)


if __name__ == "__main__":
    main()
