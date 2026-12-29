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


def rim_depth(phase,folds):
    if len(folds)>4:raise ValueError("At most four rim folds")
    depth=np.zeros_like(phase,dtype=float)
    for d,a,b in folds:
        if d<=0.:continue
        gap=abs(phase-a)
        angle=np.minimum(gap,2.*np.pi-gap)
        depth=np.maximum(depth,min(d,1.8)*(1.-smooth(0.,np.clip(b,.42,.8),angle)))
    return depth


def fittings_offset(points,tags,side,rim_folds=()):
    """Rigid hardware and flexible valve notch. Tags are the raw alpha bytes from RimFittings::Mark."""
    tags=np.asarray(tags)
    assert len(points)==len(tags) and side in (-1,1)
    delta=np.zeros((len(points),3))
    if not len(rim_folds):return delta
    for tag in np.unique(tags):
        k=int(tag)
        if not 1<=k<=30:continue
        if k==30:
            x,_,z=np.asarray(points)[tags==k].T
            angle=np.arctan2(z,x)
            r=np.hypot(x,z)
            free=np.ones_like(r)
            for d,a,_ in rim_folds:
                gap=abs(angle-a)
                u=np.clip(np.minimum(gap,2.*pi-gap)/1.4,0.,1.)
                free*=1.-np.clip(d/1.8,0.,1.)*(1.-u)**3*(1.+3.*u)
            load=1.8*(1.-free)
            flex=smooth(8.,16.3,r)*2.*load/(1.+.48*load)
            delta[tags==k]=np.column_stack((x,np.zeros_like(x),z))*(-flex/np.maximum(.001,r))[:,None]
            continue
        if k==29:phase=-7.*pi/8. if side>0 else -pi/8.
        elif k==2:phase=.52-pi if side>0 else -.52
        elif 3<=k<=26:phase=(k-3)*pi/12. if k<=15 else (k-27)*pi/12.
        else:phase=2. if side>0 else pi-2.
        depth=float(rim_depth(phase,rim_folds))
        axial=0.
        if k in (1,27,28):
            extra=min(depth,.34)*(1.-smooth(.90,1.55,depth))
            inward=min(1.06*depth+extra,1.55 if k==27 else 1.76)
            if k==27:axial=.85*depth
            elif k==28:axial=.68*depth
            else:axial=.53*depth+.50*smooth(1.55,1.75,depth)
        else:
            inward=(.915 if k in (2,29) else .82)*depth
        delta[tags==k]=[-np.cos(phase)*inward,-side*axial,-np.sin(phase)*inward]
    return delta


def rim_offset(points,side,flange,rim_dent=0.,rim_angle=0.,rim_arc=.42,rim_folds=()):
    """rim_folds overrides the old single bend with up to four (cm, radians, half-angle) triples."""
    points=np.asarray(points,dtype=float)
    if len(rim_folds)>4:raise ValueError("At most four rim folds")
    folds=rim_folds if len(rim_folds) else ((rim_dent,rim_angle,rim_arc),)
    if flange<1. or not any(d>0. for d,_,_ in folds):return np.zeros_like(points)
    p=points[:,[0,2]]
    radius=np.linalg.norm(p,axis=1)
    face=smooth(5.4,7.2,points[:,1]*side)
    zone=smooth(flange-4.5,flange-.5,radius)
    phase=np.arctan2(p[:,1],p[:,0])
    depth=rim_depth(phase,folds)
    dent=face*zone*depth
    return np.column_stack((p[:,0],np.zeros_like(radius),p[:,1]))*(-dent/np.maximum(.001,radius))[:,None]


