"""Check either front 2114 entry with SillView's panel + WALK stream, no render.

python -B Tests/SillOverlap.py EXE DATA UTUG --panels PATH --actor utug --frames 0,4,8,12
Requires NumPy and Blender's bpy. Each count is a BVH triangle pair, not a
penetration depth. Body regions use dominant skin joints. The zone inside
the seat box is reported separately since cushion contact is expected.
XYZ denotes the mean of hit character triangles in UE centimetres. This
tests intersections, not full enclosure inside a closed volume. --verify
cross-checks grid culling against an uncropped actor BVH.
"""
import argparse
from collections import Counter
import csv
import math
from pathlib import Path
import struct
import subprocess
import sys

import bpy  # noqa: F401  registers mathutils in the standalone bpy interpreter
from mathutils.bvhtree import BVHTree
import numpy as np


PANEL = struct.Struct('<3d')
MESH = np.dtype([('p', '<3f4'), ('attributes', 'V24')])
RIG = np.dtype([('bind', 'V52'), ('joint', '4u1'), ('weight', '4u1')])
# UE centimetres, X forward, Y right, Z up.
ORIGIN = np.array([8., -148.5, 0.])
RIM = np.array([-6., 0., -2.])  # Layout(3).Pivot - Cabin(0).Pivot


def header(stream):
    return struct.unpack('<3I', stream.read(12))


def faces(stream, n, count):
    indices = np.fromfile(stream, '<u4', count)
    if len(indices) != count or not count or count % 3 or indices.max() >= n:
        raise ValueError('invalid indices')
    return indices.reshape(-1, 3)


def panel(path):
    with path.open('rb') as stream:
        magic, version, sections = struct.unpack('<4sII', stream.read(12))
        if (magic, version) != (b'P35M', 1) or not sections:
            raise ValueError(path)
        parts = []
        for _ in range(sections):
            _, nv, ni = header(stream)
            pts = np.fromfile(stream, MESH, nv)['p']
            parts.append(pts[faces(stream, nv, ni)])
        if stream.read(1):
            raise ValueError(path)
        return np.vstack(parts)


def rig(path):
    with path.open('rb') as stream:
        if struct.unpack('<4sII', stream.read(12)) != (b'P35H', 2, 7):
            raise ValueError(path)
        stream.seek(24, 1)
        total = 0
        fs, joints = [], []
        for layer in range(7):
            nv, ni, keys = header(stream)
            v = np.fromfile(stream, RIG, nv)
            f = faces(stream, nv, ni)
            stream.seek(keys*28, 1)
            if layer != 6:  # Glasses hidden in SillView.
                fs.append(f + total)
                j = v['joint'][:, 0] if not layer else np.full(nv, 4, dtype=int)
                joints.append(j[f[:, 0]])
            total += nv
        if stream.read(1):
            raise ValueError(path)
    return total, np.vstack(fs), np.hstack(joints)


def bvh(pts, indices):
    return BVHTree.FromPolygons(pts.tolist(), indices.tolist(), all_triangles=True)


def zones(q):
    x, y, z = q.T
    seat = (x < -3) & (x > -90) & (y > -60) & (y < -9) & (z < 129) & (z > 24.9)
    return np.select([z < 25, seat, z >= 129, (x < -8) & (y < -54),
                      (x >= 28) & (z > 95)], ['sill', 'seat', 'roof', 'post', 'glass'], 'trim')


def voxels(pts):
    """4 cm cells in a bounded grid. Clipping can only add candidates."""
    return np.clip(np.floor(pts*.25 + (34., 34., 2.)), 0, 67).astype(np.int32)


def corners(cells):
    low = np.minimum(np.minimum(cells[:, 0], cells[:, 1]), cells[:, 2])
    high = np.maximum(np.maximum(cells[:, 0], cells[:, 1]), cells[:, 2]) + 1
    for x, a in zip((low[:, 0], high[:, 0]), (-1, 1)):
        for y, b in zip((low[:, 1], high[:, 1]), (-a, a)):
            yield (x, y, low[:, 2]), -b
            yield (x, y, high[:, 2]), b


def occupancy(tri):
    """Range add, then summed volume for conservative AABB queries."""
    grid = np.zeros((69, 69, 69), np.int32)
    for idx, sign in corners(voxels(tri)):
        np.add.at(grid, idx, -sign)
    for axis in range(3):
        grid.cumsum(axis, out=grid)
    grid = np.pad((grid[:-1, :-1, :-1] > 0).astype(np.int32), ((1, 0),)*3)
    for axis in range(3):
        grid.cumsum(axis, out=grid)
    return grid


def candidates(pts, triangles, grid):
    cells = voxels(pts)[triangles]
    counts = np.zeros(len(triangles), np.int32)
    for idx, sign in corners(cells):
        counts += sign*grid[idx]
    return np.flatnonzero(counts)


