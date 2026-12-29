"""Compare two versions of TYRE_CONTACT on the Niva MT driven by DentOnset.py.

Supply both P35M tyres from CordCut --heel at 0 radians and full opening.
Replay every frame with identical topology, road plane and rim damage.
"""
import argparse
from contextlib import ExitStack
import csv
import os
from pathlib import Path
import sys

import numpy as np

from RuptureContact import SOURCE, contact
from LandingTrace import load
from TornContact import tread_mask
from TyreDispatch import shoulder_pair
from TyreFootprint import normals


def trace(stream):
    outputs = {}
    for raw in csv.DictReader(stream):
        if raw['id'] != '17' or raw['hit'] != '24':
            continue
        r = {k:float(x) for k,x in raw.items()}
        key = tuple(int(r[k]) for k in ('side','wet','camber','tick'))
        if key in outputs or r['rise_mm'] != 80. or r['tear'] != 1. or r['cut'] != 0.:
            raise ValueError(('unexpected Niva input',key))
        outputs[key] = r
    return outputs


def run(args, side, poses, shaders, writer):
    v, f = load(args.cut, 17, side)
    print('side',side,'vertices',len(v),'triangles',len(f),flush=True)
    # Separate lugs are protected, as are the inner wall and tread.
    lug = tread_mask(v,f,np.arange(len(v)))
    protected = lug | (side*v[:,1] <= 7.)
    # The test kernel consumes xyz and U. Reuse identical inputs at seams
    # and expand back to the original P35M before measuring every triangle.
    _, first, index = np.unique(v[:,[0,1,2,6]],axis=0,return_index=True,return_inverse=True)
    index = index.reshape(-1)
    vertices = v[first]
    ref = None
    for wet in (0,1):
        for camber in (0,10,20):
            count = np.zeros(2, dtype=int)
            minimum = np.full(2,np.inf)
            delta = motion = 0.
            for tick in range(1,265):
                key = side,wet,camber,tick
                r = poses.pop(key)
                up, scale, plane, cpd = contact(r,17,side)
                if ref is None:
                    factors = scale
                    ref = normals(v[:,:3]*scale,f)
                if not np.array_equal(scale,factors):
                    raise ValueError('inconsistent scale')
                pair = [shader(vertices,cpd,up)[index] for shader in shaders]
                low = [10.*(q@plane+r['height']).min() for q in pair]
                delta = max(delta,abs(low[0]-low[1]))
                diff = (pair[1]-pair[0])*scale
                motion = max(motion,10.*np.linalg.norm(diff,axis=1).max())
                # Up to 0.06 mm in section space, scaled by 11/9 on MT.
                # The outer shoulder can lift. It must not sink further.
                if np.any(diff[protected]) or motion>.08 or low[1]<low[0]-.001 or delta>.02:
                    raise ValueError(('unexpected motion',key,motion,delta))
                for i,q in enumerate(pair):
                    xyz = q*scale
                    n = normals(xyz,f)
                    area = 50.*np.linalg.norm(n,axis=1)
                    bad = np.flatnonzero((ref*n).sum(1)<0.)
                    minimum[i] = min(minimum[i],area.min())
                    count[i] += len(bad)
                    if i and (bad.size or not area.min()>0.):
                        raise ValueError(('MT edge regression',key,bad,area.min()))
                    if len(bad):
                        print('turn',key,i,bad,area[bad],flush=True)
                    if key == (-1,0,20,160):
                        # A common crop and coordinate frame in mm on the left shoulder.
                        centre = np.array([21.195,-10.208,-1.304])*scale
                        local = (xyz-centre)*10.
                        if i==0:
                            near = (np.linalg.norm(local,axis=1)<2.)[f].any(1)
                            used, mapped = np.unique(f[near],return_inverse=True)
                        np.savez_compressed(args.out/('after.npz' if i else 'before.npz'),
                                            xyz=local[used],faces=mapped.reshape(-1,3),ref=ref[near],
                                            turned=np.isin(np.flatnonzero(near),bad))
            writer.writerow([side,wet,camber,264,*count,*minimum,delta,motion])
            print('series',side,wet,camber,*count,delta,motion,flush=True)


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    for name in ('cut','before','out'):
        cli.add_argument(name,type=Path)
    args = cli.parse_args()
    args.out.mkdir(exist_ok=True,parents=True)
    poses = trace(sys.stdin)
    with ExitStack() as stack, (args.out/'Roll.csv').open('w',newline='') as fp:
        # Isolate shoulder travel with the same normalized basis on both materials.
        shaders = shoulder_pair(stack,os.environ.get('DXC','dxc'),args.before,SOURCE)
        writer = csv.writer(fp,lineterminator='\n')
        writer.writerow('side wet camber poses turns_old turns_new min_old_mm2 min_new_mm2 max_height_change_mm max_motion_mm'.split())
        for side in (-1,1):
            run(args,side,poses,shaders,writer)
        if poses:
            raise ValueError('unexpected Niva series')


if __name__=='__main__':
    main()
