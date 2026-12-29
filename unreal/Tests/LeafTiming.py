"""Aggregate three alternating DoorRepeat --cost + LeafCost runs. See Docs/Handoff/LeafCost.md."""
import argparse
import csv
import math
from pathlib import Path
from statistics import median


def table(path, columns, rows):
    with path.open("w", newline="") as stream:
        out = csv.writer(stream, lineterminator="\n")
        out.writerow(columns.split())
        for row in rows:
            out.writerow([round(x, 3) if isinstance(x, float) else x for x in row])


def stats(values):
    ordered = sorted(values)
    return [ordered[len(ordered) * i // 100] for i in (50, 95, 99)] + [ordered[-1]]


def middle(series):
    return list(map(median, zip(*series, strict=True)))


def steps(log, trial):
    line = next(line for line in log if line.startswith(trial + " "))
    fields = line.split()[1:]
    values = dict(zip(fields[::2], fields[1::2], strict=True))
    if values["samples"] != "864":
        raise ValueError(line)
    return [float(values[k]) for k in ("p50_us", "p95_us", "p99_us", "peak_us", "rays_per_step")]


def frames(log, trial, hz):
    stride = 120 // hz
    rows = [row for row in log if int(row["hz"]) == hz and row["trial"] == trial]
    expect = [(r, step) for r in range(1, 5) for step in range(stride, 73, stride)]
    if [(int(x["repeat"]), int(x["step"])) for x in rows] != expect:
        raise ValueError(f"Incomplete series for {trial} at {hz} Hz")
    keys = ("physics_us", "refresh_us", "door_us", "total_us")
    if not all(math.isfinite(float(x[k])) and float(x[k]) >= 0 for x in rows for k in keys):
        raise ValueError("Invalid clock")
    first = [x for x in rows if int(x["step"]) == 36 + stride]
    return stats(float(x["total_us"]) for x in rows) + [median(float(x[k]) for x in first) for k in keys]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    racks, totals = [], []
    for rev in ("old", "new"):
        logs, data = [], []
        for i in range(1, 4):
            logs.append((args.folder / f"{rev}-rack{i}.txt").read_text().splitlines())
            with (args.folder / f"{rev}-{i}.csv").open(newline="") as stream:
                data.append(list(csv.DictReader(stream)))
        for trial in ("control", "post"):
            racks.append([rev, trial, 864] + middle([steps(log, trial) for log in logs]))
        for trial in ("control", "post", "aperture", "hinge"):
            for hz in (30, 60, 120):
                values = middle([frames(log, trial, hz) for log in data])
                totals.append([rev, trial, hz, 4 * 72 // (120 // hz)] + values)
    args.output.mkdir(exist_ok=True, parents=True)
    table(args.output / "Rack.csv", "rev trial steps p50_us p95_us p99_us peak_us rays_per_step", racks)
    table(args.output / "Frames.csv", "rev trial hz frames p50_us p95_us p99_us peak_us "
          "next_physics_us next_refresh_us next_door_us next_total_us", totals)


if __name__ == "__main__":
    main()
