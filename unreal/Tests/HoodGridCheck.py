"""Check the 24 stock hood P35M files before and after grid refinement.

python3 -B Tests/HoodGridCheck.py OLD NEW > grid.csv
OLD and NEW contain Coachwork exports {0..23}/<source>_1.p35.
Optional --max-triangles and --max-bytes apply to the fleet total.
"""
import argparse
from collections import Counter, defaultdict
import csv
from pathlib import Path
import struct
import sys

import numpy as np


VERTEX = np.dtype([('attr', '<f4', 8), ('rgba', 'u1', 4)])
# HoodFoldFixture ignores triangles with squared double-area <= 1e-18 m^4.
TINY_MM2 = .0005


def load(path):
    blob = path.read_bytes()
    magic, version, count = struct.unpack_from('<4sII', blob)
    if (magic, version) != (b'P35M', 1) or not 0 < count <= 65535:
        raise ValueError(f'{path}: invalid P35M header')
    sections = []
    offset = 12
    for section in range(count):
        material, n, k = struct.unpack_from('<III', blob, offset)
        offset += 12
        v = np.frombuffer(blob, VERTEX, n, offset)
        offset += n*VERTEX.itemsize
        f = np.frombuffer(blob, '<u4', k, offset).reshape(-1, 3)
        offset += 4*k
        if n < 3 or not k or f.max() >= n or not np.isfinite(v['attr']).all():
            raise ValueError(f'{path}, section {section}: invalid vertex or index')
        sections.append((material, v, f))
    if offset != len(blob):
        raise ValueError(f'{path}: trailing data')
    return sections


def geometry(v, f):
    attr = v['attr'].astype(float)
    pos, normals = attr[:, :3], attr[:, 3:6]
    deviation = np.max(np.abs(np.linalg.norm(normals, axis=1)-1.))
    a, b, c = pos[f].transpose(1, 0, 2)
    cross = np.cross(b-a, c-a)
    # Clockwise P35M winding. Coordinates are centimetres.
    area = 50.*np.linalg.norm(cross, axis=1)
    if deviation > 1.e-5 or not (np.sum(cross*normals[f].mean(axis=1), axis=1) < 0.).all():
        raise ValueError('non-unit normal, inverted or degenerate triangle')
    tiny = Counter(map(tuple, np.sort(f[area <= TINY_MM2], axis=1).tolist()))
    return pos, area, deviation, tiny


def boundary(faces):
    # Preserve multiplicities and index seams. Only opposite edges cancel.
    edges = Counter()
    for a, b, c in faces.tolist():
        edges[a, b] += 1
        edges[b, c] += 1
        edges[c, a] += 1
    return Counter({(a, b): n-edges[b, a] for (a, b), n in edges.items() if n > edges[b, a]})


def match_edges(before, after, positions, count, seams):
    old, new = boundary(before), boundary(after)
    # Check the Euler balance for local dissection, including open seams.
    if 2*(len(positions)-count) != len(after)-len(before)+new.total()-old.total():
        raise ValueError('unexpected vertex/triangle balance')
    next_point = defaultdict(list)
    for a, b in new:
        if b >= count:
            next_point[a].append(b)
    splits = 0
    for a, b in old.elements():
        cuts = []
        tail, progress = a, 0.
        while not new[tail, b]:
            # A replacement chain follows the original segment, with only
            # newly created indices in between. Position units are cm.
            d = positions[b]-positions[a]
            for m in next_point[tail]:
                if not new[tail, m]:
                    continue
                v = positions[m]-positions[a]
                t = (v @ d)/(d @ d)
                if progress < t < 1 and np.linalg.norm(v-t*d) <= 2.e-5:
                    new[tail, m] -= 1
                    cuts.append(tuple(positions[m]))
                    tail, progress = m, t
                    break
            else:
                raise ValueError(f'missing or bent directed boundary edge {a} -> {b}')
        new[tail, b] -= 1
        splits += bool(cuts)
        # Split positions must match exactly across material/UV seams.
        x, y = tuple(positions[a]), tuple(positions[b])
        if x > y:
            x, y = y, x
            cuts.reverse()
        if seams.setdefault((x, y), cuts) != cuts:
            raise ValueError(f'inconsistent subdivision along geometric seam {x} -> {y}')
    if any(new.values()):
        raise ValueError('new unmatched edges inside a section')
    return old.total(), splits


def check(old_file, new_file):
    old, new = load(old_file), load(new_file)
    if len(old) != len(new):
        raise ValueError('section count changed')
    row = Counter(sections=len(old), old_bytes=old_file.stat().st_size, bytes=new_file.stat().st_size)
    seams = {}
    for i, ((mat, v0, f0), (other, v, f)) in enumerate(zip(old, new)):
        try:
            if mat != other or v[:len(v0)].tobytes() != v0.tobytes():
                raise ValueError('material or original vertex bytes changed')
            _, area0, _, tiny0 = geometry(v0, f0)
            p, area, dev, tiny = geometry(v, f)
            if tiny != tiny0:
                raise ValueError('sub-threshold triangle set changed')
            edges, splits = match_edges(f0, f, p, len(v0), seams)
            row.update(old_vertices=len(v0), vertices=len(v), old_triangles=len(f0), triangles=len(f),
                       boundary_edges=edges, split_boundary_edges=splits, tiny=tiny.total())
            row['normal_error'] = max(row['normal_error'], dev)
            for name, values in [('old_min_mm2', area0), ('min_mm2', area)]:
                row[name] = min(row.get(name, float('inf')), values.min())
        except ValueError as err:
            raise ValueError(f'{new_file}, section {i}: {err}') from err
    return row


def main(args):
    rows = {}
    for model in range(24):
        before, = (args.old/str(model)).glob('*_1.p35')
        after, = (args.new/str(model)).glob('*_1.p35')
        if before.name != after.name:
            raise ValueError(f'{model}: different source')
        rows[model] = check(before, after)
    total = {}
    for key in rows[0]:
        reduce = min if key.endswith('_mm2') else max if key == 'normal_error' else sum
        total[key] = reduce(row[key] for row in rows.values())
    writer = csv.writer(sys.stdout, lineterminator='\n')
    writer.writerow(['model', *total, 'extra_triangles_pct', 'extra_bytes_pct'])
    for name, row in [*rows.items(), ('total', total)]:
        growth = [100*(row[k]/row['old_'+k]-1) for k in ('triangles', 'bytes')]
        writer.writerow([name, *(f'{row[k]:.10g}' for k in total), *(f'{x:.4f}' for x in growth)])
    for key, limit in [('triangles', args.max_triangles), ('bytes', args.max_bytes)]:
        if limit is not None and total[key] > limit:
            raise ValueError(f'{key} budget exceeded ({total[key]} > {limit})')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('old', type=Path)
    cli.add_argument('new', type=Path)
    cli.add_argument('--max-triangles', type=int)
    cli.add_argument('--max-bytes', type=int)
    main(cli.parse_args())
