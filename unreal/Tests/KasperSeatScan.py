"""Compare two Kasper.cpp neutral.bin captures on the same grey P35H body.

Run from unreal/ with the standing folder first. All distances are measured
in P35H axes (X lateral, Y up, Z forward) after undoing the UE conversion.
"""
import argparse
from collections import Counter
import json
from pathlib import Path

import numpy as np
from scipy.spatial import cKDTree

from KasperFaceMetrics import packed
from KasperSpecsTest import _clearance
from KasperStanceTest import crossings


def _read(folder):
    parts = packed(folder)
    vertices, faces = parts['Body']
    path = folder/'neutral.bin'
    with path.open('rb') as stream:
        if stream.read(4) != b'WALK':
            raise ValueError(f'Unexpected pose stream in {folder}')
        count = sum(len(v) for v, _ in parts.values())
        if path.stat().st_size != 4+count*24:
            raise ValueError(f'Incorrect pose size in {folder}')
        # The C++ writer emits Body, then Face. Read the actual skinned
        # positions and normals, never the standing positions in the rig.
        raw = np.fromfile(stream, '<f4', count=count*6).reshape(count, 2, 3)
    pose = raw[:, :, [1, 2, 0]].astype(float)
    pose[:, :, 0] *= -1.
    pose[:, 0] *= 10.
    if not np.isfinite(pose).all():
        raise ValueError(f'Non-finite pose in {folder}')
    body = pose[:len(vertices)]
    face = pose[len(vertices):len(vertices)+len(parts['Face'][0]), 0]
    metal, fs = parts['Teeth']
    start = count-len(parts['Glasses'][0])-len(metal)
    links = fs[(metal['uv'][fs, 0] == -1.).all(1)]
    chain = pose[start+links, 0]
    if len(chain) != 112*14*6*2:
        raise ValueError("Expected the 112 links of the grey jersey")
    # Check the final pose, including the shoulder underneath the chain.
    # Limit the search radius so distant triangles are discarded early.
    xyz = body[faces, 0]
    chin = face[parts['Face'][1]]
    clear = dict(chain_mm=float(_clearance(chain, xyz, 1., vertex_edges=True)),
                 face_mm=float(_clearance(chin, xyz, 1., vertex_edges=True)))
    return vertices, faces, body[:, 0], body[:, 1], face, clear


def _regions(v, tri, standing):
    # Use fixed face IDs across poses, even when a sleeve or trouser leg
    # has moved to the other side of its original classification plane.
    code = v['colors'][:, 0]
    arm = (code == 128) & (standing[:, 1] < 1400.)
    names = np.full(len(v), '', dtype='U12')
    names[code == 102] = 'shoes'
    names[code == 128] = 'neck'
    names[arm] = 'arms'
    names[arm & (v['uv'][:, 0]*2240. < 410.)] = 'hands'
    names[code == 230] = 'trousers'
    names[(code >= 206) & (code <= 225)] = 'shirt'
    if (names == '').any() or (names[tri] != names[tri[:, :1]]).any():
        raise ValueError('Expected the grey outfit with split wrist and garment charts')
    region = names[tri[:, 0]]
    x, y, z = standing[tri].mean(1).T
    shirt = region == 'shirt'
    # These are spatial regions of one continuous jersey. The underarm
    # seam follows the shoulder arc of KasperShirt, in standing millimetres.
    seam = 249.+.10*(y-1390.)-.00054*(y-1390.)**2
    sleeve = shirt & (y > 1120.) & (abs(x) > seam) & (z < 170.)
    region[sleeve] = 'sleeves'
    region[shirt & ~sleeve & (y < 1220.) & (z > 0.)] = 'abdomen'
    return region, np.sign(x)


def _crossings(points, tri, limit=2048):
    """Run the existing 0.2 micron SAT test on overlapping spatial partitions."""
    xyz = points[tri]
    lo, hi = xyz.min(1), xyz.max(1)

    def split(ids):
        if len(ids) > limit:
            a, b = lo[ids], hi[ids]
            axis = np.argmax(b.max(0)-a.min(0))
            mid = .5*np.median(a[:, axis]+b[:, axis])
            left = ids[a[:, axis] <= mid]
            right = ids[b[:, axis] >= mid]
            # A spanning face belongs to both sides, including contacts
            # exactly on a partition plane. Deduplicate original IDs below.
            if max(len(left), len(right)) < len(ids):
                yield from split(left)
                yield from split(right)
                return
        vertices, f = np.unique(tri[ids], return_inverse=True)
        local = dict(positions=points[vertices]*.001, triangles=f.reshape(-1, 3))
        yield ids[crossings(local)]

    return np.unique(np.concatenate(list(split(np.arange(len(tri))))), axis=0)


def _gap(a, b):
    """Triangle clearance in mm, including contacts nearest an edge interior."""
    # A vertex distance is only an upper bound. Prune by enclosing spheres
    # before testing separating axes, especially for raised hands.
    upper = float(cKDTree(b.reshape(-1, 3)).query(a.reshape(-1, 3))[0].min())

    def near(x, y):
        u, v = x.mean(1), y.mean(1)
        r = np.linalg.norm(x-u[:, None], axis=2).max(1)
        s = np.linalg.norm(y-v[:, None], axis=2).max()
        return x[cKDTree(v).query(u)[0] <= upper+r+s+1.e-8]

    a = near(a, b)
    b = near(b, a)
    return float(max(0., _clearance(a, b, upper, vertex_edges=True)))


