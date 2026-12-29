"""Contact between the relief and carcass at five problematic ticks.

Use the raw shader vertices (no welding of vertices deformed across UV seams).
The two signed depths are measured parallel to the axle in world mm.
"""
import argparse
from contextlib import ExitStack
import csv
import ctypes
import os
from pathlib import Path
import subprocess
import tempfile

import numpy as np

from LandingTrace import KEY, SOURCE, read, load, dims, shape
from StampCross import Tyre
from TyreDispatch import compile_contact, dispatch


def build(folder):
    so = folder/'StampCross.so'
    subprocess.run([os.environ.get('CXX', 'g++'), '-std=c++20', '-O3', '-Wall', '-Wextra',
                    '-Werror', '-pedantic', '-shared', '-fPIC', str(Path(__file__).with_name('StampCross.cpp')),
                    '-o', str(so)], check=True)
    scan = ctypes.CDLL(str(so)).StampCross
    ptr, count = ctypes.c_void_p, ctypes.c_int
    scan.argtypes = [ptr, count, ptr, count, count, ptr, ptr]
    scan.restype = None
    return scan


def check(cuts, frames, shaders, scan):
    for model, steps in ((3, (36, 51)), (17, (6, 7, 43))):
        for side in (-1, 1):
            tyre = Tyre(cuts, model, side)
            v, faces = load(cuts, model, side)
            # StampCross identifies the base and relief by connectivity.
            # Use the original indices for the per-vertex HLSL displacements.
            if not np.array_equal(tyre.points[tyre.faces], v[faces, :3]):
                raise ValueError('Unexpected P35M topology')
            tyre.faces = faces
            rest = None
            for key, r in frames.items():
                if key[:2] != (model, side) or key[-1] not in steps:
                    continue
                if rest is None:
                    rest, initial = tyre.contact(scan, v[:, :3]*dims(r))
                row = dict(zip(KEY, key))
                samples = []
                for stage, shader in zip(('old', 'new'), shaders):
                    points = shape(v, r, shader)*dims(r)
                    status, final = tyre.contact(scan, points)
                    crossing = ((status & 2) != 0) & ((rest & 2) == 0)
                    outer = crossing & (initial[:, 0] > 1.e-6) & np.isfinite(initial[:, 0])
                    inner = crossing & (initial[:, 1] < -1.e-6) & np.isfinite(initial[:, 1])
                    row[stage+'_entered'] = int(outer.sum())
                    row[stage+'_emerged'] = int(inner.sum())
                    row[stage+'_in_mm'] = -min(0., final[outer, 0].min(initial=0.))
                    row[stage+'_out_mm'] = max(0., final[inner, 1].max(initial=0.))
                    row[stage+'_uncertain'] = int((crossing & ~(outer | inner)).sum())
                    samples.append((points, final, inner))
                # The maximum can jump because a different face now crosses.
                # Track that same facet even if it was previously buried.
                row.update(face=-1, crossed_before=0, prior_span_mm=0., face_shift_mm=0.)
                if inner.any():
                    p, prior, old_inner = samples[0]
                    index = np.argmax(np.where(inner, final[:, 1], -np.inf))
                    face = np.flatnonzero(tyre.prints)[index]
                    shift = 10.*np.linalg.norm(points[faces[face]]-p[faces[face]], axis=1)
                    row.update(face=int(face), crossed_before=int(old_inner[index]),
                               prior_span_mm=prior[index, 1], face_shift_mm=shift.max())
                yield row


def run(cuts, guard, before, after, dxc, out):
    with ExitStack() as stack:
        scan = build(Path(stack.enter_context(tempfile.TemporaryDirectory())))
        shaders = [dispatch(stack, compile_contact(dxc, s), 65536) for s in (before, after)]
        rows = list(check(cuts, read(guard), shaders, scan))
    with out.open('w') as file:
        writer = csv.DictWriter(file, fieldnames=list(rows[0]), lineterminator='\n')
        writer.writeheader()
        writer.writerows(rows)
    if len(rows) != 60 or not all(np.isfinite(list(row.values())).all() for row in rows):
        raise ValueError('Incomplete cross sections')
    for model in (3, 17):
        group = [r for r in rows if r['id'] == model]
        for field in ('entered','emerged'):
            if sum(r['new_'+field] for r in group) > sum(r['old_'+field] for r in group):
                raise ValueError(('more crossing faces',model,field))
        if any(r['new_uncertain'] for r in group):
            raise ValueError(('unclassified crossing',model))
        print(model, len(group), {k:(max if k.endswith('_mm') else sum)(r[k] for r in group)
                                 for k in group[0] if k.startswith(('old_', 'new_'))})


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for name in ('cuts', 'guard', 'before', 'out'):
        cli.add_argument(name, type=Path)
    cli.add_argument('--after', type=Path, default=SOURCE)
    cli.add_argument('--dxc', default=os.environ.get('DXC', 'dxc'))
    run(**vars(cli.parse_args()))
