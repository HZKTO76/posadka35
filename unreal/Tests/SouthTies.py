"""P35M surface audit at the stream crossing south of Kharovsk station.
From unreal/, python3 -B Tests/SouthTies.py --out Saved/SouthTies [--after export]
© OpenStreetMap contributors, ODbL 1.0. World metres unless marked.
"""
import argparse
import json
import math
from pathlib import Path

import numpy as np

from CatenaryCheck import save
from KharovskStation import area, clip, cross, plane
from NorthPlants import DATA,check,parts,read
from SleeperEnds import section
from StreamPlants import Surface


RAW=DATA/'meshes'
TIES=np.array([0,351,702,1035,1369,1704])
SPANS=np.array([0,44,88,129,170,211])
RANGES=tuple(zip(TIES[:-1],TIES[1:]))
WORLD=json.loads((DATA/'runtime/world.json').read_bytes())
SHIFT=np.asarray(WORLD['tiles'][40]['center'])*.01
EPS=1.e-9


def compare(a,b):
    """Triangle intersection projected to XY. On each clipped polygon,
    A.z-B.z is linear. Return its extrema and exact negative area."""
    if not len(a) or not len(b):return np.empty((0,6))
    sa,sb=Surface(a),Surface(b)
    hits=sb.tree.query_ball_point((sa.lo+sa.hi)*.5,(sa.hi-sa.lo).max(1)*.5+sb.radius,p=np.inf)
    i=np.repeat(np.arange(len(a)),list(map(len,hits)))
    j=np.hstack(hits).astype(int)
    use=((sa.lo[i]<=sb.hi[j])&(sa.hi[i]>=sb.lo[j])).all(1)
    out=[]
    aa=a.tolist()
    bb=b.tolist()
    for k,l in zip(i[use],j[use]):
        u=aa[k]
        q=bb[l]
        sign=math.copysign(1.,cross(*u))
        for r,s in zip(u,u[1:]+u[:1]):
            q=clip(q,lambda p:sign*cross(r,s,p))
            if not q:break
        size=area(q)
        if size<EPS:continue
        z=plane(u)
        h=[z(p)-p[2] for p in q]
        low,high=min(h),max(h)
        neg=size if high<0 else (area(clip(q,lambda p:p[2]-z(p))) if low<0 else 0.)
        out.append((k,l,size,low,high,neg))
    return np.array(out).reshape(-1,6)


def aggregate(data,ids,n):
    lo=np.full(n,np.inf)
    hi=-lo
    np.minimum.at(lo,ids,data[:,3])
    np.maximum.at(hi,ids,data[:,4])
    total,neg=[np.bincount(ids,data[:,k],minlength=n) for k in (2,5)]
    return total,lo,hi,neg


def neighbours(west=None):
    layers={63:[],75:[],78:[]}
    for j,tile in enumerate(WORLD['tiles']):
        off=np.asarray(tile['center'])*.01-SHIFT
        if not tile['mesh'] or abs(off).max()>520:continue
        folder=west if j==39 and west else RAW
        for mi,v,f in parts(folder/(tile['mesh']+'.p35')):
            if mi not in layers or (j==40 and mi==75):continue
            q=v[f]+off
            use=(q[:,:,0].min(1)<180)&(q[:,:,0].max(1)>-180)
            use&=(q[:,:,1].min(1)<70)&(q[:,:,1].max(1)>-155)
            layers[mi].append(q[use])
    return {mi:np.concatenate(blocks) for mi,blocks in layers.items()}


def pair(q):
    """Recover the crown triangles and the actual lower edges of each wall."""
    x=q.reshape(-1,6,3,3)
    top=x[:,:2]
    ends=x[:,[4,2,2,4],[1,0,1,0]]
    base=ends[:,[[0,1,2],[0,2,3]]]
    check(np.max(abs(top[:,:,:,:2]-base[:,:,:,:2]))<.00002,'rail plan')
    check(np.min(top[:,:,:,2]-base[:,:,:,2])>.01,'rail height')
    return top.reshape(-1,3,3),base.reshape(-1,3,3)


def stream(folder):
    water=[]
    files=sorted(folder.glob('detail_*.p35'))
    for file in files:
        idx=int(file.stem.split('_')[1])
        off=np.asarray(WORLD['tiles'][idx]['center'])*.01-SHIFT
        for mi,v,f in parts(file):
            if mi==167:water.append(v[f]+off)
    check(len(water)==16,'StreamFit required')
    return np.concatenate(water)


