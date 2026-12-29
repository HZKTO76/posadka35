"""Replay the MT split at a banked landing where a 3-degree sweep misses folds.

From unreal/: python3 -B Tests/RimLip.py CUTS GUARD.csv MATERIAL_66aeff2.py OUT.csv
Both versions use the same C++ vertices, roll, load and axle scales. Only
the angle varies. The 401 angles per side are synthetic, not extra ticks.
"""
import argparse
from contextlib import ExitStack
import csv
import os
from pathlib import Path

import numpy as np

from LandingTrace import SOURCE, dims, load, read, shape
from SidewallRoll import spin
from TyreDispatch import compile_contact, dispatch
from TyreFootprint import normals


def lip(cuts, side):
    v,f = load(cuts,17,side)
    path = cuts/f"stock_niva_trail_tyre_{'r' if side>0 else 'l'}.p35"
    tags = np.frombuffer(path.read_bytes(),np.uint8,offset=24,count=len(v)*36)[35::36]
    # Cut::Strip marks the four exposed layers with alpha 251. Include
    # both lips, all depths and both diagonals as emitted by CordCut.
    strip = tags[f]==251
    selected = np.flatnonzero(strip.all(axis=1))
    if not len(selected) or np.any(strip.any(axis=1)!=strip.all(axis=1)):
        raise ValueError('missing or mixed MT strip faces')
    ids,remap = np.unique(f[selected],return_inverse=True)
    return v[ids],remap.reshape(-1,3),selected


def sweep(vertices,faces,indices,row,shaders):
    scale = dims(row)
    ref = normals(vertices[:,:3]*scale,faces)
    if np.any((ref*ref).sum(1)==0.):
        raise ValueError('degenerate unloaded strip')
    for step in range(-300,101):
        deg = step/50.
        pose = spin(row,np.deg2rad(deg))
        result = dict(side=int(row['side']),tick=int(row['tick']),spin_deg=deg,faces=len(faces))
        for name,shader in zip(('before','after'),shaders):
            xyz = shape(vertices,pose,shader)
            n = normals(xyz*scale,faces)
            area = np.linalg.norm(n,axis=1)*50.
            flipped = (ref*n).sum(1)<=0.
            if not np.isfinite(area).all() or area.min()<=0.:
                raise ValueError(('degenerate lip',name,result))
            result[name+'_turns'] = int(flipped.sum())
            result[name+'_first_face'] = int(indices[flipped][0]) if flipped.any() else -1
            result[name+'_min_mm2'] = area.min()
        yield result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('cuts','guard','before','out'):
        parser.add_argument(key,type=Path)
    args = parser.parse_args()
    frames = read(args.guard)
    groups = {side:lip(args.cuts,side) for side in (-1,1)}
    with ExitStack() as stack:
        capacity = max(len(v) for v,_,_ in groups.values())
        shaders = [dispatch(stack,compile_contact(os.getenv('DXC','dxc'),src),capacity)
                   for src in (args.before,SOURCE)]
        rows = [r for side,mesh in groups.items()
                for r in sweep(*mesh,frames[17,side,0,-.027,.031,43],shaders)]
    with args.out.open('w',newline='') as file:
        writer = csv.DictWriter(file,list(rows[0]),lineterminator='\n')
        writer.writeheader()
        writer.writerows(rows)
    for side in groups:
        part = [r for r in rows if r['side']==side]
        print(side,len(part),'angles',part[0]['faces'],'faces',
              'before',sum(r['before_turns'] for r in part),
              'after',sum(r['after_turns'] for r in part),
              'min mm2',min(r['after_min_mm2'] for r in part))
        if len(part)!=401 or any(r['after_turns'] for r in part):
            raise ValueError(('MT strip orientation',side))


if __name__=='__main__':
    main()
