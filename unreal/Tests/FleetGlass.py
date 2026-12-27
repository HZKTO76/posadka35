"""Glass perimeter and frame diagnostics on freshly baked P35M meshes.

python3 unreal/Tests/FleetGlass.py --coachwork ./Coachwork --csv panes.csv
python3 unreal/Tests/FleetGlass.py --folder /path/to/one/export 20
Requires NumPy and SciPy. Geometry and distances use UE centimetres.

max_bend / p99_bend are dihedral angles in degrees. gap_max and deep_max
measure projected uncovered widths within 4 and 12 cm of the pane.
open_length sums edge samples with gap >= 3 mm in the first pass.
sag measures the maximum inward deviation under a 16 cm chord. An inset
is distance along the pane from the nearest edge sample, not penetration
depth. Contacts include intended trim, wiper and mirror attachments.
"""
import argparse
from contextlib import nullcontext
import csv
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

import numpy as np
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components
from scipy.spatial import cKDTree

SOURCE = ("saray klassik klin torp partner granit dps partner klin klassik klassik klassik "
          "klin partner partner partner partner klassik klassik dps klin klassik klin torp").split()
# Glazing and frame only. Trim includes the rubber surround and wiper assembly.
PANELS = (0, 1, 10, 11, 14)
PAINT = (0, 17, 19, 20, 21, 22, 23)


def mesh(path):
    data = path.read_bytes()
    if len(data) < 12 or data[:8] != b'P35M\x01\x00\x00\x00':
        raise ValueError(f'{path}: not a P35M v1 mesh')
    n, = struct.unpack_from('<I', data, 8)
    offset = 12
    for _ in range(n):
        m, nv, ni = struct.unpack_from('<III', data, offset)
        offset += 12
        end = offset + 36 * nv + 4 * ni
        if end > len(data) or not ni or ni % 3:
            raise ValueError(f'{path}: bad MI{m} length')
        if m in (1, 2, *PAINT):
            xyz = np.frombuffer(data, '<f4', nv * 9, offset).reshape(-1, 9)[:, :3]
            faces = np.frombuffer(data, '<u4', ni, offset + 36 * nv).reshape(-1, 3)
            if faces.max() >= nv or not np.isfinite(xyz).all():
                raise ValueError(f'{path}: bad MI{m} positions or indices')
            yield m, xyz, faces
        offset = end
    if offset != len(data):
        raise ValueError(f'{path}: unexpected trailing data')


def panes(xyz, faces):
    # The exporter splits coincident vertices for UV and normal seams.
    _, keep, indices = np.unique(xyz.round(3), axis=0, return_index=True, return_inverse=True)
    xyz = xyz[keep].astype(float)
    faces = indices.reshape(-1)[faces]
    graph = coo_matrix((np.ones(faces.size), (faces.ravel(), faces[:, [1, 2, 0]].ravel())),
                       shape=(len(xyz), len(xyz)))
    count, label = connected_components(graph, directed=False)
    for i in range(count):
        group = faces[label[faces[:, 0]] == i]
        if not len(group):
            continue
        tri = xyz[group]
        if tri[:, :, 1].min() < -40 and tri[:, :, 1].max() > 40:
            yield 'front' if tri[:, :, 0].mean() > 0 else 'rear', xyz, group


def dot(a, b):
    return np.einsum('...i,...i->...', a, b)


def unit(v):
    return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1.e-12)


