"""Open edges of Oktyabrskaya Square MI70 against original P35M, in UE metres.
From unreal/ after RestoreData: python3 -B Tests/SquareGaps.py --out Saved/SquareGaps
No edits or visibility claims. Map data © OpenStreetMap contributors, ODbL 1.0.
"""
import argparse
from collections import defaultdict, Counter
import json
from pathlib import Path

import numpy as np

from NorthPlants import DATA, parts, check, write

FIRST = 11888
OFFSET = .00002  # evaluate surface ownership 20 micrometres out from each directed edge


def surface(world):
    t = world['tiles'][15]
    _, v, f = next(row for row in parts(DATA/'meshes/city_15.p35') if row[0] == 70)
    walk = v[f[FIRST:]]+np.array(t['center'])*.01
    nz = np.cross(walk[:, 1]-walk[:, 0], walk[:, 2]-walk[:, 0])[:, 2]
    check(t['mesh'] == 'city_15' and len(walk) == 340 and nz.max() < -5., 'review square faces')
    lo, hi = walk.min((0, 1))-.01, walk.max((0, 1))+.01
    lo[2] -= 2.
    hi[2] += 2.
    faces, tags = [walk], [('walk', 15, 70, FIRST+j) for j in range(len(walk))]
    for j, tile in enumerate(world['tiles']):
        if not tile['mesh']:
            continue
        base = np.array(tile['center'])*.01
        for mi, v, f in parts(DATA/'meshes'/(tile['mesh']+'.p35')):
            if mi not in (63, 70, 75, 78):
                continue
            if j == 15 and mi == 70:
                f = f[:FIRST]
            if not len(f) or (v.min(0)+base > hi).any() or (v.max(0)+base < lo).any():
                continue
            q = v[f]+base
            use = ((q.max(1) >= lo) & (q.min(1) <= hi)).all(1)
            n = np.cross(q[:, 1]-q[:, 0], q[:, 2]-q[:, 0])
            # Support surfaces only. Exclude near-vertical edges and building faces.
            ids = np.flatnonzero(use & (np.abs(n[:, 2]) > .75*np.linalg.norm(n, axis=1)))
            if not len(ids):
                continue
            kind = 'soil' if mi == 78 else 'road' if mi in (63, 75) else 'other'
            faces.append(q[ids])
            tags += [(kind, j, mi, i) for i in ids]
    terrain = {j for k, j, _, _ in tags if k == 'soil'}
    check(terrain == {5, 12, 15}, f'review terrain owners {terrain}')
    return walk, np.vstack(faces), tags


def border(tri):
    edges = defaultdict(list)
    parent = list(range(len(tri)))

    def root(i):
        while i != parent[i]:
            i = parent[i]
        return i
    for j, face in enumerate(tri):
        for k, a in enumerate(face):
            b = face[(k+1) % 3]
            key = tuple(sorted((tuple(a), tuple(b))))
            edges[key].append((j, k, a, b))
    free = []
    for use in edges.values():
        if len(use) == 1:
            free.append(use[0])
        else:
            check(len(use) == 2 and np.array_equal(use[0][2], use[1][3]), 'review shared edge')
            a, b = [root(r[0]) for r in use]
            parent[max(a, b)] = min(a, b)
    check(len(free) == 370, 'boundary topology')
    return [(FIRST+root(i), FIRST+i, k, a, b) for i, k, a, b in free]


def samples(walk, q, labels):
    # The projected face barycentrics and the world Z along each edge are
    # affine functions. Cut where the outside surface starts, ends, overtakes
    # another surface or crosses the height of the deck. Integrate each piece.
    lo, hi = q[:, :, :2].min(1), q[:, :, :2].max(1)
    inv = np.linalg.inv(np.concatenate((q[:, :, :2], np.ones((len(q), 3, 1))), axis=2))
    plane = (inv@q[:, :, 2, None])[:, :, 0]
    for group, face, edge, a, b in border(walk):
        ab = b-a
        length = np.linalg.norm(ab[:2])
        outside = np.array([-ab[1], ab[0]])*(OFFSET/length)
        path = np.array([a, b])[:, :2]+outside
        ids = np.flatnonzero(((lo <= path.max(0)) & (hi >= path.min(0))).all(1))
        sides = np.c_[path, np.ones(2)]@inv[ids]
        z = plane[ids]@np.array([[a[0], b[0]], [a[1], b[1]], [1., 1.]])
        intervals, cuts = [], [0., 1.]
        for j, (u, v) in enumerate(sides):
            if (np.maximum(u, v) < -1.e-10).any():
                continue
            left, right = 0., 1.
            for d, e in zip(u, v):
                if min(d, e) >= 0. or abs(e-d) < 1.e-12:
                    continue
                if d < 0.:
                    left = max(left, d/(d-e))
                else:
                    right = min(right, d/(d-e))
            if right-left < 1.e-9:
                continue
            x, y = z[j]
            intervals.append((left, right, x, y-x, labels[ids[j]]))
            cuts += [left, right]
        for i, (l, r, x, u, _) in enumerate(intervals):
            for ll, rr, y, v, _ in intervals[i+1:]+[(0., 1., a[2], ab[2], '')]:
                if abs(v-u) > 1.e-12:
                    t = (x-y)/(v-u)
                    if max(l, ll) < t < min(r, rr):
                        cuts.append(t)
        cuts = sorted(set(cuts))
        for start, end in zip(cuts, cuts[1:]):
            if end-start < 1.e-9:
                continue
            t = .5*(start+end)
            possible = [(x+u*t, x, u, tag) for l, r, x, u, tag in intervals if l <= t <= r]
            soil = [item for item in possible if item[3][0] == 'soil']
            check(soil, f'missing soil under face {face}, edge {edge}')
            floor = max(soil)
            # Interior overlap is separate from a free perimeter. Include the
            # continuation on city_12. Do not infer visibility from these numbers.
            neighbors = [item for item in possible if item[3][0] == 'walk' or
                         (item[3][0] == 'other' and item[3][1] == 12)]
            top = max(possible)
            role = 'internal' if neighbors else 'outer'
            origin = a+ab*start
            target = a+ab*end
            delta = (end-start)*length

            def heights(surface):
                return origin[2]-surface[1]-start*surface[2], target[2]-surface[1]-end*surface[2]
            g0, g1 = heights(floor)
            h0, h1 = heights(top)
            check(min(h0, h1) >= -1.e-6 or max(h0, h1) <= 1.e-6, 'unsplit sign change')
            yield [group, face, edge, role, *origin, *target, delta, floor[3][1], floor[3][3],
                   g0, g1, *top[3], h0, h1, max(0., .5*(h0+h1))*delta]


