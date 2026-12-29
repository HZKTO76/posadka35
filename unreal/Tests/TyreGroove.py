"""Regression poses from the 4,192-position shoulder scan.

Run with a TyreFlex output directory. A rotation past 90 degrees is a
diagnostic for a sharp crease, not a mesh intersection test.
"""
import argparse
import csv
from math import cos, pi, sin
import sys
from pathlib import Path

import numpy as np

from TyreFootprint import normals
from TyreSurface import mesh, offset


# Radial and axial scales from PosadkaLineup for four affected profiles.
SCALES = {'steel': (34.32/28.08, 1.), 'tico': (26.04/28.08, 13.5/17.85),
          'm150': (26.6/28.08, 15.5/17.85), 'samara': (1., 16.5/17.85)}


def scan(path):
    for name, (s, w) in SCALES.items():
        for side in (-1, 1):
            file = path/f"stock_{name}_tyre_{'l' if side < 0 else 'r'}.p35"
            vertices, ids = mesh(file)
            points, remap = np.unique(vertices[:, [0, 1, 2, 6]], axis=0, return_inverse=True)
            points, stamp_u = points[:, :3], points[:, 3]
            faces = remap.reshape(-1)[ids]
            scale = np.array([s, w, s])
            before = normals(points*scale, faces)
            normal = np.linalg.norm(before, axis=1) > 1.e-6
            for spin, drop in ((.55, 1.81116), (1.61, 1.81116), (2.87, 1.81116),
                               (-pi/2-.70, 2.41488), (-.51, 3.0186)):
                down = np.array([sin(spin), -cos(spin)])
                drop = float(np.float32(drop))
                q = points+offset(points, drop, 0., 0., side, 19.1, down=down, stamp_u=stamp_u)
                after = normals(q*scale, faces)
                bad = ((after*before).sum(axis=1) < 0.) & normal
                if not np.isfinite(q).all() or not normal.any():
                    raise ValueError(file.name)
                height = (28.48-drop-q[:, (0, 2)]@down)*10.*s
                contact = q[height < .5][:, (0, 2)]@np.array([cos(spin), sin(spin)])
                if not len(contact) or height.min() < -.001:
                    raise ValueError(f'contact {file.name}')
                yield [file.stem, spin, drop, int(bad.sum()), height.min(), 10.*s*np.ptp(contact)]


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('directory', type=Path)
    cli.add_argument('--report', action='store_true')
    args = cli.parse_args()
    output = csv.writer(sys.stdout, lineterminator='\n')
    output.writerow(['mesh', 'spin', 'drop_cm', 'turns', 'gap_mm', 'span_mm'])
    rows = list(scan(args.directory))
    output.writerows(rows)
    turns = sum(r[3] for r in rows)
    print(f'grooves / {len(rows)} poses / {turns} turns', file=sys.stderr)
    if turns and not args.report:
        raise ValueError('shoulder groove turned past 90 degrees')
