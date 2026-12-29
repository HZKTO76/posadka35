"""Check the actual city_15 bake result in memory against the original supports.
From unreal/ after RestoreData (output folder created by SquareGaps.py):
g++ -std=c++20 -O2 -ISource/PosadkaBake/Private Tests/SquareRim.cpp -o Saved/SquareGaps/SquareRim
python3 -B Tests/SquareRim.py Saved/SquareGaps/SquareRim --out Saved/SquareGaps
© OpenStreetMap contributors, ODbL 1.0.
"""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
from types import SimpleNamespace

import numpy as np
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components

from NorthPlants import DATA, check, read, write
from SquareGaps import samples, surface
from SquareProfile import intervals


def extra(src, baked):
    old, new = list(read(src)), list(read(SimpleNamespace(read_bytes=lambda: baked)))
    check(len(old) == len(new) == 26 and old[4][0] == 70, 'tile sections')
    for i, ((mi, v, f), (new_mi, w, g)) in enumerate(zip(old, new)):
        check(mi == new_mi and w.startswith(v) and g.startswith(f), f'original data {i}')
        if i != 4:
            check((v, f) == (w, g), f'changed section {i}')
    _, v, f = old[4]
    _, w, g = new[4]
    points = np.frombuffer(w[len(v):], '<f4').reshape(-1, 9)[:, :8].astype(float)
    colors = np.frombuffer(w[len(v):], 'u1').reshape(-1, 36)[:, 32:]
    faces = np.frombuffer(g[len(f):], '<u4').reshape(-1, 3).astype(int)-len(v)//36
    check(len(points) == 1538 and len(faces) == 828, 'rim budget')
    check(np.array_equal(np.unique(faces), np.arange(len(points))), 'unreferenced or invalid vertex')
    check(np.isfinite(points).all() and (colors[:, 3] == 255).all(), 'vertex data')
    check(np.allclose(np.linalg.norm(points[:, 3:6], axis=1), 1.), 'normal length')
    tri = points[faces, :3]
    check(len({tuple(sorted(map(tuple, t))) for t in tri}) == len(tri), 'duplicate faces')
    uv = points[faces, 6:]
    a, b = uv[:, 1]-uv[:, 0], uv[:, 2]-uv[:, 0]
    tex = .5*np.abs(a[:, 0]*b[:, 1]-a[:, 1]*b[:, 0])
    check(tex.min() > .00029, 'collapsed UV')
    return points, faces, tex


def areas(p, f, step=0., rounding=None):
    q = p[f, :3]
    if step:
        q = rounding(q/step)*step
    cross = np.cross(q[:, 2]-q[:, 0], q[:, 1]-q[:, 0])
    return (cross*p[f[:, 0], 3:6]).sum(axis=1)*.5


def rounding_probe(out, p, f):
    # Position rounding only. This is not a simulation of Nanite simplification.
    rows = []
    for mm in (20., 10., 5., 2.5, 1.25, .625, .3125):
        for mode, fn in (('even', np.round), ('up', lambda q: np.floor(q+.5))):
            a = areas(p, f, mm/10, fn)
            rows.append([mm, mode, (a == 0.).sum(), (a < 0.).sum(), a.min()])
            check(mm > 10 or a.min() > 0., f'rounding at {mm} mm')
    write(out/'SquareRimRounding.csv', 'step_mm half collapsed flipped min_cm2', rows)


def contacts(out, p, f, area):
    # Recover each independent strip from the exported indices. Compare its
    # projected top and lower envelope to piecewise-linear support breakpoints.
    edges = coo_matrix((np.ones(f.size), (f.ravel(), np.roll(f, 1, axis=1).ravel())),
                       shape=(len(p), len(p)))
    num, label = connected_components(edges, directed=False)
    world = json.loads((DATA/'runtime/world.json').read_bytes())
    groups = list(intervals(samples(*surface(world))))
    check(num == len(groups) == 355, 'strip count')
    pos = (p[:, :3]+world['tiles'][15]['center'])*.01
    rows = []
    ids, starts = np.unique(label, return_index=True)
    for i, group in zip(ids[np.argsort(starts)], groups):
        v = label == i
        origin = np.array(group[0][4:7])
        axis = np.array(group[-1][7:10])-origin
        length = np.linalg.norm(axis[:2])
        axis /= length
        normal = np.array([-axis[1], axis[0], 0.])
        delta = pos[v]-origin
        check(np.abs(p[v, 3:6]-normal).max() < .00001, 'outside normals')
        check(np.abs(delta@normal).max() < .00002, 'off plane')
        t = delta[:, :2]@axis[:2]
        drop = t*axis[2]-delta[:, 2]
        # Two upper corners are followed by the lower chain. At a road exit
        # the top and foot are the same vertex, so include this corner once.
        check(np.max(np.abs(t[:2]-[0., length])) < .0002, 'rim extent')
        check(np.abs(drop[:2]).max() < .00001 and drop[2:].min() > 0., 'rim height')
        keep = [j for j in range(2) if np.min(np.abs(t[j]-t[2:])) > .00001]+list(range(2, len(t)))
        order = np.array(keep)[np.argsort(t[keep])]
        x, y = t[order], drop[order]
        check(np.diff(x).min() > 0., 'overlapping lower corners')
        section = area[label[f[:, 0]] == i].sum()*.0001
        target = .5*np.sum(np.diff(x)*(y[1:]+y[:-1]))
        check(abs(section-target) < .00001, 'strip area')
        depth = []
        for r in group:
            a = (np.array(r[4:6])-origin[:2])@axis[:2]
            b = a+r[10]
            knots = np.r_[a, x[(x > a) & (x < b)], b]
            depth.extend(np.interp(knots, x, y)-np.interp(knots, [a, b], r[19:21]))
        check(min(depth) > -.0001 and max(depth) < .005, 'support contact')
        rows.append([*group[0][1:3], length, section, min(depth), max(depth)])
    write(out/'SquareRim.csv', 'face edge length_m area_m2 min_depth_m max_depth_m', rows)
    print('Strips', num, 'burial mm', min(r[-2] for r in rows)*1000, max(r[-1] for r in rows)*1000)


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('exe', type=Path)
    cli.add_argument('--out', type=Path, default=Path('Saved/SquareGaps'))
    cli.add_argument('--export', action='store_true', help='write checked P35M in <out>/After')
    args = cli.parse_args()
    args.out.mkdir(exist_ok=True, parents=True)
    src = DATA/'meshes/city_15.p35'
    baked = subprocess.check_output([str(args.exe.resolve()), str(src)])
    p, f, tex = extra(src, baked)
    area = areas(p, f)
    check(area.min() > 6. and np.allclose(area/22500, tex, atol=.000001), 'area or UV scale')
    rounding_probe(args.out, p, f)
    contacts(args.out, p, f, area)
    print('Rim', len(p), 'vertices', len(f), 'faces', area.sum()/10000, 'm²',
          area.min(), 'min cm²', tex.min(), 'min UV area')
    print('Bytes added', len(baked)-src.stat().st_size, 'SHA-256', hashlib.sha256(baked).hexdigest())
    if args.export:
        folder = args.out/'After'
        folder.mkdir(exist_ok=True)
        (folder/src.name).write_bytes(baked)


if __name__ == '__main__':
    main()
