"""Rotate a cut wheel under the same load, sampling every three degrees.

CPD and the vertical axis are rotated together in local XZ. Suspension,
steering and loads are fixed. These synthetic samples are not Step frames.
"""
from contextlib import ExitStack
import argparse
import csv
from pathlib import Path
import os

import numpy as np

from LandingTrace import SOURCE, dims, load, read, shape
from TyreDispatch import dispatch, compile_contact
from TyreFootprint import normals


def spin(row, angle):
    c, s = np.cos(angle), np.sin(angle)
    rotated = row.copy()
    for x, z in (('ux','uz'), ('nx','nz'), ('c20','c22')):
        rotated[x] = c*row[x]-s*row[z]
        rotated[z] = s*row[x]+c*row[z]
    return rotated


def wheel(cuts, model, side, source, shaders):
    v, f = load(cuts, model, side)
    # Include the common edges with the protected part of the tyre.
    active = abs(v[:,1]) > (8.24 if model == 17 else 7.)
    ids, remap = np.unique(f[active[f].any(axis=1)], return_inverse=True)
    faces, vertices = remap.reshape(-1,3), v[ids]
    ref = normals(vertices[:,:3], faces)
    valid = np.linalg.norm(ref, axis=1) > 1.e-6
    cases = [(36,-.027,.031),(51,-.027,.031)] if model == 3 else [(6,0.,0.),(7,0.,0.),(43,-.027,.031)]
    for tick, grade, cross in cases:
        sample = source[model, side, 0, grade, cross, tick]
        scale = dims(sample)
        counts = np.zeros(3, int)
        areas = np.zeros(3)
        peak = 0.
        for theta in range(0,360,3):
            frame = spin(sample,np.deg2rad(theta))
            before, after = (shape(vertices,frame,s) for s in shaders)
            peak = max(peak,10.*np.linalg.norm((after-before)*scale,axis=1).max())
            a,b = (normals(q*scale, faces) for q in (before, after))
            old,new = (valid & ((n*ref/scale).sum(1)<0.) for n in (a,b))
            for i,(mask,n) in enumerate(((old,a),(new,b),(new & ~old,b))):
                counts[i] += mask.sum()
                areas[i] = max(areas[i],50.*np.linalg.norm(n[mask],axis=1).max(initial=0.))
        if counts[2] or counts[1] > counts[0] or areas[1] > .002 or peak > 1.1:
            raise ValueError(('new sidewall fold', model, side, tick, counts, areas, peak))
        yield model,side,tick,len(faces),120,*counts,*areas,peak


def run(cuts, guard, before, after, dxc, out):
    frames = read(guard)
    with ExitStack() as stack, out.open('w') as stream:
        shaders = [dispatch(stack,compile_contact(dxc,p),65536) for p in (before, after)]
        writer = csv.writer(stream,lineterminator='\n')
        writer.writerow('id side tick faces angles old_turns new_turns added old_max_mm2 new_max_mm2 added_max_mm2 shift_mm'.split())
        for model in (3,17):
            for side in (-1,1):
                for row in wheel(cuts, model, side, frames, shaders):
                    if not np.isfinite(row).all():
                        raise ValueError(row)
                    writer.writerow(row)
                    stream.flush()


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for name in ('cuts', 'guard', 'before', 'out'):
        cli.add_argument(name, type=Path)
    cli.add_argument('--after', type=Path, default=SOURCE)
    cli.add_argument('--dxc', default=os.environ.get('DXC', 'dxc'))
    run(**vars(cli.parse_args()))
