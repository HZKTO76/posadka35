"""Из unreal/ после NorthEnd и Kubena — python3 -B Tests/StreamCross.py --end Saved/NorthEnd --out Saved/StreamCross
Ручей, игровая высота MI78 и фактические перекрытия MI63/75. Метры UE.
© участники OpenStreetMap, ODbL 1.0. Водопропускные сооружения не предполагаются.
"""
import json
import numpy as np
from scipy.spatial import cKDTree

from NorthPlants import DATA,check,parts,write
from RootWater import configure,files,geometry167,segments,support


def cross(a,b):
    return a[...,0]*b[...,1]-a[...,1]*b[...,0]


def axis_cross(axis,path):
    a,b=axis[:-1,:2],path[:-1]
    da,db=np.diff(axis[:,:2],axis=0),np.diff(path,axis=0)
    det=cross(da[:,None],db)
    det=np.where(abs(det)>1.e-9,det,np.nan)
    t=cross(b-a[:,None],db)/det
    u=cross(b-a[:,None],da[:,None])/det
    i,j=np.where((t>=0.)&(t<1.)&(u>=0.)&(u<1.))
    return [(int(k),axis[k]+(axis[k+1]-axis[k])*s) for k,s in zip(i,t[i,j])]


def clip(q,h):
    inside=h>=0.
    if inside.all():return q
    if not inside.any():return q[:0]
    p=[]
    for j in range(len(q)):
        if inside[j]!=inside[j-1]:
            p.append(q[j-1]+(q[j]-q[j-1])*(h[j-1]/(h[j-1]-h[j])))
        if inside[j]:p.append(q[j])
    return np.asarray(p)


def area(q):
    return .5*abs(cross(q,np.roll(q,-1,axis=0)).sum())


def overlap(q,g):
    n=np.cross(g[1]-g[0],g[2]-g[0])
    if abs(n[2])<1.e-12:return None
    for i in range(3):
        q=clip(q,cross(g[i]-g[i-1],q-g[i-1])*np.sign(n[2]))
        if len(q)<3:return None
    a=area(q)
    if a<1.e-7:return None
    h=(q-g[0])@n/n[2]
    return a,area(clip(q,h)),h.min(),h.max()


def main():
    opt=configure()
    check(opt.end,'pass --end')
    opt.out.mkdir(exist_ok=True,parents=True)
    w=json.loads((DATA/'runtime/world.json').read_bytes())
    city=json.loads((DATA/'osm.json').read_bytes())
    scene=list(files(opt,w))
    water,r,_,_=geometry167(scene)
    a,b=r[:,0,1],r[:,1,1]
    _,idx=cKDTree(a).query(b)
    order=[cKDTree(b).query(a)[0].argmax()]
    for _ in range(len(r)-1):order.append(idx[order[-1]])
    r=r[order]
    check(len(set(order))==375 and abs(r[:-1,1]-r[1:,0]).max()<1.e-6,'stream seam')
    p=np.concatenate([r[:,0],r[-1:,1]])
    axis=p[:,1]
    s=np.r_[0.,np.linalg.norm(np.diff(axis[:,:2],axis=0),axis=1).cumsum()]
    # Station edges and span midpoints. Contact against actual gameplay MI78.
    depth,_=support(scene,np.vstack((p,r.mean(1))))
    end,mid=-depth[:len(p)],-depth[len(p):]
    print('vertex offset',end.min(),end.max(),'max error',abs(end-.55).max())
    check(abs(end-.55).max()<.0001,'offset exported incorrectly')
    print('midpoint offset',mid.min(),np.median(mid),mid.max())
    print('reversed vertical spans',int((np.diff(axis[:,2])<0.).sum()),'of',len(r))
    write(opt.out/'StreamSections.csv','station s_m x y z dz_left dz_axis dz_right mid_left mid_axis mid_right',
          [[i,*np.round([s[i],*q,*end[i]],5),*(np.round(mid[i],5) if i<len(r) else ['']*3)] for i,q in enumerate(axis)])
    roads=[('road',i,city['E'][i][4],np.array(path)*.01) for i,path in enumerate(w['roads'])]
    roads+=[('lane',i,row[0],np.array(row[3])[:,::-1]*[1.,-1.]) for i,row in enumerate(city['L'])]
    roads+=[('rail',0,'rail',np.array(city['rail'])[:,::-1]*[1.,-1.])]
    hits=[]
    for kind,j,name,path in roads:
        for k,q in axis_cross(axis,path):
            hits.append([kind,j,name,k,*np.round(q,4)])
    write(opt.out/'StreamAxes.csv','kind i name span x y z',hits)
    print('axis crossings',len(hits))
    # Use the original individual triangles, including four faces per stream span.
    # Reject any material reorder or change of diagonal in the restored export.
    surf=r.reshape(-1,6,3)[:,[[0,1,3],[1,4,3],[1,2,4],[2,5,4]]].reshape(-1,3,3)
    ref=np.concatenate([t for fname,(t,o) in water.items() if fname!='detail_73']).reshape(-1,4,3,3)
    check(np.allclose(ref[order].reshape(-1,3,3),surf,atol=1.e-8,rtol=0.),'faces')
    a,b=surf[:,:,:2].min(1),surf[:,:,:2].max(1)
    grid=cKDTree((a+b)*.5)
    rows=[]
    for j,key,path,o in scene:
        if key!='mesh':continue
        for mi,v,f in parts(path):
            if mi not in (63,75,78):continue
            g=v[f]+o
            lo,hi=g[:,:,:2].min(1),g[:,:,:2].max(1)
            near=grid.query_ball_point((lo+hi)*.5,.5*((hi-lo).max(1)+(b-a).max()),p=np.inf)
            for face,n in enumerate(near):
                if not n:continue
                n=np.asarray(n)
                valid=((lo[face]<=b[n])&(hi[face]>=a[n])).all(1)
                for i in n[valid]:
                    info=overlap(surf[i],g[face])
                    if info:
                        rows.append([j,mi,face,i//4,i,*info])
    q=np.array(rows)
    for mi in [63,75,78]:
        m=q[q[:,1]==mi]
        if len(m):
            print('MI',mi,len(m),'pairs / spans',len(set(m[:,3])),'area / above m²',m[:,5:7].sum(0),'dz',m[:,7].min(),m[:,8].max())
    ground=q[q[:,1]==78]
    check(set(ground[:,4])==set(range(len(surf))) and ground[:,7].min()>0.,'review submerged faces')
    write(opt.out/'StreamRoads.csv','tile mi road_face span water_face area_m2 water_above_m2 min_dz_m max_dz_m',
          [[*a[:5],*np.round(a[5:],6)] for a in rows if a[1]!=78])
    stats=[]
    for i in range(len(r)):
        m=q[q[:,3]==i]
        t=m[m[:,1]==78]
        b=m[m[:,1]!=78]
        stats.append([i,*np.round([t[:,7].min(),t[:,8].max(),*b[:,5:7].sum(0)],5)])
    write(opt.out/'StreamGaps.csv','span ground_min ground_max road_m2 water_above_road_m2',stats)


if __name__=='__main__':
    main()