def _counts(pairs, regions):
    groups = np.sort(regions[pairs], axis=1)
    counts = Counter('/'.join(k) for k in groups)
    arm = np.isin(groups, ['hands', 'arms']).any(1)
    shirt = np.isin(groups, ['shirt', 'sleeves', 'abdomen']).any(1)
    pants = (groups == 'trousers').any(1)
    return dict(total=len(pairs), by_region=dict(sorted(counts.items())),
                arms_and_hands_to_clothes=int((arm & (shirt | pants)).sum()),
                arms_and_hands_to_sleeves=int((arm & (groups == 'sleeves').any(1)).sum()),
                jersey_to_trousers=int((shirt & pants).sum()),
                abdomen_to_trousers=int((pants & (groups == 'abdomen').any(1)).sum()),
                shoes_to_trousers=int((pants & (groups == 'shoes').any(1)).sum()))


def _scan(capture, regions, side):
    _, tri, p, normals, _, clear = capture
    xyz = p[tri]
    a, b, c = xyz.transpose(1, 0, 2)
    n = np.cross(b-a, c-a)
    area = .5*np.linalg.norm(n, axis=1)
    n /= np.maximum(2.*area[:, None], 1.e-20)
    cosine = (n[:, None]*normals[tri]).sum(2)
    facing = cosine.mean(1)
    reverse = np.flatnonzero(facing < 0.)
    corners = np.flatnonzero(cosine.min(1) < 0.)
    pairs = _crossings(p, tri)
    gaps = {}
    for part in ('hands', 'arms'):
        for s in (-1, 1):
            arm = (regions == part) & (side == s)
            gaps[f'{part}_x{s:+d}'] = round(_gap(xyz[arm], xyz[regions == 'trousers']), 6)
    report = dict(triangles=len(tri), body_clearance_lower_bound=clear, area_mm2=dict(min=float(area.min()), total=float(area.sum()),
                  max=float(area.max()), degenerate=int((area <= 1.e-10).sum())),
                  normals=dict(opposed_faces=len(reverse), faces_with_opposed_corners=len(corners),
                               min_face_dot=float(facing.min()), min_corner_dot=float(cosine.min()),
                               opposed_by_region=dict(Counter(regions[reverse].tolist())),
                               opposed_face_ids=reverse.tolist(), opposed_corner_faces=corners.tolist(),
                               opposed_corners_by_region=dict(Counter(regions[corners].tolist()))),
                  intersections=_counts(pairs, regions), trousers_gap_mm=gaps,
                  sole_height_mm=float(xyz[regions == 'shoes', :, 1].min()))
    return report, pairs, area, reverse, corners


def report(before, seated):
    old, new = _read(before), _read(seated)
    if (not np.array_equal(old[1], new[1]) or len(old[0]) != len(new[0]) or
            any(not np.array_equal(old[0][k], new[0][k]) for k in ('uv', 'joints', 'weights'))):
        raise ValueError('Body topology, UVs or skin changed between poses')
    regions, side = _regions(old[0], old[1], old[2])
    base, prev, a, r, c = _scan(old, regions, side)
    pose, curr, b, s, d = _scan(new, regions, side)
    past, now = (set(map(tuple, pairs)) for pairs in (prev, curr))

    def compare(pairs):
        indices = np.asarray(sorted(pairs), dtype=int).reshape(-1, 2)
        return dict(_counts(indices, regions), triangle_pairs=indices.tolist())

    delta = np.linalg.norm(new[2]-old[2], axis=1)
    valid = np.flatnonzero(a > 1.e-10)
    ratio = b[valid]/a[valid]
    changed = (delta[old[1][valid]] > .001).any(1)
    changed_ratio = ratio[changed]
    return dict(source='Kasper.cpp neutral.bin and P35H Body topology. Millimetres.',
                method='Transverse crossings, 0.2 micron SAT. Shared vertices and coplanar touches excluded.',
                standing=base, seated=pose,
                differences=dict(moved_vertices=int((delta > .001).sum()),
                                 face_max_mm=float(np.linalg.norm(new[4]-old[4], axis=1).max()),
                                 area_ratio_min=float(ratio.min()), area_ratio_max=float(ratio.max()),
                                 area_ratio_min_triangle=int(valid[ratio.argmin()]),
                                 area_ratio_max_triangle=int(valid[ratio.argmax()]),
                                 changed_triangles=int(changed.sum()),
                                 changed_area_ratio_p01_p99=(np.percentile(changed_ratio, [1, 99]).tolist()
                                                             if changed.any() else []),
                                 new_opposed_faces=np.setdiff1d(s, r).tolist(),
                                 new_opposed_corner_faces=np.setdiff1d(d, c).tolist(),
                                 added=compare(now-past), retained=compare(now & past),
                                 removed=compare(past-now)))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('before', 'seated', 'out'):
        parser.add_argument(key, type=Path)
    parser.add_argument('--check', action='store_true', help='Reject a defective seated export')
    args = parser.parse_args()
    data = report(args.before, args.seated)
    args.out.write_text(json.dumps(data, indent=2, allow_nan=False)+'\n')
    for key in ('standing', 'seated'):
        print(key, data[key])
    changes = data['differences']
    print('Body pairs added / retained / removed', *(changes[k]['total'] for k in ('added', 'retained', 'removed')))
    if args.check:
        seated = data['seated']
        if (seated['intersections']['total'] or seated['area_mm2']['degenerate']
                or seated['normals']['faces_with_opposed_corners']
                or changes['face_max_mm'] > .001 or changes['moved_vertices'] < 30000
                or abs(seated['sole_height_mm']-266.) > .01
                or min(seated['body_clearance_lower_bound'].values()) < .05
                or min(seated['trousers_gap_mm'].values()) <= 0.):
            raise SystemExit('Invalid seated pose. Inspect '+str(args.out))
