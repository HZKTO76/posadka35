"""Replay both wheel sides through the high camber transition outside UE.

Read DentOnset.py on stdin and use the exact Step poses for the two views.
The intermediate axle inclinations are synthetic. Keep the spin, cut and
rim damage of the steep endpoint and interpolate tilt and height only.
"""
import argparse
from contextlib import ExitStack
import csv
from itertools import product
import os
from pathlib import Path
import sys

import numpy as np

from LandingTrace import SOURCE,load,read,shape
from SplitFootprint import cases
from RuptureContact import contact
from ShoulderCompare import road_space
from TyreDispatch import compile_contact,dispatch
from TyreFootprint import normals


# The two peak poses from RimShoulder/R13.csv and MT.csv, at camber=20.
VIEWS = {3:(1,26),17:(0,25)}


def series():
    rows = {}
    keys = set()
    for car,side in product(VIEWS,(-1,1)):
        keys.add((car,side,*VIEWS[car]))
        keys.update((car,side,wet,tick) for wet,tick in ((0,25),(1,205)))
    for text in csv.DictReader(sys.stdin):
        key = tuple(int(text[name]) for name in ('id','side','wet','tick','camber'))
        if text['hit']!='24' or key[:-1] not in keys or key[-1] not in (10,20):
            continue
        row = {name:float(v) for name,v in text.items()}
        if row['rise_mm']!=80. or row['tear']!=1. or row['cut']!=0. or key in rows:
            raise ValueError(('invalid impact',key))
        rows[key] = row
    if len(rows)!=2*len(keys):
        raise ValueError('incomplete camber trace')
    return rows


def radial_clearance(points, edges, flange):
    # Endpoints on a triangle crossing the inner rim plane. Also check
    # the perpendicular foot if it falls between the two endpoints.
    a,b,fraction = edges
    line = (points[a]+fraction*(points[b]-points[a]))[:,[0,2]].reshape(-1,2,2)
    start = line[:,0]
    span = line[:,1]-start
    t = -np.sum(start*span,axis=1)/np.maximum(1.e-20,np.sum(span*span,axis=1))
    radius = np.linalg.norm(start+np.clip(t,0.,1.)[:,None]*span,axis=1)
    return radius-flange


def inner_plane(points,faces,side):
    # PosadkaTyreSeat::Edges for Pressed and Niva. Axial position is
    # invariant under compression, but depends on the earlier seat pass.
    y = points[:,1]*side
    inner = y[faces]<-7.68
    i,j = np.nonzero(inner!=np.roll(inner,-1,axis=1))
    a,b = faces[i,j],faces[i,(j+1)%3]
    return a,b,((-7.68-y[a])/(y[b]-y[a]))[:,None]


def replay(mesh,shaders,rows,key,folder):
    car,side,wet,tick = key
    lo,hi = (rows[(*key,c)] for c in (10,20))
    v,f,used,radius = mesh
    up,scale,plane,cpd = contact(hi,car,side)
    axis = up[[0,2]]/np.linalg.norm(up[[0,2]])
    ref = normals(v[:,:3]*scale,f)
    bead = radius<=hi['flange']+.30
    if not bead.any():
        raise ValueError('missing bead')
    for index in range(41):
        alpha = index/40.
        if index==40:
            vertical,normal,height = up,plane,hi['height']
        else:
            y = (1.-alpha)*lo['axis']+alpha*hi['axis']
            x,z = axis*np.sqrt(1.-y*y)
            vertical = np.array([x,y,z])
            normal = vertical*scale
            height = (1.-alpha)*lo['height']+alpha*hi['height']
        cpd[20:24] = [*normal,height]
        a,b = [shader(v,cpd,vertical) for shader in shaders]
        if not np.array_equal(a[:,1],b[:,1]) or not np.array_equal(a[bead],b[bead]):
            raise ValueError(('shifted bead or axial position',key,index))
        if not np.isfinite([a,b]).all() or ((normals(b*scale,f)*ref).sum(1)<=0.).any():
            raise ValueError(('invalid surface',key,index))
        old,new = [10.*(p@normal+height) for p in (a,b)]
        low = old[used].min(),new[used].min()
        shift = 10.*np.linalg.norm((b-a)*scale,axis=1)
        if ((new-old).min()<-.001 or low[1]>=0. or shift.max()>.991 or
            shift[old>=0.].max()>.001 or shift[normal[1]*a[:,1]>=0.].max()>.001):
            raise ValueError(('lost or excess contact',key,index,low,shift.max()))
        edges = inner_plane(a,f,side)
        gap,after = [10.*scale[0]*radial_clearance(p,edges,hi['flange']) for p in (a,b)]
        moving = (gap-after)>.001
        margin = after[moving].min() if moving.any() else None
        if margin is not None and margin<0.:
            raise ValueError(('metal crossing at inner edge',key,index,margin))
        if index==40:
            if low[1]-low[0]<.5:
                raise ValueError(('insufficient relief',key,low))
            if side==1 and (wet,tick)==VIEWS[car]:
                row = dict(hi,nx=normal[0],ny=normal[1],nz=normal[2])
                for name,p,z in zip(('before','after'),(a,b),low):
                    np.savez(folder/f'{car}-{name}.npz',xyz=road_space(p,row),faces=f,low=z,tick=tick)
        yield [*key,index,vertical[1],height,*low,shift.max(),margin]


def unchanged(guard,shaders,car,side,v):
    # The old landing study is below the camber threshold. Check every
    # vertex, including the secondary spin and compression sweep.
    count = 0
    for kind,angle,row in cases(guard,car,side,56):
        a,b = [shape(v,row,s) for s in shaders]
        if not np.array_equal(a,b):
            raise ValueError(('landing changed',car,side,kind,angle,row['tick']))
        count += 1
    if count!=408:
        raise ValueError(('incomplete landing',car,side,count))
    print(car,side,count,'identical landing poses')


def main():
    cli = argparse.ArgumentParser()
    for arg in ('cuts','before','out'):
        cli.add_argument(arg,type=Path)
    cli.add_argument('--guard',type=Path,help='also verify low camber poses from check_trail_wall.sh')
    args = cli.parse_args()
    guard = read(args.guard) if args.guard else None
    args.out.mkdir(exist_ok=True,parents=True)
    rows = series()
    with ExitStack() as stack:
        shaders = [dispatch(stack,compile_contact(os.getenv('DXC','dxc'),src),65536)
                   for src in (args.before,SOURCE)]
        fp = stack.enter_context((args.out/'Bank.csv').open('w',newline=''))
        writer = csv.writer(fp,lineterminator='\n')
        writer.writerow('id side wet tick index axis height_cm before_mm after_mm motion_mm inner_clearance_mm'.split())
        for car,side in product(VIEWS,(-1,1)):
            v,f = load(args.cuts,car,side)
            if guard is not None:
                unchanged(guard,shaders,car,side,v)
            mesh = v,f,np.unique(f),np.hypot(v[:,0],v[:,2])
            for key in sorted({k[:4] for k in rows if k[:2]==(car,side)}):
                writer.writerows(replay(mesh,shaders,rows,key,args.out))


if __name__=='__main__':
    main()
