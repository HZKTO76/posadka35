"""Geometry of P35M tyres under a CPU copy of TYRE_CONTACT, independent of UE.
Run Tests/TyreSurface.py with the stock and refined export directories from TyreFlex.
"""
import struct
import sys
from math import pi
from pathlib import Path

from scipy.spatial import cKDTree
import numpy as np


def smooth(a,b,v):
    t=np.clip((v-a)/(b-a),0.,1.)
    return t*t*(3.-2.*t)


def dot(a,b):
    return a[...,0]*b[0]+a[...,1]*b[1]


def offset(points,drop,amount,angle,side,flange,down=(0.,-1.),stamped=True):
    points=np.asarray(points,dtype=np.float64)
    down=np.asarray(down,dtype=float)
    down/=max(.001,np.hypot(*down))
    p=points[:,[0,2]]
    y=points[:,1]
    bottom=dot(p,down)
    floor=28.48-drop
    push=np.maximum(0.,bottom-floor)
    wall=smooth(floor-3.5,floor+1.1,bottom)
    bulge=np.sign(y)*min(1.28,.31*drop)*wall*smooth(4.,8.6,abs(y))
    seat=np.stack([-down[0]*push,bulge,-down[1]*push],axis=1) if drop>0 else np.zeros_like(points)
    if amount<=0 or flange<1.:return seat
    face=np.sign(side)
    axis=np.array([np.cos(angle),np.sin(angle)])
    tangent=np.array([-axis[1],axis[0]])
    rad=np.hypot(p[:,0],p[:,1])
    use=(face*y>5.)&(dot(p,axis)>=.82*rad)&(rad>flange)
    p=p[use]
    y=y[use]
    load=np.clip(amount,0.,1.)*smooth(5.,8.,face*y)
    def fold(q):
        r=np.hypot(q[:,0],q[:,1])
        h=np.clip((r-flange)/max(1.,28.48-flange),0.,1.)
        band=smooth(0.,.45,h)*(1.-smooth(.69,1.,h))
        s=dot(q,tangent)+1.65*(h-.55)
        w=band*(1.-smooth(6.,9.,abs(s)))*smooth(6.8,10.,floor-dot(q,down))
        height=1.48*(1.-smooth(0.,3.9,abs(s-2.1)))-.81*(1.-smooth(0.,3.1,abs(s+1.45)))+.51*(1.-smooth(0.,3.5,abs(s+5.2)))
        split=np.clip(s*.43,-1.,1.)*(1.-smooth(2.,7.,abs(s)))
        pull=.49*split[:,None]*tangent-.55*axis*(1.-smooth(0.,5.,abs(s)))[:,None]
        return w[:,None]*np.column_stack((pull[:,0],face*height,pull[:,1]))
    delta=fold(p)
    if stamped:
        rings=np.array([19.7 if flange<20. else 20.728668,23.11,23.796,26.148] if flange<21. else [22.7,24.76,25.236,26.868])
        pitch=np.pi/24.
        a=np.floor(-face*np.arctan2(p[:,1],p[:,0])/pitch)*pitch
        e0=np.column_stack((np.cos(a),-face*np.sin(a)))
        e1=np.column_stack((np.cos(a+pitch),-face*np.sin(a+pitch)))
        v=np.maximum(0.,face*(p[:,0]*e0[:,1]-p[:,1]*e0[:,0])/.13052619222)
        r=(p*e0).sum(axis=1)+v*(1.-.99144486137)
        valid=(abs(y)>=8.)&(r>=rings[0]-.001)&(r<=rings[-1]+.001)
        k=(r>=rings[1]).astype(int)+(r>=rings[2]).astype(int)
        x,z=rings[k],rings[k+1]
        t=np.clip((r-x)/(z-x),0.,1.)
        lo=np.minimum(1.-t,v/x)
        hi=np.clip((v-(1.-t)*x)/z,0.,t)
        # Same two coarse triangles as the shader. The stamp uses the
        # displacement of its three supports on the 4-by-4 subdivision.
        first=hi<=0.
        p0=np.where(first[:,None],e0,e1)*x[:,None]
        p1=np.where(first[:,None],e1*x[:,None],e0*z[:,None])
        p2=np.where(first[:,None],e0,e1)*z[:,None]
        uv=np.where(first[:,None],np.column_stack((lo,t)),np.column_stack((t-hi,hi)))
        step1=(p1-p0)*.25
        step2=(p2-p0)*.25
        cell=np.floor(uv*4.)
        local=uv*4.-cell
        flip=local.sum(axis=1)>1.
        cell[flip]+=1.
        local[flip]=1.-local[flip]
        direction=np.where(flip[:,None],-1.,1.)
        start=p0+step1*cell[:,0,None]+step2*cell[:,1,None]
        add=((1.-local.sum(axis=1))[:,None]*fold(start)+
             local[:,0,None]*fold(start+direction*step1)+
             local[:,1,None]*fold(start+direction*step2))
        delta[valid]=add[valid]
    seat[use]+=load[:,None]*delta
    return seat