def offset(points,drop,amount,angle,side,flange,down=(0.,-1.),stamped=True,
           bead_shift=0.,bead_angle=0.,bead_arc=.45,ink_cm=0.,
           rim_dent=0.,rim_angle=0.,rim_arc=.42,rim_folds=(),*,heel=False,rebound=0.,stamp_u=None,road_tread=False):
    points=np.asarray(points,dtype=np.float64)
    down=np.asarray(down,dtype=float)
    down/=max(.001,np.hypot(*down))
    p=points[:,[0,2]]
    y=points[:,1]
    bottom=dot(p,down)
    floor=28.48-drop
    relief=.0005*smooth(7.,8.3,abs(y)-ink_cm)*np.maximum(0.,27.25-bottom)
    split=smooth(.65,1.,amount) if road_tread and stamped and 18.<flange<20. else 0.
    if split>0.:
        ramp=25.55-bottom
        bevel=np.clip(ramp,0.,4.)+.0875*np.sign(2.-ramp)*np.maximum(0.,1.-abs(abs(ramp-2.)-2.)/.35)**2
        relief+=.006*split*smooth(7.,8.3,abs(y)-ink_cm)*bevel
    signed=bottom-floor+relief
    rad=np.hypot(p[:,0],p[:,1])
    # Round the transition from air to flat tread. The radial support
    # section and the heel at the rim retain their measured positions.
    width=max(.0001,min(3.5,.9*drop))
    roll=np.maximum(0.,1.-abs(signed)/width)**2
    rise=np.maximum(0.,rad-bottom)
    free=smooth(.4,1.4,rad-flange)*(rise/(rise+.5))
    tread=.5+.5*smooth(1.5,6.,abs(y)-ink_cm)
    push=np.maximum(0.,signed)+.125*width*free*tread*roll*roll
    if heel:
        push+=.002*(1.-smooth(.65,1.,amount))*smooth(0.,3.,rise)*np.maximum(0.,28.48-bottom)*smooth(0.,2.,signed)
    wall=smooth(floor-3.5,floor,bottom)
    bulge=np.sign(y)*min(1.28,.31*drop)*wall*smooth(4.,8.3,abs(y)-ink_cm)
    # RoadTyre's continuous tread. MT has separate lugs and its own
    # projection. The two are fitted to the same diameter of rim.
    if split>0.:
        wall_y=abs(y)-ink_cm
        recess=np.maximum(0.,28.48-.0032*wall_y**2-rad)
        band=smooth(26.8,27.55,rad)*(1.-smooth(6.13,7.35,wall_y))
        push+=.25*recess*band*smooth(0.,2.,bottom-floor)*split
    # Pass the mould U coordinates for the current stamped R13. Without
    # them this remains the reference seat for isolated tear deltas.
    release=max(amount,abs(bead_shift))
    if stamp_u is not None and stamped and 18.<flange<20. and release<.25 and drop>.75:
        chord=np.clip(27.25-bottom,0.,7.)
        gap=signed+.015*chord**2
        curved=np.maximum(0.,gap)+.195*np.maximum(0.,1.-abs(gap)/.78)**2
        gain=smooth(7.25,8.3,abs(y)-ink_cm)*smooth(.75,4.,drop)*(1.-smooth(0.,.25,release))
        push+=gain*np.maximum(0.,curved-push)
        roots=(abs(np.asarray(stamp_u)+12.79)<.005)&(rad>20.)&(rad<22.7)
        bulge-=np.sign(y)*.085*smooth(.15,1.,rise)*smooth(floor-4.,floor-2.,bottom)*gain*roots
    # The bead wire slides along the barrel without ballooning.
    if flange>=1.:bulge*=np.where(y*side>0.,smooth(-.14,.1,rad-flange),1.)
    seat=np.stack([-down[0]*push,bulge,-down[1]*push],axis=1) if drop>0 else np.zeros_like(points)
    seat*=1.-rebound
    floor+=drop*rebound
    bent=any(d>0. for d,_,_ in rim_folds) if len(rim_folds) else rim_dent>0.
    def buckle(support):
        if bent and flange>=1.:
            h=np.hypot(support[:,0],support[:,2])-flange
            seat[:]+=(1.-smooth(-.12,.26,h))[:,None]*rim_offset(support,side,flange,rim_dent,rim_angle,rim_arc,rim_folds)
        return seat
    if (amount<=0. and bead_shift==0.) or flange<1.:return buckle(points)
    axis=np.array([np.cos(angle),np.sin(angle)])
    tangent=np.array([-axis[1],axis[0]])
    torn=(side*y>5.)&(dot(p,axis)>=.82*rad)&(rad>flange)
    slipped=(np.sign(bead_shift)*y>5.)
    use=torn|slipped
    p=p[use]
    y=y[use]
    face=np.sign(y)
    load=np.clip(amount,0.,1.)*smooth(5.,8.,abs(y)-ink_cm)*torn[use]
    # At the bead only the selected side can slip. Keep the footprint fixed.
    retreat=2.5*np.clip(bead_shift,-1.,1.)*smooth(5.,7.,abs(y)-ink_cm)*slipped[use]
    arc=np.clip(bead_arc,.45,pi)
    shallow=stamped and 20.<flange<21.
    inner=arc-(min(.93*arc,.72) if shallow else min(.52*arc,.45))
    closure=smooth(pi-pi/24.,pi,arc)
    arc_start=np.cos(arc)
    arc_end=np.cos(inner)
    bead=np.array([np.cos(bead_angle),np.sin(bead_angle)])
    def fold(q):
        r=np.hypot(q[:,0],q[:,1])
        h=np.clip((r-flange)/max(1.,28.48-flange),0.,1.)
        band=smooth(0.,.45,h)*(1.-smooth(.69,1.,h))
        s=dot(q,tangent)+1.65*(h-.55)
        w=band*(1.-smooth(6.,9.,abs(s)))*smooth(6.8,10.,floor-dot(q,down))
        height=1.48*(1.-smooth(0.,3.9,abs(s-2.1)))-.81*(1.-smooth(0.,3.1,abs(s+1.45)))+.51*(1.-smooth(0.,3.5,abs(s+5.2)))
        split=np.clip(s*.43,-1.,1.)*(1.-smooth(2.,7.,abs(s)))
        pull=.49*split[:,None]*tangent-.55*axis*(1.-smooth(0.,5.,abs(s)))[:,None]
        shape=w[:,None]*np.column_stack((pull[:,0],face*height,pull[:,1]))
        if bead_shift!=0.:
            lobe=closure+(1.-closure)*smooth(arc_start,arc_end,dot(q,bead)/np.maximum(.001,r))
            heel=3.6*(1.-smooth(-.2,.20,r-flange))
            motion=lobe*(1.-smooth(.02 if shallow else .05,.79,h))*smooth(1.5,4.6,floor-dot(q,down)+heel)
            support=1. if shallow else 1.-smooth(4.6,8.,floor-dot(q,down))
            motion*=1.-.36*smooth(-.17,.42,r-flange)*support
            shape=np.column_stack((shape,motion))
        return shape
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
    seat[use]+=load[:,None]*delta[:,:3]
    if bead_shift!=0.:
        slip=retreat*delta[:,3]
        seat[use,1]-=slip
        r=rad[use]
        lift=.05*smooth(0.,.30,abs(slip)/2.5)*(1.-smooth(-.18,.20,r-flange))
        lift=np.maximum(0.,np.minimum(lift,floor-bottom[use]-.25))
        seat[use]+=np.column_stack((p[:,0],np.zeros_like(r),p[:,1]))*(lift/np.maximum(.001,r))[:,None]
        if bent:
            # An unseated bead now rests on the barrel behind the bent lip.
            points=points.copy()
            points[use,1]-=slip
    return buckle(points)


