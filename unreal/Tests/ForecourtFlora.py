"""Live vegetation near the road entrance to Kharovskaya. No UE runtime required.
From unreal/ run python3 -B Tests/ForecourtFlora.py
© OpenStreetMap contributors, ODbL 1.0. All dimensions in metres unless marked.
"""
import argparse
import csv
from functools import lru_cache
import json
import os
from pathlib import Path
import subprocess
import tempfile
import xml.etree.ElementTree as ET

import numpy as np

from NorthPlants import DATA,check,parts,write
from SouthFlora import positions
from KharovskStation import area,clip,cross
from KharovskScale import OSM,calibration
from PitchSurvey import signed
from SpruceCollar import ray,contacts,mix
from StationRegression import classify,EPS
from StreamPlants import Surface
from TreeRoofs import matrix

LO=np.array([363.,360.])
HI=np.array([458.,408.])


def save(opt,name,fields,rows):
    write(opt.out/(name+'.csv'),fields,([round(float(x),7) if isinstance(x,(float,np.floating)) else x
                                        for x in row] for row in rows))


def current_lawn(opt):
    # A 40 x 39 m grid covers the complete region with 30 m culling for
    # stones, 55 m for low tufts and 100 m for tall meadow vegetation.
    with tempfile.TemporaryDirectory(dir=opt.out) as tmp:
        exe=Path(tmp)/'Flora'
        output=Path(tmp)/'Live.json'
        subprocess.run([os.getenv('CXX','g++'),'-std=c++20','-O2','Tests/Flora.cpp','-o',exe],check=True)
        cameras=[str(a) for x in (370,410,450) for y in (359,398) for a in (x,y)]
        subprocess.run([exe,DATA/'runtime/flora.bin','--json',*cameras,output],check=True)
        p=np.array(json.loads(output.read_bytes()))
    return p[((p[:,:2]>=LO)&(p[:,:2]<=HI)).all(1)]


def scene(opt,world):
    shift=np.array(world['tiles'][39]['center'])*.01
    layers={}
    def put(key,t):
        layers.setdefault(key,[]).append(t)
    for name in ('city','detail'):
        for idx,(mi,v,f) in enumerate(parts(opt.station/(name+'_39.p35'))):
            tri=v[f]+shift
            if name=='city':
                if mi==78:put('soil',tri)
                if mi==63:put('asphalt',tri)
                if idx==5:
                    check(mi==70,'entry section')
                    check(len(tri) in (1244,1580),'review city approach range')
                    put('stair',tri[832:898])
                    if len(tri)==1580:put('stair',tri[1244:])
                    put('side_landing',tri[898:908])
                if mi in (64,66,68,79,84,85,86):put('station',tri)
            else:
                lo,hi=tri[:,:,:2].min(1),tri[:,:,:2].max(1)
                if mi in (66,70,71,76,79,85,170):
                    shelter=((lo>=[442.,396.])&(hi<=[447.4,400.15])).all(1)
                    if mi==70:
                        check(shelter.sum()==30 and shelter[:30].all(),'shelter slab')
                        put('shelter_floor',tri[:10])
                        shelter[:10]=False
                    if shelter.any():put('shelter',tri[shelter])
                    outside=(~shelter)&(lo[:,0]>365.)&(hi[:,0]<439.)&(hi[:,1]>360.)&(lo[:,1]<377.)
                    if outside.any():put('station',tri[outside])
                if mi in (169,170):
                    check(len(tri)==2,'sign layout')
                    put('sign'+str(mi),tri)
    return {key:np.vstack(group) for key,group in layers.items()}


def local(opt,world):
    rows,xyz=positions(world,opt)
    for r,p in zip(rows,xyz):
        if np.any((p[:2]<LO-10.)|(p[:2]>HI+10.)):continue
        tile,name,idx=r[:3]
        conifer=8<=int(name[7:])<=10
        for level in (('Near','Mid','Far') if conifer else ('Near',)):
            folder=opt.near.parent/level if conifer else DATA/'meshes'
            for mi,v,f in parts(folder/(name+'.p35')):
                t=v[f]@matrix(r)+p
                if np.any((t[:,:,:2].max((0,1))<LO)|(t[:,:,:2].min((0,1))>HI)):continue
                yield (tile,name,idx,level,mi),p,t


@lru_cache(None)
def tuft(name):
    (mi,v,f),=parts(DATA/'meshes'/(name+'.p35'))
    return mi,v[f]


def lawn(world,records):
    for idx,(x,y,z,yaw,width,height,kind) in enumerate(records):
        c,s=np.cos(yaw),np.sin(yaw)
        rot=np.array([[width*c,width*s,0.],[-width*s,width*c,0.],[0.,0.,height]])
        name=world['meadow'][int(kind)]
        mi,g=tuft(name)
        p=np.array([x,y,z])
        yield ('P35F',name,idx,'live',mi),p,g@rot+p


