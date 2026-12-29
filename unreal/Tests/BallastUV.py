"""Metre scale, seams, UV orientation and precision for station MI75.
From unreal/, python3 -B Tests/BallastUV.py --west Saved/Platform/Truss/After
    --after Saved/South/After --out Saved/StoneQA/UV
© OpenStreetMap contributors, ODbL 1.0. P35M before Unreal mesh processing.
"""
import argparse
import json
from pathlib import Path

import numpy as np
from scipy.spatial import cKDTree

from CatenaryCheck import save
from NorthPlants import DATA,check,read
from SleeperEnds import section


SCALE=.31
MOVE=[353,361,363,371,373,381]
WORLD=json.loads((DATA/'runtime/world.json').read_bytes())


def planar(position):
    return np.array([0.,1.])-SCALE*position[:,[1,0]]


def tile(folder,index):
    file=folder/('city_%d.p35'%index)
    check(sum(mi==75 for mi,v,f in read(file))==1,'ambiguous MI75')
    p,n,uv,f=section(file,75)
    check(np.isfinite(uv).all() and f.max()<len(p),'invalid UV or triangle')
    return p+np.asarray(WORLD['tiles'][index]['center'])*.01,n,uv,f


def derivatives(values,faces):
    p=values[faces]
    return p[:,1:]-p[:,:1]


def metrics(label,xyz,uv,f,ideal,details):
    # UV0 /.31 is a physical metre in the horizontal survey plane.
    # Use that plane for the primary scale and also report the true slope cost.
    x=derivatives(ideal,f)/SCALE
    y=derivatives(uv,f)/SCALE
    d=derivatives(xyz,f)
    seq=np.linalg.solve(x,y)
    stretch=np.linalg.svd(seq,compute_uv=False)
    tilt=np.degrees(np.arctan2(seq[:,[0,1],[1,0]],seq[:,[0,1],[0,1]]))
    # Intrinsic coordinates of each 3D triangle, with no projection on XY.
    local=np.linalg.cholesky(d@d.transpose(0,2,1))
    real=np.linalg.svd(np.linalg.solve(local,y),compute_uv=False)
    det=np.linalg.det(y)*SCALE**2
    half=np.linalg.det(derivatives(uv.astype('f2').astype(float),f))
    drift=np.linalg.norm(uv-ideal,axis=1)*1000/SCALE
    stats=[label,len(f),drift.max(),stretch.min(),stretch.max(),abs(tilt).max(),
           real.min(),real.max(),det.min(),int((det<=0).sum()),int((half==0).sum()),int((half<0).sum())]
    print(*stats)
    shift=520 if label=='walls' else 0
    centres=xyz[f].mean(1)
    for i,(lo,hi) in enumerate(real[:,::-1]):
        details.append([label,shift+i,*centres[i],stretch[i,1],stretch[i,0],
                        abs(tilt[i]).max(),lo,hi,det[i],half[i]])
    check(drift.max()<.1 and det.min()>1.e-7,'UV placement or winding')
    check(abs(stretch-1.).max()<.005 and abs(tilt).max()<.3,'texture scale or direction')
    return stats


def upper(folder,index,changed,details):
    p,n,uv,f=tile(folder,index)
    src,_,raw,old=tile(DATA/'meshes',index)
    check(len(src)==650 and len(old)==520 and np.array_equal(old,f[:520]),'base topology')
    xy=p[:650,:2]
    ids=np.flatnonzero((src[:,:2]!=xy).any(1))
    check(np.array_equal(ids,MOVE if index==40 else []) and
          np.array_equal(ids,np.flatnonzero((raw!=uv[:650]).any(1))),'XY/UV edit set')
    expected=planar(p[:650])
    for j in ids:
        dist=np.linalg.norm(xy[j]-src[j,:2])
        step=np.linalg.norm(uv[j]-raw[j])/SCALE
        residual=np.linalg.norm(uv[j]-expected[j])/SCALE
        check(abs(dist-.4)<.00002 and abs(step-dist)<.00005,'displaced shoulder')
        changed.append([index,j,*p[j],*raw[j],*uv[j],1000*dist,1000*step,1000*residual])
    # Duplicated vertices where two spans meet must carry the exact same UV.
    pos,first,idx=np.unique(p[:650],axis=0,return_index=True,return_inverse=True)
    check(np.array_equal(uv[first][idx.ravel()],uv[:650]),'internal UV seam')
    row=metrics('city_%d'%index,p[:650],uv[:650],f[:520],expected,details)
    return p,n,uv,f,row


