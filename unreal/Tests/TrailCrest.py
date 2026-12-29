"""Track MT ridge height relative to the same rubber throughout a landing.
python3 Tests/TrailCrest.py CUTS GUARD.csv > crest.csv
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
from TrailPose import band
from TyreDispatch import compile_contact, dispatch


def samples(v, faces, tyre):
    # Sample both chords on either side of the 0° cut. Keep only exposed
    # lengths with a continuous crest and supporting rubber below them.
    ring = faces[tyre.prints & band(v, faces)]
    phi = np.degrees(np.arctan2(v[:, 2], v[:, 0]))
    edges = ring[:, [[0, 1], [1, 2], [2, 0]]].reshape(-1, 2)
    edges = edges[(np.abs(phi[edges]) <= 7.501).all(1) & (v[edges, 6] > -12.6001).all(1)]
    angles = np.arange(-7.49, 7.5, .02)
    span = phi[edges]
    hits = (span.min(1) < angles[:, None]) & (span.max(1) >= angles[:, None])
    keep = hits.any(1)
    edge = edges[hits[keep].argmax(1)]
    slope = np.tan(np.deg2rad(angles[keep]))[:, None]
    d = v[edge, 2] - slope*v[edge, 0]
    t = (d[:, 0]/(d[:, 0]-d[:, 1]))[:, None]

    def crest(p):
        return (1.-t)*p[edge[:, 0]] + t*p[edge[:, 1]]

    # Project once, before the shader folds the surface. Measure against
    # that same material point after WPO, including faces already crossing
    # at rest. A fresh projection could hit another layer of the fold.
    shell = faces[tyre.base]
    shell = shell[(v[shell, 0].min(1) < 23.) & (v[shell, 0].max(1) > 22.7) &
                  (v[shell, 2].min(1) < 3.01) & (v[shell, 2].max(1) > -3.01)]
    a, b, c = v[shell, :3].transpose(1, 0, 2)
    delta = crest(v[:, :3])[:, None]-a
    b, c = b-a, c-a

    def det(x, y):
        return x[..., 0]*y[..., 2] - x[..., 2]*y[..., 0]

    with np.errstate(divide='ignore', invalid='ignore'):
        wb = det(delta, c)/det(b, c)
        wc = det(b, delta)/det(b, c)
        wa = 1.-wb-wc
    i, j = np.nonzero((wa >= -1.e-6) & (wb >= -1.e-6) & (wc >= -1.e-6))
    if len(i) != 666 or len(np.unique(i)) != len(i):
        raise ValueError(('unexpected support on stock MT', len(i)))
    weights = np.stack([w[i, j] for w in (wa, wb, wc)], axis=1)

    def measure(p):
        a, b, c = p[shell[j]].transpose(1, 0, 2)
        foot = (p[shell[j]]*weights[:, :, None]).sum(1)
        normal = np.cross(c-a, b-a)
        normal /= np.linalg.norm(normal, axis=1)[:, None]
        return 10.*((crest(p)[i]-foot)*normal).sum(1)

    return measure


def replay(args, shader):
    frames = read(args.guard)
    for side in (-1, 1):
        tyre = Tyre(args.cuts, 17, side)
        v, faces = load(args.cuts, 17, side)
        measure = samples(v, faces, tyre)
        for key, row in frames.items():
            if key[:2] != (17, side) or key[-1] not in (6, 7, 43):
                continue
            scale = dims(row)
            rest = measure(v[:, :3]*scale)
            actual = measure(shape(v, row, shader)*scale)
            yield (*key, len(actual), rest.min(), actual.min(), actual.max(),
                   (actual < 0.).sum(), np.abs(actual-rest).mean())


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('cuts', type=Path)
    cli.add_argument('guard', type=Path)
    args = cli.parse_args()
    with ExitStack() as stack:
        code = compile_contact(os.getenv('DXC', 'dxc'), SOURCE)
        rows = list(replay(args, dispatch(stack, code, 65536)))
    out = csv.writer(sys.stdout, lineterminator='\n')
    out.writerow([*KEY, 'samples', 'rest_low_mm', 'low_mm', 'high_mm', 'buried', 'mean_change_mm'])
    out.writerows(rows)
    if (len(rows) != 36 or not np.isfinite(rows).all() or
            any(r[-5] <= 0. or r[-2] for r in rows)):
        raise ValueError('unexpected crest penetration')


if __name__ == '__main__':
    main()
