"""Contact between the relief and carcass at five problematic ticks.

Raw shader vertices, without welding across UV seams. Each stage counts
crossings relative to the unloaded tyre. For each direction, normal_mm is
the peak distance to the plane of an intersecting carcass triangle over the
pair's XZ overlap. axial_mm and the face IDs refer to that same pair.
projection_mm retains the old axle span over ALL XZ overlaps, including
distant folds. It has its own face IDs. Neither measure tests visibility.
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


def peaks(row, prefix, mask, direction, spans, depth, stamps, base):
    # StampDepth reports indices within the two filtered triangle arrays.
    # Keep original P35M face IDs in the CSV for replay in the mesh viewer.
    fields = dict(normal_mm=0., axial_mm=0., face=-1, base_face=-1,
                  projection_mm=0., projection_face=-1, projection_base_face=-1)
    indices = np.flatnonzero(mask)
    if len(indices):
        pairs = depth[indices, direction]
        heights = spans[indices, direction]*(1. if direction else -1.)
        if (not np.isfinite(pairs).all() or not np.isfinite(heights).all()
                or (pairs[:, :2] < -1.e-6).any() or (pairs[:, 2:] < 0).any()
                or (pairs[:, 2:] >= len(base)).any()):
            raise ValueError(('unresolved crossing', prefix, tuple(row[k] for k in KEY)))
        i = np.argmax(pairs[:, 0])
        j = np.argmax(heights)
        fields.update(normal_mm=max(0., pairs[i, 0]), axial_mm=pairs[i, 1],
                      face=int(stamps[indices[i]]), base_face=int(base[int(pairs[i, 2])]),
                      projection_mm=max(0., heights[j]), projection_face=int(stamps[indices[j]]),
                      projection_base_face=int(base[int(pairs[j, 3])]))
    row.update({prefix+'_'+k: v for k, v in fields.items()})


def check(cuts, frames, shaders, scan, measure):
    for model, steps in ((3, (36, 51)), (17, (6, 7, 43))):
        for side in (-1, 1):
            tyre = Tyre(cuts, model, side)
            v, faces = load(cuts, model, side)
            # StampCross identifies the base and relief by connectivity.
            # Use the original indices for the per-vertex HLSL displacements.
            if not np.array_equal(tyre.points[tyre.faces], v[faces, :3]):
                raise ValueError('Unexpected P35M topology')
            tyre.faces = faces
            stamps, base = np.flatnonzero(tyre.prints), np.flatnonzero(tyre.base)
            depth = np.empty((len(stamps), 2, 4), dtype=np.float64)

            def capture(*args):
                measure(*args, depth.ctypes.data)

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
                    status, final = tyre.contact(capture, points)
                    crossing = ((status & 2) != 0) & ((rest & 2) == 0)
                    outer = crossing & (initial[:, 0] > 1.e-6) & np.isfinite(initial[:, 0])
                    inner = crossing & (initial[:, 1] < -1.e-6) & np.isfinite(initial[:, 1])
                    row[stage+'_entered'] = int(outer.sum())
                    row[stage+'_emerged'] = int(inner.sum())
                    peaks(row, stage+'_in', outer, 0, final, depth, stamps, base)
                    peaks(row, stage+'_out', inner, 1, final, depth, stamps, base)
                    row[stage+'_uncertain'] = int((crossing & ~(outer | inner)).sum())
                    samples.append((points, final, inner))
                # Legacy tracking fields follow the new OUT projection peak,
                # even when a different stamp has the largest normal depth.
                row.update(face=-1, crossed_before=0, prior_span_mm=0., face_shift_mm=0.)
                if inner.any():
                    p, prior, old_inner = samples[0]
                    index = np.argmax(np.where(inner, final[:, 1], -np.inf))
                    face = stamps[index]
                    shift = 10.*np.linalg.norm(points[faces[face]]-p[faces[face]], axis=1)
                    row.update(face=int(face), crossed_before=int(old_inner[index]),
                               prior_span_mm=prior[index, 1], face_shift_mm=shift.max())
                yield row


def run(cuts, guard, before, after, dxc, out):
    with ExitStack() as stack:
        folder = Path(stack.enter_context(tempfile.TemporaryDirectory()))
        scan = build(folder)
        measure = ctypes.CDLL(str(folder/'StampCross.so')).StampDepth
        measure.argtypes = [*scan.argtypes, ctypes.c_void_p]
        measure.restype = None
        shaders = [dispatch(stack, compile_contact(dxc, s), 65536) for s in (before, after)]
        rows = list(check(cuts, read(guard), shaders, scan, measure))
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
                                 for k in group[0] if k.startswith(('old_', 'new_'))
                                 and not k.endswith(('_face', '_axial_mm'))})


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for name in ('cuts', 'guard', 'before', 'out'):
        cli.add_argument(name, type=Path)
    cli.add_argument('--after', type=Path, default=SOURCE)
    cli.add_argument('--dxc', default=os.environ.get('DXC', 'dxc'))
    run(**vars(cli.parse_args()))
