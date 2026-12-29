"""Street-level inspection positions. Cross-check Blender/UE shots against the world origin in cm.
Run after Tests/KharovskPlaces.py, with measured P35M tile pairs and the Kubena test executable.
OpenStreetMap contributors, ODbL 1.0. These probes do not simulate traffic or renderer culling.
"""
import argparse
import csv
import json
from pathlib import Path
import sys
import numpy as np
from scipy.spatial import cKDTree

from KharovskPlaces import SIGNS
from KubenaMap import roads
from NorthPlants import DATA,check,parts,write
from SpruceSoil import configure,files
from StreamPlants import Surface


def between(origin,goal,triangles):
    # Intersect a finite segment (not an infinite ray) with opaque city triangles.
    # Exclude coincident geometry up to 2 cm from either end.
    mid=(origin+goal)*.5
    vec=goal-origin
    half=np.abs(vec)*.5
    lo,hi,tri,mi=triangles
    ids=np.flatnonzero(((lo<=mid+half)&(hi>=mid-half)).all(1))
    if not len(ids):return ''
    a,b,c=tri[ids].transpose(1,0,2)
    u,v=b-a,c-a
    d=origin-a
    h=np.cross(vec,v)
    t=np.cross(d,u)
    dot=lambda p,q:np.sum(p*q,axis=1)
    det=dot(h,u)
    det=np.where(abs(det)>1.e-10,det,np.nan)
    s,w,r=dot(d,h)/det,dot(t,vec)/det,dot(v,t)/det
    limit=.02/np.linalg.norm(vec)
    valid=(s>=0)&(w>=0)&(s+w<=1.)&(r>limit)&(r<1.-limit)
    if not valid.any():return ''
    k=ids[np.argmin(np.where(valid,r,np.inf))]
    return int(mi[k])


def collect(out,world,scene,exe,sever):
    with (out/'Places.csv').open(encoding='utf8') as f:
        places=list(csv.DictReader(f))
    centres=np.array([(float(r['x_south_m']),float(r['y_west_m'])) for r in places])
    targets=cKDTree(centres)
    check(len(places)==44 and np.isfinite(centres).all(),'review register')
    q,ids,names,_=roads(exe,world,json.loads((DATA/'osm.json').read_bytes()))
    signs={}
    asphalt=[]
    solids=[]
    labels=[]
    mats=json.loads((DATA/'materials.json').read_bytes())
    for tile,key,path,offset in scene:
        if targets.query(offset[:2],p=np.inf)[0]>370:continue
        if key=='deco' and tile not in {s[0] for s in SIGNS.values()}:continue
        if tile==14 and key=='deco' and sever:path=sever/path.name
        for mi,v,f in parts(path):
            if key=='deco':
                if mi in SIGNS:
                    points=v[np.unique(f)]+offset
                    a,b,c=v[f[0]]
                    n=np.cross(c-a,b-a)
                    check(len(points)==4 and np.linalg.norm(n)>0,'sign dimensions')
                    signs[mi]=points.mean(0),n/np.linalg.norm(n)
                continue
            tri=v[f]+offset
            if mi==63:asphalt.append(tri)
            if mats[mi]['type']=='Glass':continue
            solids.append(tri)
            labels.append(np.full(len(tri),mi))
    check(signs.keys()==SIGNS.keys(),'missing signs')
    pavement=Surface(np.concatenate(asphalt))
    tri=np.concatenate(solids)
    centre=(tri.min(1)+tri.max(1))*.5
    radius=np.abs(tri-centre[:,None,:]).max(axis=(1,2))
    tree=cKDTree(centre[:,:2])
    material=np.concatenate(labels)
    candidates=np.flatnonzero(targets.query(q)[0]<210.)
    z=np.full(len(q),-np.inf)
    for chunk in np.array_split(candidates,80):
        if len(chunk):z[chunk]=pavement.height(q[chunk])
    rows=[]
    for p,place in zip(centres,places):
        # Aim at a sign if one exists. Other points are planimetric probes only.
        sign=int(place['sign'].split('MI')[-1]) if place['sign'] else 0
        goal,normal=signs.get(sign,(None,None))
        point=goal[:2] if sign else p
        if sign:check(np.linalg.norm(point-[float(place[k]) for k in ('sign_x_m','sign_y_m')])<.01,'sign mismatch')
        dist=np.linalg.norm(q-point,axis=1)
        nearby=np.flatnonzero(np.isfinite(z)&(dist>=12.)&(dist<=125.))
        check(len(nearby)>0,('no road',place['label']))
        if sign:
            subset=np.asarray(tree.query_ball_point(point,126.+radius.max(),p=np.inf))
            keep=subset[np.max(abs(centre[subset,:2]-point),axis=1)<126.+radius[subset]]
            t=tri[keep]
            obstacles=t.min(1),t.max(1),t,material[keep]
        # Two stations at least 18 m apart. Prefer a clear front view of real
        # signage, then an oblique angle, and record failure if the sign is hidden.
        chosen=[]
        for view in range(2):
            allow=nearby
            if chosen:
                allow=allow[np.linalg.norm(q[allow]-q[chosen[0]],axis=1)>=18.]
            check(len(allow)>0,('no second station',place['label']))
            score=dist[allow].copy()
            if sign:
                delta=q[allow]-point
                score+=45.*(1.-(delta@normal[:2])/dist[allow])
            else:
                if chosen:
                    score+=18.*(1.+((q[allow]-point)@(q[chosen[0]]-point))/dist[allow]/dist[chosen[0]])
            first=None
            for k in allow[np.lexsort((allow,score))]:
                eye=np.r_[q[k],z[k]+1.45]
                forward,block,cosine='','',''
                if sign:
                    cosine=float((eye-goal)@normal/np.linalg.norm(eye-goal))
                    forward=int(cosine>.15)
                    block=between(eye,goal,obstacles)
                record=k,eye,forward,block,cosine
                if first is None:first=record
                if not sign or (forward and block==''):break
            else:record=first
            k,eye,forward,block,cosine=record
            chosen.append(k)
            d=point-q[k]
            yaw=np.degrees(np.arctan2(d[1],d[0]))
            pitch=0. if not sign else np.degrees(np.arctan2(goal[2]-eye[2],dist[k]))
            rows.append([place['id'],place['label'],'AB'[view],ids[k],names[ids[k]],*np.round(eye*100.,2),
                         round(yaw,3),round(pitch,3),round(dist[k],3),sign or '',forward,block,
                         round(cosine,4) if sign else ''])
    write(out/'Approaches.csv','id label view road name X_cm Y_cm Z_cm yaw_deg pitch_deg range_m sign_MI front blocker_MI facing',rows)
    check(len(rows)==88 and len({r[0] for r in rows if r[11]})==11,'inspection set')
    print('road stations',len(rows),'roads',len({r[3] for r in rows}),
          'clear front sign probes',sum(r[12]==1 and r[13]=='' for r in rows),'of 22')
    for r in rows:
        if r[11] and (not r[12] or r[13]!=''):print('review',r)


if __name__=='__main__':
    cli=argparse.ArgumentParser(add_help=False)
    cli.add_argument('exe',type=Path)
    cli.add_argument('--sever',type=Path,help='directory with the updated detail_14.p35')
    local,sys.argv[1:]=cli.parse_known_args()
    exe=local.exe
    opt=configure()
    world=json.loads((DATA/'runtime/world.json').read_bytes())
    collect(opt.out,world,files(opt,world),exe,local.sever)
