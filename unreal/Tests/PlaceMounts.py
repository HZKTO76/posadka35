"""Ground and backing surfaces at all eleven game signs, from unreduced P35M.
Run from unreal as python3 -B Tests/PlaceMounts.py --out ... [--sever ...].
OpenStreetMap contributors, ODbL 1.0. No claims about surveyed sign locations.
"""
import argparse
import csv
import json
from pathlib import Path
import numpy as np
from scipy.spatial import cKDTree
from KharovskPlaces import SIGNS
from NorthPlants import DATA,check,parts,write
from StreamPlants import Surface


def read_sign(path,material,center):
    _,v,f=next(r for r in parts(path) if r[0]==material)
    p=v[np.unique(f)] + center
    check(len(p)==4 and len(f)==2, ('sign shape',material))
    a,b,c=v[f[0]]
    normal=np.cross(c-a,b-a)
    normal/=np.linalg.norm(normal)
    x=np.cross(normal,[0,0,1])
    check(abs(normal[2])<.001, ('sign not vertical',material))
    return p.mean(0), x, normal, np.ptp(p@x),np.ptp(p[:,2])


def hit(eye,delta,triangles):
    # First intersection on a finite ray. Ignore either incident endpoint.
    tri,mi=triangles
    a,b,c=tri.transpose(1,0,2)
    u,v=b-a,c-a
    d=eye-a
    h,t=np.cross(delta,v),np.cross(d,u)
    def dot(p,q):
        return np.sum(p*q,axis=1)
    det=dot(h,u)
    det=np.where(abs(det)>1.e-10,det,np.nan)
    s,w,r=dot(d,h)/det,dot(t,delta)/det,dot(v,t)/det
    valid=(s>=-1.e-7)&(w>=-1.e-7)&(s+w<=1.+1.e-7)&(r>.00001)&(r<.99999)
    if not valid.any():return 0,np.inf
    k=np.argmin(np.where(valid,r,np.inf))
    return int(mi[k]),float(r[k]*np.linalg.norm(delta))


def crossing(pos,x,n,width,height,t):
    # Triangle crosses the interior of the finite sign, not just its infinite plane.
    # Tolerance 0.1 mm protects common perimeter edges from float rounding.
    z=np.array([0.,0.,1.])
    p=(t-pos)@np.stack([x,n,z],axis=1)
    a,b=p.min(1),p.max(1)
    use=(a[:,1]<-.0001)&(b[:,1]>.0001)
    use&=(a[:,0]<width*.5)&(b[:,0]>-width*.5)&(a[:,2]<height*.5)&(b[:,2]>-height*.5)
    intervals=[]
    for tri in p[use]:
        points=[]
        for u,v in zip(tri,tri[[1,2,0]]):
            if u[1]==0.:points.append(u[[0,2]])
            if u[1]*v[1]<0.:points.append((u+(v-u)*(-u[1]/(v[1]-u[1])))[[0,2]])
        if len(points)!=2:continue
        start,end=points
        delta=end-start
        lo,hi=0.,1.
        for i,h in enumerate([width*.5-.0001,height*.5-.0001]):
            if abs(delta[i])<1.e-10:
                if abs(start[i])>h:hi=-1.
            else:
                lower,upper=sorted(((-h-start[i])/delta[i],(h-start[i])/delta[i]))
                lo=max(lo,lower)
                hi=min(hi,upper)
        if hi>lo:intervals.extend((start+lo*delta,start+hi*delta))
    if intervals:
        q=np.asarray(intervals)
        return np.round(np.r_[q.min(0),q.max(0)],5)


def probe(opt):
    world=json.loads((DATA/'runtime/world.json').read_bytes())
    tiles=world['tiles']
    mats=json.loads((DATA/'materials.json').read_bytes())
    folders={18:opt.train,39:opt.station,14:opt.sever}
    def file(tile,k):
        name=tiles[tile][k]+'.p35'
        override=folders.get(tile)
        if override and (override/name).is_file():return override/name
        return DATA/'meshes'/name
    def center(tile):
        return np.asarray(tiles[tile]['center'])*.01
    def read(mi):
        tile=SIGNS[mi][0]
        if mi==144 and opt.mir:return read_sign(opt.mir,mi,center(tile))
        return read_sign(file(tile,'deco'),mi,center(tile))
    poses={mi:read(mi) for mi in SIGNS}
    tree=cKDTree([s[0][:2] for s in poses.values()])
    blocks=[]
    for j,t in enumerate(tiles):
        offset=center(j)
        if tree.query(offset[:2],p=np.inf)[0]>370:continue
        for k in ('mesh','deco'):
            if not t[k]:continue
            for mi,v,f in parts(file(j,k)):
                tri=v[f]+offset
                lo=tri.min(1)
                hi=tri.max(1)
                if mats[mi]['type']=='Glass' or mi in SIGNS:continue
                blocks.append((mi,t[k],tri,lo,hi))
    rows=[];cuts=[]
    for mi,(pos,x,n,width,height) in poses.items():
        tri=[];labels=[];soil=[];owners=[]
        for m,key,t,lo,hi in blocks:
            inside=((lo[:,:2]<pos[:2]+12.)&(hi[:,:2]>pos[:2]-12.)).all(1)
            if not inside.any():continue
            overlap=crossing(pos,x,n,width,height,t[inside])
            if overlap is not None:cuts.append((mi,key,m,*overlap))
            if m==78:
                soil.append(t[inside])
                owners.append(key)
            if m!=78:
                tri.append(t[inside])
                labels.append(np.full(inside.sum(),m))
        obstacles=np.concatenate(tri),np.concatenate(labels)
        ground=Surface(np.concatenate(soil))
        base=pos[2]-height*.5
        sample=pos[None,:2]+np.linspace(-.5,.5,401)[:,None]*width*x[:2]
        z=ground.height(sample)
        check(np.isfinite(z).all(),('ground not present',mi))
        obstruction=np.clip((z-base)/height,0.,1.)
        hidden=100.*(.5*(obstruction[0]+obstruction[-1])+obstruction[1:-1].sum())/(len(z)-1)
        contacts=[hit(pos+u*x*width+w*np.array([0.,0.,height]),-3.*n,obstacles)
                  for u in np.linspace(-.47,.47,9) for w in (-.45,0.,.45)]
        gaps=[r for m,r in contacts if m]
        row=(mi,SIGNS[mi][2],*np.round(pos,5),round(float(width),4),round(float(height),4),
             round(float(base-z.max()),5),round(float(base-z.min()),5),round(float(hidden),3),
             len(gaps),round(1000*min(gaps),2) if gaps else '',round(1000*max(gaps),2) if gaps else '',
             ' '.join(map(str,sorted({m for m,r in contacts if m}))),' '.join(owners))
        print(*row)
        rows.append(row)
    check(len(rows)==11,'sign count')
    opt.out.mkdir(exist_ok=True,parents=True)
    write(opt.out/'Crossings.csv','sign mesh MI min_u min_v max_u max_v',cuts)
    write(opt.out/'Signs.csv','MI label x_m y_m center_z_m width_m height_m edge_min_m edge_max_m buried_percent backed_of_27 min_gap_mm max_gap_mm backing_MI ground_candidates',rows)


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--out',type=Path,required=True)
    p.add_argument('--sever',type=Path)
    p.add_argument('--train',type=Path,default=Path('Saved/CabFinal/Mechanism'))
    p.add_argument('--station',type=Path,default=Path('Saved/DoorKit/Combined/After'))
    p.add_argument('--mir',type=Path,help='single MI144 section from Mir.cpp')
    probe(p.parse_args())
