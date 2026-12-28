"""Compare two wall70 CSVs from ReleaseFleet on the same 24-car set."""

import argparse
import csv
from pathlib import Path

LOOSE = (1, 2, 5, 6, 7)
BODY = tuple(i for i in range(15) if i not in LOOSE)


def read(path):
    rows = {}
    starts = {}
    contacts = set()
    with path.open(encoding="utf-8", newline="") as stream:
        for line, row in enumerate(csv.DictReader(stream), 2):
            model, step, panel, mode, first, stock, total = (
                int(row[k]) for k in ("variant", "step", "panel", "mode", "release_step", "stock_pairs", "pairs")
            )
            key = model, step, panel
            counts = {j: int(row[f"panel_{j}"]) for j in BODY}
            initial = first, row["car"], stock
            if (model not in range(24) or panel not in LOOSE or mode not in (2, 3)
                    or not 1 <= first <= step <= 30 or not row["car"] or stock < 0
                    or key in rows or min(counts.values()) < 0 or sum(counts.values()) != total
                    or starts.setdefault((model, panel), initial) != initial):
                raise ValueError(f"{path}:{line} invalid record")
            rows[key] = total
            contacts.update((*key, j) for j, n in counts.items() if n)
    for model in range(24):
        for panel in LOOSE:
            first, _, _ = starts[model, panel]
            for step in range(first, 31):
                if (model, step, panel) not in rows:
                    raise ValueError(f"{path} missing {model=} {step=} {panel=}")
    late = sum(n for (m, s, k), n in rows.items() if s > starts[m, k][0])
    print(f"{path.name}: {len(rows)} rows, {sum(n > 0 for n in rows.values())} crossing rows, "
          f"{sum(rows.values())} triangle pairs ({late} after the release step)")
    return {k: v[:2] for k, v in starts.items()}, contacts


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("baseline", type=Path)
    parser.add_argument("current", type=Path)
    args = parser.parse_args()
    try:
        starts, before = read(args.baseline)
        current, after = read(args.current)
    except (ValueError, KeyError, OSError, TypeError, csv.Error) as error:
        parser.error(str(error))
    if starts != current:
        parser.error("different cars or release steps, review trajectories before comparing")
    print(f"Body contacts per step: {len(before - after)} removed, {len(after - before)} new")
    for car, step, k, j in sorted(after - before):
        print(f"variant {car} step {step}: panel {k} crosses {j}")
    return int(bool(after - before))


if __name__ == "__main__":
    raise SystemExit(main())
