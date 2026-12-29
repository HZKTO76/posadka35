"""Rail-section fit from actual P35M near Kharovskaya.
python3 -B Tests/RailSection.py --before Saved/RailSurvey/After --out Saved/RailSection
Coordinates are tile-local metres. © OpenStreetMap contributors, ODbL 1.0.
"""
import argparse
import hashlib
from pathlib import Path

import numpy as np
from scipy.spatial import cKDTree

from NorthPlants import check, write
from SleeperEnds import section
from StationRegression import classify


def candidates(a,b,same=False):
    # Segment AABB, conservative infinity-norm radius for asymmetric parts.
    low,high=b.min(1),b.max(1)
    tree=cKDTree((low+high)*.5)
    radius=(high-low).max()*.5+.000025
    for start in range(0,len(a),256):
        p=a[start:start+256]
        lo,hi=p.min(1),p.max(1)
        hits=tree.query_ball_point((lo+hi)*.5,(hi-lo).max(1)*.5+radius,p=np.inf)
        i=np.repeat(np.arange(len(lo)),list(map(len,hits)))
        j=np.hstack(hits).astype(int)
        use=((lo[i]<=high[j]+.000025)&(hi[i]>=low[j]-.000025)).all(1)
        if same:use &= i+start<j
        if use.any():yield np.c_[start+i[use],j[use]]


