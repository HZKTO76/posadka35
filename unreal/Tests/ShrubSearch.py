"""Nearest supporting pose on a 1 cm lattice, in metres.
A rejected triangle pair eliminates all translations keeping its projected
intervals overlapping (same conservative test as NorthCanopy.static_pairs).
Thus the search need not retest every individual lattice point.
"""
import numpy as np

from NorthPlants import check


def heights(soil,pts):
    """Top MI78 triangle at each XY, or -inf for unsupported candidates."""
    z=np.full(len(pts),-np.inf)
    near=((soil[:,:,:2].max(1)>=pts.min(0))&(soil[:,:,:2].min(1)<=pts.max(0))).all(1)
    for a,b,c in soil[near]:
        e=b-a
        f=c-a
        det=e[0]*f[1]-e[1]*f[0]
        if abs(det)<1.e-12:
            continue
        lo=np.minimum(np.minimum(a,b),c)
        hi=np.maximum(np.maximum(a,b),c)
        j=np.flatnonzero(((pts>=lo[:2])&(pts<=hi[:2])).all(1))
        if len(j):
            x=pts[j]-a[:2]
            u=(x[:,0]*f[1]-x[:,1]*f[0])/det
            v=(x[:,1]*e[0]-x[:,0]*e[1])/det
            mask=(u>=-1.e-9)&(v>=-1.e-9)&(u+v<=1.+1.e-9)
            z[j[mask]]=np.maximum(z[j[mask]],a[2]+u[mask]*e[2]+v[mask]*f[2])
    return z


def offsets(p,n,minimum,soil,limit):
    # Stay on the same side of the panel, with positive normal separation.
    xx,yy=np.meshgrid(np.arange(-limit,limit+1),np.arange(int(np.ceil(minimum*100)),limit+1))
    good=(xx*xx+yy*yy<=limit**2)
    xx,yy=xx[good],yy[good]
    order=np.argsort(xx*xx+yy*yy,kind='stable')
    pts=p[:2]+.01*(xx[order,None]*np.array([n[1],-n[0]])+yy[order,None]*n)
    z=heights(soil,pts)-.05
    return np.round(np.column_stack((pts,z))[np.isfinite(z)],5)


def witnesses(test,point):
    plant,static,low,high,lo,hi,pad=test
    select=((hi>=low.min(0)+point-pad)&(lo<=high.max(0)+point+pad)).all(1)
    if not select.any():
        return []
    i,j=np.nonzero((((low[:,None]+point-pad)<=hi[select])&
                    ((high[:,None]+point+pad)>=lo[select])).all(2))
    if not len(i):
        return []
    a,b=plant[i],static[select][j]
    def normal(t):
        return np.cross(t[:,1]-t[:,0],t[:,2]-t[:,0])
    axes=[normal(a),normal(b)]
    for u in range(3):
        for v in range(3):
            axes.append(np.cross(a[:,u]-a[:,u-1],b[:,v]-b[:,v-1]))
    vec=np.stack(axes,axis=1)
    extent=1.e-8+pad*np.linalg.norm(vec,axis=2)
    h=(a[:,None]*vec[:,:,None]).sum(-1)
    q=(b[:,None]*vec[:,:,None]).sum(-1)
    mids=(vec*point).sum(-1)
    left=q.min(-1)-h.max(-1)-extent
    right=q.max(-1)-h.min(-1)+extent
    ok=((mids>=left)&(mids<=right)).all(1)
    if not ok.any():
        return []
    vec=np.concatenate((vec[ok],np.broadcast_to(np.eye(3),(ok.sum(),3,3))),axis=1)
    left=np.hstack((left[ok],lo[select][j[ok]]-high[i[ok]]-pad))
    right=np.hstack((right[ok],hi[select][j[ok]]-low[i[ok]]+pad))
    norm=np.maximum(np.linalg.norm(vec,axis=2),1.e-12)
    left/=norm
    right/=norm
    vec/=norm[:,:,None]
    t=(vec*point).sum(-1)
    radius=np.minimum(t-left,right-t).min(1)
    # Fewer iterations when a deeply intersecting pair is tested first.
    return [(vec[k],left[k],right[k]) for k in np.argsort(-radius)[:12]]


def nearest(plant,p,n,minimum,soil,obstacles,limit=400):
    """Return the shortest lattice move with the required SAT margins."""
    q=offsets(p,n,minimum,soil,limit)
    check(len(q)>0,'no supported lattice points')
    tests=[]
    low,high=plant.min(1),plant.max(1)
    first=low.min(0)+q.min(0)
    last=high.max(0)+q.max(0)
    for _,scene,margin in obstacles:
        lo,hi=scene.min(1),scene.max(1)
        use=((hi>=first-margin)&(lo<=last+margin)).all(1)
        if use.any():
            tests.append((plant,scene[use],low,high,lo[use],hi[use],margin))
    while len(q):
        for test in tests:
            conflicts=witnesses(test,q[0])
            if conflicts:
                break
        else:
            return q[0]
        # The final three axes are x,y,z (triangle bounding boxes).
        keep=np.ones(len(q),bool)
        for axes,lo,hi in conflicts:
            active=np.flatnonzero(keep & ((q>=lo[-3:])&(q<=hi[-3:])).all(1))
            for d,a,b in zip(axes[:-3],lo[:-3],hi[:-3]):
                z=np.einsum('ij,j->i',q[active],d)
                active=active[(z>=a)&(z<=b)]
            keep[active]=False
        keep[0]=False
        q=q[keep]
    raise ValueError('no local position')