ORIG = Path(sys.argv[1])
ALLOY=np.array([22.7,24.76,25.236,26.868])
TALL=np.array([19.7,23.11,23.796,26.148])
DEPTH=np.array([8.3125,8.925,8.75,8.6625])


def mesh(path):
    raw=path.read_bytes()
    magic,version,count=struct.unpack_from('<4sII',raw)
    assert (magic,version,count)==(b'P35M',1,1)
    mat,nv,ni=struct.unpack_from('<III',raw,12)
    v=np.frombuffer(raw,np.float32,nv*9,offset=24).reshape(-1,9)[:,:8].astype(float)
    faces=np.frombuffer(raw,np.uint32,ni,offset=24+nv*36).reshape(-1,3)
    return v,faces


def source_triangles(v,faces,side,rings):
    # Select only triangles on the source chords. Exclude raised stamps and the shoulder.
    radii=np.hypot(v[:,0],v[:,2])
    on_ring=np.zeros(len(v),bool)
    for r,y in zip(rings,DEPTH):
        on_ring|=(abs(radii-r)<.001)&(abs(side*v[:,1]-y)<.001)
    return on_ring[faces].all(axis=1)


def children(n=4):
    # Local barycentric coordinates ordered by winding, including the downward cells.
    t=[]
    for i in range(n):
        for j in range(n-i):
            t.append(((i,j),(i+1,j),(i,j+1)))
            if i+j+2<=n:t.append(((i+1,j+1),(i,j+1),(i+1,j)))
    uv=np.array(t)/n
    return np.concatenate((1.-uv.sum(axis=2)[...,None],uv),axis=2)


def split(v,faces,side,rings,n=4):
    cut=source_triangles(v,faces,side,rings)
    assert cut.sum()==48*2*3,cut.sum()
    return (children(n)[None,:,:,:]@v[faces[cut],:3][:,None,:,:]).reshape(-1,3,3)


def delta(p,d=8.63,a=.7,s=1,f=19.1,down=(0.,-1.),op=offset):
    return op(p,d,1.,a,s,f,down)-op(p,d,0.,a,s,f,down)


def stamp_faces(tri,ink):
    xy=tri[:,:,[0,2]]
    query=ink[:,[0,2]]
    # Filter triangles near each ink point, then resolve the actual support barycentrically.
    cand=cKDTree(xy.mean(axis=1)).query(query,k=48)[1]
    a=xy[cand,0]
    ab=xy[cand,1]-a
    ac=xy[cand,2]-a
    p=query[:,None,:]-a
    def cross(x,y):return x[:,:,0]*y[:,:,1]-x[:,:,1]*y[:,:,0]
    det=cross(ab,ac)
    u=cross(p,ac)/det
    v=cross(ab,p)/det
    w=np.stack((1.-u-v,u,v),axis=-1)
    k=np.argmax(w.min(axis=-1),axis=1)
    rows=np.arange(len(k))
    local=w[rows,k]
    use=local.min(axis=-1)>-1.e-5
    return use,cand[rows,k][use],local[use]


