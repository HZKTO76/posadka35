"""Check matching 24-car BumperStrain sweeps, including coverage and local field orientation."""

import argparse
import csv
import itertools
import math
from pathlib import Path


def read(path, speeds, steps):
    rows = {}
    with path.open(encoding="utf-8", newline="") as src:
        for line, row in enumerate(csv.DictReader(src), 2):
            key = int(row["variant"]), float(row["speed"]), int(row["side"]), int(row["step"])
            car, vertices, mode = row["car"], int(row["vertices"]), int(row["mode"])
            ratio, det = float(row["p99_edge_ratio"]), float(row["min_det"])
            if (None in row or key in rows or not car or mode not in range(4) or vertices <= 0
                    or int(row["non_positive"]) != 0 or ratio <= 0 or det <= 0
                    or not all(math.isfinite(float(row[k])) for k in
                               ("min_det", "p99_edge_ratio", "x_cm", "y_cm", "z_cm"))):
                raise ValueError(f"{path}:{line}: invalid or repeated sample, or inverted field")
            rows[key] = (car, vertices, mode), ratio
    expected = set(itertools.product(range(24), speeds, (-1, 0, 1), range(1, steps + 1)))
    if rows.keys() != expected:
        raise ValueError(f"{path}: expected all {len(expected)} model/speed/side/step combinations")
    return rows


def compare(before, after):
    peaks = [[0., 0.] for _ in range(24)]
    for key, (metadata, old) in before.items():
        current, new = after[key]
        if current != metadata:
            raise ValueError(f"{key}: car, vertex count or panel state differs")
        pair = peaks[key[0]]
        pair[0], pair[1] = max(pair[0], old), max(pair[1], new)
    for name, samples in (("before", before), ("after", after)):
        worst = max(samples, key=lambda k: samples[k][1])
        count = sum(value > 1.5 for _, value in samples.values())
        print(f"{name}: {count}/{len(samples)} poses above 1.5, peak P99 {samples[worst][1]:.6f} at {worst}")
    worse = [i for i, (a, b) in enumerate(peaks) if b > a + 1.e-5]
    print(f"Peak P99 reduced for {sum(b < a for a, b in peaks)}/24 models")
    if worse:
        print("Higher peak P99 on models", *worse)
    return int(bool(worse))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("before", type=Path)
    parser.add_argument("after", type=Path)
    parser.add_argument("--loads", action="store_true", help="compare the nine-step wall and corner trials")
    args = parser.parse_args()
    speeds, steps = ((13., 19.4, 25.), 9) if args.loads else ((19.4,), 15)
    try:
        return compare(read(args.before, speeds, steps), read(args.after, speeds, steps))
    except (ValueError, KeyError, TypeError, OSError, csv.Error) as error:
        parser.error(str(error))


if __name__ == "__main__":
    raise SystemExit(main())
