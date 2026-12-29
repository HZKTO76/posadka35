"""City entrance glazing, frame and handles in the actual station exports.
Run from unreal/ after TownDoor.cpp. Excludes the unchanged glass backing.
"""
import argparse
from pathlib import Path
import numpy as np
from PIL import Image
from Forecourt import arrays,get,save
from NorthPlants import DATA,check
from StationRegression import check_pairs
from SpruceMaterial import Import


def atlas(glass,out):
    Import.setUpClass()
    street=set()
    roads,land=Import.m['outdoor_indices'](DATA,Import.rows,street)
    check(84 not in street and 68 in street and {84,68}.isdisjoint(land) and {84,68}.isdisjoint(roads),'graph')
    t=np.array(Image.open(DATA/'textures'/(Import.rows[84]['base']+'.png'))).astype(int)
    check(t.shape==(320,512,4),'atlas')
    rows=[]
    for name,pane in zip(('left','right','transom'),glass.reshape(3,4,-1)):
        uv=pane[:,6:8]
        check(np.max(abs(uv[0]+uv[2]-uv[1]-uv[3]))<1.e-6,'diagonal shear')
        w,h=np.linalg.norm(np.diff(pane[:3,:3],axis=0),axis=1)*.01
        check(np.max(abs(np.array([w,h])-([1.8,.32] if name=='transom' else [.735,1.13])))<.00004,'size')
        bounds=uv[[0,2]]*[512,320]
        lod=[]
        for k in range(5):
            scale=2**k
            lo=(np.floor(bounds.min(0)/scale-.5)*scale).astype(int)
            hi=((1+np.ceil(bounds.max(0)/scale-.5))*scale).astype(int)
            check((lo>=0).all() and (hi<=[512,320]).all(),'outside atlas')
            box=t[lo[1]:hi[1],lo[0]:hi[0],:3]
            peak=int(np.ptp(box,axis=1).max())
            check(peak<=1 and np.max(np.abs(np.diff(box,axis=0)))<=2,'edge or stripe')
            lod.append(peak)
        rows.append([name,w,h,*uv[0],*uv[2],*lod])
    save(out,'Panes','pane w_m h_m u0 v_bottom u1 v_top max_l0 max_l1 max_l2 max_l3 max_l4',rows)


def audit(before,after,out):
    old,new=[get(d,'city') for d in (before,after)]
    other=[]
    allowed=[]
    added=[]
    changed={2:(336,360),3:(1644,1662),14:(0,0)}
    glass,_=arrays(new[14])
    atlas(glass[180:],out)
    origin=glass[96,:3]
    u=glass[97,:3]-origin
    u=u/np.linalg.norm(u)
    n=np.array([-u[1],u[0],0.])
    def xyz(v):
        return (v[:,:3]-origin)@np.array([u,n,[0,0,1]]).T*.01
    for k,part in enumerate(new):
        v,f=arrays(part)
        t=xyz(v)[f]
        mask=np.zeros(len(f),bool)
        if k in changed:
            _,base=arrays(old[k])
            a,b=changed[k]
            mask[a:b]=True
            mask[len(base):]=True
            uv=v[f[mask],6:8]
            check((abs(np.linalg.det(uv[:,1:]-uv[:,:1]))>1.e-10).all(),'zero area UV')
            if k==2:
                col=512*uv[:,:,0]
                check(col.min()>=21 and col.max()<29,'hardware samples a corrugated ridge')
            added.append(t[mask])
        elif part!=old[k]:raise ValueError(('extra change',k))
        local=(~mask)&(t.min(1)<=[2.01,.3,2.61]).all(1)&(t.max(1)>=[-.01,0.,-.01]).all(1)
        other.append(t[local])
        allowed.extend(k==13 and i in {935,936,937,938,939,940,941,942} for i in np.flatnonzero(local))
    check(get(before,'detail')==get(after,'detail'),'altered detail')
    for part in get(after,'detail'):
        v,f=arrays(part)
        t=xyz(v)[f]
        mask=(t.min(1)<=[2.01,.3,2.61]).all(1)&(t.max(1)>=[-.01,0.,-.01]).all(1)
        other.append(t[mask])
        allowed.extend([False]*int(mask.sum()))
    print('Frame envelope',added[1].min((0,1)),added[1].max((0,1)))
    check(np.max(abs(added[2][:,:,1]-.06))<.00003,'pane depth')
    all_new=np.concatenate(added)
    check_pairs(all_new,all_new)
    check_pairs(all_new,np.concatenate(other),np.array(allowed))
    # Use the actual screw plate rings. Before, the two blocks missed both stiles.
    mounts=[]
    for state,part in [('before',old[2]),('after',new[2])]:
        v,f=arrays(part)
        tri=xyz(v)[f]
        if state=='before':
            v,f=arrays(old[3])
            frame=xyz(v)[f]
            for j,side in [(336,1650),(348,1658)]:
                pts=tri[j:j+12].reshape(-1,3)
                jamb=frame[side:side+2].reshape(-1,3)
                check(jamb[:,2].min()<pts[:,2].min()<pts[:,2].max()<jamb[:,2].max(),'height')
                gap=1000*np.hypot(jamb[:,0].min()-pts[:,0].max(),pts[:,1].min()-jamb[:,1].max())
                check(abs(gap-71.06)<.05,'old corner clearance')
                mounts.append([state,np.mean(pts[:,0]),np.mean(pts[:,2]),gap])
        else:
            points=np.unique(added[0].reshape(-1,3),axis=0)
            for x in (.955,1.045):
                for z in (.9,1.14):
                    r=np.linalg.norm(points[:,[0,2]]-[x,z],axis=1)
                    sel=points[(abs(r-.021)<.00004)&(points[:,1]<.071)]
                    check(len(sel)==16,'missing washer')
                    gap=1000*np.max(abs(sel[:,1]-.068))
                    check(gap<.04,'floating handle')
                    mounts.append([state,x,z,gap])
    print('Mounts',mounts)
    save(out,'Pulls','stage x_m z_m offset_mm',mounts)


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    for key in ('before','after','out'):cli.add_argument(key,type=Path)
    opt=cli.parse_args()
    opt.out.mkdir(parents=True,exist_ok=True)
    audit(opt.before,opt.after,opt.out)