def box(t):
    return t,t.min(1),t.max(1)


def overlaps(t,other):
    q,lo,hi=other
    take=np.flatnonzero(((t.min((0,1))<=hi+EPS)&(t.max((0,1))>=lo-EPS)).all(1))
    if not len(take):return 0
    # Chunk large groups of needles against architectural detail.
    count=0
    for a in range(0,len(t),128):
        g=t[a:a+128]
        i,j=np.where(((g.min(1)[:,None]<=hi[take]+EPS)&(g.max(1)[:,None]>=lo[take]-EPS)).all(2))
        if not len(i):continue
        hit,_,_=classify(g[i],q[take[j]])
        count+=int(hit.sum())
    return count


def overhang(t,other):
    # Keep vegetation cards that cover the pavement in XY even if an entire
    # card floats above it. Test the clipped polygon, not the root alone.
    q,lo,hi=other
    low,high=t[:,:,:2].min(1),t[:,:,:2].max(1)
    select=np.flatnonzero(((low.min(0)<=hi[:,:2])&(high.max(0)>=lo[:,:2])).all(1))
    if not len(select):return 0,0.,0.
    i,j=np.where(((low[:,None]<=hi[select,:2])&(high[:,None]>=lo[select,:2])).all(2))
    matches=set()
    top=0.
    bottom=np.inf
    for a,b in zip(i,select[j]):
        poly=list(t[a])
        face=q[b]
        normal=np.cross(face[1]-face[0],face[2]-face[0])
        if abs(normal[2])<1.e-9:continue
        sign=np.sign(normal[2])
        for x,y in zip(face,np.roll(face,-1,axis=0)):
            poly=clip(poly,lambda p:sign*cross(x,y,p))
            if not poly:break
        if not poly or area(poly)<1.e-12:continue
        dz=((np.array(poly)-face[0])@normal)/normal[2]
        if dz.max()>EPS:
            matches.add(int(a))
            top=max(top,dz.max())
            bottom=min(bottom,dz.min())
    return len(matches),bottom,top


def stone(opt,layers,plants):
    floor=layers['shelter_floor']
    ground=Surface(layers['soil'])
    records=[]
    for ident,p,t in plants:
        if ident[1]!='tuft_5':continue
        i,j,a,b=contacts(t,floor)
        if not len(i):continue
        point=mix(t[i],a)
        depth=point[:,2]-ground.height(point[:,:2])
        for k in range(0,len(i),2):
            records.append([ident[2],*p,i[k],j[k],*point[k],*point[k+1],depth[k]*1000,depth[k+1]*1000,
                            (floor[8:,:,2].min()-t[:,:,2].max())*1000])
    save(opt,'ForecourtStone','index x_m y_m z_m stone_face slab_face x0_m y0_m z0_m x1_m y1_m z1_m '
         'height0_mm height1_mm below_slab_top_mm',records)
    print('stone pairs',len(records),'max above soil mm',max((max(r[-3:-1]) for r in records),default=0.))
    return records


def leaves(opt,layers,plants):
    from FenceShrub import support_hull
    from NorthCanopy import static_pairs
    from NorthPlants import read
    # Check the two broadleaf crowns above the shelter. Count complete
    # cards first, then test only the alpha-support hulls of risky cards.
    result=[]
    for ident,p,t in plants:
        if ident[4]!=57 or ident[1] not in ('nature_5','nature_6'):continue
        name=ident[1]
        _,buf,faces=list(read(DATA/'meshes'/(name+'.p35')))[1]
        indices=np.frombuffer(faces,'<u4').reshape(-1,3)
        uv=np.frombuffer(buf,'<f4').reshape(-1,9)[:,6:8].astype(float)[indices]
        roof=layers['shelter']
        count=static_pairs(t,roof,.07)
        if not count:continue
        for i,face in enumerate(t):
            if not static_pairs(face[None],roof,.07):continue
            points=support_hull(tuple(uv[i].ravel()))
            check(points is not None,'empty alpha hull')
            points=points@face
            fan=np.stack((points[:-2],points[1:-1],np.repeat(points[-1][None],len(points)-2,axis=0)),axis=1)
            hit=static_pairs(fan,roof,.07)
            affected=[j for j,b in enumerate(roof) if static_pairs(face[None],b[None],.07)]
            for j in affected:
                result.append([name,ident[2],i,face[:,2].min(),roof[j,:,2].max(),
                               (face[:,2].min()-roof[j,:,2].max())*1000,hit])
    save(opt,'ForecourtLeaves','name index leaf_face leaf_min_m other_max_m vertical_mm alpha_risks',result)
    check(len(result)==1 and result[0][:3]==['nature_5',5,53] and result[0][-1]==0,
          'review birch canopy near the roof')


