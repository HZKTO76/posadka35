"""Audit the scalp ribbons of two P35H v2 exports, in the bind pose.

python3 Tests/Scalp.py before/hero.rig after/hero.rig --out Saved/Portrait/Scalp.csv
Dependencies: NumPy and SciPy. Distances in mm. The samples are centres
and both edges at each control section. Also check noncoplanar intersections
between skin and the upper two segments of each three-segment ribbon.
"""
import argparse
import csv
from pathlib import Path
import struct
import numpy as np
from scipy.spatial import cKDTree

COUNT=8121
VERTEX=np.dtype([('p','<3f4'),('n','<3f4'),('other','u1',36)])


def check(ok,reason):
    if not ok:
        raise ValueError(reason)


def load(path):
    parts=[]
    with path.open('rb') as f:
        check(struct.unpack('<4sII',f.read(12))==(b'P35H',2,7),'portrait format')
        f.seek(24,1)
        for i in range(7):
            nv,ni,nk=struct.unpack('<III',f.read(12))
            check(0<nv<=160000 and 0<ni<=12*nv and ni%3==0 and nk<=nv,'counts')
            v=np.fromfile(f,VERTEX,nv)
            t=np.fromfile(f,'<i4',ni)
            check(len(t)==ni and t.min()>=0 and t.max()<nv,'indices')
            f.seek(nk*28,1)
            parts.append((v,t.reshape(-1,3)))
        check(f.tell()==path.stat().st_size,'file size')
    hair,tri=parts[4]
    check(len(hair)==91980 and len(tri)==63922,'hair topology')
    expected=np.arange(COUNT)[:,None,None]*8+np.arange(3)[None,:,None]*2+[0,1,2,1,3,2]
    check(np.array_equal(tri[:COUNT*6],expected.reshape(-1,3)),'scalp indices')
    check(tri[COUNT*6:].min()>=COUNT*8,'brow and beard range')
    return parts[1],hair,tri


def dot(a,b):
    return np.einsum('...i,...i->...',a,b)


def signed_distance(face,samples):
    """Nearest triangle. Orient plane distances with the source skin normals."""
    vertices,tri=face
    points=vertices['p'].astype(float)[tri]*1000
    centres=points.mean(1)
    radii=np.linalg.norm(points-centres[:,None],axis=2).max(1)
    edges=np.roll(points,-1,axis=1)-points
    norm=np.cross(edges[:,0],edges[:,1])
    norm/=np.linalg.norm(norm,axis=1,keepdims=True)
    sign=np.sign(dot(norm,vertices['n'][tri].mean(1)))
    check(np.isfinite(norm).all() and (sign!=0).all(),'invalid face normal')
    tree=cKDTree(centres)
    flat=samples.reshape(-1,3)
    result=np.empty(len(flat))
    for start in range(0,len(flat),512):
        p=flat[start:start+512]
        # The distance to any centroid is an upper bound. A closer triangle
        # must have its centroid within this bound plus its own radius.
        upper=tree.query(p)[0]+1.e-8
        groups=tree.query_ball_point(p,upper+radii.max())
        i=np.repeat(np.arange(len(p)),list(map(len,groups)))
        j=np.concatenate(groups)
        keep=dot(p[i]-centres[j],p[i]-centres[j])<=(upper[i]+radii[j])**2
        i,j=i[keep],j[keep]
        e=edges[j]
        delta=p[i,None,:]-points[j]
        plane=dot(delta[:,0],norm[j])
        inside=(dot(np.cross(e,delta),norm[j,None,:])>=-1.e-9).all(1)
        w=np.clip(dot(delta,e)/dot(e,e),0.,1.)
        err=delta-w[:,:,None]*e
        distance=np.where(inside,np.abs(plane),np.sqrt(dot(err,err).min(1)))
        starts=np.r_[0,np.where(i[1:]!=i[:-1])[0]+1]
        best=np.minimum.reduceat(distance,starts)
        match=distance==best[i]
        # Ties along an edge are resolved by the stronger plane projection.
        aligned=np.where(match,np.abs(plane),-1.)
        peak=np.maximum.reduceat(aligned,starts)
        hits=np.flatnonzero(match & (aligned==peak[i]))
        win=hits[np.r_[True,np.diff(i[hits])!=0]]
        check(np.array_equal(i[win],np.arange(len(p))),'incomplete search')
        result[start:start+len(p)]=best*np.sign(plane[win])*sign[j[win]]
    return result.reshape(samples.shape[:-1])


def pierce(a,b):
    """Möller–Trumbore for each of the three finite edges of a against b."""
    e=np.roll(a,-1,axis=1)-a
    l,r,s=b.transpose(1,0,2)
    u,v=(r-l)[:,None,:],(s-l)[:,None,:]
    pvec=np.cross(e,v)
    det=dot(u,pvec)
    ok=np.abs(det)>1.e-12
    inv=1./np.where(ok,det,1.)
    delta=a-l[:,None,:]
    t=dot(delta,pvec)*inv
    qvec=np.cross(delta,u)
    w=dot(e,qvec)*inv
    h=dot(v,qvec)*inv
    return (ok & (t>=0) & (w>=0) & (t+w<=1) & (h>=0) & (h<=1)).any(1)