def wall_check(p,n,uv,f,walls,details):
    check(len(p)==700 and len(f)==550,'wall counts')
    line=p[650:].reshape(10,5,3)
    refs=uv[650:].reshape(10,5,2)
    # A nearest-neighbour lookup for a single vertex is ambiguous at seams.
    # Use the ordered pair of actual vertices from each bank edge instead.
    edges=(10*np.arange(65)[:,None,None]+np.array([[0,2],[8,9]])).reshape(-1,2)
    ids={tuple(p[e].ravel()):e for e in edges}
    idx=np.array([ids[tuple(w[:2].ravel())] for w in line])
    check(np.array_equal(p[idx],line[:,:2]) and np.array_equal(uv[idx],refs[:,:2]),'top edge seam')
    # Project down the outside normal of the bank into its horizontal
    # continuation. This is independent of the builder's UV-space rotation.
    q=line[:,0]
    d=line[:,1]-q
    side=np.cross([0,0,-1.],d)
    side/=np.linalg.norm(side,axis=1)[:,None]
    side*=np.where(idx[:,0]%10>=8,-1.,1.)[:,None]
    check((side[:,None]*n[650:].reshape(10,5,3)).sum(2).min()>.99999,'wall exterior')
    t=((line[:,:,:2]-q[:,None,:2])*d[:,None,:2]).sum(2)/(d[:,:2]**2).sum(1)[:,None]
    edge=q[:,None]+t[:,:,None]*d[:,None]
    drop=edge[:,:,2]-line[:,:,2]
    flat=edge+drop[:,:,None]*side[:,None]
    ideal=planar(flat.reshape(-1,3))
    for j,(a,b) in enumerate(idx):
        top=refs[j,0]+t[j,:,None]*(refs[j,1]-refs[j,0])
        disp=(refs[j,2:]-top[2:])/SCALE
        delta=drop[j,2:]
        # The sign is checked relative to the outward normal on both banks.
        direction=disp@(-side[j,[1,0]])
        ratio=np.linalg.norm(disp,axis=1)/delta
        angle=np.degrees(np.arccos(np.clip(direction/np.linalg.norm(disp,axis=1),-1.,1.)))
        walls.append([j,a,b,*np.round(1000*delta,6),ratio.min(),ratio.max(),angle.max()])
        check(direction.min()>0 and abs(ratio-1.).max()<.004 and angle.max()<.3,'wall orientation')
    return metrics('walls',p[650:],uv[650:],f[520:].astype(int)-650,ideal,details)


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--west',type=Path,default=Path('Saved/Platform/Truss/After'))
    ap.add_argument('--after',type=Path,default=Path('Saved/South/After'))
    ap.add_argument('--out',type=Path,default=Path('Saved/StoneQA/UV'))
    opt=ap.parse_args()
    opt.out.mkdir(parents=True,exist_ok=True)
    changed,walls,details=[],[],[]
    a,_,left,_,west=upper(opt.west,39,changed,details)
    p,n,uv,f,south=upper(opt.after,40,changed,details)
    wall=wall_check(p,n,uv,f,walls,details)
    dist,matching=cKDTree(a).query(p[:650],distance_upper_bound=.001)
    i=np.flatnonzero(np.isfinite(dist))
    j=matching[i]
    check(len(i)==10 and np.array_equal(a[j],p[i]) and np.array_equal(left[j],uv[i]),'tile seam')
    save(opt.out,'BallastUV','part faces max_drift_mm min_projected_ratio max_projected_ratio '
         'max_direction_deg min_slope_ratio max_slope_ratio min_uv_det invalid_uv half_flat half_flipped',
         [west,south,wall])
    save(opt.out,'BallastUVFaces','part face x_m y_m z_m min_projected_ratio max_projected_ratio '
         'max_direction_deg min_slope_ratio max_slope_ratio uv_det half_det',details)
    save(opt.out,'BallastUVEdits','tile vertex x_m y_m z_m old_u old_v u v shifted_mm uv_mm residual_mm',changed)
    save(opt.out,'BallastUVWalls','wall a b right_mm centre_mm left_mm min_ratio max_ratio max_direction_deg',walls)


if __name__=='__main__':
    main()
