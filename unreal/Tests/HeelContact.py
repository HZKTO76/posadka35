"""Проверка раннего контакта по геометрии CordCut и позам TyreOnset.
Запускать из unreal/ командой Tests/check_tyre_onset.sh <каталог TyreFlex>.
"""
import csv
import sys
from pathlib import Path
import numpy as np
from TornContact import PROFILES, seated, tread_mask
from TyreSurface import smooth, mesh, offset
from TyreFootprint import normals


def replay(root, model, side, rows):
    name = f"stock_{PROFILES[model]}_tyre_{'r' if side > 0 else 'l'}.p35"
    prior, original = mesh(root/"before"/name)
    vertices, edited = mesh(root/"cut"/name)
    n = len(prior)
    if (len(vertices) != n+480 or len(edited) != len(original)+480 or
            not np.array_equal(prior, vertices[:n])):
        raise ValueError("Heel moved a source vertex or changed the budget")
    p, indices = np.unique(vertices[:, :3], axis=0, return_inverse=True)
    ids = indices.reshape(-1)
    old, f = ids[original], ids[edited]
    split = np.r_[np.any(f[:len(old)] != old, axis=1), np.ones(480, bool)]
    if split.sum() != 720 or (edited[split] < n).all(axis=1).any():
        raise ValueError("Unexpected heel topology")
    base_ids, used = np.unique(old), np.unique(f)
    ref = normals(p, f)
    valid = np.linalg.norm(ref, axis=1) > 1.e-6
    lugs = tread_mask(vertices, edited, ids) if model == 17 else None
    for r in rows:
        if r["id"] != model or r["side"] != side:
            continue
        s, w, h, drop, rim = (r[k] for k in ("scale", "width", "height", "drop", "flange"))
        scale = np.array([s, w, s])
        plane = scale*np.array([r["nx"], r["axis"], r["nz"]])
        down = -plane[[0, 2]]/np.linalg.norm(plane[[0, 2]])
        q = p+offset(p, drop, 1., 0., side, rim, down, True, r["shift"], r["angle"], r["arc"],heel=True,road_tread=model==3)
        late = np.float32(smooth(.98, 1., r["loss"])*smooth(.01, .05, r["wear"]))
        before = seated(p, q, plane, h, drop, rim, side, late, lugs=lugs, heel=True,samara=model==3,tear=1.)
        after = seated(p, q, plane, h, drop, rim, side, r["weight"], lugs=lugs, heel=True,samara=model==3,tear=1.)
        if not np.isfinite(after).all():
            raise ValueError("Invalid WPO")
        depth = 10*(before[base_ids]@plane+h).min()
        result = 10*(after[used]@plane+h).min()
        metric = np.array([s*w, s*s, s*w])**2
        a, b = normals(before, f)*ref, normals(after, f)*ref
        # У неизменных граней сравниваем маски, у новых запрещён любой перегиб.
        local = valid & (b.sum(1) < 0.)
        world = valid & (b@metric < 0.)
        added = local & (split | (a.sum(1) >= 0.))
        scaled = world & (split | (a@metric >= 0.))
        if result < -4.71 or result < depth-.001 or added.any() or scaled.any():
            raise ValueError((name, r, depth, result, added.sum(), scaled.sum()))
        yield [model, side, int(r["wet"]), int(r["camber"]), int(r["tick"]), r["air"], late,
               r["weight"], depth, result, local.sum(), world.sum(), added.sum(), scaled.sum()]


def main():
    root = Path(sys.argv[1])
    with (root/"after.csv").open() as fp:
        rows = [{k:float(v) for k,v in row.items()} for row in csv.DictReader(fp)]
    out = csv.writer(sys.stdout, lineterminator="\n")
    out.writerow("id side wet camber tick air old_weight weight old_mm new_mm local world added_local added_world".split())
    for model in (3, 17):
        for side in (-1, 1):
            series = list(replay(root, model, side, rows))
            if len({tuple(r[2:5]) for r in series}) != 1584 or len(series) != 1584:
                raise ValueError("Incomplete onset replay")
            out.writerows(series)
            sys.stdout.flush()


if __name__ == "__main__":
    main()
