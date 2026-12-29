"""Independent topology, coverage, profile and deck checks of C++ water-only exports.
python3 -B Tests/StreamFitCheck.py --end Saved/NorthEnd --out Saved/StreamFit
Source placements © OpenStreetMap contributors, ODbL 1.0. Distances in game metres.
"""
from collections import Counter
import json
import numpy as np
from scipy.spatial import cKDTree

from NorthPlants import DATA,check,write
from StationSash import read
from SpruceSoil import configure,files
from StreamCross import clip,cross,area
from StreamFit import contacts,load


def exported(folder,records):
    edges=Counter()
    rows=[]
    triangles=[]
    for name,(origin,_,_) in sorted(records.items()):
        (mi,vb,ib),=list(read(folder/(name+'.p35')))
        v=np.frombuffer(vb,'<f4').reshape(-1,9)[:,:8].astype(float)
        f=np.frombuffer(ib,'<u4').reshape(-1,3)
        check(mi==167 and np.isfinite(v).all() and (v[:,3:6]==[0.,0.,1.]).all() and
              (np.frombuffer(vb,'u1').reshape(-1,36)[:,32:]==[2,3,3,255]).all(),'material')
        check(f.max()<len(v) and len(np.unique(f))==len(v),'indices')
        v=v[:,[0,1,2,6,7]]
        v[:,:3]+=origin*100.
        for face in v[f]:
            for i in range(3):edges[tuple(face[i-1]),tuple(face[i])]+=1
        v[:,:3]*=.01
        t=v[f]
        triangles.append(t)
        xy=t[:,:,:2]
        length=np.linalg.norm(xy-np.roll(xy,1,axis=1),axis=2)
        twice=-cross(xy[:,1]-xy[:,0],xy[:,2]-xy[:,0])
        d=t[:,1:]-t[:,0:1]
        normals=np.cross(d[:,1,:3],d[:,0,:3])
        nz=normals[:,2]/np.linalg.norm(normals,axis=1)
        uv=-cross(d[:,0,3:],d[:,1,3:])
        rows.append([name,len(v),len(f),twice.sum()*.5,length.min()*1000.,
                     (twice/length.max(1)).min()*1000.,twice.min()*5.e5,nz.min(),uv.min()])
    write(folder.parent/'StreamTriangles.csv','tile vertices triangles area_m2 edge_min_mm altitude_min_mm face_min_mm2 normal_min_z uv_det_min',
          [[r[0],*r[1:3],*np.round(r[3:],10)] for r in rows])
    check(max(edges.values())==1,'duplicate oriented edge')
    b=[(a,c) for a,c in edges if (c,a) not in edges]
    link=dict(b)
    check(len(link)==len(b)==len(set(link.values())),'non-manifold boundary')
    k=b[0][0]
    for _ in range(len(b)):
        k=link.pop(k)
    check(not link and k==b[0][0],'extra boundary (hole or split seam)')
    t=np.concatenate(triangles)
    vmin=t[:,:,4].min()
    for a,c in b:
        check((a[3]==c[3] and abs(abs(a[3])-.8)<1.e-6) or (a[4]==c[4] and a[4] in [1.,vmin]),
              f'unexpected exterior edge {tuple(map(float,a))}, {tuple(map(float,c))}')
    q=np.array([r[1:] for r in rows])
    print('nodes / faces / area m²',q[:,:3].sum(0),'boundary',len(b))
    print('min edge mm / altitude mm / area mm² / normal.z / UV determinant',q[:,3:].min(0),flush=True)
    check((q[:,3:].min(0)>[1.,.90,3.,.75,0.]).all(),'thin or folded face')
    return t


