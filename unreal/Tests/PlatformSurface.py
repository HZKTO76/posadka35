"""Independent profile, attachment, topology and clearance checks on baked P35M.
From unreal/ after Tests/Platform.cpp and Tests/KharovskStation.cpp:
python3 -B Tests/PlatformSurface.py --before Saved/DoorKit/Combined/After --after Saved/Platform/After
© OpenStreetMap contributors, ODbL 1.0. Project geometry in metres, no field survey.
"""
import argparse
from collections import Counter
import csv
from pathlib import Path

import numpy as np

from CityLinks import interval
from KharovskScale import ROOT,calibration
import KharovskStation as station
from NorthPlants import check,parts,read,write
from StationRegression import classify,EPS

REFERENCE=ROOT/'Docs/Handoff/Kharovsk/Station/After'


def orient(t):
    return np.cross(t[:,2]-t[:,0],t[:,1]-t[:,0])


def save(out,name,fields,rows):
    write(out/(name+'.csv'),fields,([round(float(q),7) if isinstance(q,(float,np.floating)) else q
                                   for q in row] for row in rows))


def load(before,after):
    a,b=[list(read(folder/'city_39.p35')) for folder in [before,after]]
    check(len(a)==18 and len(b)==19 and [i for i,r in enumerate(a) if r!=b[i]]==[3,5], 'changed city sections')
    check((before/'detail_39.p35').read_bytes()==(after/'detail_39.p35').read_bytes(), 'station lights moved')
    def signatures(row):
        v=np.frombuffer(row[1],'V36')
        return Counter(tuple(v[i].tobytes() for i in f) for f in np.frombuffer(row[2],'<u4').reshape(-1,3))
    for k,n in [(3,200),(5,204)]:
        old,new=signatures(a[k]),signatures(b[k])
        check(a[k][0]==b[k][0] and not new-old and sum((old-new).values())==n, 'paint or original concrete')
    reg,_,_,_,_,city,world=calibration()
    east,south=reg.original(*station.camera(None))
    origin=np.array([south,-east,0])
    tile=world['tiles'][39]
    c=np.array(tile['center'])*.01
    u=np.diff(np.array(city['rail'][33:35])[:,::-1]*[1,-1],axis=0)[0]
    u/=np.linalg.norm(u)
    frame=np.array([[*u,0],[-u[1],u[0],0],[0,0,1]]).T
    def local(p):
        return (np.asarray(p)-origin)@frame
    def triangles(path):
        return [(mi,local(v+c)[f]) for mi,v,f in parts(path)]
    blocks=triangles(after/'city_39.p35')
    detail=triangles(after/'detail_39.p35')
    old=triangles(before/'city_39.p35')[5][1]
    deck=old[((old[:,:,:2]>[-81.121,3.278])&(old[:,:,:2]<[68.882,8.081])).all((1,2))&(orient(old)[:,2]>1.e-4)]
    check(len(deck)==100 and abs(orient(deck)[:,2].sum()*.5-720)<.001,'legacy deck')
    return b[-1],frame,deck,blocks,detail,tile,local


def topology(tri,with_rear):
    # Weld positions exactly. Verify opposite winding on every interior edge
    # and check that the sole boundary of the combined shell is below ground.
    p,j=np.unique(tri.reshape(-1,3),axis=0,return_inverse=True)
    j=j.reshape(-1,3)
    edges=np.c_[j.reshape(-1),np.roll(j,-1,axis=1).reshape(-1)]
    e,idx,count=np.unique(np.sort(edges,axis=1),axis=0,return_counts=True,return_inverse=True)
    bal=np.bincount(idx.ravel(),weights=(edges[:,0]>edges[:,1])*2-1)
    check(count.max()==2 and not bal[count==2].any() and len(p)-len(e)+len(j)==1, 'interior weld')
    rim=p[e[count==1]]
    check(len(rim)==(102 if with_rear else 104),'unexpected opening')
    print('With rear' if with_rear else 'Deck only',len(p),len(e),len(j),'paired',(count==2).sum())
    return rim


