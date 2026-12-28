"""Compare the two baked sidewalls and slit them at 24 different angles."""
import csv
import math
from pathlib import Path
import subprocess
import sys

import numpy as np

from TyreSurface import mesh, offset
from TyreFootprint import normals


def profiles(old, new, dest):
    names = [f.name for f in sorted(old.glob('stock_*_tyre_[lr].p35'))]
    if len(names) != 16 or names != [f.name for f in sorted(new.glob('stock_*_tyre_[lr].p35'))]:
        raise ValueError('incomplete wheel library')
    with dest.open('w', newline='') as stream:
        writer = csv.writer(stream, lineterminator='\n')
        writer.writerow(['file', 'vertices', 'triangles', 'letter_faces', 'min_normal_dot'])
        for name in names:
            v0, f0 = mesh(old/name)
            v, f = mesh(new/name)
            if v0.shape != v.shape or not np.array_equal(f0, f):
                raise ValueError(f'{name}: topology changed')
            def attributes(path):
                # UVs and four packed material bytes, including the shader tags.
                return np.frombuffer(path.read_bytes(), '<u4', len(v)*9, 24).reshape(-1, 9)[:, 6:]
            if not np.array_equal(attributes(old/name), attributes(new/name)):
                raise ValueError(f'{name}: material tags changed')
            changed = (v != v0).any(axis=1)
            mark = np.isclose(v[:, 6], -12.79) | np.isclose(v[:, 6], -12.60)
            if not changed.any() or not mark[changed].all():
                raise ValueError(f'{name}: moved a non-stamped vertex or found no lettering')
            faces = f[changed[f].any(axis=1)]
            geometric = -normals(v[:, :3], faces)
            length = np.linalg.norm(geometric, axis=1)
            if np.any(length < 1.e-8):
                raise ValueError(f'{name}: degenerate stamp')
            dot = ((geometric/length[:, None])[:, None, :]*v[faces, 3:6]).sum(axis=-1)
            if not np.isfinite(v).all() or np.min(dot) < .99:
                raise ValueError(f'{name}: inconsistent emboss normals {np.min(dot)}')
            writer.writerow([name, len(v), len(f), len(faces), float(dot.min())])


def slit(tool, folder, target, angle):
    name = 'stock_samara_tyre_r'
    subprocess.run([tool, folder, target, str(angle), '1', name], check=True, stdout=subprocess.DEVNULL)
    v, f = mesh(target/(name+'.p35'))
    # Include clipped triangles as their U coordinate is interpolated by CordCut.
    mark = (v[:, 6] >= -12.79001) & (v[:, 6] <= -12.59999) & np.isclose(v[:, 7], -12.)
    use = f[mark[f].all(axis=1)]
    p, ix = np.unique(v[use.ravel(), :3], axis=0, return_inverse=True)
    ix = ix.reshape((-1, 3))
    ref = normals(p, ix)
    valid = np.linalg.norm(ref, axis=1) > 1.e-6
    states, turns, peak = 0, 0, 0.
    # Rotate the strike, displaced bead and dent together in wheel coordinates.
    for i in range(72):
        spin = math.tau*i/72.
        delta = offset(p, 8.63, 1., angle, 1, 19.1, down=(math.sin(spin), -math.cos(spin)),
                       bead_shift=1., bead_angle=angle+.0084204348948966, bead_arc=.52842043489,
                       rim_folds=[(1.6249099504, angle, .78104554717)])
        after = normals(p+delta, ix)
        failed = ((ref*after).sum(1) < 0.) & valid
        if not np.isfinite(after).all() or not valid.any():
            raise ValueError('invalid displaced triangle')
        states += int(bool(failed.any()))
        turns += int(failed.sum())
        peak = max(peak, 50.*np.linalg.norm(after[failed], axis=1).sum())
    return len(f), len(use), states, turns, peak


def main(tool, old, new, target):
    target.mkdir(exist_ok=True)
    profiles(old, new, target/'profiles.csv')
    with (target/'cuts.csv').open('w', newline='') as stream:
        writer = csv.writer(stream, lineterminator='\n')
        writer.writerow(['id', 'version', 'angle_rad', 'triangles', 'stamped', 'states_with_turns', 'turns', 'peak_mm2'])
        totals = [0, 0]
        for j in range(24):
            angle = -math.pi+j*math.tau/24
            for k, folder in enumerate((old, new)):
                row = slit(tool, folder, target, angle)
                totals[k] += row[3]
                writer.writerow([j, ('before', 'after')[k], angle, *row])
    print('24 cuts x 72 poses, relief faces turning past 90 degrees', *totals)
    if not totals[0] or totals[1]:
        raise ValueError('unexpected relief rotation after cutting')


if __name__ == '__main__':
    main(*map(Path, sys.argv[1:]))