def boundaries(xyz, faces):
    tri = xyz[faces]
    area = np.cross(tri[:, 1]-tri[:, 0], tri[:, 2]-tri[:, 0])
    if (np.linalg.norm(area, axis=1) < 1.e-10).any():
        raise ValueError('degenerate glass face')
    normal = unit(area)
    edges = faces[:, [[0, 1], [1, 2], [2, 0]]].reshape(-1, 2)
    key = np.sort(edges, axis=1)
    order = np.lexsort(key.T)
    distinct = np.any(np.diff(key[order], axis=0), axis=1)
    first, last = np.r_[True, distinct], np.r_[distinct, True]
    if (~first & ~last).any():
        raise ValueError('non-manifold glass edge')
    pairs = order[~last]
    if not len(pairs) or not (first & last).any():
        raise ValueError('no interior or perimeter edges on pane')
    n1, n2 = normal[pairs // 3], normal[order[~first] // 3]
    bend = np.degrees(np.arccos(dot(n1, n2).clip(-1., 1.)))
    peak = xyz[edges[pairs[bend.argmax()]]].mean(axis=0)
    border = order[first & last]
    a, b = xyz[edges[border]].transpose(1, 0, 2)
    length = np.linalg.norm(b - a, axis=1)
    pieces = np.maximum(1, np.ceil(length / .5).astype(int))
    index = np.repeat(np.arange(len(pieces)), pieces)
    t = (np.arange(len(index)) - (np.cumsum(pieces) - pieces)[index] + .5) / pieces[index]
    sample = a[index] + (b - a)[index] * t[:, None]
    tangent = unit(b - a)[index]
    axis = normal[border // 3][index]
    return bend, peak, sample, tangent, np.cross(tangent, axis), axis, (length / pieces)[index]


def depression(tri):
    # On 34 vertical/horizontal sections, find the largest inward deviation
    # from a 16 cm chord. The section coordinates follow the mean pane plane.
    n = np.cross(tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0]).sum(axis=0)
    n[1] = 0.
    n = unit(n) * (1 if n[2] > 0 else -1)
    side = np.array([0., 1., 0.])
    up = np.cross(n, side)
    edges = tri[:, [[0, 1], [1, 2], [2, 0]]].reshape(-1, 2, 3)
    maximum, location = 0., ''
    for along, across in ((up, side), (side, up)):
        plane = edges @ across
        for cut in np.linspace(plane.min(), plane.max(), 19)[1:-1]:
            mask = (plane[:, 0] < cut) != (plane[:, 1] < cut)
            if not mask.any():
                continue
            a, b = edges[mask].transpose(1, 0, 2)
            t = (cut - plane[mask, 0]) / (plane[mask, 1] - plane[mask, 0])
            pts = a + (b-a)*t[:, None]
            x, order = np.unique((pts @ along).round(6), return_index=True)
            z = pts[order] @ n
            sag = .5 * (np.interp(x-8, x, z) + np.interp(x+8, x, z)) - z
            sag[(x < x[0]+8) | (x > x[-1]-8)] = 0.
            if sag.max() > maximum:
                maximum, location = sag.max(), place(pts[order[sag.argmax()]])
    return round(maximum, 3), location


def nearby(centres, triangles, radius=0.):
    if not len(triangles):
        return np.empty(0, dtype=int), np.empty(0, dtype=int)
    lo, hi = triangles.min(axis=1), triangles.max(axis=1)
    tree = cKDTree(centres)
    other = cKDTree((lo + hi) * .5)
    pairs = tree.sparse_distance_matrix(other, radius + .5 * (hi - lo).max(),
                                        p=np.inf, output_type='ndarray')
    return pairs['i'], pairs['j']


def opening(samples, tangent, outward, axis, frame, depth):
    # Slice the neighbouring frame perpendicular to each boundary edge.
    # Collect coverage within a 2 cm strip outside the pane.
    i, j = nearby(samples, frame, np.hypot(depth, 2.))
    rel = frame[j] - samples[i, None]
    along = dot(rel, tangent[i, None])
    neg = along < 0
    sliced = neg.any(axis=1) & ~neg.all(axis=1)
    rel, along, neg, i = rel[sliced], along[sliced], neg[sliced], i[sliced]
    rows = np.arange(len(i))
    lone = np.argmax(neg == (neg.sum(axis=1) == 1)[:, None], axis=1)
    p, x = rel[rows, lone], along[rows, lone]

    def section(k):
        idx = (lone + k) % 3
        t = x / (x - along[rows, idx])
        point = p + (rel[rows, idx] - p) * t[:, None]
        return dot(point, outward[i]), dot(point, axis[i])

    a, z = section(1)
    b, w = section(2)
    # Clip depth in the local normal direction before combining intervals.
    low, high = np.minimum(z, w), np.maximum(z, w)
    valid = (low <= depth) & (high >= -depth)
    t = (np.clip(z, -depth, depth) - z) / np.where(z == w, 1., w-z)
    u = (np.clip(w, -depth, depth) - w) / np.where(z == w, 1., z-w)
    a, b = a + (b-a)*t, b + (a-b)*u
    lo = np.rint(np.minimum(a, b)*20).astype(int).clip(0, 40)
    hi = np.rint(np.maximum(a, b)*20).astype(int).clip(0, 40)
    coverage = np.zeros((len(samples), 41), dtype=int)
    np.add.at(coverage, (i[valid], lo[valid]), 1)
    np.add.at(coverage, (i[valid], hi[valid]), -1)
    return (coverage[:, :40].cumsum(axis=1) == 0).sum(axis=1) * .05


def crossings(glass, frame, border):
    # Möller–Trumbore in both directions. An edge touching its seal is allowed.
    lo, hi = glass.min(axis=1), glass.max(axis=1)
    i, j = nearby((lo + hi) * .5, frame, (hi - lo).max() * .5)
    mask = np.all((hi[i] >= frame[j].min(axis=1)) & (lo[i] <= frame[j].max(axis=1)), axis=1)
    a, b = glass[i[mask]], frame[j[mask]]
    hits = []
    for source, target in ((a, b), (b, a)):
        side = target[:, 1] - target[:, 0]
        up = target[:, 2] - target[:, 0]
        for s, e in ((0, 1), (1, 2), (2, 0)):
            origin = source[:, s]
            direction = source[:, e] - origin
            delta = origin - target[:, 0]
            p, q = np.cross(direction, up), np.cross(delta, side)
            d = dot(side, p)
            with np.errstate(divide='ignore', invalid='ignore'):
                u, v, t = dot(delta, p)/d, dot(direction, q)/d, dot(up, q)/d
                hit = (abs(d) > 1.e-10) & (u > 0) & (v > 0) & (u+v < 1) & (t > 0) & (t < 1)
            hits.append(origin[hit] + direction[hit] * t[hit, None])
    points = np.vstack(hits)
    if not len(points):
        return 0, 0., ''
    distance, _ = cKDTree(border).query(points)
    return len(points), round(distance.max(), 2), place(points[distance.argmax()])


def place(p):
    return ' '.join(f'{x:.2f}' for x in p)


def measure(folder, model):
    windows, solid = {}, {False: [], True: []}
    for panel in PANELS:
        for m, xyz, faces in mesh(folder / f'{SOURCE[model]}_{panel}.p35'):
            if m == 2:
                if panel in (0, 14):
                    for side, points, group in panes(xyz, faces):
                        if side in windows:
                            raise ValueError(f'duplicate {side} pane')
                        windows[side] = panel, points, group
            else:
                tri = xyz[faces]
                solid[m == 1].append(tri[tri[:, :, 2].max(axis=1) > 65])
    if 'front' not in windows or ('rear' not in windows and model != 8):
        raise ValueError('missing front or rear pane')
    if not any(solid.values()):
        raise ValueError('no paint or trim on body')
    solid = {k: np.vstack(v) if v else np.empty((0, 3, 3)) for k, v in solid.items()}
    for side, (panel, xyz, faces) in sorted(windows.items()):
        tri = xyz[faces]
        bend, peak, samples, tangent, out, axis, step = boundaries(xyz, faces)
        frame = []
        results = {}
        for trim, name in ((False, 'paint'), (True, 'trim')):
            parts = solid[trim]
            selected = np.all((parts.min(axis=1) < tri.max(axis=(0, 1)) + 5)
                              & (parts.max(axis=1) > tri.min(axis=(0, 1)) - 5), axis=1)
            frame.append(parts[selected].astype(float))
            count, depth, pos = crossings(tri, frame[-1], samples)
            results.update({f'{name}_hits': count, f'{name}_inset': depth, f'{name}_xyz': pos})
        sag, location = depression(tri)
        gap = opening(samples, tangent, out, axis, np.vstack(frame), 4.)
        retry = gap > 0.
        deep = np.zeros_like(gap)
        if retry.any():
            deep[retry] = opening(samples[retry], tangent[retry], out[retry], axis[retry],
                                  np.vstack([solid[False], solid[True]]).astype(float), 12.)
        yield dict(model=model, side=side, panel=panel, faces=len(faces),
                   max_bend=round(bend.max(), 2), p99_bend=round(np.percentile(bend, 99), 2),
                   bend_xyz=place(peak), gap_max=round(gap.max(), 2),
                   open_length=round(step[gap >= .3].sum(), 2),
                   gap_xyz=place(samples[gap.argmax()]) if gap.max() else '',
                   deep_max=round(deep.max(), 2), deep_xyz=place(samples[deep.argmax()]) if deep.max() else '',
                   sag=sag, sag_xyz=location, **results)


def run(args, model):
    if args.folder:
        yield from measure(args.folder, model)
        return
    with tempfile.TemporaryDirectory(dir=args.tmp) as work:
        path = Path(work)
        # The exporter also writes mechanical parts and wheels. Keep only the body panels used here.
        if sys.platform != 'win32':
            for k in set(range(15)) - set(PANELS):
                (path / f'{SOURCE[model]}_{k}.p35').symlink_to('/dev/null')
        subprocess.run([args.coachwork.resolve(), args.data, path, SOURCE[model], str(model)],
                       check=True, stdout=subprocess.DEVNULL)
        yield from measure(path, model)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument('--coachwork', type=Path)
    source.add_argument('--folder', type=Path)
    parser.add_argument('--data', type=Path, default=Path('unreal/Content/PosadkaData'))
    parser.add_argument('--tmp', type=Path)
    parser.add_argument('--csv', type=Path)
    parser.add_argument('models', type=int, nargs='*')
    args = parser.parse_args()
    if any(i not in range(len(SOURCE)) for i in args.models):
        parser.error('model ID must be between 0 and 23')
    if args.folder and len(args.models) != 1:
        parser.error('--folder needs exactly one model ID')
    writer = None
    failed = False
    with args.csv.open('w', newline='') if args.csv else nullcontext(sys.stdout) as stream:
        for model in args.models or range(len(SOURCE)):
            try:
                for row in run(args, model):
                    if writer is None:
                        writer = csv.DictWriter(stream, fieldnames=list(row))
                        writer.writeheader()
                    writer.writerow(row)
                    stream.flush()
            except (ValueError, OSError, struct.error, subprocess.CalledProcessError) as exc:
                print(f'{model}: {exc}', file=sys.stderr)
                failed = True
    return int(failed)


if __name__ == '__main__':
    sys.exit(main())
