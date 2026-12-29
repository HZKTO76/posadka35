"""Rotate a cut wheel under the same load, sampling every three degrees.

CPD and the vertical axis are rotated together in local XZ. Suspension,
steering and loads are fixed. These synthetic samples are not Step frames.
The first twelve columns retain the isolated shoulder comparison. The
remaining columns compare the live material against that shoulder shader
on the entire cut wheel. Use --after for just a historical pair.
"""
from contextlib import ExitStack
import argparse
import csv
from pathlib import Path
import os
import tempfile

import numpy as np

import TyreMotion
from LandingTrace import dims, load, read, shape
from TyreDispatch import dispatch, compile_contact
from TyreFootprint import normals


def spin(row, angle):
    c, s = np.cos(angle), np.sin(angle)
    rotated = row.copy()
    for x, z in (('ux','uz'), ('nx','nz'), ('c20','c22')):
        rotated[x] = c*row[x]-s*row[z]
        rotated[z] = s*row[x]+c*row[z]
    return rotated


def wheel(cuts, model, side, source, shaders, current=None):
    v, f = load(cuts, model, side)
    # Include the common edges with the protected part of the tyre.
    active = abs(v[:,1]) > (8.24 if model == 17 else 7.)
    ids, remap = np.unique(f[active[f].any(axis=1)], return_inverse=True)
    faces, vertices = remap.reshape(-1,3), v[ids]
    ref = normals(vertices[:,:3], faces)
    valid = np.linalg.norm(ref, axis=1) > 1.e-6
    if current is not None:
        profile = TyreMotion.profile(v, f, model)
    max_motion = 0.
    cases = [(36,-.027,.031),(51,-.027,.031)] if model == 3 else [(6,0.,0.),(7,0.,0.),(43,-.027,.031)]
    for tick, grade, cross in cases:
        sample = source[model, side, 0, grade, cross, tick]
        scale = dims(sample)
        counts = np.zeros(3, int)
        areas = np.zeros(3)
        peak = 0.
        if current is not None:
            rest = normals(v[:,:3]*scale, f)
            profile_peak, sector_peak, min_area, turns = 0., 0., np.inf, 0
        for theta in range(0,360,3):
            frame = spin(sample,np.deg2rad(theta))
            before = shape(vertices, frame, shaders[0])
            if current is None:
                after = shape(vertices, frame, shaders[1])
            else:
                shoulder = shape(v, frame, shaders[1])
                after = shoulder[ids]
                live, _, _, delta, sector = TyreMotion.live_pose(v,frame,profile,shoulder,current)
                sector_peak = max(sector_peak,sector)
                n = normals(live*scale, f)
                flipped = int(((n*rest).sum(1) < 0.).sum())
                area = 50.*np.linalg.norm(n, axis=1).min()
                if not np.isfinite(area) or flipped or area <= 0.:
                    raise ValueError(('current wheel regression',model,side,tick,theta,delta,flipped,area))
                profile_peak = max(profile_peak, delta)
                min_area = min(min_area, area)
                turns += flipped
            peak = max(peak,10.*np.linalg.norm((after-before)*scale,axis=1).max())
            a,b = (normals(q*scale, faces) for q in (before, after))
            old,new = (valid & ((n*ref/scale).sum(1)<0.) for n in (a,b))
            for i,(mask,n) in enumerate(((old,a),(new,b),(new & ~old,b))):
                counts[i] += mask.sum()
                areas[i] = max(areas[i],50.*np.linalg.norm(n[mask],axis=1).max(initial=0.))
        if counts[2] or counts[1] > counts[0] or areas[1] > .002 or peak > 1.1:
            raise ValueError(('new sidewall fold', model, side, tick, counts, areas, peak))
        row = model,side,tick,len(faces),120,*counts,*areas,peak
        if current is not None:
            row += (len(f), turns, min_area, profile_peak, sector_peak)
            max_motion = max(max_motion, profile_peak)
        yield row
    if current is not None and max_motion == 0.:
        raise ValueError(('missing live response', model, side))


def run(cuts, guard, before, after, dxc, out, shoulder=None):
    frames = read(guard)
    with ExitStack() as stack, out.open('w') as stream:
        current = None
        fields = 'id side tick faces angles old_turns new_turns added old_max_mm2 new_max_mm2 added_max_mm2 shift_mm'
        if after is None:
            TyreMotion.validate_trace(frames)
            after = shoulder or TyreMotion.shoulder_material(stack.enter_context(tempfile.TemporaryDirectory()))
            current = TyreMotion.live_shaders(stack,dxc)
            fields += ' current_faces current_turns current_min_mm2 profile_mm sector_mm'
        shaders = [dispatch(stack,compile_contact(dxc,p),65536) for p in (before, after)]
        writer = csv.writer(stream,lineterminator='\n')
        writer.writerow(fields.split())
        for model in (3,17):
            for side in (-1,1):
                for row in wheel(cuts, model, side, frames, shaders, current):
                    if not np.isfinite(row).all():
                        raise ValueError(row)
                    writer.writerow(row)
                    stream.flush()


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for name in ('cuts', 'guard', 'before', 'out'):
        cli.add_argument(name, type=Path)
    source = cli.add_mutually_exclusive_group()
    source.add_argument('--after', type=Path, help='strict historical pair only')
    source.add_argument('--shoulder', type=Path, help='local copy of 653d6bc material for a shallow checkout')
    cli.add_argument('--dxc', default=os.environ.get('DXC', 'dxc'))
    run(**vars(cli.parse_args()))
