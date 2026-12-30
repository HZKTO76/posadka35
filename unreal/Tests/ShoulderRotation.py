"""Turn a dented R13 (default) or MT (--mt) through 360 degrees at the wet Step 205 pose.

Feed DentOnset.py output on stdin. Keep the cut and dents in wheel space.
Rotate the plane and vertical together without changing the suspension.
These rotations are synthetic, not additional steps of the driving model.
"""
from contextlib import ExitStack
import argparse
import csv
from itertools import product
import os
from pathlib import Path
import sys

import numpy as np

from LandingTrace import SOURCE, load
from RuptureContact import contact
from TyreDispatch import compile_contact, dispatch
from TyreFootprint import normals


def sweep(cuts, row, shader):
    side,camber = int(row['side']),int(row['camber'])
    car = int(row['id'])
    v,f = load(cuts,car,side)
    up,scale,_,cpd = contact(row,car,side)
    ref = normals(v[:,:3]*scale,f)
    for deg in range(0,360,3):
        a = np.deg2rad(deg)
        c,s = np.cos(a),np.sin(a)
        axis = up.copy()
        axis[0],axis[2] = c*up[0]-s*up[2],s*up[0]+c*up[2]
        plane = axis*scale
        cpd[20:23] = plane
        xyz = shader(v,cpd,axis)
        bad = np.flatnonzero((ref*normals(xyz*scale,f)).sum(1)<=0.)
        low = (xyz@plane+row['height']).min()*10.
        yield (car,side,1,camber,205,deg,len(bad),low,int(bad[0]) if len(bad) else -1)
        if len(bad) or not np.isfinite(xyz).all() or not -4.71<=low<=0.:
            raise ValueError(('wheel rotation',car,side,camber,deg,bad,low))


def main(cuts,car):
    writer = csv.writer(sys.stdout,lineterminator='\n')
    writer.writerow('id side wet camber tick degrees turns lowest_mm face'.split())
    expected = set(product((-1,1),(0,10,20)))
    with ExitStack() as stack:
        shader = dispatch(stack,compile_contact(os.getenv('DXC','dxc'),SOURCE),65536)
        for raw in csv.DictReader(sys.stdin):
            if (raw['id'],raw['wet'],raw['hit'],raw['tick'])!=(str(car),'1','24','205'):
                continue
            row = {k:float(v) for k,v in raw.items()}
            expected.remove((row['side'],row['camber']))
            if row['rise_mm']!=80. or row['tear']!=1. or row['cut']!=0.:
                raise ValueError('wrong wheel trace')
            writer.writerows(sweep(cuts,row,shader))
    if expected:
        raise ValueError(('missing wheel trace',expected))


if __name__=='__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('cuts',type=Path)
    parser.add_argument('--mt',action='store_true')
    args = parser.parse_args()
    main(args.cuts,17 if args.mt else 3)
