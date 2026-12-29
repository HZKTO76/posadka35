"""Сверка полного прогона WheelSweep. Пути к каталогам до и после."""
import csv
import math
from pathlib import Path
import sys

ANGLES = (0., .1, .15, .2, .35, .45, .55, .62)
SPEEDS = (13., 19.4, 25.)
COUNTS = "tyre rim brake body cover arch door other".split()


def load(folder, folds):
    path = folder / ("scan--folds.csv" if folds else "scan.csv")
    rows = {}
    with path.open(newline="", encoding="utf-8") as f:
        for r in csv.DictReader(f):
            speed, side = float(r["mps"]), int(r["side"])
            tick, wheel, kind = int(r["tick"]), int(r["corner"]), r["case"]
            angle = float(r["angle_rad"])
            key = speed, side, tick, wheel, kind, angle if kind == "S" else 0.
            pose = tuple(float(r[p]) for p in ("x_cm", "y_cm", "toe_rad", "angle_rad"))
            modes = int(r["bumper"]), int(r["wing"])
            hits = tuple(int(r[p]) for p in COUNTS)
            if (key in rows or None in r or speed not in SPEEDS or side not in (-1, 1) or
                    int(r["folds"]) != folds or tick not in range(121) or wheel not in (0, 1) or
                    kind not in ("S", "A", "D") or not all(map(math.isfinite, pose)) or
                    (kind == "S" and abs(angle) not in ANGLES) or (kind == "A" and angle >= 0) or
                    (kind == "D" and angle <= 0) or not all(v in range(4) for v in modes) or
                    min(hits) < 0 or sum(hits[:3]) != sum(hits[3:]) or (not tick and any(hits))):
                raise ValueError(f"{path}: invalid or duplicate sample {key}")
            rows[key] = pose, modes, hits
    if len(rows) != len(SPEEDS) * 2 * 121 * 2 * (2 * len(ANGLES) + 1):
        raise ValueError(f"{path}: incomplete sweep")
    return rows


def compare(before, after):
    table = csv.writer(sys.stdout, lineterminator="\n")
    table.writerow(["mps", "folds", "angles", "run", "samples", "crossings", *COUNTS, "sleep_changes"])
    for folds in (0, 1):
        old, new = load(before, folds), load(after, folds)
        sleep = set()
        for key, (pose, modes, hits) in new.items():
            ref, state, _ = old[key]
            if pose != ref or modes[1] != state[1] or (modes[0] != state[0] and {modes[0], state[0]} != {2, 3}):
                raise ValueError(f"pose or attachment changed at {key}")
            if any(hits):
                raise ValueError(f"wheel contact at {key} in folds={folds}, {hits}")
            if modes != state:
                sleep.add(key[:3])
        for speed in SPEEDS:
            for label, kinds in [("grid", {"S"}), ("controls", {"A", "D"})]:
                for run, data in [("before", old), ("after", new)]:
                    rows = [hits for (v, _, tick, _, kind, _), (_, _, hits) in data.items()
                            if tick > 0 and v == speed and kind in kinds]
                    table.writerow([speed, folds, label, run, len(rows), sum(map(any, rows)),
                                    *map(sum, zip(*rows)), sum(k[0] == speed for k in sleep)])


if __name__ == "__main__":
    compare(Path(sys.argv[1]), Path(sys.argv[2]))
