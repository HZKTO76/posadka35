"""Check six mapped sites against the material from 0253ff3.

Pass fixed.csv from BankCapture, the partial tyre folder, the full cut folder,
the material at 0253ff3 and an output CSV. Units are world mm. No Unreal runtime.
"""
import argparse
import csv
import os
from contextlib import ExitStack
from pathlib import Path

import numpy as np
from BankSurface import KEY, read
from LandingTrace import SOURCE, dims, load, normals, plane, tread_mask
from TyreDispatch import compile_contact, dispatch


def shape(v, r, shader):
    up = [r[k] for k in ('ux','uy','uz')]
    cpd = [r['drop'], r['tear'], 0., r['side'], r['flange'], r['shift'], r['angle'], r['arc'],
           *([0.]*12), *plane(r), r['height'], r['weight'], float(r['id']==17), 1.]
    return shader(v, cpd, up)


def plateau(p, r, T):
    # Only a saturated first push, outside RoadContact.Seat. All calculations
    # up to the final stored position must use the selected precision.
    x,y,z = p.astype(T,copy=False).T
    nx,ny,nz,height,drop,tear = (T(r[k]) for k in ('nx','ny','nz','height','drop','tear'))
    inv = T(1.) / np.sqrt(nx*nx+nz*nz)
    dx,dz = -nx*inv,-nz*inv
    bottom = x*dx+z*dz
    floor = T(28.48)-drop
    # Max rolling width = 3.5 cm. No bevel support on steep camber, no
    # low-depth tread taper under load, no active crease in this plateau.
    depth = floor*np.sqrt(nx*nx+nz*nz)+T(10.23)*abs(ny)-height
    active = (bottom>=floor+T(3.5)) & (abs(ny)*T(10.23)>=T(.65)) & (depth>=T(.4))
    def smooth(a,b,v):
        t = np.clip((v-T(a))/(T(b)-T(a)),T(0.),T(1.))
        return t*t*(T(3.)-T(2.)*t)
    push = bottom-floor + T(.0005)*smooth(7.,8.3,abs(y))*np.maximum(T(0.),T(27.25)-bottom)
    if tear < T(.65):
        rise = np.maximum(T(0.),np.sqrt(x*x+z*z)-bottom)
        push += T(.002)*smooth(0.,3.,rise)*np.maximum(T(0.),T(28.48)-bottom)
    qx,qz = x-dx*push,z-dz*push
    qy = y+np.sign(y)*min(T(1.28),T(.31)*drop)*smooth(4.,8.3,abs(y))
    # The Samara ramp cannot exceed .53 cm. All three corners must be free
    # of road correction. Classify the two precisions over the same faces.
    active &= nx*qx+ny*qy+nz*qz+height > T(.53)
    return np.column_stack((qx,qy,qz)).astype(float), active


def compare(v, f, selected, shaders, model):
    p = v[:,:3]
    used = np.unique(f)
    ref = normals(p, f)
    valid = np.linalg.norm(ref, axis=1) > 1.e-6
    if model == 17:
        blocks = tread_mask(v, f, np.arange(len(v)))
    for key, r in selected:
        if (r['weight'] < .25 or r['shift'] or r['flange'] != 19.1 or
                abs(r['tear']-(.61212 if key[-1] else 1.)) > 1.e-6):
            raise ValueError(('unexpected load or tear', key))
        scale = dims(r)
        base = ref / scale
        old, new = (shape(v, r, shader) for shader in shaders)
        row = dict(zip(KEY, key))
        for label, xyz in [('old', old), ('new', new)]:
            n = normals(xyz*scale, f)
            length = np.linalg.norm(n, axis=1)
            signed = (base*n).sum(1)
            cosine = signed/np.maximum(1.e-18,length*np.linalg.norm(base,axis=1))
            bad = valid & (signed < 0.)
            row[label+'_low_mm'] = 10.*((xyz[used] @ plane(r)).min()+r['height'])
            row[label+'_turns'] = int(bad.sum())
            row[label+'_max_mm2'] = 50.*length[bad].max(initial=0.)
            row[label+'_min_cos'] = cosine[valid].min()
            if label == 'old':
                prior = np.flatnonzero(bad)
        # Independently reproduce the old cancellation in the compressed,
        # unloaded part of the Samara tyre. A double-precision-only test
        # misses it. The full compute shader remains authoritative.
        if model == 3:
            low, mask = plateau(p, r, np.float32)
            precise, mask64 = plateau(p, r, np.float64)
            ids = np.flatnonzero(valid & (mask & mask64)[f].all(axis=1))
            def turned(q):
                return ids[(normals(q*scale,f[ids])*base[ids]).sum(1) < 0.]
            fp32, fp64 = turned(low), turned(precise)
            if not np.array_equal(prior, fp32) or len(fp64):
                raise ValueError(('unexpected reference rounding', key, prior, fp32, fp64))
            if not np.array_equal(old[f[prior]], low[f[prior]]):
                raise ValueError(('different reference coordinates',key))
            row.update(plateau_faces=len(ids), fp32=len(fp32), fp64=len(fp64))
        else:
            row.update(plateau_faces=0, fp32=0, fp64=0)
        diff = 10.*np.linalg.norm((new-old)*scale,axis=1)
        row['shift_mm'] = diff[used].max()
        row['lug_mm'] = diff[blocks].max() if model == 17 else 0.
        yield row


def run(poses, partial, full, before, out, after, dxc):
    records = read(poses)
    rows = []
    with ExitStack() as stack:
        shaders = [dispatch(stack,compile_contact(dxc,src),65536) for src in (before,after)]
        for torn, folder in enumerate((full,partial)):
            for model in (3,17):
                for side in (-1,1):
                    select = [(key,r) for key,r in records.items() if key[1:3]==(model,side) and key[-1]==torn]
                    if len(select)!=180:
                        raise ValueError('incomplete bank poses')
                    rows.extend(compare(*load(folder,model,side),select,shaders,model))
    with out.open('w') as stream:
        writer = csv.DictWriter(stream, fieldnames=list(rows[0]), lineterminator='\n')
        writer.writeheader()
        writer.writerows(rows)
    for model in (3,17):
        for torn in (0,1):
            group = [r for r in rows if r['id']==model and r['partial']==torn]
            old, new = (sum(r[k+'_turns'] for r in group) for k in ('old','new'))
            print(model, 'partial',torn,'poses',len(group),'turns',old,'->',new,
                  'max shift mm',max(r['shift_mm'] for r in group),
                  'worst clearance change mm',min(r['new_low_mm']-r['old_low_mm'] for r in group))
            if old != ((17,15)[torn] if model==3 else 0):
                raise ValueError(('wrong baseline',model,torn,old))
    for r in rows:
        if (not np.isfinite(list(r.values())).all() or r['new_min_cos'] <= 0. or
                r['new_low_mm'] < r['old_low_mm']-.001 or r['new_low_mm'] < -4.77 or
                r['lug_mm'] or r['shift_mm'] > .31):
            raise ValueError(('road regression', r))


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for name in ('poses','partial','full','before','out'):
        cli.add_argument(name, type=Path)
    cli.add_argument('--after', type=Path, default=SOURCE)
    cli.add_argument('--dxc', default=os.environ.get('DXC','dxc'))
    run(**vars(cli.parse_args()))
