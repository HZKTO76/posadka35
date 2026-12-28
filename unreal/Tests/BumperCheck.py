"""Compare complete 24-car BumperLoads traces, keeping mounted and loose contacts separate."""

import argparse
import csv
import itertools
import math
from pathlib import Path

from ReleaseCheck import BODY

CASES = set(itertools.product(range(24), ("wall", "left", "right"), (13.0, 19.4, 25.0)))
PHASES = ("mounted", "release", "later")


def read(path):
    starts, steps, contacts = {}, set(), {}
    counts = {phase: [0, 0, 0] for phase in PHASES}
    with path.open(newline="", encoding="utf-8") as stream:
        for row in csv.DictReader(stream):
            key = int(row["variant"]), row["load"], float(row["speed_mps"])
            step, first, mode = (int(row[name]) for name in ("step", "release_step", "mode"))
            ident = row["car"], first
            if (key not in CASES or not row["car"] or not 0 <= first <= 6
                    or (not first and key[1:] == ("wall", 19.4))
                    or starts.setdefault(key, ident) != ident or (key, step) in steps):
                raise ValueError(f"{path} invalid or duplicate trial {key}, step {step}")
            steps.add((key, step))
            loose = first > 0 and step >= first
            if mode not in range(4) or (mode >= 2) != loose:
                raise ValueError(f"{path} inconsistent mode {key}, step {step}")
            panels = {j: int(row[f"panel_{j}"]) for j in BODY}
            zones = [int(row[f"{k}_pairs"]) for k in ("near", "far", "center")]
            pairs = int(row["pairs"])
            if (pairs != sum(panels.values()) or pairs != sum(zones) or min(zones) < 0
                    or min(panels.values()) < 0 or None in row
                    or any(not math.isfinite(float(row[k])) for k in row if k.endswith("_mm"))):
                raise ValueError(f"{path} invalid samples {key}, step {step}")
            phase = "mounted" if not loose else ("release" if step == first else "later")
            counts[phase][0] += 1
            counts[phase][1] += int(pairs > 0)
            counts[phase][2] += pairs
            if loose:
                contacts.update({(*key, step, j): n for j, n in panels.items() if n})
    expected = {(key, step) for key, (_, first) in starts.items()
                for step in range(1, max(1, first) + 6)}
    if starts.keys() != CASES or steps != expected:
        raise ValueError(f"{path} incomplete or unexpected trials or steps")
    print(f"{path.name}: {sum(first > 0 for _, first in starts.values())}/{len(starts)} released")
    for phase, (total, hit, pairs) in counts.items():
        print(f"  {phase}: {hit}/{total} crossing rows, {pairs} triangle pairs")
    return starts, contacts


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("baseline", type=Path)
    parser.add_argument("current", type=Path)
    parser.add_argument("--report", action="store_true", help="list new contacts without failing")
    args = parser.parse_args()
    try:
        base, old = read(args.baseline)
        current, new = read(args.current)
    except (ValueError, KeyError, TypeError, OSError, csv.Error) as error:
        parser.error(str(error))
    if base != current:
        parser.error("different cars or release steps, review trajectories before comparing")
    added = new.keys() - old.keys()
    print(f"Loose contacts per step: {len(old.keys() - new.keys())} removed, {len(added)} new")
    for key in sorted(added):
        model, load, speed, step, panel = key
        print(f"  variant {model} {load} {speed:g} m/s step {step} vs panel {panel}: {new[key]} pairs")
    return int(bool(added) and not args.report)


if __name__ == "__main__":
    raise SystemExit(main())
