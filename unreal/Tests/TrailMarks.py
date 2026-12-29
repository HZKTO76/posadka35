"""Direct crossings of raised MT mould marks with their sidewall, at a full 0° cut.
python3 Tests/TrailMarks.py CUTS GUARD.csv --check > marks.csv

Count each exposed segment once per pose, even if it enters and exits the shell.
This test excludes submerged feet and tangencies. It does not measure visible area.
"""
import argparse
from contextlib import ExitStack
import csv
import os
from pathlib import Path
import sys

import numpy as np

from LandingTrace import KEY, SOURCE, dims, load, read, shape
from StampCross import Tyre
from TyreDispatch import compile_contact, dispatch


def marks(v, faces, tyre):
    # Recover nominal radius along each of the 48 chords. A plain circle
    # clips the inner ends of the strokes or includes the adjacent rings.
    phi = np.arctan2(v[:, 2], v[:, 0])
    step = np.pi/24.
    radius = np.hypot(v[:, 0], v[:, 2])*np.cos(phi % step - step/2.)/np.cos(step/2.)
    inside = (np.abs(np.degrees(phi)) <= 7.501) & (radius > 24.04) & (radius < 25.87)
    return tyre.prints & inside[faces].all(1)


def crests(v, faces, tyre):
    if not np.array_equal(tyre.points[tyre.faces], v[faces, :3]):
        raise ValueError('inconsistent P35M face order')
    strokes = faces[marks(v, faces, tyre)]
    edges = strokes[:, [[0, 1], [1, 2], [2, 0]]].reshape(-1, 2)
    edges = edges[(v[edges, 6] > -12.60001).all(1)]
    # The two slopes duplicate their ridge vertices. Match exact positions,
    # retaining original indices so the deformation sees the original UVs.
    _, ids = np.unique(v[edges, :3].reshape(-1, 3), axis=0, return_inverse=True)
    _, first, counts = np.unique(np.sort(ids.reshape(-1, 2), axis=1), axis=0,
                                 return_index=True, return_counts=True)
    if len(first) < 60 or (counts != 2).any():
        raise ValueError(('incomplete MT crests', tyre.side, len(first)))
    return edges[first]


def dot(x, y):
    return (x*y).sum(1)


def crossings(p, edges, base):
    """One flag per crest segment. Test the finite triangles in 3D, not
    extensions of their planes, which can cross the next fold of the tear."""
    if not np.isfinite(p).all():
        raise ValueError('non-finite tyre position')
    segments, shell = p[edges], p[base]
    lo, hi = shell.min(1), shell.max(1)
    near = ((lo <= segments.max((0, 1))) & (hi >= segments.min((0, 1)))).all(1)
    lo, hi = lo[near], hi[near]
    a, b, c = shell[near].transpose(1, 0, 2)
    b, c = b-a, c-a
    n = np.cross(b, c)
    hits = np.zeros(len(edges), dtype=bool)
    for i, (start, end) in enumerate(segments):
        box = ((lo <= np.maximum(start, end)) & (hi >= np.minimum(start, end))).all(1)
        s, t = dot(start-a[box], n[box]), dot(end-a[box], n[box])
        through = s*t < 0.
        if not through.any():
            continue
        j = np.flatnonzero(box)[through]
        u = (s[through]/(s-t)[through])[:, None]
        delta = start + u*(end-start) - a[j]
        wb = dot(np.cross(delta, c[j]), n[j])
        wc = dot(np.cross(b[j], delta), n[j])
        hits[i] = ((wb > 0.) & (wc > 0.) & (wb+wc < dot(n[j], n[j]))).any()
    return hits


def replay(args, shader):
    frames = read(args.guard)
    for side in (-1, 1):
        tyre = Tyre(args.cuts, 17, side)
        v, faces = load(args.cuts, 17, side)
        edges = crests(v, faces, tyre)
        shell = faces[tyre.base]
        rest = crossings(v[:, :3], edges, shell)
        for key, row in frames.items():
            if key[:2] != (17, side) or key[-1] not in (6, 7, 43):
                continue
            loaded = crossings(shape(v, row, shader)*dims(row), edges, shell)
            yield (*key, len(edges), rest.sum(), loaded.sum(), (loaded & ~rest).sum())


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('cuts', type=Path)
    cli.add_argument('guard', type=Path)
    cli.add_argument('--check', action='store_true')
    args = cli.parse_args()
    with ExitStack() as stack:
        code = compile_contact(os.getenv('DXC', 'dxc'), SOURCE)
        rows = list(replay(args, dispatch(stack, code, 65536)))
    out = csv.writer(sys.stdout, lineterminator='\n')
    out.writerow([*KEY, 'segments', 'rest', 'crossed', 'added'])
    out.writerows(rows)
    if len(rows) != 36 or not np.isfinite(rows).all():
        raise ValueError('incomplete MT landing replay')
    if args.check and any(r[-3] or r[-2] for r in rows):
        raise ValueError('MT mould crest intersects sidewall')


if __name__ == '__main__':
    main()
