"""ВАЗ-2114. Сравнение положения номера, колёс и передних крыльев на полных сериях."""
import csv
import math
from pathlib import Path
import sys

import ArchContacts


def plate(path):
    rows = {}
    with path.open(newline="", encoding="utf-8") as stream:
        for r in csv.DictReader(stream):
            key = float(r["mps"]), int(r["side"]), int(r["pole"]), int(r["tick"])
            if key in rows or None in r or any(not math.isfinite(float(value))
                                               for field, value in r.items() if field != "peak_mm" or value):
                raise ValueError(f"{path}: bad or repeated sample {key}")
            if int(r["mode"]) not in range(4) or int(r["samples"]) < 2000 or int(r["checks"]) <= 0:
                raise ValueError(f"{path}: invalid plate or support at {key}")
            if not r["peak_mm"] and int(r["mode"]) < 2:
                raise ValueError(f"{path}: no backing at {key}")
            rows[key] = r
    expected = {(speed, side, pole, step) for speed in (13., 19.4, 25.) for side in (0, -1, 1)
                for pole in range(1 + abs(side)) for step in range(121)}
    if rows.keys() != expected:
        raise ValueError(f"{path}: incomplete plate data")
    return rows


def joint(path, spec):
    wheel = ArchContacts.read(path, *spec)
    pairs = {}
    with path.open(newline="", encoding="utf-8") as stream:
        for r in csv.DictReader(stream):
            corner = int(r["corner"])
            count = int(r["wing_door"])
            if corner in (0, 1) and int(r["panel"]) == 8 + corner:
                if count < 0:
                    raise ValueError(f"{path}: invalid pair count")
                pairs[int(r["tick"]), corner] = count
            elif count:
                raise ValueError(f"{path}: unexpected wing index")
    return wheel, pairs


def moved(before, after, where):
    if before == after:
        return False
    if {before, after} != {2, 3}:
        raise ValueError(f"{where}: attachment changed")
    return True


def summarize(before, after, writer):
    writer.writerow("run,folds,comparison,steps,obstructed,holder_pairs,holder_gap_mm,hidden_pct,"
                    "pair_mm,plane_mm,inverted,min_det,sleep_diff_steps".split(","))
    for folds in (0, 1):
        file = "full--folds.csv" if folds else "full.csv"
        old, new = (plate(d / file) for d in (before, after))
        changes = 0
        for key, r in new.items():
            ref = old[key]
            if ref["mask"] != r["mask"] or ref["checks"] != r["checks"]:
                raise ValueError(f"{file} {key}: bolt mask or mesh changed")
            changes += moved(int(ref["mode"]), int(r["mode"]), key)
            if (any(int(r[k]) for k in ("hidden", "shell", "insert", "holder_hits", "inverted"))
                    or float(r["holder_gap_mm"]) <= 0
                    or max(float(r["pair_mm"]), float(r["plane_mm"])) >= (.25 if folds else .01)):
                raise ValueError(f"{file} {key}: clearance or rigidity failed")
        for v, rows in (("before", old), ("after", new)):
            for label, test in [("all", None), ("post", 1), ("corner", 0), ("wall", -1)]:
                group = [r for (_, side, pole, step), r in rows.items()
                         if step and (test is None or (pole if side else -1) == test)]
                writer.writerow([label, folds, v, len(group),
                                 sum(any(int(r[k]) for k in ("hidden", "shell", "insert")) for r in group),
                                 sum(int(r["holder_hits"]) for r in group),
                                 min(float(r["holder_gap_mm"]) for r in group),
                                 round(100 * max(int(r["hidden"])/int(r["samples"]) for r in group), 2),
                                 max(float(r["pair_mm"]) for r in group),
                                 max(float(r["plane_mm"]) for r in group),
                                 sum(int(r["inverted"]) for r in group),
                                 min(float(r["min_det"]) for r in group),
                                 changes if label == "all" else ""])


def seams(before, after, writer):
    writer.writerow("run side folds steps old_rest new_rest old_pairs new_pairs wheel_pairs sleep_diff_ticks".split())
    for spec in ArchContacts.cases():
        case, _, side, folds = spec
        file = ArchContacts.filename(case, side, folds)
        (old, a), (new, b) = (joint(d / file, spec) for d in (before, after))
        changes = set()
        hits = 0
        for key, (pose, counts) in new.items():
            tick, _, part = key
            ref = old[key][0]
            if pose[1:] != ref[1:]:
                raise ValueError(f"{file} {key}: wheel moved")
            if moved(ref[0], pose[0], key):
                if part != 2:
                    raise ValueError(f"{file} {key}: only the loose bumper can change sleep time")
                changes.add(tick)
            if part in ArchContacts.PARTS:
                hits += sum(counts)
        if hits or sum(b.values()):
            raise ValueError(f"{file}: wheel or wing contact")
        rest_a = a[0, 0] + a[0, 1]
        rest_b = b[0, 0] + b[0, 1]
        writer.writerow([case, side, int(folds), ArchContacts.STEPS, rest_a, rest_b,
                         sum(a.values()) - rest_a, sum(b.values()) - rest_b, hits, len(changes)])


if __name__ == "__main__":
    if len(sys.argv) != 4 or sys.argv[1] not in ("plate", "seams"):
        raise SystemExit("FrontClearance.py plate|seams before_dir after_dir")
    check = summarize if sys.argv[1] == "plate" else seams
    check(Path(sys.argv[2]), Path(sys.argv[3]), csv.writer(sys.stdout, lineterminator="\n"))