def registration(opt,plants,layers):
    reg,coords,*_=calibration()
    def xy(n):
        east,south=reg.original(*coords[n])
        return np.array([south,-east])
    root=ET.parse(OSM).getroot()
    ids=[int(n.get('ref')) for n in root.find("./way[@id='1358356188']").findall('nd')]
    check(len(ids)==5 and ids[0]==ids[-1],'parking polygon')
    poly=np.array([xy(n) for n in ids[:-1]])
    check(((poly>LO)&(poly<HI)).all(),'survey extent')
    dist=signed(np.array([p[:2] for _,p,_ in plants]),poly)
    paving=Surface(layers['asphalt'])
    rows=[]
    for i in np.flatnonzero(dist<0):
        ident,p,t=plants[i]
        covered=int(np.isfinite(paving.height(p[None,:2])[0]))
        rows.append([ident[1],ident[2],*p,-dist[i],t[:,:,2].max(),covered])
    save(opt,'ForecourtParking','name index x_m y_m z_m inside_m top_m asphalt_center',rows)
    check(len(rows)==10 and sum(r[0]=='tuft_5' for r in rows)==1 and
          not any(r[-1] for r in rows),'parking edge changed')
    return xy(12571217805),xy(12571217804)


def views(opt,layers,points):
    with (opt.places/'Places.csv').open(encoding='utf8') as f:
        stop=next(r for r in csv.DictReader(f) if r['id']=='4')
    check(stop['source']=='n12571217804','stop registration')
    point=np.array([float(stop[k]) for k in ('x_south_m','y_west_m')])
    stop_position,registered=points
    check(np.linalg.norm(registered-point)<.00001,'point registration')
    with (opt.places/'Approaches.csv').open(encoding='utf8') as f:
        camera={r['view']:np.array([float(r[s+'_cm']) for s in 'XYZ'])*.01
                for r in csv.DictReader(f) if r['id']=='4'}
    stairs=layers['stair'][58:60].mean((0,1))[:2]
    # Road-facing painted sign, not the separate sign facing the tracks.
    sign=layers['sign169']
    shelter=layers['shelter_floor']
    edge=shelter[:2].mean((0,1))[:2]
    center=shelter[8:].mean((0,1))[:2]
    away=(edge-center)/np.linalg.norm(edge-center)
    paths={'A_marker':(camera['A'][:2],point),'B_marker':(camera['B'][:2],point),
           'marker_stair':(point,stairs),'stop_marker':(stop_position,point),'shelter_exit':(edge,edge+away*4.)}
    eyes={**camera,'marker':np.r_[point,Surface(layers['asphalt']).height(point[None])[0]+1.6]}
    eyes['stop']=np.r_[stop_position,Surface(layers['asphalt']).height(stop_position[None])[0]+1.6]
    targets={}
    for key,tri in [('station',sign),('shelter',layers['sign170'])]:
        u=np.linspace(.05,.95,9)
        v=np.linspace(.1,.9,5)
        a,b,c=tri[0]
        targets[key]=np.array([a+t*(c-a)+s*(b-a) for t in u for s in v])
    return paths,eyes,targets


