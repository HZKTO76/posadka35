"""Sensitivity of P35M positions to a local power-of-two grid, in cm.

Run from unreal/ after KharovskLocomotive.cpp and KharovskStation.cpp
python -B Tests/CityPrecision.py Saved/Kch4 Saved/Entry/HEAD Saved/Precision

The input includes the actual street-lamp pass. Tests do not run UE, choose
Auto, build clusters or alter collision. See FMeshNaniteSettings in UE 5.6
https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/FMeshNaniteSettings?application_version=5.6
https://dev.epicgames.com/documentation/en-us/unreal-engine/nanite-virtualized-geometry-in-unreal-engine?application_version=5.6#vertex-precision
Map data © OpenStreetMap contributors, ODbL 1.0.
"""
import argparse
import json
import struct
from pathlib import Path

import numpy as np
from scipy.spatial import cKDTree

from KharovskReference import DATA, ROOT
from KharovskScale import save
from KharovskStation import check
from StationSash import read


def sections(path):
    for mi, raw, indices in read(path):
        vertices = np.frombuffer(raw, '<f4').reshape(-1, 9)[:, :3].astype(float)
        faces = np.frombuffer(indices, '<u4').reshape(-1, 3)
        check(np.isfinite(vertices).all() and faces.max() < len(vertices), path)
        yield mi, vertices, faces


def mesh(path):
    blocks, ids = [], []
    for mi, vertices, faces in sections(path):
        blocks.append(vertices[faces])
        ids.extend([mi] * len(faces))
    return np.concatenate(blocks), np.asarray(ids), len(blocks)


def normals(t):
    return np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0])


def quantize(v, p, rule):
    # Test two common tie rules instead of assuming the exact UE implementation.
    scaled = np.ldexp(v, p)
    return np.rint(scaled) if rule == 'even' else np.floor(scaled + .5)


def bits(span):
    # Per-axis unsigned offset from the bounding-box minimum, NOT a GPU size.
    return [int(v).bit_length() for v in span]


def train_mask(triangles, ids, stage):
    x, y, z = (8400., 6100., 168.) if stage == 'Before' else (7630., 7240., 180.)
    g = triangles
    inside = ((abs(g[:, :, 0] - x) < 170) & (abs(g[:, :, 1] - y) < 600)
              & (g[:, :, 2] > z) & (g[:, :, 2] < 525)).all(1)
    return inside & np.isin(ids, [66, 71, 68])


def audit(path, expected, carriage, materials):
    tri, ids, count = mesh(path)
    raw = normals(tri)
    name, stage = path.stem, path.parent.name
    check(len(tri) == expected and (np.linalg.norm(raw, axis=1) > 0).all(), path)
    # These tiles contain only opaque Surface entries. Mirrors and glass
    # atlases do not imply a translucent shader in the source manifest.
    check(all(materials[i]['type'] == 'Surface' for i in np.unique(ids)), path)
    eligible = int(len(tri) >= 50000 and count <= 64)
    groups = {'tile': np.ones(len(tri), dtype=bool)}
    if carriage:
        groups['mechanical'] = train_mask(tri, ids, stage)
        check(groups['mechanical'].sum() == carriage, 'invalid locomotive footprint')
    for p in range(7):
        for rule in ('even', 'up'):
            q = quantize(tri, p, rule)
            n = normals(q)
            dead = (n == 0.).all(1)
            turned = np.einsum('ij,ij->i', n, raw) < 0.
            drift = np.linalg.norm(np.ldexp(q, -p) - tri, axis=2).max(axis=1) * 10
            for region, mask in groups.items():
                span = np.ptp(q[mask], axis=(0, 1))
                largest = np.ptp(q[mask], axis=1).max(0)
                lost, flips = int(dead[mask].sum()), int(turned[mask].sum())
                if p == 5:
                    check(not lost and not flips and max(bits(span)) <= 21,
                          ('review local precision', path, lost, flips, span))
                yield [name, stage, eligible, region, int(mask.sum()), p, 10 / (2**p), rule,
                       lost, flips, round(float(drift[mask].max()), 6), *bits(span), *bits(largest)]