ORIG = Path(sys.argv[1]) if __name__=="__main__" else None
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


def bead_check(path,p,ids,tri,marks,k,w,side,flange):
    # Include all triangles, even the heel, tread and raised lettering.
    nodes,rev=np.unique(p,axis=0,return_inverse=True)
    faces=rev.reshape(-1)[ids]
    index=cKDTree(nodes)
    support=index.query(tri)[1]
    stamps=index.query(marks)[1]
    xz=nodes[:,[0,2]]
    radius=np.linalg.norm(xz,axis=1)
    bead=abs(radius-flange+.2)<.001
    assert bead.sum()>=96,path
    def normal(q):
        a,b,c=(nodes+q)[faces].transpose(1,0,2)
        return np.cross(b-a,c-a)
    inv=0
    ink=ground=travel=peak=0.
    deflated=28.08-flange-.35
    # First case is the stand shot. Second is a short arc over a compressed
    # shoulder, oblique to the gravity vector and straddling a segment seam.
    cases=[(deflated,.7,-.68,(0.,-1.),.52,side),
           (deflated,-2.996,2.357,(-.886075,.463543),.45,side)]
    for i,a in enumerate(np.linspace(-pi,pi,6,endpoint=False)):
        for arc,sign,d in ((.45,side,deflated),(1.2,-side,deflated),(.98,.55*side,0.),(pi-.055,side,deflated),(pi,side,deflated)):
            b=a+(i%3)*1.33
            cases.append((d,a+.23,a,(np.cos(b),np.sin(b)),arc,sign))
    for d,a,b,down,arc,shift in cases:
        base=offset(nodes,d,1.,a,side,flange,down)
        after=offset(nodes,d,1.,a,side,flange,down,True,shift,b,arc)
        delta=after-base
        inv+=int(np.sum((normal(base)*normal(after)).sum(axis=1)<-1.e-11))
        ink=max(ink,10.*np.linalg.norm(delta[stamps]-(delta[support[k]]*w[:,:,None]).sum(axis=1),axis=1).max())
        # The heel has no stamped interpolation. Check the angular cut-off
        # there, and verify that the opposite side never moves anywhere.
        outside=(arc<=pi-pi/24.)&(dot(xz,(np.cos(b),np.sin(b)))<radius*(np.cos(arc)-1.e-6))
        assert not np.any(delta[(bead&outside)|(shift*nodes[:,1]<=0.)]),path
        toward=-np.sign(shift)*delta[bead&(shift*nodes[:,1]>0.),1]*10.
        assert toward.min()>=0. and toward.max()<=25.00001*abs(shift),path
        if arc==pi:assert toward.min()>24.9,(path,toward.min())
        travel=max(travel,toward.max())
        # Ground plane is stationary in world space as the mesh turns.
        before=dot((nodes+base)[:,[0,2]],down)
        moved=dot((nodes+after)[:,[0,2]],down)
        ground=max(ground,10.*abs(before.max()-moved.max()))
        # Conservative bound using the Niva radial scale on every model.
        peak=max(peak,np.linalg.norm(after*(34.32/28.08,1.,34.32/28.08),axis=1).max())
    assert inv==0 and ink<.0001 and ground<1.e-5 and peak<=12. and travel>24.99,(path,inv,ink,ground,peak,travel)
    return dict(bead_states=len(cases),bead_inversions=inv,bead_stamp_mm=ink,
                bead_ground_mm=ground,bead_travel_mm=travel,wpo_bound_cm=peak)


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
    return dict(name=path.stem,vertices=len(v),triangles=len(ids),wall_faces=len(tri),unsupported_edges=loose,missing_centroid_mm=centre_dist,marks=len(marks),states=cases,inversions=inv,ground_drift_mm=drift,max_stamp_drift_mm=peak,
                **bead_check(path,p,ids,tri,marks,k,w,side,flange))


if __name__=="__main__":
    cohort=sorted(Path(sys.argv[2]).glob('stock_*_tyre_[lr].p35'))
    assert len(cohort)==16,len(cohort)
    for j,path in enumerate(cohort):
        r=one(path)
        if j==0:print(','.join(r),flush=True)
        print(','.join(str(round(v,8)) if isinstance(v,float) else str(v) for v in r.values()),flush=True)
