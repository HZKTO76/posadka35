"""Stress the raised sidewall pattern after deflation, separately from the arch replay.
python3 Tests/ReliefSpin.py Saved/CheckArch/flex Saved/CheckArch/CordCut > spin.csv
"""
import argparse
from contextlib import ExitStack
import csv
import os
from pathlib import Path
import sys
import tempfile

import numpy as np
from ArchSurface import length, normals, read_tyre
from ReliefSeam import bevels
from TyreDispatch import compile_contact, dispatch


def cases(tips):
    if tips:
        # Vary cut angle and tyre rotation independently on either side
        # of the original failures, including the shoulder at 93.75°.
        for side, angle, spin in ((-1, 46.875, 115), (1, 46.875, 105), (1, 125., 25),
                                  (-1, 78.125, 155), (1, 78.125, 75), (1, 258.125, 155),
                                  (1, 93.75, 25), (-1, 273.75, 25)):
            for offset in (0., .01, -.01, .025, -.025, .05, -.05, .10, -.10, .25, -.25, .50, -.50):
                yield side, np.deg2rad(angle+offset), 1., range(spin-15, spin+16, 3)
        return
    for side in (-1, 1):
        for k in range(24):
            # Vary the position relative to a 7.5 degree chord as well as the lettering.
            phase = np.deg2rad(k*15 + (k%12)*.625)
            for tear in (1., .635):
                yield side, phase, tear, range(0, 360, 5)


def scan(args, folder, shader):
    scale = np.array([1., 16.5/17.85, 1.])
    for side, phase, tear, spins in cases(args.tips):
        v, f, tags, _ = read_tyre(args, dict(side=side, phase=phase, tear=tear), folder)
        rings, marks, _ = bevels(v, f, tags, side)
        u = v[f, 6]
        x = v[f, 0]*np.cos(phase) + v[f, 2]*np.sin(phase)
        mask = ((u.min(1) >= -12.791) & (u.max(1) <= -12.599) &
                (x.min(1) > 20.) & ((side*v[f, 1]).min(1) > 6.))
        rings, marks = rings[mask], marks[mask]
        used, faces = np.unique(f[mask], return_inverse=True)
        vertices = v[used]
        faces = faces.reshape(-1, 3)
        ref = normals(vertices[:, :3]*scale, faces)
        valid = length(ref) > 1.e-6
        if not (valid & rings).any() or not (valid & ~rings).any():
            raise ValueError('missing sidewall geometry')
        for degree in spins:
            spin = phase + np.deg2rad(degree)
            up = np.array([-np.sin(spin), 0., np.cos(spin)])
            cpd = [8.63, tear, phase, side, 19.1, 0., 0., .45, *([0.]*12),
                   *up, 19.45, .975, 0., 1., 0., 0., 0., 0., 0.]
            after = normals(shader(vertices, cpd, up)*scale, faces)
            bad = valid & ((after*ref).sum(1) < 0.)
            yield (side, np.rad2deg(phase), tear, degree, int((bad & rings).sum()),
                   int((bad & marks).sum()), int((bad & ~(rings | marks)).sum()), 50.*length(after[bad]).sum())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('flex', type=Path)
    parser.add_argument('cutter', type=Path)
    parser.add_argument('--tips', action='store_true', help='probe neighbourhoods of crease and tear endpoints')
    args = parser.parse_args()
    out = csv.writer(sys.stdout, lineterminator='\n')
    out.writerow('side phase_deg tear relative_deg rings marks other area_mm2'.split())
    count = turns = 0
    with ExitStack() as stack:
        folder = Path(stack.enter_context(tempfile.TemporaryDirectory()))
        code = compile_contact(os.getenv('DXC', 'dxc'), Path('Content/Python/make_materials.py'))
        for row in scan(args, folder, dispatch(stack, code, 65536)):
            out.writerow(row)
            count += 1
            turns += sum(row[4:7])
    if count != (1144 if args.tips else 6912) or turns:
        raise ValueError(('sidewall check', count, turns))


if __name__ == '__main__':
    main()
