"""Niva MT full-tear seam check using TYRE_CONTACT, from unreal/.
python3 Tests/TrailSeam.py FLEX CUTTER --sweep
"""
import argparse
from contextlib import ExitStack
import csv
import os
from pathlib import Path
import subprocess
import sys
import tempfile

import numpy as np
from ReliefSeam import joints, seam_error
from TyreDispatch import compile_contact, dispatch
from TyreSurface import mesh


def inspect(args, folder, shader, side, degree):
    phase = np.deg2rad(degree)
    name = 'stock_niva_trail_tyre_'+('r' if side > 0 else 'l')
    subprocess.run([args.cutter, args.flex, folder, str(phase), '1', name, '--heel'],
                   check=True, stdout=subprocess.DEVNULL)
    path = folder/(name+'.p35')
    v, faces = mesh(path)
    tags = np.frombuffer(path.read_bytes(), np.uint8, len(v)*36, offset=24)[35::36]
    if not (250 in tags and 251 in tags):
        raise ValueError('missing torn casing')
    a, b, broken = joints(v, faces, tags, side, phase, 1.)
    # Restore the nominal radius on P35Sidewall's 48 straight chords.
    step = np.pi/24
    angle = np.arctan2(v[:, 2], v[:, 0])
    r = np.hypot(v[:, 0], v[:, 2])*np.cos(angle % step-step*.5)/np.cos(step*.5)
    u = (v[:, 6]+12.60)/-.19
    mask = ((np.abs(np.abs(r-22.96)-.055*u) < 1.e-5) & (tags == 255) &
            (u > -.0001) & (u < 1.0001))
    ring = mask[a].all(1)
    defects = broken[mask[broken].all(1)]
    if ring.sum() < 220:
        raise ValueError(('missing R22.96 edges', side, degree, ring.sum()))
    scale = np.array([34.32/28.08, 1., 34.32/28.08])
    gap = gap22 = 0.
    for spin in np.deg2rad([37.5, 150., 152.375, 160., 167.5]):
        up = np.array([-np.sin(spin), 0., np.cos(spin)])
        cpd = [8.63, 1., phase, side, 19.1, 0., 0., .45, *([0.]*12), *up,
               19.45, .975, 1., 1., 0., 0., 0., 0., 0.]
        q = shader(v, cpd, up)*scale
        gap = max(gap, seam_error(q, a, b, broken, v[:, :3]))
        gap22 = max(gap22, seam_error(q, a[ring], b[ring], defects, v[:, :3]))
    return side, degree, len(a), len(broken), gap, ring.sum(), len(defects), gap22


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('flex', type=Path)
    cli.add_argument('cutter', type=Path)
    cli.add_argument('--sweep', action='store_true')
    args = cli.parse_args()
    angles = [*np.arange(150)*.05, 5.083] if args.sweep else [
        *np.arange(15)*.5, 1.7, 2.8, 3.35, 4.15, 4.75, 5.083, 6.9, 7.4]
    out = csv.writer(sys.stdout, lineterminator='\n')
    out.writerow('side phase_deg pairs unmatched gap_mm ring_pairs ring_unmatched ring_gap_mm'.split())
    failures = []
    with ExitStack() as stack:
        folder = Path(stack.enter_context(tempfile.TemporaryDirectory()))
        code = compile_contact(os.getenv('DXC', 'dxc'), Path('Content/Python/make_materials.py'))
        shader = dispatch(stack, code, 65536)
        for side in (-1, 1):
            for degree in angles:
                row = inspect(args, folder, shader, side, degree)
                out.writerow(row)
                if row[3] or row[4] > .001 or row[6] or row[7] > .001:
                    failures.append(row)
    if failures:
        raise ValueError(('MT seams', len(failures), failures[0]))


if __name__ == '__main__':
    main()
