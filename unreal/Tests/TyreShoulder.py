"""Compare baked shoulder strips with identical tyre offsets.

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


def trail(before, after, old_p, old, p, new):
    # Two inner rows of the three strips gain vertices. Keep both boundaries.
    side = -1 if before.stem.endswith('_l') else 1
    start = 24+36*len(old_p)
    if (len(p) != len(old_p)+4*48 or len(new) != len(old)+8*48 or
            before.read_bytes()[24:start] != after.read_bytes()[24:start]):
        raise ValueError("Trail vertex buffer or channel size mismatch")

    def split(points, faces):
        band = np.all((points[faces, 6] == -13.) & (side*points[faces, 1] >= 6.2999), axis=1)
        return faces[band], faces[~band]

    a, rest = split(old_p, old)
    b, now = split(p, new)
    if (len(a) != 9*48 or len(b) != 17*48 or not np.array_equal(rest, now) or
            boundary(a) != boundary(b) or
            not np.array_equal(np.setdiff1d(b, a), np.arange(len(old_p), len(p)))):
        raise ValueError("Trail channel moved outside the strip or changed the seam")
    # Three quarter points and one midpoint per sector, on chords instead of arcs.
    extra = p[len(old_p):]
    angle = np.arange(49)*pi/24.
    ray = np.column_stack((np.cos(angle), np.sin(angle)))
    t = np.array([.25, .5, .75]) if side < 0 else np.array([.75, .5, .25])
    quarters = ray[:-1, None, :]*(1.-t[:, None])+ray[1:, None, :]*t[:, None]
    expected = np.vstack((26.42*quarters.reshape(-1, 2), 26.62*(ray[:-1]+ray[1:])*.5))
    if (not np.allclose(extra[:, [0, 2]], expected, atol=5.e-6, rtol=0.) or
            not np.allclose(extra[:144, 1], side*8.46, atol=1.e-6, rtol=0.) or
            not np.allclose(extra[144:, 1], side*8., atol=1.e-6, rtol=0.) or
            not np.all(extra[:, 6:8] == (-13., -12.)) or
            not np.allclose(np.linalg.norm(extra[:, 3:6], axis=1), 1., atol=1.e-6, rtol=0.)):
        raise ValueError("invalid Trail chord or vertex attributes")
    v = normals(p[:, :3], b)
    if np.any((v[:, None, :]*p[b, 3:6]).sum(axis=2) >= 0.):
        raise ValueError("reversed or collapsed Trail face")
    if abs(np.linalg.norm(v, axis=1).sum()-np.linalg.norm(normals(old_p[:, :3], a), axis=1).sum()) > .002:
        raise ValueError("Trail channel surface area changed")
    # No road-plane CPD. Test the original casing deformation at fixed loads.
    indices, local = np.unique(np.vstack((a, b)), return_inverse=True)
    positions, faces = p[indices, :3], local.reshape(-1, 3)
    scale = np.array([34.32/28.08, 1., 34.32/28.08])
    ref = normals(positions*scale, faces)
    # Keep the topology identical throughout the turn. The last case applies
    # the full release displacement without clipping a slit into this mesh.
    for drop, released in ((28.08*.215*.4, False), (28.08*.215, False), (8.63, False), (8.63, True)):
        old_turns = new_turns = 0
        for k in range(720):
            phase = k*pi/360.
            moved = positions+offset(positions, drop, float(released), 0., side, 19.1,
                                     (sin(phase), -cos(phase)), bead_shift=side if released else 0.,
                                     bead_arc=pi)
            turns = (normals(moved*scale, faces)*ref).sum(axis=1) < 0.
            old_turns += np.count_nonzero(turns[:len(a)])
            new_turns += np.count_nonzero(turns[len(a):])
        print(f"{before.stem} / {drop:g} cm / released={released} / 720 phases / "
              f"{old_turns} -> {new_turns}", file=sys.stderr)
        if not old_turns or new_turns:
            raise ValueError("expected the loaded Trail channel to unfold")
    return len(a)


def inspect(before, after):
    vertices, old = mesh(before)
    points, new = mesh(after)
    if 'niva_trail' in before.name:
        return trail(before, after, vertices, old, points, new)
    # Compare the entire vertex buffer, including four packed colour channels.
    start = 24+36*len(vertices)
    if old.shape != new.shape or before.read_bytes()[:start] != after.read_bytes()[:start]:
        raise ValueError(f"vertex attributes or size changed on {before.name}")
    changed = (old != new).any(axis=1)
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