def main():
    opt=configure()
    check(opt.end,'pass --end')
    scene=list(files(opt,json.loads((DATA/'runtime/world.json').read_bytes())))
    records,names,s,src=load(scene)
    q=exported(opt.out/'After',records)
    # All 376 * 3 station pins (axis, left and right), including tile boundaries.
    station=np.concatenate([src[::4,1],src[-1:,2]],axis=0)
    points=np.vstack([src[::4,0],station,src[2::4,1],src[-4,2],src[-1,1]])
    original=cKDTree(q[:,:,:2].reshape(-1,2)).query(points[:,:2])[0]
    print('station pins',len(points),'max XY error mm',original.max()*1000.)
    check(len(points)==1128 and original.max()<.000031,'station pin drift')
    v=-station[:,4].astype('f4').astype(float)
    check(np.all(np.diff(v)>0.) and abs(station[:,3]).max()==0.,'station axis')
    rows=[]
    lower=np.full(len(s),np.inf)
    upper=np.full(len(s),-np.inf)
    core=[]
    edge=[]
    visited=set()
    for i,tile,mi,face,p,z in contacts(scene,q):
        h=p[:,2]-z
        a=area(p[:,:2]-p[0,:2])
        wet=clip(p,h)
        above=area(wet[:,:2]-wet[0,:2]) if len(wet)>=3 else 0.
        rows.append((mi,i,a,above,h.min(),h.max()))
        if mi!=78:continue
        visited.add(i)
        # The entire outer boundary must terminate below ground.
        bank=(abs(p[:,3])>.7999999)|(p[:,4]>=1.-1.e-8)|(p[:,4]<=-v[-1]+1.e-8)
        if bank.any():edge.append(h[bank].max())
        # All non-crossing portions of the centreline must remain above ground.
        centre=(abs(p[:,3])<1.e-10)
        if centre.any():
            for step,height in zip(np.interp(-p[centre,4],v,s),h[centre]):
                core.append((step,height))
        if not len(wet):continue
        # Wet cross-section at the original station V, interpolated along
        # every clipped edge, includes the actual crossing with MI78.
        y=-wet[:,4]
        for k in range(v.searchsorted(y.min()),v.searchsorted(y.max(),side='right')):
            for j in range(len(y)):
                if y[j]==v[k]:u=wet[j,3]
                elif min(y[j-1],y[j])<v[k]<max(y[j-1],y[j]):
                    u=wet[j-1,3]+(wet[j,3]-wet[j-1,3])*(v[k]-y[j-1])/(y[j]-y[j-1])
                else:continue
                lower[k]=min(lower[k],u)
                upper[k]=max(upper[k],u)
    check(len(visited)==len(q),'uncovered triangle')
    width=np.maximum(0.,3.*(upper-lower))
    write(opt.out/'StreamWidth.csv','station s_m axis_x_m axis_y_m width_m',
          [[i,*np.round([s[i],*p[:2],width[i]],6)] for i,p in enumerate(station)])
    covers=np.loadtxt(opt.out/'StreamCovers.csv',skiprows=1,delimiter=',')
    def exposed(step):
        use=(step>.25)&(step<s[-1]-.25)
        for _,_,_,a,b,_ in covers:use&=(step<a-2.01)|(step>b+2.01)
        return use
    step,height=np.array(core).T
    h=height[exposed(step)]
    print('axis min / max mm',h.min()*1000.,h.max()*1000.,'edge max mm',max(edge)*1000.)
    print('exposed width m',np.quantile(width[exposed(s)],[0.,.5,1.]),'stations',exposed(s).sum())
    check(h.min()>.014 and max(edge)<-.007 and width[exposed(s)].min()>3.2,'unexpected shore/axis')
    r=np.array(rows)
    deck=[]
    for mi in (63,75,78):
        m=r[r[:,0]==mi]
        print('MI',mi,'area, above m²',m[:,2:4].sum(0),'height mm',m[:,4].min()*1000.,m[:,5].max()*1000.)
        if mi==78:
            total=sum(area(t[:,:2]-t[0,:2]) for t in q)
            check(m[:,5].max()<.017 and abs(total-m[:,2].sum())<.001,'film height or coverage')
        else:
            check(m[:,5].max()<-.12 and m[:,3].sum()==0.,'deck clearance')
    for mi,_,_,a,b,_ in covers:
        m=r[r[:,0]==mi]
        x=np.interp(-q[m[:,1].astype(int),:,4].mean(1),v,s)
        m=m[(x>=a-5.)&(x<=b+5.)]
        deck.append([int(mi),a,b,*m[:,2:4].sum(0),-m[:,5].max()])
    write(opt.out/'StreamDecks.csv','mi s0_m s1_m area_m2 above_m2 clearance_m',
          [[r[0],*np.round(r[1:],6)] for r in deck])


if __name__=='__main__':
    main()