def integral(q, labels, step):
    # Midpoint XY quadrature at two independent resolutions. Only the highest
    # overlapping MI70 deck contributes. This measures void above the MI78
    # surface; excludes pavement thickness, contact with gravel and props.
    x0, y0 = -239., -154.
    shape = (round(72./step), round(154./step))
    volume = []
    for layer in ('walk', 'soil', 'road'):
        surface = np.full(shape, -np.inf)
        for face, tag in zip(q, labels):
            if tag[0] != layer:
                continue
            a, b, c = face
            lo, hi = face[:, :2].min(0), face[:, :2].max(0)
            ix, iy = np.maximum(0, np.floor((lo-[x0, y0])/step).astype(int))
            jx, jy = np.minimum(shape, np.ceil((hi-[x0, y0])/step).astype(int))
            if jx <= ix or jy <= iy:
                continue
            x = x0+(np.arange(ix, jx)[:, None]+.5)*step-a[0]
            y = y0+(np.arange(iy, jy)[None, :]+.5)*step-a[1]
            e, f = b-a, c-a
            det = e[0]*f[1]-e[1]*f[0]
            u, v = (x*f[1]-y*f[0])/det, (e[0]*y-e[1]*x)/det
            region = surface[ix:jx, iy:jy]
            z = a[2]+u*e[2]+v*f[2]
            keep = (u >= -1.e-10) & (v >= -1.e-10) & (u+v <= 1.+1.e-10) & (z > region)
            region[keep] = z[keep]
        if layer == 'walk':
            inside = np.isfinite(surface)
        volume.append(surface[inside])
    walk, soil, road = volume
    check(np.isfinite(soil).all(), 'soil coverage')
    gap = walk-soil
    cell = step*step
    return [step, len(gap)*cell, np.count_nonzero(gap > 0.)*cell, gap.min(), gap.max(),
            np.maximum(0., gap).sum()*cell, np.maximum(0., walk-np.maximum(soil, road)).sum()*cell]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--out', type=Path, default=Path('Saved/SquareGaps'))
    out = parser.parse_args().out
    out.mkdir(exist_ok=True, parents=True)
    world = json.loads((DATA/'runtime/world.json').read_bytes())
    walk, q, labels = surface(world)
    rows = list(samples(walk, q, labels))
    print('Faces', len(q), Counter(t[0] for t in labels), 'segments', len(rows))
    write(out/'SquareGaps.csv', 'group face edge role x0 y0 z0 x1 y1 z1 length_xy_m soil_tile soil_face '
          'soil_gap0_m soil_gap1_m support support_tile support_mi support_face gap0_m gap1_m open_m2', rows)
    groups = []
    for role in ('outer', 'internal'):
        for group in [0]+sorted({r[0] for r in rows}):
            subset = [r for r in rows if r[3] == role and (not group or r[0] == group)]
            if not subset:
                continue
            length = sum(r[10] for r in subset)
            open_length = sum(r[10] for r in subset if r[19]+r[20] > .00002)
            area = sum(r[-1] for r in subset)
            z, x, y = max((r[19+k], r[4+k*3], r[5+k*3]) for r in subset for k in (0, 1))
            groups.append([role, group, length, open_length, area, z, x, y])
            if not group:
                print(role, np.round(groups[-1][2:], 6))
    write(out/'SquareGapGroups.csv', 'role first_face length_xy_m positive_m open_m2 max_m x_max y_max', groups)
    totals = [integral(q, labels, step) for step in (.10, .05)]
    write(out/'SquareVolume.csv', 'step_m footprint_m2 positive_m2 min_m max_m above_soil_m3 above_road_and_soil_m3', totals)
    print(np.round(totals, 6))


if __name__ == '__main__':
    main()
