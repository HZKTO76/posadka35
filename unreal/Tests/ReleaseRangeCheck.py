"""Check the five wall speeds against a matched ReleaseRange CSV from the same fleet."""

import argparse
import csv
import itertools
import math
from pathlib import Path

from ReleaseCheck import LOOSE

SPEEDS = (17.4, 18.4, 19.4, 20.4, 21.4)


def read(path):
    rows, starts = {}, {}
    with path.open(encoding="utf-8", newline="") as stream:
        for number, row in enumerate(csv.DictReader(stream), 2):
            key = int(row["variant"]), float(row["speed_mps"]), int(row["panel"])
            first, hits, pairs, later, last = (int(row[name]) for name in (
                "release_step", "crossing_rows", "pairs", "late_pairs", "last_contact"))
            travel = float(row["release_travel_cm"])
            initial = pairs - later
            later_hits = hits - int(initial > 0)
            if (key in rows or None in row or not row["car"] or not 1 <= first <= 30
                    or not 0 <= later <= pairs or not 0 <= hits <= min(31 - first, pairs)
                    or not math.isfinite(travel) or travel < 0 or bool(pairs) != bool(hits)
                    or not 0 <= later_hits <= later or bool(later) != bool(later_hits)
                    or (not hits and last != 0) or (hits and not first + later_hits <= last <= 30)
                    or (last > first) != bool(later)):
                raise ValueError(f"{path} invalid measurement on line {number}")
            starts[key] = row["car"], first
            rows[key] = hits, pairs, later, travel
    if rows.keys() != set(itertools.product(range(24), SPEEDS, LOOSE)):
        raise ValueError(f"{path} expected 24 cars, five speeds and five loose panels per trial")
    return starts, rows


def summarize(results, speed):
    rows = [r for k, r in results.items() if k[1] == speed]
    hits, pairs, late, travel = zip(*rows)
    return f"{sum(hits)} / {sum(pairs)} / {sum(late)} / {max(travel):.3f}"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("baseline", type=Path)
    parser.add_argument("current", type=Path)
    args = parser.parse_args()
    try:
        old_starts, before = read(args.baseline)
        new_starts, after = read(args.current)
    except (ValueError, KeyError, TypeError, OSError, csv.Error) as error:
        parser.error(str(error))
    if old_starts != new_starts:
        parser.error("car names or release steps differ, review the trajectories first")
    print("speed: crossing rows / pairs / later pairs / peak release travel in cm")
    for speed in SPEEDS:
        print(f"{speed}: {summarize(before, speed)} -> {summarize(after, speed)}")
    failures = 0
    for key, (_, pairs, later, _) in after.items():
        old_initial = before[key][1] - before[key][2]
        if later or (pairs > later and not old_initial):
            print(f"late or new initial crossing for {key}: {before[key][:3]} -> {after[key][:3]}")
            failures += 1
    return int(failures != 0)


if __name__ == "__main__":
    raise SystemExit(main())
