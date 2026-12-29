"""Replay SeamRoll.cpp and one slow revolution through the stock TYRE_CONTACT.
From unreal/ with DXC, Vulkan and NumPy. Vertical wheel, zero camber and pitch,
no road plane CPD. The C++ trace supplies actual deflection and spin.
"""
import argparse
from contextlib import ExitStack
import csv
import os
from pathlib import Path
import sys

import numpy as np

from LandingTrace import load
from TyreDispatch import compile_contact, dispatch
from TyreFootprint import normals
from TyreSurface import offset


def params(side, drop, flange=19.1, tear=0., shift=0.):
    return [drop, tear, -np.pi/2, side, flange, shift, -np.pi/2, .48]+[0.]*19


def run(args, current, old):
    with args.trace.open(newline='') as stream:
        rows = list(csv.DictReader(stream))
    expected = [(s, w, i) for s in (-1, 1) for w in (0, 1) for i in range(1, 361)]
    if [(int(r['side']), int(r['wet']), int(r['tick'])) for r in rows] != expected:
        raise ValueError("missing or unordered SeamRoll trace")
    scale = [1., 16.5/17.85, 1.]
    for side in (-1, 1):
        v, f = load(args.flex, 3, side)
        if len(f) != 21330 or len(v) != 23798:
            raise ValueError("expected the refined uncut Samara shell")
        for p in (params(side, 0.), params(side, .75), params(side, 6., 20.37),
                  params(side, 6., 22.1), params(side, 8.63, tear=1.), params(side, 6., shift=.5)):
            for up in ([0., 0., 1.], [.6, 0., .8]):
                a, b = current(v, p, up), old(v, p, up)
                if p[1] == 1.:
                    # The later full-split treatment retains tread grooves
                    # and the folded sidewall even with no plane (CPD24=0).
                    # Compare that pose independently with the CPU reference.
                    cpu = v[:, :3]+offset(v[:, :3], p[0], p[1], p[2], side, p[4],
                                           down=-np.array(up)[[0, 2]], road_tread=True)
                    if 10.*abs(cpu-a).max() > .01:
                        raise ValueError(('split R13 profile mismatch', side, up))
                elif not np.array_equal(a, b):
                    raise ValueError(('unexpected change to a control', side, p, up))
        ref = normals(v[:, :3]*scale, f)
        valid = np.linalg.norm(ref, axis=1) > 1.e-6
        cases = [(int(r['wet']), int(r['tick']), float(r['drop_cm']), float(r['spin_rad']))
                 for r in rows if int(r['side']) == side]
        cases.extend((-1, i, 6.0372, i*np.pi/360.) for i in range(720))
        for wet, i, drop, spin in cases:
            up = np.array([-np.sin(spin), 0., np.cos(spin)])
            q = current(v, params(side, drop), up)
            n = normals(q*scale, f)
            flips = np.flatnonzero(((n*ref).sum(1) < 0.) & valid)
            area = 50.*np.linalg.norm(n, axis=1)
            gap = 10.*(q@up+28.48-drop)
            contact = q[gap < .5]@[up[2], 0., -up[0]]
            span = np.ptp(contact)*10. if len(contact) else 0.
            # Independently evaluate the double precision reference regularly
            # and whenever the GPU sweep detects a possible crease.
            error = ''
            if i % 12 == 0 or len(flips):
                cpu = v[:, :3]+offset(v[:, :3], drop, 0., -np.pi/2, side, 19.1,
                                       down=-up[[0, 2]], stamp_u=v[:, 6])
                error = 10.*abs(cpu-q).max()
            yield (side, wet, i, drop, spin, gap.min(), span, area[valid].min(),
                   len(flips), ' '.join(map(str, flips)), error)


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('flex', 'trace', 'before'):
        cli.add_argument(key, type=Path)
    cli.add_argument('--source', type=Path, default=Path('Content/Python/make_materials.py'))
    args = cli.parse_args()
    with ExitStack() as stack:
        def make(path):
            return dispatch(stack, compile_contact(os.environ.get('DXC', 'dxc'), path), 24000)
        out = csv.writer(sys.stdout, lineterminator='\n')
        out.writerow('side,wet,tick_or_half_degree,drop_cm,spin_rad,gap_mm,span_mm,min_area_mm2,turns,faces,cpu_mm'.split(','))
        results = list(run(args, make(args.source), make(args.before)))
        out.writerows(results)
    for label, sweep in (('drive', False), ('revolution', True)):
        cases = [r for r in results if (r[1] == -1) == sweep]
        turns = sum(r[8] for r in cases)
        error = max(r[10] for r in cases if r[10] != '')
        gap = max(abs(r[5]) for r in cases)
        span = min(r[6] for r in cases if r[3] > 6.03)
        area = min(r[7] for r in cases)
        print(label, len(cases), 'turns', turns, 'max_gap_mm', gap, 'flat_span_mm', span,
              'min_area_mm2', area, 'max_cpu_mm', error, file=sys.stderr)
        if turns or gap > .001 or span < 300. or area <= 0. or error > .001:
            raise ValueError(('contact regression', label))


if __name__ == '__main__':
    main()
