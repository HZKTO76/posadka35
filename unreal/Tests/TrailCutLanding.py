"""Replay the two MT shoulders on landing. Requires BankCapture's rebound column."""
import argparse
import csv
import os
from contextlib import ExitStack
from pathlib import Path

import numpy as np

from LandingTrace import SOURCE, dims, load, plane, read, shape
from TornContact import tread_mask
from TyreDispatch import shoulder_pair
from TyreFootprint import normals


def run(cuts, frames, shaders, side):
    vertices, faces = load(cuts,17,side)
    lug = tread_mask(vertices,faces,np.arange(len(vertices)))
    protected = lug | (side*vertices[:,1] <= 7.)
    for key,r in frames.items():
        if key[:2] != (17,side):
            continue
        if 'rebound' not in r:
            raise ValueError('use a current BankCapture trace including rebound')
        scale = dims(r)
        a,b = [shape(vertices,r,shader) for shader in shaders]
        ref = normals(vertices[:,:3]*scale,faces)
        now = normals(b*scale,faces)
        low = [10.*((q@plane(r)).min()+r['height']) for q in (a,b)]
        motion = 10.*np.linalg.norm((b-a)*scale,axis=1)
        state = 'loaded' if r['support']>=0. else 'touchdown' if r['weight'] else 'clear'
        turns = ((now*ref).sum(1)<0.).sum()
        if (turns or not np.linalg.norm(now,axis=1).min()>0. or
                motion[protected].any() or motion.max()>.08 or
                (not r['weight'] and motion.any()) or not -.001<=low[1]-low[0]<=.02):
            raise ValueError(('landing regression',key,turns,low,motion.max()))
        yield (*key[1:],state,*low,motion.max(),turns)


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    for k in ('cuts','guard','before','out'):
        cli.add_argument(k,type=Path)
    args = cli.parse_args()
    frames = read(args.guard)
    with ExitStack() as stack, args.out.open('w',newline='') as fp:
        # Isolate shoulder travel with the same normalized basis on both materials.
        shaders = shoulder_pair(stack,os.environ.get('DXC','dxc'),args.before,SOURCE)
        writer = csv.writer(fp,lineterminator='\n')
        writer.writerow('side wet grade cross tick state old_mm new_mm motion_mm turns'.split())
        for side in (-1,1):
            rows = list(run(args.cuts,frames,shaders,side))
            if len(rows)!=336:
                raise ValueError('missing MT landing poses')
            writer.writerows(rows)


if __name__=='__main__':
    main()
