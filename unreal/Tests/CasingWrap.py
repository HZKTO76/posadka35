"""R13 and Niva MT carcass continuity at the tear and the ±pi wrap. Run from unreal/:
python3 Tests/CasingWrap.py Saved/CheckArch/flex Saved/CheckArch/CordCut > wrap.csv
python3 Tests/CasingWrap.py FLEX CUTTER --trail > trail.csv
"""
import argparse
from contextlib import ExitStack
import csv
import os
from pathlib import Path
import sys
import tempfile

import numpy as np
from scipy.sparse import csr_matrix
from scipy.sparse.csgraph import connected_components
from ArchSurface import length, read_tyre
from TyreDispatch import compile_contact, dispatch


def inspect(v, faces, tags, side, phase):
    p = v[:, :3]
    x = p[:, 0]*np.cos(phase) + p[:, 2]*np.sin(phase) - (19.1+.53*(28.48-19.1))
    z = p[:, 2]*np.cos(phase) - p[:, 0]*np.sin(phase) + .52*x
    # Connect coincident float positions, including the walls of the tear.
    # Exclude separate lettering, shoulder blocks, cord and the open lower lip.
    points, indices = np.unique(p, axis=0, return_inverse=True)
    indices = indices.reshape(-1)
    a, b, c = indices[faces].T
    edge = np.r_[a, b, c], np.r_[b, c, a]
    graph = csr_matrix((np.ones(len(edge[0])), edge), shape=(len(points),)*2)
    _, labels = connected_components(graph, directed=False)
    shell = faces[labels[a] == np.argmax(np.bincount(labels[a]))]
    edges = shell[:, [[0, 1], [1, 2], [2, 0]]].reshape(-1, 2)
    inside = (side*p[:, 1] > 7.) & (np.abs(x) < 4.) & (np.abs(z) < 3.) & (tags == 255)
    # Count before filtering to include a neighbour on the inside of the slit.
    _, first, count = np.unique(np.sort(indices[edges], axis=1), axis=0,
                                return_index=True, return_counts=True)
    zone = inside[edges[first]].all(1)
    if zone.sum() < 100:
        raise ValueError('missing carcass')
    # Compare original GPU vertex IDs on both sides of the angular seam,
    # even when they share exact XYZ. Ignore the tiny sin(pi) residual only
    # for pairing, never change the input to the shader.
    seam = np.unique(edges[inside[edges].all(1)])
    seam = seam[np.abs(p[seam, 2]) < 1.e-10]
    _, starts, inverse = np.unique(p[seam, :2], axis=0, return_index=True, return_inverse=True)
    other = starts[inverse.reshape(-1)]
    pick = np.flatnonzero(other != np.arange(len(seam)))
    return zone.sum(), (count[zone] != 2).sum(), seam[pick], seam[other[pick]]


def scan(args, folder, shader):
    profile = "niva_trail" if args.trail else "samara"
    scale = [34.32/28.08, 1., 34.32/28.08] if args.trail else [1., 16.5/17.85, 1.]
    for side in (-1, 1):
        for k in range(24):
            angle = k*15 + (k%12)*.625
            phase = np.deg2rad(angle)
            v, f, tags, _ = read_tyre(args, dict(phase=phase, side=side, tear=1.), folder, profile)
            total, bad, a, b = inspect(v, f, tags, side, phase)
            gap = 0.
            if len(a):
                vertices = v[np.r_[a, b]]
                for degree in range(0, 360, 5):
                    spin = phase + np.deg2rad(degree)
                    up = np.array([-np.sin(spin), 0., np.cos(spin)])
                    cpd = [8.63, 1., phase, side, 19.1, 0., 0., .45, *([0.]*12),
                           *up, 19.45, .975, float(args.trail), 1., 0., 0., 0., 0., 0.]
                    left, right = np.split(shader(vertices, cpd, up), 2)
                    gap = max(gap, 10.*length((left-right)*scale).max())
            yield side, angle, total, bad, len(a), gap


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('flex', type=Path)
    cli.add_argument('cutter', type=Path)
    cli.add_argument('--trail', action='store_true')
    args = cli.parse_args()
    with ExitStack() as stack:
        folder = Path(stack.enter_context(tempfile.TemporaryDirectory()))
        code = compile_contact(os.getenv('DXC', 'dxc'), Path('Content/Python/make_materials.py'))
        rows = list(scan(args, folder, dispatch(stack, code, 65536)))
    out = csv.writer(sys.stdout, lineterminator='\n')
    out.writerow('side phase_deg edges unpaired wrap_pairs max_gap_mm'.split())
    out.writerows(rows)
    if sum(r[4] > 0 for r in rows) < 4 or any(r[3] or r[5] > .001 for r in rows):
        raise ValueError('carcass seam')
