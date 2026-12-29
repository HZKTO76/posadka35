"""Niva MT relief at the 36 SidewallCross poses. Run from unreal/.
python3 Tests/TrailDepth.py CUTS GUARD.csv --before OLD_CUTS --out poses.csv --details events.csv
Use --check --limit-mm 0.1 to cap the current mesh's peak. Both meshes use
the same HLSL. Depth is measured over the XZ overlap of each crossing pair,
perpendicular to the carcass face. This is not a visibility or clearance test.
"""
import argparse
from contextlib import ExitStack
import csv
import ctypes
import os
from pathlib import Path
import sys
import tempfile

import numpy as np

from LandingTrace import KEY, SOURCE, dims, load, read, shape
from SidewallCross import build
from StampCross import Tyre
from TyreDispatch import compile_contact, dispatch


def events(tyre, vertices, rest, initial, status, spans, depth):
    # SidewallCross excludes existing crossings. Classify a newly crossing
    # stamp by which side of the entire shell it occupied before the load.
    stamps = np.flatnonzero(tyre.prints)
    base = np.flatnonzero(tyre.base)
    for index in np.flatnonzero(((status & 2) != 0) & ((rest & 2) == 0)):
        low, high = initial[index]
        if np.isfinite(low) and low > 1.e-6:
            direction = 0
        elif np.isfinite(high) and high < -1.e-6:
            direction = 1
        else:
            raise ValueError(('unclassified crossing', stamps[index]))
        normal, axial, pair, projection = depth[index, direction]
        if not np.isfinite([normal, axial]).all() or normal < -1.e-6 or pair < 0 or projection < 0:
            raise ValueError(('unresolved pair', stamps[index], normal, pair, projection))
        face = stamps[index]
        p = vertices[tyre.faces[face]]
        # Undo the 48-chord shortening used by P35Sidewall::Point.
        angle = np.arctan2(p[:, 2], p[:, 0])
        half = np.pi/48.
        radius = np.hypot(p[:, 0], p[:, 2])*np.cos(angle % (2*half)-half)/np.cos(half)
        yield dict(face=face, kind=('in', 'out')[direction], normal_mm=max(0., normal),
                   projection_mm=spans[index, direction]*(1. if direction else -1.),
                   axial_mm=axial, base_face=base[int(pair)], projection_face=base[int(projection)],
                   radius_cm=radius.mean(), phase_deg=np.rad2deg(np.angle(np.exp(1j*angle).mean())))


def replay(version, cuts, frames, shader, scan, measure):
    for side in (-1, 1):
        tyre = Tyre(cuts, 17, side)
        v, faces = load(cuts, 17, side)
        if not np.array_equal(tyre.points[tyre.faces], v[faces, :3]):
            raise ValueError('unexpected P35M topology')
        # Keep the original render indices and per-wedge displacements.
        tyre.faces = faces
        depth = np.empty((tyre.prints.sum(), 2, 4), dtype=np.float64)

        def capture(*args):
            measure(*args, depth.ctypes.data)

        rest = None
        for key, row in frames.items():
            if key[:2] != (17, side) or key[-1] not in (6, 7, 43):
                continue
            if rest is None:
                rest, initial = tyre.contact(scan, v[:, :3]*dims(row))
            status, spans = tyre.contact(capture, shape(v, row, shader)*dims(row))
            pose = dict(version=version, **dict(zip(KEY, key)))
            hits = list(events(tyre, v, rest, initial, status, spans, depth))
            yield pose, int(tyre.prints.sum()), hits


def report(version, samples, summary, details, limit):
    seen, unique, values = set(), set(), []
    for pose, count, hits in samples:
        seen.add(tuple(pose[k] for k in KEY))
        for hit in hits:
            unique.add((pose['side'], hit['face']))
            values.append(float(hit['normal_mm']))
            if details is not None:
                details.writerow({**pose, **hit})
        record = dict(pose, facets=count)
        for kind in ('in', 'out'):
            group = [hit for hit in hits if hit['kind'] == kind]
            record[kind+'_count'] = len(group)
            for field in ('projection_mm', 'normal_mm'):
                record[kind+'_'+field] = max((hit[field] for hit in group), default=0.)
        for threshold in (10, 50, 100):
            record[f'above_{threshold}um'] = sum(hit['normal_mm'] > threshold*.001 for hit in hits)
        summary.writerow(record)
    if len(seen) != 36:
        raise ValueError(('missing poses', version, len(seen)))
    peak = max(values, default=0.)
    print(version, len(seen), 'poses,', len(values), 'new crossings on', len(unique),
          'distinct facets, peak', peak, 'mm, >10/50/100 um',
          [sum(x > threshold for x in values) for threshold in (.01, .05, .1)], file=sys.stderr)
    if limit is not None and peak > limit:
        raise ValueError(('normal depth exceeds limit (mm)', version, peak, limit))


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('cuts', type=Path)
    cli.add_argument('guard', type=Path)
    cli.add_argument('--before', type=Path)
    cli.add_argument('--out', type=Path)
    cli.add_argument('--details', type=Path)
    cli.add_argument('--dxc', default=os.environ.get('DXC', 'dxc'))
    cli.add_argument('--check', action='store_true')
    cli.add_argument('--limit-mm', type=float, default=.1)
    args = cli.parse_args()
    if not np.isfinite(args.limit_mm) or args.limit_mm < 0:
        cli.error('expected a finite, nonnegative limit in mm')
    frames = read(args.guard)
    with ExitStack() as stack:
        folder = Path(stack.enter_context(tempfile.TemporaryDirectory()))
        scan = build(folder)
        measure = ctypes.CDLL(str(folder/'StampCross.so')).StampDepth
        measure.argtypes = [*scan.argtypes, ctypes.c_void_p]
        measure.restype = None
        shader = dispatch(stack, compile_contact(args.dxc, SOURCE), 65536)

        def writer(path, extra):
            stream = stack.enter_context(path.open('w', newline='')) if path else sys.stdout
            out = csv.DictWriter(stream, ['version', *KEY, *extra.split()], lineterminator='\n')
            out.writeheader()
            return out

        summary = writer(args.out, 'facets in_count in_projection_mm in_normal_mm out_count '
                         'out_projection_mm out_normal_mm above_10um above_50um above_100um')
        details = writer(args.details, 'face kind normal_mm axial_mm base_face projection_face '
                         'radius_cm phase_deg projection_mm') if args.details else None
        for version, cuts in (('before', args.before), ('after', args.cuts)):
            if cuts:
                samples = replay(version, cuts, frames, shader, scan, measure)
                report(version, samples, summary, details, args.limit_mm if args.check and version == 'after' else None)


if __name__ == '__main__':
    main()
