"""Сравнить два полных экспорта 24 машин из Coachwork одной версии.
Первый собрать с -DP35_BEFORE_CONTOUR, второй со штатными флагами.
python3 Tests/BodyContour.py Saved/Before Saved/After > comparison.csv"""
import csv
from pathlib import Path
import sys

import numpy as np

from StockPanels import sections, PAINT, SOURCE


def area(v, f):
    p = v["p"].astype(np.float64)
    return np.cross(p[f[:, 1]] - p[f[:, 0]], p[f[:, 2]] - p[f[:, 0]])


def test(before, after, i):
    slots = original = current = pressed = shifted = 0
    peak = 0.
    for k in range(15):
        name = Path(str(i)) / f"{SOURCE[i]}_{k}.p35"
        old, new = [list(sections(d / name)) for d in (before, after)]
        if [s[0] for s in old] != [s[0] for s in new]:
            raise ValueError(f"{name}: material slots")
        slots += len(new)
        for (_, a, f), (material, b, g) in zip(old, new):
            original += len(f)
            current += len(g)
            if material not in (1, *PAINT) or k in (4, 5, 6, 7):
                if not (np.array_equal(a, b) and np.array_equal(f, g)):
                    raise ValueError(f"{name}: unexpected edit to {material}")
                continue
            if any(not np.array_equal(a[key], b[key][:len(a)]) for key in ("uv", "c")):
                raise ValueError(f"{name}: UV or paint mask {material}")
            dist = np.linalg.norm(b["p"][:len(a)] - a["p"], axis=1)
            peak = max(peak, dist.max(initial=0) * 10.)
            pressed += np.count_nonzero(dist > .1)
            shifted += np.count_nonzero(np.linalg.norm(b["n"][:len(a)] - a["n"], axis=1) > .01)
            # Первый потомок начинается со старого индекса, остальные с середины ребра.
            parent = np.cumsum(g[:, 0] < len(a)) - 1
            if material == 1:
                if len(g) != len(f) or any(not np.array_equal(a[key][f], b[key][g]) for key in ("uv", "c")):
                    raise ValueError(f"{name}: trim corner attributes")
                parent = np.arange(len(f))
            if parent[-1] + 1 != len(f) or parent[0] != 0:
                raise ValueError(f"{name}: triangle partition")
            x, y = area(a, f)[parent], area(b, g)
            bad = (np.einsum("ij,ij->i", x, y) <= 0.) & (np.einsum("ij,ij->i", x, x) > 1.e-12)
            if bad.any():
                raise ValueError(f"{name}: {bad.sum()} overturned faces, material {material}, first {parent[bad][0]}")
    if not pressed or not shifted or not original < current < original * 1.35:
        raise ValueError(f"{name}: geometry budget {original} -> {current}, changed {pressed}/{shifted}")
    return i, slots, original, current, pressed, shifted, round(peak, 3)


if __name__ == "__main__":
    writer = csv.writer(sys.stdout, lineterminator="\n")
    writer.writerow(("model", "slots", "before", "after", "moved_gt_1mm", "normal_change_gt_0.01", "max_mm"))
    for model in range(len(SOURCE)):
        writer.writerow(test(Path(sys.argv[1]), Path(sys.argv[2]), model))
