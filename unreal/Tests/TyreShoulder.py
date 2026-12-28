"""Compare the two baked shoulder strips with identical tyre offsets.

Run bash Tests/check_tyre_footprint.sh --baseline. No UE installation required.
"""
from collections import Counter
import csv
from math import sin, cos, pi
from pathlib import Path
import sys

import numpy as np

from TyreSurface import mesh, offset
from TyreFootprint import normals


def boundary(faces):
    edges = Counter((int(i), int(j)) for f in faces for i, j in zip(f, np.roll(f, -1)))
    return edges-Counter({(j, i): n for (i, j), n in edges.items()})


def inspect(before, after):
    vertices, old = mesh(before)
    _, new = mesh(after)
    # Compare the entire vertex buffer, including four packed colour channels.
    start = 24+36*len(vertices)
    if old.shape != new.shape or before.read_bytes()[:start] != after.read_bytes()[:start]:
        raise ValueError(f"vertex attributes or size changed on {before.name}")
    changed = (old != new).any(axis=1)
    if 'niva_trail' in before.name:
        if changed.any():
            raise ValueError("unexpected modification of an off-road profile")
        return 0
    a, b = old[changed], new[changed]
    if len(a) != 144 or boundary(a) != boundary(b) or not np.array_equal(np.unique(a), np.unique(b)):
        raise ValueError(f"retriangulation boundary mismatch on {before.name}")
    y = vertices[np.unique(a), 1]*(-1 if before.stem.endswith('_l') else 1)
    if not np.all(np.isclose(y, 8.6625) | np.isclose(y, 8.52)):
        raise ValueError("unexpected change outside the shoulder")
    # Check winding and the sum of the three area vectors in every sector.
    areas = []
    for triangles in (a, b):
        n = normals(vertices[:, :3], triangles).reshape(48, 3, 3)
        area = n.sum(axis=1)
        if np.any((n*area[:, None]).sum(axis=-1) <= 0.):
            raise ValueError("reversed or collapsed triangle")
        areas.append(area)
    if not np.allclose(*areas, atol=1.e-9, rtol=0.):
        raise ValueError("area vector mismatch")
    if before.stem == 'stock_steel_tyre_r':
        # Niva, full revolution in half-degree steps. Scale the vertices
        # themselves before computing normals, to account for different radial and axial scales.
        indices, local = np.unique(np.stack([a, b]), return_inverse=True)
        positions = vertices[indices, :3]
        faces = local.reshape(-1, 3)
        scale = np.array([34.32/28.08, 1., 34.32/28.08])
        ref = normals(positions*scale, faces)
        turns = np.zeros(2, dtype=int)
        for k in range(720):
            phase = k*pi/360.
            down = (sin(phase), -cos(phase))
            moved = positions+offset(positions, 28.08*.215*.4, 0., 0., 1, 19.1, down)
            n = normals(moved*scale, faces)
            turns += ((ref*n).sum(axis=1) < 0.).reshape(2, -1).sum(axis=1)
        print(f"Niva / changed triangles only / 720 phases / {turns.tolist()}", file=sys.stderr)
        if not turns[0] or turns[1]:
            raise ValueError("expected the loaded shoulder to unfold")
    return len(a)


if __name__ == '__main__':
    source, dest = map(Path, sys.argv[1:])
    files = sorted(source.glob('stock_*_tyre_[lr].p35'))
    if len(files) != 16 or len(list(dest.glob('stock_*_tyre_[lr].p35'))) != 16:
        raise ValueError("incomplete stock export")
    writer = csv.writer(sys.stdout, lineterminator='\n')
    writer.writerow(('tyre', 'changed_faces'))
    for path in files:
        writer.writerow((path.stem, inspect(path, dest/path.name)))