def shape(raw,frame,tri,retained,deck,out):
    _,v,f=raw
    a=np.frombuffer(v,'<f4').reshape(-1,9)[:,:8].astype(float)
    norm=a[:,3:6]@frame
    ix=np.frombuffer(f,'<u4').reshape(-1,3)
    check(len(np.unique(ix))==len(a) and np.isfinite(a).all(),'unused or invalid vertex')
    n=orient(tri)
    area=np.linalg.norm(n,axis=1)
    check(area.min()>6.e-5,'collapsed triangle')
    n/=area[:,None]
    angle=np.degrees(np.arccos(np.clip(np.sum(n[:,None]*norm[ix],axis=2),-1,1)))
    check(angle.max()<10 and np.max(abs(np.linalg.norm(norm,axis=1)-1))<1.e-5,'normal')
    uv=a[ix,6:]
    uvarea=np.linalg.det(uv[:,1:]-uv[:,:1])
    check(abs(uvarea).min()>1.e-7,'collapsed UV')
    topology(tri,False)
    rear=retained[(retained[:,:,1].min(1)>8.0793)&(retained[:,:,1].max(1)<8.0796)&
                  (retained[:,:,0].min(1)>-81.121)&(retained[:,:,0].max(1)<68.882)]
    check(len(rear)==100,'rear wall')
    rim=topology(np.concatenate((tri,rear)),True)
    ref=np.unique(deck.reshape(-1,3),axis=0)
    front=ref[ref[:,1]<4]
    check(len(front)==51,'expected 50 platform bays')
    z=lambda x:np.interp(x,front[:,0],front[:,2])
    print('bottom edges',len(rim),'max depth error m',np.max(abs(rim[:,:,2]-z(rim[:,:,0])+1.4)))
    check(np.max(abs(rim[:,:,2]-z(rim[:,:,0])+1.4))<.000005,'unexpected boundary depth')
    end=abs(n[:,0])>.999
    check(end.sum()==24 and (n[end,0]>0).sum()==12,'end closures')
    top=tri[(n[:,2]>.2)&~end]
    plan=orient(top)[:,2].sum()*.5
    check(abs(plan-719.996)<.001,'upper projection')
    p=np.unique(top.reshape(-1,3),axis=0)
    rows=[]
    for i,(s,t,h) in enumerate(front):
        q=p[abs(p[:,0]-s)<.0001]
        check(len(q)==7,'profile vertices')
        q=q[np.argsort(q[:,1])]
        joint=i not in (0,50)
        d=(q[:,1]-t)*1000
        drop=(h-q[:,2])*1000
        target=[6.5,10.1,19.5] if joint else [0,3.6,13]
        check(np.max(abs(d-[*target,1490,1500,1510,4800]))<.05,'lip or rear position')
        target=[18.5,9.1,5.5,2.5] if joint else [13,3.6,0,0]
        check(np.max(abs(drop-[*target,4.5,0,0]))<.001,'seam depth')
        rows.append([i,s,d[0],d[2],drop[0],drop[2],drop[3],drop[4],drop[-1]])
    save(out,'PlatformJoints','joint station_m lip_shift_mm flat_start_mm lip_drop_mm flat_drop_mm '
         'outer_joint_drop_mm groove_mm rear_drop_mm',rows)
    print('area m²',plan,'minimum mm²',area.min()*5.e5,'normal deviation deg',angle.max())
    return top


def crossings(a,b,self_test=False):
    lo,hi=b.min(1),b.max(1)
    ids=np.flatnonzero((lo<=a.max((0,1))+EPS).all(1)&(hi>=a.min((0,1))-EPS).all(1))
    if not len(ids):return np.empty((0,2),int),np.empty((0,2),int)
    lo,hi=lo[ids],hi[ids]
    batches=[]
    for start in range(0,len(a),128):
        t=a[start:start+128]
        ij=np.argwhere(((t.min(1)[:,None]<=hi+EPS)&(t.max(1)[:,None]>=lo-EPS)).all(2))
        ij[:,0]+=start
        ij[:,1]=ids[ij[:,1]]
        batches.append(ij)
    ij=np.vstack(batches)
    if self_test:ij=ij[ij[:,0]<ij[:,1]]
    if not len(ij):return ij,ij
    i,j=ij.T
    hit,cut,overlap=classify(a[i],b[j])
    check(not overlap.any(),'coincident faces')
    return ij[hit],ij[cut]


def contacts(tri,old,blocks,detail,out):
    rows=[]
    h,c=crossings(tri,tri,True)
    check(not len(c),'self intersection')
    rows.append(['self',18,blocks[-1][0],len(h),len(c)])
    for name,mesh in [('city',blocks[:-1]),('detail',detail)]:
        for j,(mi,other) in enumerate(mesh):
            h,c=crossings(tri,other)
            if not len(h):continue
            rows.append([name,j,mi,len(h),len(c)])
            if name=='detail' and j==3:
                oldhits,oldcuts=crossings(old,other)
                check(set(h[:,1])==set(oldhits[:,1]) and set(c[:,1])==set(oldcuts[:,1]),'changed pole set')
                rows.append(['old_top_detail',j,mi,len(oldhits),len(oldcuts)])
            elif name=='city' and j==5:
                check(not len(c),'rear cut')
            else:
                check(name=='city' and mi in (75,78),'unexpected deck contact')
    save(out,'PlatformContacts','mesh section mi touching_pairs penetrating_pairs',rows)
    print('Contact or cut pairs',rows)


