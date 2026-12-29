"""Compare HubClearance exports for the stock 2114, including the late settling of the wing."""
import argparse
import csv
import math
from pathlib import Path
import subprocess
import sys

STEPS = 120
PARTS = {0: "body", 2: "bumper", 8: "wing", 9: "wing", 10: "door", 11: "door"}
POSE = ("mode", "x_cm", "y_cm", "z_cm", "toe_rad", "lock_rad")
WHEEL = ("live_tyre", "live_rim", "live_brake")


def cases():
    for folds in (False, True):
        for case, speed, sides in (("post", 19.4, (-1, 1)), ("wall", 19.4, (0,)),
                                   ("load", 25, (-1, 1)), ("corner", 25, (-1, 1))):
            for side in sides:
                yield case, speed, side, folds


def filename(case, side, folds):
    return f"{case}-{side}{'--folds' if folds else ''}.csv"


def capture(args):
    args.out.mkdir(parents=True, exist_ok=True)
    for case, speed, side, folds in cases():
        kind = "load" if case == "wall" else case
        cmd = [args.binary.resolve(), args.runtime, args.fleet, args.wheels, args.brakes, "3",
               "--" + kind, str(speed), str(side), "--steps", str(STEPS), "--doors", "--strict"]
        if folds:
            cmd.append("--folds")
        with (args.out / filename(case, side, folds)).open("wb") as out:
            result = subprocess.run(cmd, stdout=out, check=False)
        if result.returncode not in (0, 1) or (result.returncode and not args.baseline):
            raise ValueError(f"{cmd} exited {result.returncode}")


def read(path, case, speed, side, folds):
    expected = ("load" if case == "wall" else case, speed, side, int(folds))
    data = {}
    with path.open(newline="", encoding="utf-8") as stream:
        for row in csv.DictReader(stream):
            key = tuple(int(row[k]) for k in ("tick", "corner", "panel"))
            tick, wheel, part = key
            identity = row["test"], float(row["m_s"]), int(row["side"]), int(row["folds"])
            pose = tuple(float(row[k]) for k in POSE)
            counts = tuple(int(row[k]) for k in WHEEL)
            if (identity != expected or row["variant"] != "3" or key in data or None in row
                    or tick not in range(STEPS + 1) or wheel not in range(4) or part not in range(15)
                    or min(counts) < 0 or not all(map(math.isfinite, pose)) or pose[-1] != 0.
                    or pose[0] not in range(4)):
                raise ValueError(f"{path} invalid sample {key}")
            data[key] = pose, counts
    if len(data) != (STEPS + 1)*4*15:
        raise ValueError(f"{path} missing samples")
    return data


def compare(args):
    out = csv.writer(sys.stdout, lineterminator="\n")
    out.writerow(["case", "speed_mps", "side", "folds", "part", "ticks", "before_frames",
                  "after_frames", "before_pairs", "after_pairs", "first_after", "last_after"])
    failures = []
    for spec in cases():
        case, speed, side, folds = spec
        name = filename(case, side, folds)
        old, new = (read(folder / name, *spec) for folder in (args.before, args.after))
        for key in old:
            if old[key][0] != new[key][0] or (key[0] == 0 and old[key] != new[key]):
                raise ValueError(f"{name} changed attachment, wheel transform or rest contact at {key}")
        for part in dict.fromkeys(PARTS.values()):
            hits = []
            for records in (old, new):
                # Count triangle pairs across all four wheels, one flag per step.
                hits.append([sum(sum(records[t, j, p][1]) for j in range(4)
                                 for p in PARTS if PARTS[p] == part) for t in range(1, STEPS+1)])
            a, b = hits
            steps = [t+1 for t, count in enumerate(b) if count]
            out.writerow([case, speed, side, int(folds), part, STEPS, sum(v > 0 for v in a),
                          len(steps), sum(a), sum(b), steps[0] if steps else "", steps[-1] if steps else ""])
            if steps:
                failures.append(f"{name} {part} at {steps[0]}")
    if failures:
        raise ValueError(", ".join(failures))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    modes = parser.add_subparsers(required=True)
    save = modes.add_parser("capture")
    for label in ("binary", "runtime", "fleet", "wheels", "brakes", "out"):
        save.add_argument(label, type=Path)
    save.add_argument("--baseline", action="store_true")
    save.set_defaults(run=capture)
    check = modes.add_parser("compare")
    check.add_argument("before", type=Path)
    check.add_argument("after", type=Path)
    check.set_defaults(run=compare)
    opts = parser.parse_args()
    try:
        opts.run(opts)
    except (ValueError, OSError, KeyError, TypeError, csv.Error) as error:
        parser.error(str(error))
