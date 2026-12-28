"""Spin the fully torn Samara tread through a synthetic 3% incline.
Run from unreal/ after BankCapture, with the same inputs as LandingBoundary.
Weights and depths are test parameters. These are not successive Step frames.
The two end cases require a byte-identical free and fully seated tread.
"""
import argparse
from contextlib import ExitStack
import csv
import os
from pathlib import Path
import sys
import numpy as np

from LandingTrace import read, load, dims, shape, normals
from TyreDispatch import dispatch, compile_contact

# CPD24, depth of the support envelope in cm, phases in one revolution.
CASES = ((0.,-1.,72), (.002,-.60,72), (.025,-.54,180), (.125,-.30,360),
         (.2375,-.03,180), (.975,.1,180), (.975,.3,180), (.975,.4,72))


def calculate(cuts, rows, side, shaders, output):
    source,indices = load(cuts,3,side)
    # Keep adjacent faces so the guard also sees edges crossing the mask.
    tread = (np.hypot(source[:,0],source[:,2])>27.5)&(np.abs(source[:,1])<7.25)
    ids,index = np.unique(indices[tread[indices].any(1)],return_inverse=True)
    faces = index.reshape(-1,3)
    vertices = source[ids]
    if len(faces)!=11520:
        raise ValueError(('review tread profile',len(faces)))
    row = rows[3,side,0.,.03,-.02,28]
    scale = dims(row)
    valid = np.linalg.norm(normals(vertices[:,:3],faces),axis=1)>1.e-6
    ref = normals(vertices[:,:3]*scale,faces)
    for weight,depth,steps in CASES:
        turns = np.zeros(2,int)
        low = np.full(2,np.inf)
        added = largest = shift = 0
        for step in range(steps):
            angle = 2.*np.pi*step/steps
            up = np.array([np.sin(angle),.012,np.cos(angle)])
            up /= np.linalg.norm(up)
            axis = up+.03*np.array([up[2],0.,-up[0]])
            n = axis/np.linalg.norm(axis)*scale
            h = (28.48-row['drop'])*np.hypot(n[0],n[2])+10.23*abs(n[1])-depth
            frame = {**row,'c20':n[0],'c21':n[1],'c22':n[2],'c23':h,'weight':weight,
                     'ux':up[0],'uy':up[1],'uz':up[2]}
            pair = [shape(vertices,frame,shader) for shader in shaders]
            if not np.array_equal(pair[0][~tread[ids]],pair[1][~tread[ids]]):
                raise ValueError('shift outside the tread')
            changed = []
            for k,q in enumerate(pair):
                area = normals(q*scale,faces)
                mask = valid&((area*ref).sum(1)<0.)
                changed.append(mask)
                turns[k] += int(mask.sum())
                low[k] = min(low[k],10.*(q@n+h).min())
                if k==1:
                    largest = max(largest,50.*np.linalg.norm(area[mask],axis=1).max(initial=0.))
            added += int((changed[1]&~changed[0]).sum())
            shift = max(shift,10.*np.linalg.norm((pair[1]-pair[0])*scale,axis=1).max())
        values = [side,steps,len(faces),weight,depth*10.,*turns,added,shift,largest,*low]
        output.writerow(values)
        active = weight>0. and depth<.4
        if (not np.isfinite(values).all() or shift>.07 or added or low[1]<low[0]-.001 or
                (active and (turns[1] or not turns[0] or shift==0.)) or (not active and shift)):
            raise ValueError(('tread regression',values))


if __name__=='__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('cuts','guard','before'):
        cli.add_argument(key,type=Path)
    cli.add_argument('--after',type=Path,default=Path('Content/Python/make_materials.py'))
    cli.add_argument('--dxc',default=os.environ.get('DXC','dxc'))
    args = cli.parse_args()
    writer = csv.writer(sys.stdout,lineterminator='\n')
    writer.writerow('side phases face_count weight depth_mm base_turns candidate_turns new_turns '
                    'max_change_mm max_area_mm2 low_before low_after'.split())
    poses = read(args.guard)
    with ExitStack() as stack:
        runs = [dispatch(stack,compile_contact(args.dxc,src),32768) for src in (args.before,args.after)]
        for direction in (-1,1):
            calculate(args.cuts,poses,direction,runs,writer)
