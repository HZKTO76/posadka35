"""Из unreal/ — python3 -B Tests/DentContact.py Saved/DentStudy > Saved/DentStudy/contact.csv

В каталоге нужны dents.csv из DentOnset и четыре P35M в cut/ из CordCut --heel 0 1.
Сравниваем прежнее отключение опоры при замине и CPD24 из SetTornContact.
Отрицательные расстояния означают проникновение в плоскость, мм.
"""
import argparse
import csv
import itertools
import sys
from pathlib import Path

import numpy as np
from TornContact import PROFILES, seated, tread_mask
from TyreFootprint import normals
from TyreSurface import mesh, offset


def series(root, model, side, traces, report):
    file = root/"cut"/f"stock_{PROFILES[model]}_tyre_{'l' if side < 0 else 'r'}.p35"
    v, tri = mesh(file)
    p, inv = np.unique(v[:, :3], axis=0, return_inverse=True)
    ids = inv.reshape(-1)
    faces = ids[tri]
    used = np.unique(faces)
    lugs = tread_mask(v, tri, ids) if model == 17 else None
    ref = normals(p, faces)
    valid = np.linalg.norm(ref, axis=1) > 1.e-6
    for (car, sign, wet, camber, hit), run in traces.items():
        if (car, sign) != (model, side) or not hit:
            continue
        target = traces[car, sign, wet, camber, 0]
        start = next(t for t, pos in run.items() if t > hit and pos["late"] > 0.)
        ticks = [hit] if report == "hit" else range(hit, 265) if report == "all" else sorted(
            set(range(hit-1, hit+14)) | {start-1, start, start+4, start+16, 264, 84, 120})
        for tick in ticks:
            r = run[tick]
            height, drop, rim, scale, width = (r[k] for k in ("height", "drop", "flange", "scale", "width"))
            plane = np.array([r[k] for k in ("px", "py", "pz")])
            down = -plane[[0, 2]]/np.linalg.norm(plane[[0, 2]])
            folds = [tuple(r[f"{key}{i}"] for key in ("dent","site","span")) for i in range(4) if r[f"dent{i}"]]
            q = p+offset(p, drop, r["tear"], r["cut"], side, rim, down, True, r["shift"], r["angle"],
                         r["arc"], rim_folds=folds,heel=True,road_tread=model==3)
            def sample(weight):
                return seated(p, q, plane, height, drop, rim, side, weight, lugs=lugs, heel=True, samara=model == 3, tear=r["tear"])
            prior = np.float32(r["late"] if folds else r["full"])
            a, b = sample(prior), sample(r["weight"])
            if not np.isfinite(a).all() or not np.isfinite(b).all():
                raise ValueError("non-finite contact")
            old = 10.*(a[used]@plane+height).min()
            new = 10.*(b[used]@plane+height).min()
            current, full = (normals(x, faces)*ref for x in (a, b))
            metric = np.array([scale*width, scale**2, scale*width])**2
            al, bl = valid & (current.sum(1)<0.), valid & (full.sum(1)<0.)
            aw, bw = valid & (current@metric<0.), valid & (full@metric<0.)
            phase = np.arctan2(down[1], down[0])
            delta = np.remainder(phase-r["site0"]+np.pi, 2.*np.pi)-np.pi
            if new < -4.71 or new < old-.001 or (bl & ~al).any() or (bw & ~aw).any():
                raise ValueError((model, side, wet, camber, hit, tick, old, new, (bl & ~al).sum(), (bw & ~aw).sum()))
            yield (model, side, wet, camber, hit, tick, start, prior, r["weight"], r["dent0"]*scale*10.,
                   r["site0"], delta, height, 10.*(height-target[tick]["height"]), old, new,
                   al.sum(), bl.sum(), (bl & ~al).sum(), aw.sum(), bw.sum(), (bw & ~aw).sum())


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("root", type=Path)
    cli.add_argument("--sample", choices=("hit", "transition", "all"), default="transition")
    args = cli.parse_args()
    out = csv.writer(sys.stdout, lineterminator="\n")
    out.writerow("id side wet camber hit tick late_start prior weight dent_mm site phase height hub_delta_mm prior_mm "
                 "actual_mm prior_local local added_local prior_world world added_world".split())
    seen = set()
    with (args.root/"dents.csv").open() as stream:
        rows = csv.DictReader(stream)
        groups = itertools.groupby(rows, key=lambda row: (int(row["id"]), int(row["side"])))
        for (model, side), group in groups:
            traces = {}
            for row in group:
                key = tuple(int(row[k]) for k in ("id", "side", "wet", "camber", "hit"))
                traces.setdefault(key, {})[int(row["tick"])] = {k:float(v) for k,v in row.items()}
            if len(traces)!=36 or any(set(rows)!=set(range(1,265)) for rows in traces.values()):
                raise ValueError("incomplete series")
            out.writerows(series(args.root,model,side,traces,args.sample))
            sys.stdout.flush()
            seen.add((model, side))
    if seen != {(3,-1), (3,1), (17,-1), (17,1)}:
        raise ValueError("missing tyre")


if __name__ == "__main__":
    main()