def edges(path, world):
    # Inspect the eight neighbouring raw tiles. All stay under the bake
    # threshold even without considering the material types. Match same-MI
    # vertices within 0.02 mm in world coordinates before changing any grid.
    tiles = {t['mesh']: np.asarray(t['center'], dtype=float) for t in world['tiles'] if t['mesh']}
    source = tiles[path.stem]
    points = {mi: np.unique(v, axis=0) for mi, v, _ in sections(path)}
    trees = {mi: cKDTree(v) for mi, v in points.items()}
    seen = 0
    for key, center in sorted(tiles.items()):
        if key == path.stem or np.max(abs(center - source)) > 26000.:
            continue
        neighbour = list(sections(DATA / 'meshes' / (key + '.p35')))
        check(sum(len(f) for _, _, f in neighbour) < 50000, ('review adjacent tile', key))
        seen += 1
        for mi, v, _ in neighbour:
            if mi not in trees:
                continue
            target = np.unique(v, axis=0) + (center - source)
            distance, idx = trees[mi].query(target, distance_upper_bound=.002)
            use = np.isfinite(distance)
            if not use.any():
                continue
            local = points[mi][idx[use]]
            for p in range(7):
                for rule in ('even', 'up'):
                    snapped = np.ldexp(quantize(local, p, rule), -p)
                    gap = np.linalg.norm(snapped - target[use], axis=1) * 10
                    if p == 5:
                        check(gap.max() < .30, ('review boundary', key, mi, gap.max()))
                    yield [key, mi, p, rule, len(local), round(float(distance[use].max()) * 10, 6),
                           round(float(gap.max()), 6), int((gap > .30).sum())]
    check(seen == 8, 'city_18 neighbours')


def supports(path):
    """Reproject the same twelve tread edges and two rails after each rounding."""
    from Kch4Contact import section

    angle = json.loads((DATA / 'osm.json').read_bytes())['B'][2381][4]
    s, c = np.sin(angle), np.cos(angle)
    frame = np.array([[-s, -c, 0.], [c, -s, 0.], [0., 0., 1.]])
    base = [76300., 72400., 1801.3241]
    [(v, f)] = [(v, f) for mi, v, f in sections(path) if mi == 71]
    local = (v * 10 - base) @ frame.T
    for sign in (-1, 1):
        xyz = local * [1, sign, 1]
        u, w, h = xyz.T
        # Identify faces and vertices on the unrounded mesh, so the search
        # cannot hide a missing contact by picking a different feature.
        rail = f[(np.ptp(u[f], axis=1) > 11000)
                 & ((abs(h - 120) < .02) & (w > 379) & (w < 451))[f].all(1)]
        check(len(rail) == 2, 'rail top')
        for x in (600, -500, -1600, -2700, 3650, 5150):
            edge = (abs(u - x) < .02) & (abs(h - 120) < .02) & ((abs(w - 370) < .02) | (abs(w - 465) < .02))
            check(len(np.unique(v[edge], axis=0)) == 2, ('tread edge', x, sign))
            for p in range(7):
                for rule in ('even', 'up'):
                    def project(points):
                        rounded = np.ldexp(quantize(points, p, rule), -p)
                        return ((rounded * 10 - base) @ frame.T) * [1, sign, 1]
                    tread = project(v[edge])
                    top = section(project(v[rail]), tread[:, 0].mean())
                    gap = tread[:, 2].min() - top[:, 2].max()
                    width = min(tread[:, 1].max(), top[:, 1].max()) - max(tread[:, 1].min(), top[:, 1].min())
                    if p == 5:
                        check(abs(gap) < .01 and abs(width - 70) < .4, ('contact', x, sign, gap, width))
                    yield [x, sign, p, rule, round(float(gap), 6), round(float(width), 6)]