def grouped(data,faces=2,column=0):
    return aggregate(data,data[:,column].astype(int)//faces,TIES[-1])


def summary(out,stage,name,layer,data):
    row=[stage,name,layer,len(data),data[:,2].sum(),data[:,5].sum()]
    row.extend([data[:,3].min()*1000,data[:,4].max()*1000] if len(data) else ['',''])
    print(*row,flush=True)
    out.append(row)


def sleepers(path,new):
    v,n,uv,f=section(path,76)
    n_tie=TIES[-1]
    a=v[:n_tie*12].reshape(-1,12,3)
    top=a[:,8:12]
    bot=a[:,[5,0,1,4]]
    old=section(RAW/'detail_40.p35',76)[0].reshape(-1,12,3)[:,8:]
    check(np.array_equal(bot[:,:,:2],old[:,:,:2]),'sleeper footprint')
    check(np.max(np.ptp(top[:,:,2],axis=1))<1.e-6,'tilted tie top')
    keep=f[:6*n_tie].reshape(-1,6,3)
    check(np.array_equal(v[keep[:,4:6]],top[:,[[0,1,2],[0,2,3]]]),'tie top faces')
    crown=v[keep[:,4:6]]
    if new:
        extra=f[6*n_tie:].reshape(n_tie,12,3)
        crown=np.concatenate((crown,v[extra[:,[6,7,10,11]]]),axis=1)
        points=v[np.concatenate((keep,extra),axis=1)]
        norms=np.cross(points[:,:,2]-points[:,:,0],points[:,:,1]-points[:,:,0])
        size=np.linalg.norm(norms,axis=2)
        check(size.min()>1.e-6 and
              np.min((norms[:,:,None]*n[np.concatenate((keep,extra),axis=1)]).sum(3)/size[:,:,None])>.99,
              'tie normals')
        check(np.max(abs(np.linalg.norm(top[:,:,:2]-old[:,:,:2],axis=2)-.014))<.00002,'bevel')
        _,idx=np.unique(points.reshape(-1,3),axis=0,return_inverse=True)
        idx=idx.reshape(points.shape[:-1])
        edge=np.stack((idx,np.roll(idx,-1,axis=2)),axis=3).reshape(-1,2)
        _,rev,count=np.unique(np.sort(edge,axis=1),axis=0,return_inverse=True,return_counts=True)
        border=count[rev].reshape(idx.shape)==1
        check(count.max()==2 and np.all(border.sum((1,2))==4) and
              len(np.unique(edge,axis=0))==len(edge),'split end or nonmanifold tie')
        rim=points[border].reshape(-1,4,3)
        check(np.max(np.min(np.linalg.norm(rim[:,:,None]-bot[:,None],axis=3),axis=2))<1.e-6,
              'boundary above sleeper base')
    return top,bot,crown.reshape(-1,3,3),bot[:,[[0,1,2],[0,2,3]]].reshape(-1,3,3)


def rail_geometry(path,west,terrain,stage,grades):
    v,_,_,g=section(path,71)
    rails=v[g]
    ov,_,_,og=section(RAW/path.name,71)
    check(np.array_equal(g,og) and np.array_equal(ov[:,:2],v[:,:2]),'rail XY and order')
    head,base=pair(rails)
    extra=[]
    for j,k in [(39,96),(56,0)]:
        off=np.asarray(WORLD['tiles'][j]['center'])*.01-SHIFT
        name='city_%d.p35'%j
        r,_,_,s=section(RAW/name,71)
        original=r[s[k:]]
        if j==39 and west:
            updated,_,_,f=section(west/name,71)
            # Last span of every western line. Only these face ranges can reach tile 40.
            for e in (44,88,132,176,220):
                start=k+(e-1)*12
                check(np.array_equal(updated[f[start:start+12]],r[s[start:start+12]]),'west splice')
        extra.append(pair(original+off))
    web=np.concatenate((head,extra[0][0],extra[1][0]))
    foot=np.concatenate((base,extra[0][1],extra[1][1]))
    # All four rail corners at each end. Old elevations follow MI78 at the centre.
    c=rails.reshape(-1,2,6,3,3)
    p=c[:,:,[0,0,0,1],[0,1,2,2]].reshape(-1,2,2,2,3).mean((1,3))
    z=terrain.height(p[:,:,:2].reshape(-1,2)).reshape(-1,2)
    d=(p[:,:,2]-z)*1000
    check(np.isfinite(z).all(),'missing terrain')
    if stage=='before':
        check(abs(d-560).max()<.01,'rail reference')
        print('max rail reference residual mm',abs(d-560).max())
    slope=1000*np.diff(p[:,:,2],axis=1).ravel()/np.linalg.norm(p[:,1,:2]-p[:,0,:2],axis=1)
    for i,(j,k) in enumerate(zip(SPANS[:-1],SPANS[1:])):
        check(abs(p[j+1:k,0]-p[j:k-1,1]).max()<.00005,'rail discontinuity')
        for h in range(j,k):
            grades.append([stage,i,h-j,12*h,*(p[h,0]+SHIFT),*(p[h,1]+SHIFT),*d[h],slope[h]])
    return web,foot,head,slope


def contacts(upper,top,web,foot):
    hi=compare(web,upper)
    lo=compare(foot,upper)
    check(np.array_equal(hi[:,:2],lo[:,:2]),'lower rim projection')
    ids=hi[:,1].astype(int)//(len(upper)//len(top))
    delta=web[hi[:,0].astype(int)].mean(1)[:,:2]-top[ids,:,:2].mean(1)
    side=(delta*(top[ids,0,:2]-top[ids,3,:2])).sum(1)>0
    key=2*ids+side.astype(int)
    cover,hlo,hhi,_=aggregate(hi,key,len(top)*2)
    _,flo,fhi,_=aggregate(lo,key,len(top)*2)
    missing=cover==0
    check(np.array_equal(np.flatnonzero(missing)[::2]//2,[1033,1034,1367,1368,1702,1703]) and
          missing.sum()==12 and np.max(abs(cover[~missing]-.0168))<.00002,'bilateral rail overlap')
    return [v.reshape(-1,2) for v in (cover,hlo,hhi,flo,fhi)]


def analyse(folder,m,terrain,west,stage,reports):
    tracks,rows,grades,layers=reports
    city=folder/'city_40.p35'
    detail=folder/'detail_40.p35'
    top,bot,upper,bottom=sleepers(detail,stage=='after')
    p=top.mean(1)
    ground=(p[:,2]-terrain.height(p[:,:2]))*1000
    if stage=='before':check(abs(ground-420).max()<.01,'sleeper reference')
    v,_,_,f=section(city,75)
    own=v[f[:520]]
    bed=np.concatenate((own,m[75]))
    # Old and new shoulders must share exactly the same plan and elevation
    # at the slab ends and duplicate vertices at all interior joins.
    before=section(RAW/city.name,75)[0].reshape(-1,10,3)
    spans=v[:650].reshape(-1,10,3)
    left,right=[0,1,4,6,8],[2,3,5,7,9]
    for a,b in ((0,33),(33,65)):
        check(np.array_equal(before[a,left],spans[a,left]) and
              np.array_equal(before[b-1,right],spans[b-1,right]) and
              np.array_equal(spans[a:b-1,right],spans[a+1:b,left]),'open ballast seam')
    if stage=='before':
        z=(v[:,2]-terrain.height(v[:,:2])).reshape(-1,10)*1000
        expected=np.tile([0,320,0,320,340,340,320,320,0,0],(65,1))
        expected[33:,4:6]=330
        check(abs(z-expected).max()<.01,'ballast reference')
        print('max terrain residuals mm, sleepers/ballast',abs(ground-420).max(),abs(z-expected).max())
    web,foot,head,slope=rail_geometry(city,west,terrain,stage,grades)
    data=compare(upper,bed)
    size,depth,peak,hidden=grouped(data,len(upper)//len(top))
    summary(layers,stage,'ties',75,data)
    under,low,gap,embedded=grouped(compare(bottom,bed))
    hung=under-embedded
    for tri,coverage in ((upper,size),(bottom,under)):
        # The bevel can move a vertex laterally by a few microns after float32
        # rounding. Compare against each surface's own projected triangle area.
        area2=abs(np.cross(tri[:,1]-tri[:,0],tri[:,2]-tri[:,0])[:,2])
        exact=.5*area2.reshape(len(top),-1).sum(1)
        check(abs(exact-coverage).max()<1.e-7 and abs(exact-.624).max()<.0001,'ballast coverage')
    cover,hlo,hhi,flo,fhi=contacts(upper,top,web,foot)
    for i,(j,k) in enumerate(RANGES):
        g=slice(j,k)
        sl=slope[SPANS[i]:SPANS[i+1]]
        r=[stage,i,k-j,int((hung[g]>1.e-6).sum()),int((low[g]>0).sum()),
           int((hidden[g]>1.e-6).sum()),int((peak[g]<0).sum()),hung[g].sum(),hidden[g].sum(),
           1000*depth[g].min(),1000*peak[g].max(),1000*gap[g].max(),
           1000*hlo[g].min(),1000*hhi[g].max(),1000*fhi[g].max(),int((fhi[g]>0).sum()),
           int((hlo[g]<0).sum()),int((cover[g]==0).sum()),sl.min(),sl.max()]
        print(*r,flush=True)
        tracks.append(r)
        for h in range(j,k):
            sides=[]
            for side in (0,1):
                s=h,side
                sides.extend([cover[s],1000*hlo[s],1000*hhi[s],1000*fhi[s]] if cover[s] else [0,'','',''])
            rows.append([stage,i,h,6*h+4,*(p[h]+SHIFT),ground[h],1000*depth[h],1000*peak[h],
                         1000*gap[h],hidden[h],hung[h],*sides])
    for mi in (75,63,78,167):
        for name,q in [('rails',head),('ties',upper),('bed',own)]:
            if mi==75 and name!='rails':continue
            data=compare(q,bed if mi==75 else m[mi])
            summary(layers,stage,name,mi,data)
    return hung,hidden,gap,hlo,hhi,fhi


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--after',type=Path)
    ap.add_argument('--west',type=Path)
    ap.add_argument('--stream',type=Path,default=Path('Saved/StreamVerify/After'))
    ap.add_argument('--out',type=Path,default=Path('Saved/SouthTies'))
    args=ap.parse_args()
    args.out.mkdir(exist_ok=True,parents=True)
    m=neighbours(args.west)
    m[167]=stream(args.stream)
    terrain=Surface(m[78])
    reports=([],[],[],[])
    old=analyse(RAW,m,terrain,args.west,'before',reports)
    if args.after:
        # Water and road/terrain are separate passes. Reject a displacement of
        # the reference layers even if all projected clearances still pass.
        for name,source,check_mi in [('detail_40.p35',args.stream,(167,)),
                                     ('city_40.p35',RAW,(63,78))]:
            before=[r for r in read(source/name) if r[0] in check_mi]
            after=[r for r in read(args.after/name) if r[0] in check_mi]
            check(len(before)==len(check_mi) and before==after,'displaced '+name)
        new=analyse(args.after,m,terrain,args.west,'after',reports)
    tracks,rows,grades,layers=reports
    save(args.out,'SouthTracks','stage track ties open_base floating covered buried hung_m2 hidden_m2 '
         'top_min_mm top_max_mm base_max_mm head_min_mm head_max_mm foot_max_mm foot_gap head_hidden '
         'missing_rails grade_min_per_mille grade_max_per_mille',tracks)
    save(args.out,'SouthSeats','stage track sleeper face x_m y_m z_m top_minus_terrain_mm '
         'top_min_mm top_max_mm base_max_mm hidden_m2 hung_m2 area0_m2 head0_min_mm head0_max_mm foot0_max_mm '
         'area1_m2 head1_min_mm head1_max_mm foot1_max_mm',rows)
    save(args.out,'SouthGrades','stage track span face x0_m y0_m z0_m x1_m y1_m z1_m '
         'head0_minus_terrain_mm head1_minus_terrain_mm grade_per_mille',grades)
    save(args.out,'SouthLayers','stage surface mi pairs area_m2 hidden_m2 low_mm high_mm',layers)
    check((old[0]>1.e-6).sum()==654 and (old[1]>1.e-6).sum()==50,'original tie faults')
    if args.after:
        check(new[2].max()<0 and new[3].min()>0 and new[5].max()<0,'exposed bottom or rail contact')
        check(new[1].sum()<1.e-6,'buried tie area')
        # At most 20 per mille on these game links. This regression bound
        # does not assert the track alignment was surveyed in the field.
        check(all(abs(row[-1])<20 for row in grades if row[0]=='after'),'steep rail chord')
        for name,slot,mi,pairs,total,buried,lo,hi in layers:
            if name=='after' and (mi==167 or (mi==75 and slot=='rails')):
                check(total>0 and lo>0,'water or head clearance')
            if mi==63:check(total==0,'road crossing')


if __name__=='__main__':
    main()