def crossings(face,patches):
    """Exclude the two triangles per strand deliberately rooted in skin."""
    vertices,tri=face
    skin=vertices['p'].astype(float)[tri]*1000
    centres=skin.mean(1)
    radius=np.linalg.norm(skin-centres[:,None],axis=2).max()
    tree=cKDTree(centres)
    lo,hi=skin.min(1),skin.max(1)
    result=np.zeros(COUNT,dtype=int)
    free=patches.reshape(COUNT,6,3,3)[:,2:].reshape(-1,3,3)
    for start in range(0,len(free),256):
        a=free[start:start+256]
        c=a.mean(1)
        r=np.linalg.norm(a-c[:,None],axis=2).max(1)
        hits=tree.query_ball_point(c,r+radius)
        j=np.concatenate(hits).astype(int)
        i=np.repeat(np.arange(len(a)),list(map(len,hits)))
        ok=(lo[j]<=a.max(1)[i]).all(1)&(hi[j]>=a.min(1)[i]).all(1)
        i,j=i[ok],j[ok]
        first,second=a[i],skin[j]
        hit=pierce(first,second)|pierce(second,first)
        np.add.at(result,(i[hit]+start)//4,1)
    return result


def survey(label,asset,masks):
    face,hair,indices=asset
    pos=hair['p'][:COUNT*8].astype(float)*1000
    ribbons=pos.reshape(COUNT,4,2,3)
    mid=ribbons.mean(2)
    width=np.linalg.norm(np.diff(ribbons,axis=2)[:,:,0],axis=2)
    tri=indices[:6*COUNT]
    a,b,c=pos[tri].transpose(1,0,2)
    cross=np.cross(b-a,c-a)
    twice=np.linalg.norm(cross,axis=1)
    cosine=dot((cross/twice[:,None])[:,None],hair['n'][tri])
    check(twice.min()>.004 and cosine.min()>.05,'degenerate or flipped ribbon')
    probe=np.concatenate([mid[:,:,None,:],ribbons],axis=2)
    gaps=signed_distance(face,probe)
    cuts=crossings(face,pos[tri])
    check(np.max(np.abs(gaps[:,0,0]))<.10,'detached root')
    if label=='after':
        check(gaps[:,1:,:].min()>.02 and not cuts.any(),'scalp penetration')
        check(np.median(gaps[masks['temples'],3,0])<1.8,'temple shadow')
        check(width[:,0].std()>.06 and (width[:,3]<width[:,0]).all(),'strand taper')
    rows=[]
    for name,sel in masks.items():
        row=dict(stage=label,region=name,strands=int(sel.sum()),
                 root_abs_max_mm=np.abs(gaps[sel,0,0]).max(),
                 root_width_sd_mm=width[sel,0].std(),tip_width_med_mm=np.median(width[sel,3]),
                 tip_inside=int((gaps[sel,3,0]<0).sum()),
                 tip_min_mm=gaps[sel,3,0].min(),tip_med_mm=np.median(gaps[sel,3,0]),
                 edge_min_mm=gaps[sel,1:,1:].min(),edge_inside=int((gaps[sel,1:,1:]<0).sum()),
                 triangle_pairs=int(cuts[sel].sum()),pierced_strands=int((cuts[sel]>0).sum()),
                 area_min_mm2=twice.reshape(COUNT,6)[sel].min()*.5,
                 dot_min=cosine.reshape(COUNT,-1)[sel].min())
        rows.append({key:round(float(v),6) if isinstance(v,np.floating) else v for key,v in row.items()})
        print(rows[-1],flush=True)
    return rows


def main(before,after,out):
    first,last=load(before),load(after)
    check(np.array_equal(first[2],last[2]),'changed hair indices')
    check(first[1][COUNT*8:].tobytes()==last[1][COUNT*8:].tobytes(),'changed brows or beard')
    check(first[1]['other'].tobytes()==last[1]['other'].tobytes(),'changed strand attributes')
    a,b=[asset[1]['p'][:COUNT*8].reshape(-1,4,2,3)[:,0].astype(float).mean(1)*1000
         for asset in (first,last)]
    check(np.linalg.norm(a-b,axis=1).max()<.001,'changed root centres')
    x,y,z=a.T
    masks={'scalp':np.ones(COUNT,dtype=bool),
           'temples':(abs(x)>=56)&(y<1680)&(z>64),
           'fringe':(abs(x)<52)&(y>1680)&(z>125)}
    check([int(m.sum()) for m in masks.values()]==[8121,149,294],'review root masks')
    rows=survey('before',first,masks)+survey('after',last,masks)
    if out:
        out.parent.mkdir(parents=True,exist_ok=True)
        with out.open('w',encoding='utf-8',newline='') as file:
            writer=csv.DictWriter(file,fieldnames=rows[0],lineterminator='\n')
            writer.writeheader()
            writer.writerows(rows)


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('before',type=Path)
    cli.add_argument('after',type=Path)
    cli.add_argument('--out',type=Path)
    opt=cli.parse_args()
    main(opt.before,opt.after,opt.out)
