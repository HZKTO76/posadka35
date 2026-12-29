"""From unreal/ after RestoreData, the current spruce LODs and the fence export:
python3 -B Tests/ForestCells.py --before-square --out Saved/Square/Before
python3 -B Tests/ForestCells.py --before-bank --out Saved/Square
python3 -B Tests/SquareTrees.py --out Saved/Square
Replay of C++ placements, P35M geometry and OSM reference, not a UE run.
Map data © OpenStreetMap contributors, ODbL 1.0. World XY in metres unless marked.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
import tempfile

import numpy as np
from scipy.spatial import cKDTree

from BranchProbe import BIRCH, LOD, mesh, probe
from FenceShrub import objects
from ForestCells import coordinates
from KharovskPoints import cell
from KharovskScale import calibration
from NorthPlants import DATA, check, parts, write
from RootSurvey import controls
from SpruceCollar import contacts
from TreeMove import collect, distance, geometry, matrix, roads, soil_z, split, static_pairs
from WalkSquare import reference, SQUARE

KEYS = [(15, 'nature_'+str(m), i) for m, i in (
    (8, 4), (10, 4), (5, 6), (5, 10), (5, 12), (5, 43), (5, 44), (6, 15), (6, 34), (9, 3))]


def runtime(world, folder):
    rows = [(j, g['mesh'], i, *r) for j, tile in enumerate(world['tiles'])
            for g in tile['foliage'] for i, r in enumerate(g['instances'])]
    src = Path(__file__).with_suffix('.cpp')
    with tempfile.TemporaryDirectory(dir=folder) as tmp:
        exe = Path(tmp)/'SquareTrees.exe'
        subprocess.run([os.environ.get('CXX', 'g++'), '-std=c++20', '-Wall', '-Wextra', '-Werror',
                        '-Wshadow', '-pedantic', '-O2', '-ISource/Posadka35', src, '-o', exe], check=True)
        text = ''.join(f'{j} {name[7:]} {i} {x} {y} {z}\n' for j, name, i, x, y, z, *_ in rows)
        result = subprocess.check_output([exe], input=text, text=True)
    data = np.fromstring(result, sep=' ').reshape(-1, 7)
    ids = data[:, 0].astype(int)
    check(len(ids) == 84883 and (np.diff(ids) > 0).all(), 'unexpected runtime order')
    live = [rows[k] for k in ids]
    old, new = data[:, 1:4]*.01, data[:, 4:7]*.01
    moved = {live[k][:3]: k for k in np.flatnonzero((old != new).any(1))}
    check(set(moved) == set(KEYS), 'unexpected square adjustment')
    for stage, points in [(folder/'Before', old), (folder, new)]:
        matched = coordinates(stage/'Sites.csv')
        count = 0
        for (j, name, i, *_), p in zip(live, points):
            if not 5 <= int(name[7:]) <= 10:
                continue
            key = world['tiles'][j]['deco'] or f'tile_{j}', name, i
            check(np.array_equal(p, matched[key]), 'tree lookup disagrees with forest placement')
            count += 1
        check(count == len(matched) == 50878, 'forest population')
    return live, old, new, [moved[k] for k in KEYS]


def scan_wood(spruces, live, xyz, walk, out):
    # Entire tree population. Candidate radius bounds all wood, all three spruce LODs.
    bounds = {}
    for n in range(5, 11):
        name = f'nature_{n}'
        bounds[name] = max(np.linalg.norm(mesh(spruces, name, l)[0][1][:, :, :2], axis=2).max()
                           for l in (('Near',) if name in BIRCH else LOD))
    lo, hi = walk[:, :, :2].min((0, 1)), walk[:, :, :2].max((0, 1))
    for label, points in zip(('before', 'after'), xyz):
        found = set()
        for i, p in enumerate(points):
            r = live[i]
            if r[1] not in bounds:
                continue
            radius = bounds[r[1]]*r[-1]
            if np.any(p[:2]+radius < lo) or np.any(p[:2]-radius > hi) or distance(p[:2], walk) > radius:
                continue
            region = walk[((walk[:, :, :2].max(1) >= p[:2]-radius) &
                           (walk[:, :, :2].min(1) <= p[:2]+radius)).all(1)]
            for lod in (('Near',) if r[1] in BIRCH else LOD):
                _, wood, _ = mesh(spruces, r[1], lod)[0]
                hits = list(probe(wood@matrix(r)+p, region))
                if hits:
                    found.add(r[:3])
                out.append([label, *r[:3], lod, len(hits), min((max(0., h[-1]) for h in hits), default='')])
        check(found == (set(KEYS) if label == 'before' else set()), 'wood clearance inside 2.25 m')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--out', type=Path, default=Path('Saved/Square'))
    parser.add_argument('--spruces', type=Path, default=Path('Saved/SpruceCollar/Final'))
    parser.add_argument('--fences', type=Path, default=Path('Saved/Fences/After'))
    args = parser.parse_args()
    controls()
    reg, points, *_, world = calibration()
    live, old, new, ids = runtime(world, args.out)
    xy = new[ids, :2]
    lanes, areas = reference(reg, points, xy)
    scene = []
    for j, tile in enumerate(world['tiles']):
        base = np.array(tile['center'])*.01
        for layer in ('mesh', 'deco'):
            name = tile[layer]
            if not name:
                continue
            folder = args.fences if name in ('detail_15', 'detail_34') else DATA/'meshes'
            scene.append((j, layer, folder/(name+'.p35'), base))
    origin = np.array(world['tiles'][15]['center'])*.01
    _, vertices, faces = next(r for r in parts(DATA/'meshes/city_15.p35') if r[0] == 70)
    walk = vertices[faces[11888:]]+origin
    check(len(walk) == 340 and abs(np.cross(walk[:, 1]-walk[:, 0],
          walk[:, 2]-walk[:, 0])[:, 2]).min() > 5., 'review MI70 face range')
    route = roads(world)
    tree = cKDTree(new[:, :2])
    moves, checks, wood = [], [], []
    scan_wood(args.spruces, live, (old, new), walk, wood)
    for k, (i, chunk) in enumerate(zip(ids, collect(scene, xy))):
        r = live[i]
        a, p = old[i], new[i]
        b = split(chunk)
        t = matrix(r)
        stem = geometry(args.spruces/'Near', r[1])[0]@t
        prior = len(contacts(stem+a, walk)[0])
        check((prior > 0) == (k < 9) and not len(contacts(stem+p, walk)[0]), 'stem/walk contacts')
        depth = soil_z(p[:2], b['soil'])-p[2]
        check(abs(depth-.05) < 1.e-5 and cell(*p[:2]) == 'C2', 'MI78 or cell')
        gap = distance(p[:2], walk)-.22*r[-1]
        edge = 130.-abs(p[:2]-origin[:2]).max()
        wind = .09 if r[1] in BIRCH else .04
        body, crown = [q@t+p for _, q, _ in objects(args.spruces/'Near', r[1])]
        shape = np.vstack((body, crown))
        radius = np.linalg.norm(shape[:, :, :2]-p[:2], axis=2).max()+wind
        road = min(44., distance(p[:2], b['road']))-radius
        line = route.query(p[:2])[0]-radius-2.81
        margin = .22*r[-1]+.20
        check(min(gap, edge-radius, road, line) > .2, 'road or streaming bound')
        check(areas[SQUARE[0]][k] < -margin and min(areas[m][k] for m in SQUARE[1:]) > margin
              and lanes[k][0] > 1.+margin, 'review 2025 square, pedestrian, skate or parking bounds')
        # Include whole leaf cards, all LODs, both horizontal and vertical wind displacement.
        near = walk[((walk[:, :, :2].max(1) >= p[:2]-radius-.03) &
                     (walk[:, :, :2].min(1) <= p[:2]+radius+.03)).all(1)]
        check(next(probe(shape, near, wind+.03), None) is None, '2.25 m headroom at new site')
        solids = np.vstack([b[g] for g in ('mesh', 'road', 'deco', 'plane')])
        check(not static_pairs(shape, solids, wind+.03), 'solid or decor interference')
        overlaps = 0
        for j in tree.query_ball_point(p[:2], radius+7.2):
            if i == j:
                continue
            other = live[j]
            for kind, tri, pad in objects(args.spruces/'Near', other[1]):
                q = tri@matrix(other)+new[j]
                check(not static_pairs(body, q, pad), 'woody contact')
                count = static_pairs(crown, q, max(pad, wind+.09))
                check(not count or kind == 'leaf', 'crown touches solid')
                overlaps += count
        moves.append([*r[:3], *[f'{v:.3f}' for v in np.r_[a, p]*100.]])
        checks.append([*r[:3], prior, np.linalg.norm((p-a)[:2]), depth, gap, road, line, edge,
                       overlaps, *lanes[k], *[areas[m][k] for m in SQUARE]])
    check(sum(r[3] for r in checks) == 1070, 'source intersections')
    write(args.out/'SquareMoves.csv', 'tile name instance old_x_cm old_y_cm old_z_cm new_x_cm new_y_cm new_z_cm', moves)
    write(args.out/'SquareClear.csv', 'tile name instance old_edge_hits shift_m depth_m capsule_walk_xy_m '
          'road_lower_m route_m tile_edge_m leaf_pairs_with_margin highway_gap_m highway_way highway_date highway_type '
          'square_1454421051_m pedestrian_1454421052_m skate_1454421063_m parking_1454421064_m', checks)
    write(args.out/'SquareWood.csv', 'stage tile name instance lod wood_pairs floor_m', wood)
    print('Nine stems and one low spruce branch group. 1070 stem edge hits to zero.')
    print('No wood within 2.25 m of MI70. Leaf clearance checked only for ten moved trees.')
    print('84,922 inputs, 39 exclusions, 54 earlier moves and 10 new. Leaf pair count', sum(r[10] for r in checks))


if __name__ == '__main__':
    main()