def pairs(name,a,b,same=False):
    rows=np.concatenate(list(candidates(a,b,same)))
    counts=np.zeros(3,dtype=int)
    for chunk in np.array_split(rows,len(rows)//30000+1):
        i,j=chunk.T
        hit,cut,overlap=classify(a[i],b[j])
        counts += [hit.sum(),cut.sum(),overlap.sum()]
    print(name,len(rows),*counts,flush=True)
    check(not counts[1:].any(),name+' crosses or overlays')
    return [name,len(rows),*counts]


def normals(t):
    return np.cross(t[:,2]-t[:,0],t[:,1]-t[:,0])


def rounding(name,t,n):
    base=normals(t)
    magnitude=np.linalg.norm(base,axis=1)
    check(magnitude.min()>1.e-7 and np.min((n*base[:,None]).sum(2)/magnitude[:,None])>.95,name+' normal')
    print(name,'min cm2',magnitude.min()*5000)
    for mm in (10.,5.,2.5,1.25,.625,.3125):
        for key,fn in [('even',np.rint),('up',lambda p:np.floor(p+.5))]:
            stepped=normals(fn(t*(1000/mm))*(mm*.001))
            dot=(stepped*base).sum(1)
            if mm<=1.25:check(np.min(dot)>0.,'rounding instability')
            yield [name,mm,key,(dot==0).sum(),(dot<0).sum()]


def fit(out,rails,profile,plates):
    # Added flange sections have 321 spans alternating the seats with free gaps.
    # First and last seats end at a splice. 154 of 161 seats have steel backing.
    rows=[]
    for i in range(2):
        for j in range(2):
            block=profile[i,j]
            heads=rails[i,15:35,j]
            seat=plates[i,:,1-j]
            # Two unmodified corners per end describe a 335 mm line across the plate.
            ends=seat[:,[2,0],:2].copy()
            ends[:,:,:,2]=seat[:,0,None,None,2,2]
            along=ends[:,:,1]-ends[:,:,0]
            along/=np.linalg.norm(along,axis=2,keepdims=True)
            eye=ends.mean(2)
            support=2*(i+1+np.arange(154))
            corners=[]
            lip=[]
            seams=[]
            for side in range(2):
                start=side*3349
                cheeks=block[start:start+120].reshape(20,6,3,3)
                # Original side-wall bottom vertices against the new shoulder.
                line=heads[:,4 if side==0 else 2,:2]
                if side==0:line=line[:,::-1]
                points=cheeks[:,:2].reshape(20,6,3)
                seams.append(np.linalg.norm(line[:,:,None]-points[:,None],axis=3).min(2).max()*1000)
                edge=block[start+120:start+2688].reshape(321,8,3,3)[support,6:8]
                # The first two corners of either edge quad can be reversed by winding.
                points=edge.reshape(len(seat),6,3)
                low=points[:,:,2].min(1)
                selected=np.abs(points[:,:,2]-low[:,None])<.000001
                gap=points[:,None,:,:]-eye[:,:,None,:]
                dist=np.linalg.norm(gap,axis=3)
                choose=np.argmin(np.where(selected[:,None],dist,np.inf),axis=2)
                witness=gap[np.arange(len(seat))[:,None],np.arange(2),choose]
                error=np.abs((witness*along).sum(2))
                check(np.max(np.abs(error-.075))<.00004,'foot width')
                offset=witness-(witness*along).sum(2)[:,:,None]*along
                corners.append(np.linalg.norm(offset,axis=2).max(1))
                # Under the toe the outside edge is in contact, with an open underside
                # over the bearing area. Outside the foot a sloped return clears it.
                toe=seat[:,44 if side==0 else 14,:2,2]
                lip.append(np.abs(toe-points[:,:,2].max(1)[:,None]).max(1))
            pads=np.maximum(*corners)*1000
            toe_mm=np.maximum(*lip)*1000
            check(max(seams)<.03 and pads.max()<.03 and toe_mm.max()<.001,'contact tolerance')
            print('track',i,'rail',j,'shoulder, base, clamp max error mm',max(seams),pads.max(),toe_mm.max())
            for slot in range(len(seat)):
                rows.append([i,j,slot,round(max(seams),6),round(pads[slot],6),round(toe_mm[slot],6)])
    write(out/'Seats.csv','track rail station seam_worst_mm seat_max_mm clamp_max_mm',rows)


def main(opt):
    out=opt.out
    after=out/'After'
    fields=[]
    for mesh,mi,added in [('city_39',71,28072),('detail_39',1,9856)]:
        v,n,uv,f=section(after/(mesh+'.p35'),mi)
        b,m,tex,g=section(opt.before/(mesh+'.p35'),mi)
        check(len(f)==len(g)+added and np.array_equal(f[:len(g)],g),'input indices changed')
        print(mesh,len(b),len(v),len(g),len(f),hashlib.sha256((after/(mesh+'.p35')).read_bytes()).hexdigest())
        if mi==71:
            rails=v[f[96:2736]].reshape(5,44,2,6,3,3)
            original=b[g[96:2736]].reshape(rails.shape)
            check(np.array_equal(rails[:,:,:,:2],original[:,:,:,:2]),'top face changed')
            check(np.array_equal(rails[2:],original[2:]),'inactive track changed')
            profile=v[f[2736:]].reshape(2,2,7018,3,3)
            check(np.allclose(v[:192],b[:192],atol=0.,rtol=0.),'unrelated metal changed')
        else:
            plates=v[f[698:41354]].reshape(2,154,2,66,3,3)
            old=b[g[698:41354]].reshape(plates.shape)
            keep=np.r_[0:10,18:38,46:66]
            check(np.array_equal(plates[:,:,:,keep],old[:,:,:,keep]),'plate, cap or bolt moved')
            fixtures=np.concatenate([plates.reshape(-1,3,3),v[f[41426:]]])
        changed=np.flatnonzero(np.any(v[f[:len(g)]]!=b[g],axis=(1,2)))
        tested=f[np.r_[changed,len(g):len(f)]]
        fields.extend(rounding(mesh,v[tested],n[tested]))
    write(out/'RailRounding.csv','tile step_mm rounding collapsed reversed',fields)
    fit(out,rails,profile,plates)
    v,_,_,f=section(after/'detail_39.p35',76)
    ties=v[np.concatenate([f[154:10678],f[11088:]])]
    group=profile.reshape(-1,3,3)
    stats=[pairs('mounts',group,fixtures),pairs('ties',group,ties)]
    for k,rail in enumerate(profile.reshape(4,7018,3,3)):
        stats.append(pairs('self'+str(k),rail,rail,True))
    write(out/'RailContacts.csv','test candidates touched penetrating coplanar',stats)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--before',type=Path,default=Path('Saved/RailSurvey/After'))
    parser.add_argument('--out',type=Path,default=Path('Saved/RailSection'))
    main(parser.parse_args())