def gauges(rails,top,out):
    raw=rails[(rails[:,:,0].min(1)<70)&(rails[:,:,0].max(1)>-82)].tolist()
    ref=np.loadtxt(REFERENCE/'Gauges.csv',delimiter=',',skiprows=1)
    profile=np.loadtxt(REFERENCE/'Station.csv',delimiter=',',skiprows=1)
    check(len(profile)==153 and len(ref)==765,'station references')
    verified=[]
    rows=[]
    surface=top.tolist()
    for r in profile:
        s=r[0]
        seg=list(station.profile(raw,s))
        for j,offset in enumerate((-4.68,.12,-11.28,-16.28,-21.28)):
            l=station.head(seg,offset)
            h=station.head(seg,offset+1.52)
            gauge=1000*(h[0]-l[1])
            axis=(sum(l[:2])+sum(h[:2]))/4
            verified.append((s,j,gauge,axis))
            if j!=1:continue
            edges=sorted(station.profile(surface,s))
            lip,z=edges[0][0]
            peak=max(v[1] for e in edges for v in e)
            gap=max(abs(b[0]-c[0]) for (_,b),(c,_) in zip(edges,edges[1:]))
            check(gap<.00005 and abs(peak-r[10])<.00001,'deck continuity')
            check(abs(lip-r[9])<.00005 and abs(peak-z-.013)<.00005,'upper bevel')
            rows.append([s,gauge,1000*(lip-h[1]),1000*(lip-axis),1000*(z-h[2]),
                         1000*(peak-h[2]),1000*gap])
    check(np.max(abs(np.array(verified)-ref))<.0001,'historic gauges')
    measured=np.asarray(rows)
    check(np.min(measured[:,2])>1569.9 and np.min(measured[:,3])>2399.9,'clearance to rail')
    check(np.max(abs(measured[:,4]-187.))<.11 and np.max(abs(measured[:,5]-200.))<.11,'height to rail')
    print('765 gauges',np.min(verified,axis=0)[2],np.max(verified,axis=0)[2])
    print('153 sections min/max',np.min(rows,axis=0),np.max(rows,axis=0))
    save(out,'PlatformRails','station_m gauge_mm head_to_lip_mm axis_to_lip_mm '
         'lip_above_head_mm crown_above_head_mm seam_error_mm',rows)


def layers(deck,top,blocks,out):
    rows=[]
    for mi,tri in blocks[:-1]:
        if mi not in (63,75,78):continue
        keep=(tri.min(1)[:,:2]<[68.882,8.081]).all(1)&(tri.max(1)[:,:2]>[-81.121,3.278]).all(1)
        for label,t in [('Before',deck),('After',top)]:
            plan,above,rise=station.overlap(t.tolist(),tri[keep].tolist())
            check(above<.0001 and rise<.0001,'buried platform')
            rows.append((label,mi,plan,above,rise))
    check(len(rows)==6,'soil, road and ballast')
    save(out,'PlatformLayers','state mi overlap_m2 above_m2 rise_m',rows)
    print('Layers',rows)


def pole_error(points,top):
    # Evaluate each bottom edge continuously between adjacent face crossings,
    # not just the corners. The edges may span two different grades.
    order=np.argsort(np.arctan2(*(points[:,:2]-points[:,:2].mean(0)).T[::-1]))
    p=points[order]
    mesh=top[(top[:,:,0].min(1)<p[:,0].max())&(top[:,:,0].max(1)>p[:,0].min())]
    errors=[]
    for a,b in zip(p,np.roll(p,-1,axis=0)):
        length=0.
        for tri in mesh:
            limits=interval(a,b,tri)
            if limits is not None:
                lo,hi,x,y=limits
                errors.extend([a[2]+(b[2]-a[2])*lo-x,a[2]+(b[2]-a[2])*hi-y])
                length+=hi-lo
        check(abs(length-1)<.001,'pole edge coverage')
    return min(errors)*1000,max(errors)*1000


def lamps(tile,folder,local,old,top,metal,out):
    positions=station.lighting(tile,folder,local,top.tolist())
    ref=np.loadtxt(REFERENCE/'StationLights.csv',delimiter=',',skiprows=1)
    check(np.max(abs(np.asarray(positions)-ref))<.00001, 'lamp positions')
    rows=[]
    for row in positions:
        j=row[0]
        pts=metal[748+j*12:760+j*12].reshape(-1,3)
        p=np.unique(pts[pts[:,2]<pts[:,2].min()+.02],axis=0)
        check(len(p)==6,'footing shape')
        before,after=pole_error(p,old),pole_error(p,top)
        check(np.max(abs(np.subtract(before,after)))<.0001 and max(map(abs,after))<.2,'footing changed')
        rows.append([*row,*before,*after])
    print('Corner max mm',max(r[5] for r in rows)*1000,'perimeter min/max mm',
          min(r[-2] for r in rows),max(r[-1] for r in rows))
    save(out,'PlatformLights','index x_cm y_cm world_z_cm shift_cm foot_vertex_error_m '
         'before_min_mm before_max_mm after_min_mm after_max_mm',rows)


def main(opt):
    out=opt.out
    out.mkdir(parents=True,exist_ok=True)
    raw,frame,old,blocks,detail,tile,local=load(opt.before,opt.after)
    tri=blocks[-1][1]
    top=shape(raw,frame,tri,blocks[5][1],old,out)
    contacts(tri,old,blocks,detail,out)
    gauges(blocks[11][1],top,out)
    layers(old,top,blocks,out)
    lamps(tile,opt.after,local,old,top,detail[3][1],out)


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--before',type=Path,default=Path('Saved/DoorKit/Combined/After'))
    cli.add_argument('--after',type=Path,default=Path('Saved/Platform/After'))
    cli.add_argument('--out',type=Path,default=Path('Saved/Platform/Surface'))
    main(cli.parse_args())