def paths_and_rays(opt,layers,plants):
    paths,eyes,targets=views(opt,layers,registration(opt,plants,layers))
    soil=Surface(layers['soil'])
    asphalt=Surface(layers['asphalt'])
    shoulder=Surface(layers['shelter_floor'])
    rows=[]
    for key,(start,end) in paths.items():
        d=end-start
        length=np.linalg.norm(d)
        u=d/length
        local=np.stack((u,[-u[1],u[0]]),axis=1)
        s=np.linspace(0.,length,int(np.ceil(length/.05))+1)
        points=start+np.c_[s,np.zeros_like(s)]@local.T
        z=asphalt.height(points)
        turf=soil.height(points)
        flat=np.maximum.reduce([z,turf,shoulder.height(points)])
        check(np.isfinite(flat).all(),'missing ground along approach')
        count=[]
        for group in ('live','Near','Mid','Far'):
            n=0
            possible=0
            for ident,p,tri in plants:
                if ident[3]!=group:continue
                if np.any((tri[:,:,:2].max((0,1))<np.minimum(start,end)-1.)|
                          (tri[:,:,:2].min((0,1))>np.maximum(start,end)+1.)):continue
                xy=(tri[:,:,:2]-start)@local
                a,b=xy.min(1),xy.max(1)
                use=((a<=[length,.9])&(b>=[0.,-.9])).all(1)
                if not use.any():continue
                n+=1
                # Conservative upper bound, inclusive of material cutouts.
                possible+=int((tri[use,:,2].max(1)>flat.min()+.01).any() and
                              (tri[use,:,2].min(1)<flat.max()+2.1).any())
            count.append((n,possible))
        rows.append([key,*start,*end,length,len(s),np.isfinite(z).sum(),flat.min(),flat.max(),
                     *[x[1] for x in count]])
    save(opt,'ForecourtPaths','probe x0_m y0_m x1_m y1_m length_m samples asphalt_samples min_z_m max_z_m '
         'grass_candidates near_candidates mid_candidates far_candidates',rows)
    check(all(not any(r[-4:]) for r in rows),'review approach obstruction')
    check(all(r[6]==r[7] for r in rows[:4]),'asphalt coverage changed')
    rays=[]
    for label,eye in eyes.items():
        for name,points in targets.items():
            hits=np.zeros(len(points),bool)
            blockers=set()
            low=np.minimum(eye,points.min(0))
            high=np.maximum(eye,points.max(0))
            for ident,p,tri in plants:
                if ident[3] not in ('live','Near'):continue
                box=((tri.max(1)>=low)&(tri.min(1)<=high)).all(1)
                if not box.any():continue
                t,_=ray(eye,points[:,None]-eye,tri[box])
                blocked=((t>0.)&(t<1.)).any(1)
                if blocked.any():blockers.add(ident[1]+'/'+str(ident[2]))
                hits|=blocked
            rays.append([label,name,*eye,*points.mean(0),len(points),hits.sum(),','.join(sorted(blockers))])
    save(opt,'ForecourtRays','eye sign x_m y_m z_m target_x_m target_y_m target_z_m samples masked_possible names',rays)
    check(len(rays)==8 and all(r[-3]==45 and not r[-2] for r in rays),'review sign obstruction')
    print('5 path probes, 360 sign rays clear of plant geometry')


def main(opt):
    opt.out.mkdir(exist_ok=True,parents=True)
    world=json.loads((DATA/'runtime/world.json').read_bytes())
    layers=scene(opt,world)
    print({key:len(v) for key,v in layers.items()})
    records=current_lawn(opt)
    plants=list(local(opt,world))+list(lawn(world,records))
    beds={key:box(v) for key,v in layers.items() if not key.startswith('sign') and key!='soil'}
    target=('asphalt','stair','side_landing','station','shelter_floor','shelter')
    ground=Surface(layers['soil'])
    surfaces={k:Surface(layers[k]) for k in target}
    roots=np.array([p for _,p,_ in plants])
    turf=ground.height(roots[:,:2])
    levels={k:surface.height(roots[:,:2]) for k,surface in surfaces.items()}
    rows=[]
    edges=[]
    for i,(ident,p,tri) in enumerate(plants):
        for category in ('asphalt','stair','side_landing','shelter_floor'):
            count,low,gap=overhang(tri,beds[category])
            if count:
                edges.append([*ident,*p,category,count,low,gap])
        contacts=[overlaps(tri,beds[key]) for key in target]
        covers=[k for k in target if np.isfinite(levels[k][i])]
        rows.append([*ident,*p,len(tri),turf[i],tri[:,:,2].max(),','.join(covers),*contacts])
    cols='owner name index lod mi x_m y_m z_m faces ground_m top_m center_over '+' '.join(target)
    save(opt,'ForecourtPlants',cols,rows)
    save(opt,'ForecourtEdges','owner name index lod mi x_m y_m z_m surface overhanging_faces low_m high_m',edges)
    print('projected overhangs',len(edges))
    contacts=stone(opt,layers,plants)
    leaves(opt,layers,plants)
    print('grass',len(records),'sites',len(set(tuple(r[:3]) for r in rows if r[0]!='P35F')))
    check(len(rows)==len(records)+11,'review local population')
    check(len(edges)==2 and all(r[-4]=='shelter_floor' for r in edges),'review canopy overhang')
    problem=[r for r in rows if sum(r[-6:]) or r[-7]]
    check(len(problem)==1 and problem[0][1]=='tuft_5' and problem[0][-6:]==[0,0,0,0,11,0]
          and len(contacts)==11,'review stone contacts')
    paths_and_rays(opt,layers,plants)


if __name__=='__main__':
    ap=argparse.ArgumentParser()
    for key,path in [('out','Saved/ForecourtFlora'),('station','Saved/Platform/Truss/After'),
                     ('places','Docs/Handoff/Kharovsk/Places'),('sites','Saved/BankVerify/Sites.csv'),
                     ('near','Saved/SpruceCollar/Final/Near')]:
        ap.add_argument('--'+key,type=Path,default=Path(path))
    main(ap.parse_args())
