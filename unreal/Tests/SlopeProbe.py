"""Replay a rigid rotation of wheel AND road on the real P35M cuts.

From unreal/, after Tests/check_torn_contact.sh:
python3 -B Tests/SlopeProbe.py Saved/TornContact.XXXXXX > Saved/slope.csv
The chassis and contact pose remain fixed relative to the road. The grade
rotates world up relative to both. This isolates a shader discrepancy,
without simulating additional chassis motion on slopes.
"""
import argparse
import csv
import os
from pathlib import Path
import sys

os.environ["OPENBLAS_NUM_THREADS"] = os.environ["OMP_NUM_THREADS"] = "1"
import numpy as np
from TornContact import PROFILES, mesh, offset, normals, seated, tread_mask


def unit(x):
    return x / np.linalg.norm(x)


def run(folder, rows, model, side, partial):
    name = f"stock_{PROFILES[model]}_tyre_{'r' if side > 0 else 'l'}"
    vertices, faces = mesh(folder / "cut" / (name+".p35"))
    p, ids = np.unique(vertices[:, :3], axis=0, return_inverse=True)
    f = ids.reshape(-1)[faces]
    used = np.unique(f)
    lugs = tread_mask(vertices, faces, ids.reshape(-1)) if model == 17 else None
    ref = normals(p, f)
    valid = np.linalg.norm(ref, axis=1) > 1.e-6
    for (idx, s, wet, camber), row in rows.items():
        if (idx, s) != (model, side):
            continue
        scale, width = row["scale"], row["width"]
        dims = np.array([scale, width, scale])
        metric = np.array([scale*width, scale**2, scale*width])**2
        normal = unit(np.array([row["nx"], row["axis"], row["nz"]]))
        plane = dims*normal
        forward = unit(np.array([-normal[2], 0., normal[0]]))
        down = -unit(plane[[0, 2]])
        height, drop, flange = row["height"], row["drop"], row["flange"]

        def rubber(axis):
            return p+offset(p, drop, 1., 0., side, flange, axis, True, side, 0., np.pi)

        def measure(axis, weight):
            q = rubber(axis)
            v = seated(p, q, plane, height, drop, flange, side, weight, lugs=lugs, first_down=axis)
            base = (normals(q, f)*ref)@metric
            changed = (normals(v, f)*ref)@metric
            added = np.count_nonzero(valid & (base >= 0.) & (changed < 0.))
            return (10.*(v[used]@plane+height).min(), added,
                    10.*np.linalg.norm((v[used]-p[used])*dims, axis=1).max())

        aligned = measure(down, 1.)
        for grade in (-5, -2, 2, 5):
            world = unit(normal+forward*(grade*.01))
            gravity = -unit(world[[0, 2]])
            weights = ((0., .5, 1.) if partial else (0., 1.)) if model == 17 else ((.5, 1.) if partial else (1.,))
            for weight in weights:
                old = measure(gravity, weight)
                # These cuts were built without --heel, so CPD 26 stays zero.
                new_axis = (gravity if weight == 0. else down if weight == 1. else
                            unit((1.-weight)*gravity + weight*down))
                new = aligned if weight == 1. else measure(new_axis, weight)
                yield (model, side, wet, camber, int(row["tick"]), grade, weight, *old, *new)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    parser.add_argument("--partial", action="store_true", help="include synthetic weight 0.5")
    args = parser.parse_args()
    rows = {}
    with (args.folder/"poses.csv").open() as source:
        for rec in csv.DictReader(source):
            key = tuple(int(rec[k]) for k in ("id","side","wet","camber"))
            row = {k:float(v) for k,v in rec.items()}
            if key not in rows or rows[key]["tick"] < row["tick"]:
                rows[key] = row  # last supported frame of each run
    if len(rows) != 12*len(PROFILES):
        raise ValueError("missing reference poses")
    out = csv.writer(sys.stdout, lineterminator="\n")
    out.writerow(("id","side","wet","camber","tick","grade_percent","weight",
                  "old_mm","old_flips","old_wpo_mm","new_mm","new_flips","new_wpo_mm"))
    bad = []
    for model in PROFILES:
        for side in (-1, 1):
            for record in run(args.folder, rows, model, side, args.partial):
                out.writerow(record)
                w = record[6]
                if (w == 0. and record[7:10] != record[10:13]) or record[12] > 120. or (
                        (w > 0. and record[11]) or (w == 1. and record[10] < -4.)):
                    bad.append(record)
            sys.stdout.flush()
    if bad:
        raise ValueError(f"{len(bad)} failures: {bad[:2]}")


if __name__ == "__main__":
    main()
