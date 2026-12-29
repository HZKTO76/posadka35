"""Из unreal/ после Tests/check_partial_contact.sh, без рендера UE.
python3 -B Tests/PartialGrade.py Saved/Partial.XXXXXX > Saved/grade.csv

Как в SlopeProbe, поворачиваем дорогу и колесо как целое. Поза, нагрузка и
CPD 20..24 в локальных координатах остаются из TyreOnset --partial.
Меняется только вертикаль мира в материале. Это тест WPO, не движения шасси.
"""
import argparse
import csv
import os
from pathlib import Path
import sys

os.environ["OPENBLAS_NUM_THREADS"] = os.environ["OMP_NUM_THREADS"] = "1"
import numpy as np
from TornContact import PROFILES, mesh, normals, offset, seated, smooth, tread_mask

GRADES = (-10, -5, -2, 2, 5, 10)
# Начало утечки, нулевое давление, нагруженный борт, сход, износ.
# Включаем прежние проблемы штампа на шагах 10, 17, 82, 192, 238.
TICKS = (*range(1, 11), 12, 17, 18, 30, 61, 75, 82, 90, 135, 175, 192, 238, 246, 264)
KEY = ("id", "side", "wet", "camber", "tick")


def unit(v):
    return v / np.linalg.norm(v)


def load(path):
    with path.open() as source:
        rows = [{k:float(v) for k,v in rec.items()} for rec in csv.DictReader(source)]
    keyed = {tuple(r[k] for k in KEY):r for r in rows}
    expected = {(m, s, w, c, t) for m in (3, 17) for s in (-1, 1)
                for w in (0, 1) for c in (0, 10, 20) for t in range(1, 265)}
    if set(keyed) != expected or len(rows) != len(keyed):
        raise ValueError(f"missing or duplicate frames in {path}")
    return {tuple(map(int,k)):r for k,r in keyed.items()}


def replay(root, model, side, poses, flat, limits):
    name = f"stock_{PROFILES[model]}_tyre_{'r' if side > 0 else 'l'}.p35"
    vertices, faces = mesh(root/name)
    p, ids = np.unique(vertices[:, :3], axis=0, return_inverse=True)
    ids = ids.reshape(-1)
    f = ids[faces]
    used = np.unique(f)
    ref = normals(p, f)
    valid = np.linalg.norm(ref, axis=1) > 1.e-6
    lugs = tread_mask(vertices, faces, ids) if model == 17 else None
    for key, row in poses.items():
        if key[:2] != (model, side) or key[4] not in TICKS:
            continue
        s, w, h, drop, rim, weight = (row[k] for k in ("scale","width","height","drop","flange","weight"))
        if not (.60 < row["tear"] < .63 and 0. < weight <= 1.
                and weight == flat[key]["weight"] and row["tear"] == flat[key]["tear"]):
            raise ValueError(("unexpected partial fixture", key))
        dims = np.array([s, w, s])
        metric = np.array([s*w, s*s, s*w])**2
        normal = np.array([row["nx"], row["axis"], row["nz"]])
        plane = dims*normal
        down = -unit(plane[[0, 2]])
        # Положительный уклон поднимается в сторону +X движения.
        along = unit(np.array([normal[2], 0., -normal[0]]))

        def measure(axis, revised=True):
            q = p+offset(p, drop, row["tear"], 0., side, rim, axis.copy(), True,
                         row["shift"], row["angle"], row["arc"],heel=revised)
            v = seated(p, q, plane, h, drop, rim, side, weight, lugs=lugs, first_down=axis, heel=revised, tear=row["tear"])
            if not np.isfinite(v).all():
                raise ValueError(("non-finite deformation", key))
            orientation = normals(v, f)*ref
            return (10.*(v[used]@plane+h).min(),
                    np.count_nonzero(valid & (orientation.sum(1) < 0.)),
                    np.count_nonzero(valid & (orientation@metric < 0.)),
                    10.*np.linalg.norm((v[used]-p[used])*dims, axis=1).max())

        aligned = measure(down)
        if not abs(aligned[0]-flat[key]["low_mm"]) <= 1.e-5:
            raise ValueError(("flat replay inconsistent", key))
        methods = [("linear", weight), ("road", 1.)]
        methods += [(f"smooth{x:g}", weight+(1.-weight)*float(smooth(0., x, weight))) for x in limits]
        for grade in GRADES:
            up = unit(normal+along*(.01*grade))
            vertical = -unit(up[[0, 2]])
            cache = {1.:aligned}
            # Меняется только ось первичного сжатия. Seat получает реальный CPD24.
            for label, blend in methods:
                if label=="linear":
                    current = measure(unit((1.-blend)*vertical+blend*down),False)
                elif blend not in cache:
                    cache[blend] = measure(unit((1.-blend)*vertical + blend*down))
                if label!="linear":
                    current = cache[blend]
                yield (*key, grade, row["tear"], weight, label, blend, *current,
                       current[0]-aligned[0])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("--sweep", action="store_true", help="also report longer ramps")
    args = parser.parse_args()
    poses = load(args.root/"poses.csv")
    flat = load(args.root/"surface.csv")
    limits = (.25, .30, .35, .40, .50, .60, .75) if args.sweep else (.25,)
    out = csv.writer(sys.stdout, lineterminator="\n")
    out.writerow((*KEY, "grade_pct","tear","weight","method","axis_blend","low_mm",
                  "local_turns","world_turns","max_wpo_mm","vs_flat_mm"))
    errors = []
    for model in (3, 17):
        for side in (-1, 1):
            count = 0
            for rec in replay(args.root, model, side, poses, flat, limits):
                count += 1
                out.writerow(rec)
                method, _, low, local, world, wpo, diff = rec[8:]
                if method in ("road", "smooth0.25") and (
                        low < -4.77 or local or world or wpo > 120. or abs(diff) > 1.e-5):
                    errors.append(rec)
            sys.stdout.flush()
            if count != 6*len(TICKS)*len(GRADES)*(2+len(limits)):
                raise ValueError("incomplete sample")
    if errors:
        raise ValueError((len(errors), errors[:2]))


if __name__ == "__main__":
    main()
