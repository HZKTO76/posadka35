"""Read back the Samara wheel material on ArchContact poses before and after the change.
Optional --stream writes geometry for ArchMesh on stdout (the CSV goes to a file).
"""
import argparse
from contextlib import ExitStack
import csv
from itertools import product
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

import numpy as np
from scipy.spatial.transform import Rotation
from TyreDispatch import compile_contact, dispatch
from TyreFootprint import mesh, normals


def length(x):
    return np.linalg.norm(x, axis=1)


def read_tyre(args, row, folder, profile="samara"):
    name = f'stock_{profile}_tyre_'+('r' if row['side']>0 else 'l')
    src = args.flex
    if row['tear']:
        subprocess.run([args.cutter, src, folder, str(row['phase']), str(row['tear']), name, '--heel'],
                       check=True, stdout=subprocess.DEVNULL)
        src = folder
    path = src/(name+'.p35')
    v, f = mesh(path)
    tags = np.frombuffer(path.read_bytes(), np.uint8, count=len(v)*36, offset=24)[35::36]
    if (250 in tags and 251 in tags)!=bool(row['tear']):
        raise ValueError('wrong cut')
    return v, f, tags, np.unique(f)


def measure(args, records, out, folder, shaders):
    last = None
    for speed,side,wet,tick in product((13.,19.4,25.),(-1,1),(0,1),range(1,121)):
        row = {k:float(x) for k,x in next(records).items()}
        key = speed,side,wet,tick
        if tuple(row[k] for k in ('speed','side','wet','tick'))!=key:
            raise ValueError(('wrong pose order',key))
        shape = side,row['tear'],row['phase']
        scale = np.array([1.,row['width'],1.])
        if shape != last:
            v,f,tags,used = read_tyre(args,row,folder)
            ref = normals(v[:,:3]*scale,f)
            good = length(ref)>1.e-6
            last = shape
        up = np.array([row['nx'],row['ny'],row['nz']])
        cpd = [row['drop'],row['tear'],row['phase'],side,row['flange'],0.,0.,0.,*([0.]*12),
               *(up*scale),row['height'],row['weight'],0.,float(row['tear']>0.),row['rebound'],0.,0.]
        a = shaders[0](v,cpd,up)*scale
        b = shaders[1](v,cpd+[row['arch_x'],row['arch_z']],up)*scale
        n0,n1 = normals(a,f),normals(b,f)
        initial = good & ((n0*ref).sum(1)<0.)
        final = good & ((n1*ref).sum(1)<0.)
        extra = int((final & ~initial).sum())
        swing = int((good & ((n0*n1).sum(1)<0.)).sum())
        delta = length(b[used]-a[used])*10.
        floor = (a[used]@up+row['height'])*10.
        seat = (b[used]@up+row['height'])*10.
        bead = length(a[used,::2])<=row['flange']+.5
        pad = floor<floor.min()+.5
        wpo = 10.*length(b[used]-v[used,:3]*scale).max()
        out.writerow((*key, len(f), row['air'], row['tear'], row['depth_cm']*10.,delta.max(),
                      np.abs(b[used,1]-a[used,1]).max()*10.,delta[bead].max(),delta[pad].max(),
                      floor.min(),seat.min(),wpo,int(initial.sum()),int(final.sum()),extra,swing))
        if args.stream:
            q = Rotation.from_quat([row[k] for k in ('qx','qy','qz','qw')])
            centre = np.array([row[k] for k in ('x','y','z')])
            pipe = sys.stdout.buffer
            pipe.write(struct.pack('<diiiii',*key,len(v),len(f)))
            pipe.write(f.astype('<u4',copy=False).tobytes())
            for points in (a,b):
                pipe.write((q.apply(points)+centre).astype('<f4').tobytes())
        if args.view and key in ((13.,1,0,7),(19.4,1,0,12),(25.,1,0,17)):
            args.view.mkdir(exist_ok=True,parents=True)
            np.savez(args.view/f'wheel-{tick}.npz', before=a,after=b,faces=f,tags=tags,up=up,
                     height=row['height'],spin=row['spin'],width=row['width'])
    if next(records,None):
        raise ValueError('excess input')


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    for arg in ('poses','flex','cutter','before','output'):
        cli.add_argument(arg,type=Path)
    cli.add_argument('--view',type=Path)
    cli.add_argument('--stream',action='store_true')
    args = cli.parse_args()
    with ExitStack() as stack:
        folder = Path(stack.enter_context(tempfile.TemporaryDirectory()))
        shaders = [dispatch(stack,compile_contact(os.environ.get('DXC','dxc'),p),65536)
                   for p in (args.before,Path('Content/Python/make_materials.py'))]
        records = csv.DictReader(stack.enter_context(args.poses.open()))
        out = csv.writer(stack.enter_context(args.output.open('w')),lineterminator='\n')
        out.writerow('speed side wet tick tris air tear depth_mm max_mm y_mm bead_mm pad_mm before_mm after_mm '
                     'wpo_mm old_flips new_flips added swing'.split())
        measure(args,records,out,folder,shaders)
    with args.output.open() as f:
        for r in csv.DictReader(f):
            if (not np.isfinite([float(x) for x in r.values()]).all() or
                    max(float(r[k]) for k in ('bead_mm','pad_mm'))>.001 or float(r['wpo_mm'])>120. or
                    abs(float(r['before_mm'])-float(r['after_mm']))>.001 or int(r['added']) or int(r['swing']) or
                    abs(float(r['depth_mm'])-float(r['max_mm']))>.2):
                raise ValueError(('arch check failed',r))


if __name__=='__main__':
    main()
