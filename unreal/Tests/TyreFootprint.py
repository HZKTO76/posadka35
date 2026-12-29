"""TyreFlex and CordCut output for the right front wheel of the 2114.

Run bash Tests/check_tyre_footprint.sh from unreal/. This checks mesh
positions under the CPU equivalent of TYRE_CONTACT, before rendering.
"""
import argparse
import csv
from math import pi, sin, cos
from pathlib import Path
import sys

import numpy as np
from TyreSurface import mesh, offset


def normals(points, faces):
    a, b, c = points[faces].transpose(1, 0, 2)
    return np.cross(b-a, c-a)


def run(path, torn, fine=False):
    vertices, indices = mesh(path)
    points, ix = np.unique(vertices[:, [0, 1, 2, 6]], axis=0, return_inverse=True)
    points, stamp_u = points[:, :3], points[:, 3]
    faces = ix.reshape(-1)[indices]
    used = np.unique(faces)
    ref = normals(points, faces)
    valid = np.linalg.norm(ref, axis=1) > 1.e-6
    # SideKerb, city_11, normal speed 8 m/s and zero pressure. The 19.1 cm
    # flange limits collapse after the tear. Dimensions here precede scaling.
    drop = 8.63 if torn else 28.08*.215
    damage = dict(bead_shift=1., bead_angle=-1.5623758919, bead_arc=.52842043489,
                  rim_folds=[(1.6249099504, -pi/2, .78104554717)]) if torn else {}
    # Include contact, the inspection view and a revolution out of phase
    # with the 48 original sectors. Avoid counting 2*pi twice.
    phases = [0., -pi/2-.70] + [k*2*pi/129 for k in range(1, 129)]
    if fine:
        phases = [k*pi/360 for k in range(720)]
    for i, spin in enumerate(phases):
        down = (sin(spin), -cos(spin))
        delta = offset(points, drop, float(torn), -pi/2, 1, 19.1, down, stamp_u=stamp_u, road_tread=True, **damage)
        new = points+delta
        after = normals(new, faces)
        turns = ((ref*after).sum(1) < 0.) & valid
        # A normal turning past 90 degrees is a diagnostic, not a proof
        # of self-intersection. Measure the area in the deformed mesh.
        section = new[used][:, [0, 2]]
        height = 28.48-drop-section@down
        x = section@np.array([cos(spin), sin(spin)])
        contact = x[height < .05]
        if not np.isfinite(new).all() or not len(contact):
            raise ValueError(f"Invalid support at {spin}")
        yield dict(state='torn' if torn else 'flat',
                   phase=('strike', 'inspect')[i] if not fine and i < 2 else 'extra', spin_rad=spin,
                   triangles=len(faces), turns=int(turns.sum()),
                   area_mm2=50.*np.linalg.norm(after[turns], axis=1).sum(),
                   gap_mm=10.*height.min(), length_05_mm=10.*np.ptp(contact),
                   faces=' '.join(map(str, np.flatnonzero(turns))))


def supports():
    # Fixed radial section in PosadkaTyreSeat.h. A repaired wheel has
    # zero offset. The contact patch must not move below the old plane.
    y, r = np.meshgrid(np.linspace(-10., 10., 31), np.linspace(19., 28.48, 57))
    p = np.column_stack((np.zeros(y.size), y.ravel(), -r.ravel()))
    for drop in (0., .1, 2., 6.0372, 8.63):
        for side in (-1., 1.):
            shift = offset(p, drop, 0., 0., side, 19.1)
            if not drop and np.any(shift):
                raise ValueError("repaired tyre displaced")
            wall = np.clip((abs(p[:, 1])-7.)/1.3, 0., 1.)
            relief = .0005*wall**2*(3.-2.*wall)*np.maximum(0., 27.25+p[:, 2])
            expected = np.maximum(0., -p[:, 2]-(28.48-drop)+relief)
            if not np.allclose(shift[:, 2], expected, rtol=0., atol=1.e-10):
                raise ValueError("radial support changed")
            if drop <= 28.08*.215:
                # The R13 shoulder can rise, but the loaded tread centre
                # and the seat of an inflated tyre retain their support.
                loaded = offset(p, drop, 0., 0., side, 19.1, stamp_u=-12.6)
                fixed = (abs(p[:, 1]) <= 7.25) | (drop <= .75)
                if not np.array_equal(loaded[fixed], shift[fixed]) or (loaded[:, 2] < shift[:, 2]).any():
                    raise ValueError("contact plane or tread centre changed")


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('flat', type=Path)
    cli.add_argument('torn', type=Path)
    cli.add_argument('--report', action='store_true', help='also allow the older shoulder profile')
    cli.add_argument('--fine', action='store_true', help='also scan the entire slit every half degree')
    args = cli.parse_args()
    supports()
    rows = list(run(args.flat, False)) + list(run(args.torn, True))
    out = csv.DictWriter(sys.stdout, list(rows[0]), lineterminator='\n')
    out.writeheader()
    out.writerows(rows)
    if rows[0]['triangles'] != 21330 or rows[-1]['triangles'] <= rows[0]['triangles']:
        raise ValueError("expected refined and torn Samara meshes")
    if max(abs(r['gap_mm']) for r in rows) > .001 or min(r['length_05_mm'] for r in rows) < 300.:
        raise ValueError("missing tread support")
    for state in ('flat', 'torn'):
        cases = [r for r in rows if r['state'] == state]
        count = sum(r['turns'] for r in cases)
        peak = max(r['area_mm2'] for r in cases)
        print(f"{state} / {len(cases)} poses / {count} turns / peak {peak:.4f} mm2", file=sys.stderr)
        if not args.report:
            if any(r['turns'] for r in cases if r['phase'] != 'extra'):
                raise ValueError("visible shoulder flip at impact or inspection")
            if count:
                raise ValueError("unexpected rotation of a triangle around the footprint")

    if args.fine:
        cases = list(run(args.torn, True, fine=True))
        out.writerows(dict(r, phase='fine') for r in cases)
        count = sum(r['turns'] for r in cases)
        peak = max(r['area_mm2'] for r in cases)
        print(f'torn / {len(cases)} fine poses / {count} turns / peak {peak:.7f} mm2', file=sys.stderr)
        if not args.report and (count or peak > 0. or max(abs(r['gap_mm']) for r in cases) > .001):
            raise ValueError('regression in the half-degree sweep')


if __name__ == '__main__':
    main()