def car(data, panels, right):
    static, moving = [], []
    for name, tri in [('shell', panel(panels/'torp_0.p35')),
                      ('rear', panel(panels/('torp_13.p35' if right else 'torp_12.p35'))),
                      ('rim', panel(data/'meshes/saray_steering.p35') + RIM),
                      ('door', panel(panels/('torp_11.p35' if right else 'torp_10.p35')))]:
        if name == 'shell':
            # Retain triangles straddling the driver's half even if all
            # their vertices are outside the opening.
            tri = tri[((tri.max(1) >= [-112, -120, 0]) &
                       (tri.min(1) <= [112, 120, 155])).all(1)]
        labels = zones(tri.mean(1)) if name == 'shell' else np.full(len(tri), name)
        target = moving if name == 'door' else static
        target.append((tri, labels))
    for items in (static, moving):
        tris = np.vstack([t for t, _ in items])
        labels = np.concatenate([l for _, l in items])
        yield bvh(tris.reshape(-1, 3), np.arange(3*len(tris)).reshape(-1, 3)), labels, occupancy(tris)


def group(j):
    if j in (3, 4):
        return 'head'
    if 13 <= j <= 20:
        return ('L' if j < 17 else 'R') + ('shoe' if j in (15, 16, 19, 20) else 'leg')
    if 5 <= j <= 12 or j >= 21:
        return 'Larm' if j in (5, 6, 7, 8, 21, 23) else 'Rarm'
    return 'hips' if j == 0 else 'trunk'


def overlap(car_parts, pose, triangles, joints, transform, cull=True):
    x, y, yaw = transform
    c, s = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
    hits = {}
    for moving, (mesh, labels, grid) in enumerate(car_parts):
        local = pose
        if moving:
            # Invert door motion rather than rebuilding the car mesh.
            local = (pose-[x, y, 0.]) @ [[c, -s, 0], [s, c, 0], [0, 0, 1]]
        if cull:
            use = candidates(local, triangles, grid)
            if not len(use):
                continue
            pts = local[triangles[use]].reshape(-1, 3)
            hero = bvh(pts, np.arange(len(pts)).reshape(-1, 3))
        else:
            use = range(len(triangles))
            hero = bvh(local, triangles)
        for i, j in mesh.overlap(hero):
            k = use[j]
            category = str(labels[i]), group(joints[k])
            hits.setdefault(category, []).append(k)
    return hits


def check(args):
    path = args.utug/'runtime/utug.rig' if args.actor == 'utug' else args.data/'runtime/hero.rig'
    nv, triangles, joints = rig(path)
    right = args.side == 'right'
    origin = ORIGIN * [1, -1 if right else 1, 1]
    meshes = list(car(args.data, args.panels, right))
    command = [args.exe.resolve(), args.data, args.utug, args.actor, args.frames, str(args.hz), args.side]
    totals = Counter()
    if args.csv:
        out = csv.writer(sys.stdout, lineterminator='\n')
        out.writerow(['frame', 'yaw', 'zone', 'actor_part', 'pairs', 'x_cm', 'y_cm', 'z_cm'])
    with subprocess.Popen(command, stdout=subprocess.PIPE) as proc:
        for frame in args.frames.split(','):
            transform = PANEL.unpack(proc.stdout.read(PANEL.size))
            if proc.stdout.read(4) != b'WALK' or not np.isfinite(transform).all():
                raise ValueError(f'bad frame {frame}')
            pose = np.frombuffer(proc.stdout.read(24*nv), '<f4').reshape(nv, 6)[:, :3] + origin
            if not np.isfinite(pose).all():
                raise ValueError(f'bad pose {frame}')
            hits = overlap(meshes, pose, triangles, joints, transform)
            if args.verify:
                full = overlap(meshes, pose, triangles, joints, transform, cull=False)
                if hits.keys() != full.keys() or any(Counter(hits[k]) != Counter(full[k]) for k in hits):
                    raise RuntimeError(f'grid mismatch at {frame}')
            if args.csv and not hits:
                out.writerow([frame, round(transform[2], 3), 'clear', '', 0, '', '', ''])
            items = []
            for (zone, part), indices in sorted(hits.items()):
                totals[zone] += len(indices)
                xyz = np.mean(pose[triangles[indices]], axis=(0, 1))
                if args.csv:
                    out.writerow([frame, round(transform[2], 3), zone, part, len(indices),
                                  *(round(float(v), 2) for v in xyz)])
                else:
                    pos = '/'.join(f'{v:.0f}' for v in xyz)
                    items.append(f'{zone}:{part}={len(indices)}@{pos}')
            if not args.csv:
                print(frame, ' '.join(items) or 'clear', flush=True)
        if proc.stdout.read(1) or proc.wait():
            raise ValueError('invalid SillView stream')
    print(args.actor, 'pairs', dict(totals), file=sys.stderr)
    return int(args.strict and bool(totals))


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('exe', 'data', 'utug'):
        cli.add_argument(key, type=Path)
    cli.add_argument('--panels', type=Path, required=True)
    cli.add_argument('--actor', choices=('utug', 'tsarev'), required=True)
    cli.add_argument('--frames')
    cli.add_argument('--hz', type=int, choices=(20, 30, 60, 120), default=20)
    cli.add_argument('--side', choices=('left','right'), default='left')
    cli.add_argument('--csv', action='store_true')
    cli.add_argument('--verify', action='store_true', help='compare to a second pass using all actor triangles')
    cli.add_argument('--strict', action='store_true', help='fail on any hit, including seat and hand contacts')
    args = cli.parse_args()
    if not args.frames:
        args.frames = ','.join(map(str, range(5*args.hz//2 + 1)))
    frames = args.frames.split(',')
    if not all(i.isascii() and i.isdecimal() for i in frames) or len(set(map(int, frames))) != len(frames):
        cli.error('expected comma-separated distinct nonnegative integers')
    sys.exit(check(args))