def inspect_copy(path, out, p):
    """Keep the triangle order and all attributes except rounded XYZ for Cycles."""
    check(out.resolve() != path.parent.resolve() and (ROOT / 'Saved').resolve() in out.resolve().parents,
          'use a separate output directory under Saved')
    buf = bytearray(path.read_bytes())
    _, version, parts = struct.unpack_from('<4s2I', buf)
    check(version == 1 and parts == 20, 'city_18 format')
    start = 12
    for _ in range(parts):
        _, n, k = struct.unpack_from('<3I', buf, start)
        xyz = np.frombuffer(buf, '<f4', n * 9, start + 12).reshape(n, 9)[:, :3]
        xyz[:] = np.ldexp(quantize(xyz.astype(float), p, 'even'), -p)
        start += 12 + 36*n + 4*k
    check(start == len(buf), 'city_18 byte length')
    out.mkdir(exist_ok=True, parents=True)
    (out / path.name).write_bytes(buf)
    (out / 'detail_18.p35').write_bytes((path.parent / 'detail_18.p35').read_bytes())


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('locomotive', type=Path)
    cli.add_argument('station', type=Path)
    cli.add_argument('out', type=Path)
    cli.add_argument('--preview', action='store_true', help='write two experimental P35M sets for StationPreview')
    a = cli.parse_args()
    check(DATA.resolve() not in (a.out.resolve(), *a.out.resolve().parents), 'keep source data intact')
    a.out.mkdir(exist_ok=True, parents=True)
    mats = json.loads((DATA / 'materials.json').read_bytes())
    world = json.loads((DATA / 'runtime/world.json').read_bytes())
    rows = []
    for stage, count, train in [('Before', 50388, 1566), ('After', 50240, 1566), ('Mechanism', 89390, 40716)]:
        rows.extend(audit(a.locomotive / stage / 'city_18.p35', count, train, mats))
    for stage, count in [('Before', 15559), ('After', 22369)]:
        rows.extend(audit(a.station / stage / 'city_39.p35', count, 0, mats))
    save(a.out / 'Precision.csv',
         'mesh stage nanite_eligible region faces precision step_mm ties zero_area reversed '
         'max_shift_mm span_bits_x span_bits_y span_bits_z face_bits_x face_bits_y face_bits_z', rows)
    border = list(edges(a.locomotive / 'Mechanism/city_18.p35', world))
    for rule in ('even', 'up'):
        selected = [r for r in border if r[2] == 5 and r[3] == rule]
        check(sum(r[4] for r in selected) == 293 and max(r[5] for r in selected) == 0.,
              ('different neighbouring pairs', rule))
    save(a.out / 'Boundary.csv',
         'neighbour mi precision ties pairs initial_mm max_gap_mm over_0_30_mm', border)
    for p in range(7):
        selected = [row for row in rows if row[1] == 'Mechanism' and row[5] == p and row[7] == 'even']
        near = [row for row in border if row[2] == p and row[3] == 'even']
        print('P', p, 'step mm', 10 / (2**p), 'zero/turned',
              {r[3]: r[8:10] for r in selected}, 'adjacent pairs', sum(r[4] for r in near),
              'worst distance mm', max(r[6] for r in near))
    support = list(supports(a.locomotive / 'Mechanism/city_18.p35'))
    save(a.out / 'Rails.csv', 'axle_u_mm side precision ties vertical_gap_mm span_mm', support)
    selected = [r for r in support if r[2] == 5]
    print('P 5 rail contact, max vertical gap mm', max(abs(r[4]) for r in selected),
          'min/max projected span mm', min(r[5] for r in selected), max(r[5] for r in selected))
    if a.preview:
        for p in (1, 5):
            inspect_copy(a.locomotive / 'Mechanism/city_18.p35', a.out / f'P{p}', p)
    print('P35M local grid experiment only. UE Auto, clusters, LODs and collision are unmeasured.')


if __name__ == '__main__':
    main()
