"""Sample the same HLSL and arch impact with two CordCut executables.
See Docs/Handoff/ReliefCut.md. Requires the environment of ArchSurface.py.
"""
import argparse
from contextlib import ExitStack
import csv
import os
from pathlib import Path
from tempfile import TemporaryDirectory

import numpy as np
from ArchSurface import length, normals, read_tyre
from ReliefSeam import bevels
from TyreDispatch import compile_contact, dispatch


def capture(args):
    with args.poses.open() as stream:
        rows = [dict((k,float(v)) for k,v in r.items()) for r in csv.DictReader(stream)]
    if len(rows)!=1440:
        raise ValueError('Expected ArchContact at 120 Hz')
    args.out.mkdir(exist_ok=True,parents=True)
    with ExitStack() as stack:
        folder = Path(stack.enter_context(TemporaryDirectory()))
        shader = dispatch(stack,compile_contact(os.environ.get('DXC','dxc'),
                          Path('Content/Python/make_materials.py')),65536)
        for speed,wet,tick in [(19.4,0,12),(19.4,0,25),(19.4,0,60),(25.,1,22)]:
            row, = [r for r in rows if (r['speed'],r['side'],r['wet'],r['tick'])==(speed,1,wet,tick)]
            up = np.array([row[k] for k in ('nx','ny','nz')])
            scale = np.array([1.,row['width'],1.])
            cpd = [row['drop'],row['tear'],row['phase'],1.,row['flange'],0.,0.,0.,*([0.]*12),
                   *(up*scale),row['height'],row['weight'],0.,1.,row['rebound'],0.,0.,
                   row['arch_x'],row['arch_z']]
            side = np.array([up[2],0.,-up[0]])
            side /= np.linalg.norm(side)
            basis = np.column_stack((side,np.cross(up,side),up))
            for state,cutter in [('before',args.before),('after',args.after)]:
                args.cutter = cutter
                v,faces,tags,_ = read_tyre(args,row,folder)
                points = shader(v,cpd,up)*scale
                n0 = normals(v[:,:3]*scale,faces)
                n1 = normals(points,faces)
                cos = (n0*n1).sum(1)/np.maximum(1.e-18,length(n0)*length(n1))
                bad = (cos<0.) & (length(n0)>1.e-6)
                rings, _, _ = bevels(v,faces,tags,1)
                if (bad & ~rings).any():
                    raise ValueError('unexpected turn outside the rings')
                if int(bad.sum()) != int(state=='before'):
                    raise ValueError(('unexpected turns',tick,state,bad.sum()))
                world = points@basis+[0.,0.,row['height']]
                if state=='before':
                    target = world[faces[bad]].mean(axis=(0,1))
                np.savez(args.out/f'{tick}-{state}.npz',points=world,faces=faces,tags=tags,target=target,
                         cosine=cos,rings=rings,turn=bad,cpd=cpd,speed=speed,wet=wet)
                print(tick,state,len(faces),bad.sum(),cos[length(n0)>1.e-6].min(),
                      50.*length(n1)[bad].max(initial=0.))


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    for arg in ('poses','flex','before','after','out'):
        parser.add_argument(arg,type=Path)
    capture(parser.parse_args())
