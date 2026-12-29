"""Samara R13 letter edges after cutting, before HLSL displacement. From unreal/:
python3 Tests/LetterSeam.py Saved/CheckArch/flex Saved/CheckArch/CordCut > letters.csv
Add --sweep to sample both rows every 0.5 degree in addition to the controls.
"""
import argparse
import csv
from pathlib import Path
import subprocess
import sys
import tempfile

import numpy as np
from TyreSurface import mesh


def lettering(v, faces, alpha, side, *, mask=False):
    # Undo P35Sidewall::Point's 48 chord projection. Both rows of Stamp
    # fit within 26.4 degrees of +/-Z. The closest arrows start at 28.6.
    x, y, z = v[:, :3].T
    angle = np.arctan2(x, z)
    step = np.pi/24
    radius = np.hypot(x, z)*np.cos(angle % step-step/2)/np.cos(step/2)
    outside = ((alpha == 255) & (side*y > 7.) & (np.abs(np.sin(angle)) < .46) &
               (radius > 20.1) & (radius < 22.5))
    # In this radial band the shell has constant U=-12.70. Stamp ramps
    # from -12.79 at the buried side to -12.60 along its raised crest.
    u = v[:, 6]
    keep = outside[faces].all(1) & (np.abs(u[faces]+12.70) > 1.e-5).any(1)
    return keep if mask else faces[keep]


def joints(v, letters, phase, tear):
    p, u = v[:, :3], v[:, 6]
    edges = letters[:, [[0, 1], [1, 2], [2, 0]]].reshape(-1, 2)
    buried = u[edges].max(1) < -12.78999
    edges = edges[~buried]
    # Welding by float XYZ removes duplicated normals at UV seams but
    # leaves vertices on the long edge of a T-junction unmatched.
    _, ids = np.unique(p[edges].reshape(-1, 3), axis=0, return_inverse=True)
    ids = ids.reshape(-1, 2)
    _, first, inverse, count = np.unique(np.sort(ids, axis=1), axis=0,
                                        return_index=True, return_inverse=True, return_counts=True)
    directed = np.sign(ids[:, 1]-ids[:, 0])
    balance = np.bincount(inverse.ravel(), weights=directed)
    invalid = (count > 2) | ((count == 2) & (balance != 0))
    boundary = edges[first[count == 1]]
    # The slit is radially shorter for a partial cut. Use the outer
    # envelope of Slit::Distance (peak shift .20 cm, ridge <= .997)
    # rather than equality with the curve, since Clip interpolates D.
    a = p[boundary]
    x = a[..., 0]*np.cos(phase)+a[..., 2]*np.sin(phase)-(19.1+.53*(28.48-19.1))
    z = a[..., 2]*np.cos(phase)-a[..., 0]*np.sin(phase)+.52*x
    half = .21*(28.48-19.1)*(.35+.65*tear)
    limit = .66*tear*(1.-(x/half)**2)+.21
    inside = ((np.abs(x) < half+.01) & (np.abs(z) < limit)).all(1)
    crest = (u[boundary] > -12.60001).all(1)
    slit = (tear > 0.) & inside & ~crest
    return (len(letters), buried.sum(), (count == 2).sum(), slit.sum(),
            (~slit).sum(), invalid.sum(), (directed == 0).sum())


def scan(args, folder):
    # Include the affected glyphs and the two ends of each inscription.
    angles = {62.5, 65., 68., 78.125, 90., 112., 116., 120.,
              245., 248., 250., 258.125, 270., 288., 290., 292.}
    if args.sweep:
        angles.update(np.arange(59., 121., .5))
        angles.update(np.arange(245., 295., .5))
    for side in (-1, 1):
        name = 'stock_samara_tyre_'+('r' if side > 0 else 'l')
        for degree in sorted(angles):
            phase = np.deg2rad(degree)
            for tear in (.635, .92, 1.):
                subprocess.run([args.cutter, args.flex, folder, str(phase), str(tear), name, '--heel'],
                               check=True, stdout=subprocess.DEVNULL)
                yield side, degree, tear, *measure(folder/(name+'.p35'), side, phase, tear)


def measure(path, side, phase, tear):
    v, faces = mesh(path)
    alpha = np.frombuffer(path.read_bytes(), np.uint8, len(v)*36, offset=24)[35::36]
    return joints(v, lettering(v, faces, alpha, side), phase, tear)


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('flex', type=Path)
    cli.add_argument('cutter', type=Path)
    cli.add_argument('--sweep', action='store_true')
    args = cli.parse_args()
    # R13 stock has 103 strokes of six faces, four embedded edges each.
    for side, file in ((-1, 'stock_samara_tyre_l.p35'), (1, 'stock_samara_tyre_r.p35')):
        stock = measure(args.flex/file, side, 0., 0.)
        if stock != (618, 412, 721, 0, 0, 0, 0):
            raise ValueError(('unexpected Samara lettering', side, stock))
    out = csv.writer(sys.stdout, lineterminator='\n')
    out.writerow('side phase_deg tear faces buried pairs slit unmatched invalid collapsed'.split())
    failures = []
    with tempfile.TemporaryDirectory() as folder:
        for row in scan(args, Path(folder)):
            out.writerow(row)
            if row[5] < 650 or any(row[-3:]):
                failures.append(row)
    if failures:
        raise ValueError(('letter seams', len(failures), failures[0]))


if __name__ == '__main__':
    main()