def one(path):
    side=-1 if path.stem.endswith('_l') else 1
    v,ids=mesh(path)
    p=v[:,:3]
    rad=np.hypot(p[:,0],p[:,2])
    rings=TALL if rad.min()<20. else (np.array([20.728668,23.11,23.796,26.148]) if rad.min()<21. else ALLOY)
    flange=20.37 if 20.<rings[0]<21. else rings[0]-.6
    mark=((abs(v[:,6]+12.79)<.001)|(abs(v[:,6]+12.60)<.001))
    stamps=mark[ids].all(axis=1)
    select=((p[:,1]*side>8.30)&(rad>rings[0]-.065)&(rad<rings[-1]+.001))[ids].all(axis=1)&(~stamps)
    tri=p[ids[select]]
    ink=np.unique(p[ids[stamps].ravel()],axis=0)
    ink=ink[ink[:,1]*side>8.]
    use,k,w=stamp_faces(tri,ink)
    marks=ink[use]
    # Confirm every boundary edge has a matching neighbor outside the wall, geometric tolerance 0.0001 mm.
    real=ids[~stamps]
    points,back=np.unique(real,return_inverse=True)
    z=cKDTree(p[points])
    key=np.array([min(ns) for ns in z.query_ball_tree(z,1.e-5)])
    faces=key[back].reshape(-1,3)
    edges=np.stack((faces,np.roll(faces,-1,axis=1)),axis=-1)
    _,idx,n=np.unique(np.sort(edges.reshape(-1,2),axis=1),axis=0,return_inverse=True,return_counts=True)
    loose=np.sum(n[idx].reshape(-1,3)[select[~stamps]]!=2)
    base=ORIG/path.name
    expected=split(*mesh(base),side,rings,n=4)
    centre_dist=cKDTree(tri.mean(axis=1)).query(expected.mean(axis=1))[0].max()*10.
    # Each wall position paired with arbitrary directions of gravity.
    grid,back=np.unique(tri.reshape(-1,3),axis=0,return_inverse=True)
    peak=inv=drift=cases=0
    down=np.array((0.,-1.))
    for a in np.linspace(-pi,pi,16,endpoint=False):
        for b in [0.,pi*.35,pi]:
            down=np.array((np.cos(a+b),np.sin(a+b)))
            for d in (0.,28.08-flange-.35):
                cases+=1
                seat=offset(grid,d,0.,a,side,flange,down)
                after=offset(grid,d,1.,a,side,flange,down)
                def tri_n(arr):
                    tri=(grid+arr)[back].reshape(-1,3,3)
                    return np.cross(tri[:,1]-tri[:,0],tri[:,2]-tri[:,0])
                orig=tri_n(seat)
                new=tri_n(after)
                impact=np.linalg.norm(after-seat,axis=1)
                use=impact[back].reshape(-1,3).max(axis=1)>1.e-6
                inv+=np.sum(((new*orig).sum(axis=1)<0)&use)
                ground0=np.max((grid+seat)[:,[0,2]]@down)
                ground1=np.max((grid+after)[:,[0,2]]@down)
                drift=max(drift,abs(ground1-ground0)*10.)
                disp=(after-seat)[back].reshape(-1,3,3)
                real=delta(marks,d=d,a=a,s=side,f=flange,down=down)
                peak=max(peak,np.linalg.norm(real-(disp[k]*w[:,:,None]).sum(axis=1),axis=1).max()*10.)
    assert len(tri)==4608 and loose==0 and centre_dist<1.e-4 and len(marks)>2100,path
    assert cases==96 and inv==0 and peak<.0001 and drift<1.e-5,(path,inv,peak,drift)
    return dict(name=path.stem,vertices=len(v),triangles=len(ids),wall_faces=len(tri),unsupported_edges=loose,missing_centroid_mm=centre_dist,marks=len(marks),states=cases,inversions=inv,ground_drift_mm=drift,max_stamp_drift_mm=peak)


cohort=sorted(Path(sys.argv[2]).glob('stock_*_tyre_[lr].p35'))
assert len(cohort)==16,len(cohort)
for j,path in enumerate(cohort):
    r=one(path)
    if j==0:print(','.join(r),flush=True)
    print(','.join(str(round(v,8)) if isinstance(v,float) else str(v) for v in r.values()),flush=True)
