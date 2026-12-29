"""Canopy seams, fastening and support checks in P35M. Run after Awning.cpp."""
import argparse
from pathlib import Path
import numpy as np
from Forecourt import arrays,get,save,surface
from StationRegression import EPS,check_pairs
from NorthPlants import check


def audit(before,after,out):
    old,new=[get(path,'city') for path in (before,after)]
    detail=get(after,'detail')
    check(detail==get(before,'detail'),'modified detail')
    glass,_=arrays(new[14])
    origin=glass[96,:3]
    u=glass[97,:3]-origin
    u=u/np.linalg.norm(u)
    normal=np.array([-u[1],u[0],0.])
    def coords(part):
        v,f=arrays(part)
        return ((v[:,:3]-origin)@np.array([u,normal,[0,0,1]]).T*.01)[f]
    added=[]
    indices={}
    for k,a,b in [(2,372,384),(3,1884,1908)]:
        v,f=arrays(new[k])
        start=len(arrays(old[k])[1])
        ids=indices[k]=np.r_[a:b,start:len(f)]
        uv=v[f[ids],6:8]
        check((abs(np.linalg.det(uv[:,1:]-uv[:,:1]))>1.e-10).all(),'UV area')
        added.append(coords(new[k])[ids])
    canopy,legs=added
    together=np.concatenate(added)
    lo,hi=together.min((0,1)),together.max((0,1))
    print('bounds',lo,hi)
    check_pairs(together,together)
    other,allowed=[],[]
    for parts in [new,detail]:
        for k,part in enumerate(parts):
            t=coords(part)
            mask=((t.min(1)<=hi+EPS)&(t.max(1)>=lo-EPS)).all(1)
            if parts is new and k in indices:mask[indices[k]]=False
            other.append(t[mask])
            allowed.extend(parts is new and k==5 and j in (840,841) for j in np.flatnonzero(mask))
    check_pairs(together,np.concatenate(other),np.array(allowed,dtype=bool))
    deck=coords(new[5])[840:842]
    points=np.unique(legs.reshape(-1,3),axis=0)
    rows=[]
    for x in (-1.,3.):
        feet=points[(abs(points[:,2]+.120)<EPS)&(abs(points[:,0]-x)<.09)]
        check(len(feet)==24,'foot outline')
        err=1000*np.array([z-surface(deck,a,b) for a,b,z in feet])
        check(np.max(abs(err))<.02,'foot seating')
        rows.append(['foot',x,1.96,len(feet),max(abs(err))])
        for dx in (-.061,.061):
            for dt in (-.061,.061):
                at=[x+dx,1.96+dt]
                dist=np.linalg.norm(points[:,:2]-at,axis=1)
                contact=points[(abs(dist-.015)<.00005)&(abs(points[:,2]+.108)<EPS)]
                check(len(contact)==12,'washer')
                a=legs[(abs(legs[:,:,2]+.108)<EPS).all(1)]
                err=[1000*(z-surface(a,j,k)) for j,k,z in contact]
                check(np.max(np.abs(err))<.02,'washer seating')
                rows.append(['washer',*at,len(contact),max(np.abs(err))])
        top=points[(abs(points[:,2]-2.6)<EPS)&(abs(points[:,0]-x)<.09)]
        check(len(top)==24,'top plate')
        beam=legs[(abs(legs[:,:,2]-2.6)<EPS).all(1)]
        err=[1000*(z-surface(beam,j,k)) for j,k,z in top]
        check(np.max(np.abs(err))<.02,'cap bearing')
        rows.append(['cap',x,1.96,len(top),max(np.abs(err))])
    print('anchors',sum(r[3] for r in rows),'max mm',max(r[-1] for r in rows))
    save(out,'Seats','part across_m depth_m points max_mm',rows)
    profiles=[]
    for j in range(1,11):
        x=-1.2+j*.4
        for depth in (.2,1.16,2.12):
            mid=surface(canopy,x,depth)
            field=surface(canopy,x+.2,depth)
            crown=(mid-field)*1000
            check(abs(crown-23)<.02 and abs(field-2.830-(2.16-depth)*.064/1.99975)<EPS,'fall')
            profiles.append([x,depth,mid,field,crown])
    save(out,'Folds','across_m depth_m raised_m panel_m rise_mm',profiles)


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    for key in ('before','after','out'):cli.add_argument(key,type=Path)
    opt=cli.parse_args()
    opt.out.mkdir(exist_ok=True,parents=True)
    audit(opt.before,opt.after,opt.out)
