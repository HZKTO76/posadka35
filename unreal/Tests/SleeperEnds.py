"""P35M rail ties, all map tiles. Metres unless marked. © OpenStreetMap contributors, ODbL 1.0.
python3 -B Tests/SleeperEnds.py --before Saved/DoorKit/Combined/After --out Saved/RailSurvey
"""
import argparse
import hashlib
import json
import math
from pathlib import Path

import numpy as np

from KharovskStation import area, clip, cross, overlap
from NorthPlants import DATA, check, parts, read, write
from StreamPlants import Surface


def source(world):
    beds=[]
    network={}
    for j,tile in enumerate(world['tiles']):
        shift=np.asarray(tile['center'])*.01
        for key in ('mesh','deco'):
            if not tile[key]:continue
            for mi,v,f in parts(DATA/'meshes'/(tile[key]+'.p35')):
                if mi==75 and key=='mesh':
                    beds.append(v[f]+shift)
                if mi!=76:continue
                # Identify the top triangles by the two spans and test both side walls.
                a,b,c=v[f[::2]].transpose(1,0,2)
                rows=np.flatnonzero((abs(np.linalg.norm(a-b,axis=1)-.24)<.001)&
                                    (abs(np.linalg.norm(c-b,axis=1)-2.60)<.001))*2
                if not len(rows):continue
                check(key=='deco' and j not in network and np.all(np.diff(rows)==6),'non-contiguous sleeper range')
                blocks=f[rows[:,None]+np.arange(-4,2)]
                shape=blocks-blocks[:,0,0,None,None]
                check(np.all(shape==[[0,1,2],[0,2,3],[4,5,6],[4,6,7],[8,9,10],[8,10,11]]),'sleeper indices')
                p=v[blocks[:,0,0,None]+np.arange(12)]
                check(np.max(abs(p[:,[6,3,2,7]]-p[:,8:]))<.00002,'displaced corners')
                check(np.max(abs(p[:,2,2]-p[:,0,2]-.12))<.00002,'side height')
                network[j]=(rows,p[:,8:]+shift)
    check(len(network)==18 and sum(len(k) for k,t in network.values())==10360,'map sleeper inventory')
    return Surface(np.concatenate(beds)),network


def profile(surface,planks):
    # Clip the original planar ballast triangles to each four-sided footprint.
    # Overlap or missing area is reported separately. Heights are linear on each polygon.
    candidates=surface.tree.query_ball_point(planks[:,:,:2].mean(1),surface.radius+1.32,p=np.inf)
    values=[]
    for tied,group in zip(planks,candidates):
        q=tied.tolist()
        sign=math.copysign(1.,cross(*q[:3]))
        h=q[0][2]
        total=above=unsupported=0.
        lo,hi=math.inf,-math.inf
        for i in group:
            poly=surface.t[i].tolist()
            for a,b in zip(q,q[1:]+q[:1]):
                poly=clip(poly,lambda p:sign*cross(a,b,p))
                if not poly:break
            extent=area(poly)
            if extent<1.e-9:continue
            total+=extent
            above+=area(clip(poly,lambda p:p[2]-h))
            unsupported+=area(clip(poly,lambda p:h-.12-p[2]))
            lo=min(lo,min(h-p[2] for p in poly))
            hi=max(hi,max(h-p[2] for p in poly))
        values.append((area(q),total,above,unsupported,lo,hi))
    return np.array(values)


def survey(out,surface,network):
    summary=[]
    events=[]
    for j,(indices,p) in network.items():
        size,cover,above,hung,lo,hi=profile(surface,p).T
        good=abs(size-cover)<.000001
        buried=(above>.000001)&good
        open_base=(hung>.000001)&good
        all_above=(lo>.12)&good
        all_below=(hi<0.)&good
        summary.append([j,len(indices),indices[0],indices[-1],good.sum(),(size-cover>.000001).sum(),
                        (cover-size>.000001).sum(),open_base.sum(),all_above.sum(),buried.sum(),
                        all_below.sum(),round(hung[good].sum(),5),round(above[good].sum(),5),
                        round(lo[good].min()*1000,4),round(hi[good].max()*1000,4)])
        for i in np.where(open_base|buried|~good)[0]:
            events.append([j,indices[i],*p[i].mean(0).round(5),round(cover[i]-size[i],7),
                           round(lo[i]*1000,4),round(hi[i]*1000,4),round(hung[i],7),round(above[i],7)])
        if j==39:
            check(good.all() and open_base.sum()==582 and buried.sum()==2,'station support changed')
            check(hi.max()<.195 and len(indices)==1754 and indices[0]==158,'station envelope')
            print('detail_39 total footprint area',size.sum(),'over 120 mm',hung.sum(),'over top',above.sum(),
                  'depth range mm',lo.min()*1000,hi.max()*1000)
        if j==40:check(all_above.sum()==20 and all_below.sum()==6,'adjacent track profile changed')
    write(out/'RailInventory.csv','tile ties first_top last_top matched short excess over_120mm '
          'entirely_above partially_buried entirely_buried over_120mm_m2 over_top_m2 min_depth_mm max_depth_mm',summary)
    write(out/'RailWitness.csv','tile face x_m y_m z_m area_error_m2 min_depth_mm max_depth_mm over_120mm_m2 over_top_m2',events)


def section(file,mi):
    _,v,f=next(row for row in read(file) if row[0]==mi)
    pts=np.frombuffer(v,'<f4').reshape(-1,9)[:,:8].astype(float)
    return pts[:,:3]*.01,pts[:,3:6],pts[:,6:8],np.frombuffer(f,'<u4').reshape(-1,3)


def fasteners(stage,folder):
    p,_,_,f=section(folder/'detail_39.p35',1)
    plates=p[f[698:698+66*616]].reshape(616,66,3,3)[:,:10].reshape(616,30,3)
    minimum,maximum=plates.min(1),plates.max(1)
    eye=.5*(minimum[:,:2]+maximum[:,:2])
    v,_,_,f=section(folder/'detail_39.p35',76)
    support=Surface(v[f[154:154+6*1754]]).height(eye)
    v,_,_,f=section(folder/'city_39.p35',71)
    head=Surface(v[f[96:]]).height(eye)
    seat=(minimum[:,2]-support)*1000
    depth=(head-maximum[:,2])*1000
    check(np.max(abs(seat+6.))<.001 and np.isfinite(depth).all(),'mount to sleeper')
    print(stage,'plate minus tie mm',seat.min(),seat.max(),'head minus plate mm',depth.min(),depth.max())
    return [[stage,j,round(s,5),round(d,5)] for j,(s,d) in enumerate(zip(seat,depth))]


def geometry(out,before,after,world,surface,network):
    rows,p=network[39]
    shift=np.asarray(world['tiles'][39]['center'])*.01
    old=before/'detail_39.p35'
    new=after/'detail_39.p35'
    prior=list(read(old))
    final=list(read(new))
    check(len(prior)==len(final)==26 and all(s==t for k,(s,t) in enumerate(zip(prior,final)) if k!=4),'other section')
    a,b=prior[4],final[4]
    left,right=308*36,(308+12*1754)*36
    check(b[1][:left]==a[1][:left] and b[1][right:len(a[1])]==a[1][right:] and b[2].startswith(a[2]),'non-tie data')
    check((before/'city_39.p35').read_bytes()==(after/'city_39.p35').read_bytes(),'station changed')
    v,n,uv,f=section(new,76)
    ties=f[154:154+1754*6].reshape(-1,6,3)
    faces=np.concatenate([ties,f[11088:].reshape(-1,12,3)],axis=1)
    points=v[faces]
    check(len(v)==57256 and len(f)==32136 and len(faces)==1754,'cost')
    check(np.allclose(points[:,:,0,2][:,4],p[:,0,2],atol=.000001,rtol=0.),'top height')
    normal=np.cross(points[:,:,2]-points[:,:,0],points[:,:,1]-points[:,:,0])
    area2=np.linalg.norm(normal,axis=2)
    check(area2.min()>.0025 and np.min((normal[:,:,None,:]*n[faces]).sum(3)/area2[:,:,None])>.9999,'normal or area')
    ta,tb,tc=uv[faces].transpose(2,0,1,3)
    tex=np.abs(np.linalg.det(np.stack([ta-tc,tb-tc],axis=2)))
    check(tex.min()>.00001,'collapsed UV')
    print('min area cm2',area2.min()*5000.,'min UV area',tex.min()*.5)
    # Weld only identical positions. Each tie must be closed down to the four buried bottom edges.
    _,index=np.unique(points.reshape(-1,3),axis=0,return_inverse=True)
    index=index.reshape(faces.shape)
    edges=np.stack([index,np.roll(index,-1,axis=-1)],axis=-1).reshape(-1,2)
    _,inverse,cnt=np.unique(np.sort(edges,axis=1),axis=0,return_counts=True,return_inverse=True)
    counts=cnt[inverse].reshape(faces.shape)
    checks=np.where(counts==1)
    check(cnt.max()==2 and np.all((counts==1).sum((1,2))==4),'missing end or split seam')
    bottom=np.stack([points,np.roll(points,-1,axis=2)],axis=3)[checks].reshape(len(p),4,2,3)
    check(abs(bottom[:,:,:,2]-p[:,0,None,None,2]+.2).max()<.000001,'open edge above underside')
    check(np.max(np.min(np.linalg.norm(bottom[:,:,0,None,:2]+shift[:2]-p[:,None,:,:2],axis=3),axis=2))<.000001,
          'footprint drift')
    newtop=v[308+np.arange(1754)[:,None]*12+np.arange(8,12)]+shift
    check(np.max(abs(np.linalg.norm(newtop-p,axis=2)-.014))<.00002,'bevel inset')
    size,cover,above,hung,lo,hi=profile(surface,p).T
    check(np.all((p[:,0,2]-(bottom[:,:,:,2].max((1,2))+shift[2])-hi)>.005),'foot clearance')
    # A bevel may go into the ballast even if the planar part remains clear.
    hits=[]
    for j in np.flatnonzero(lo<.015):
        faces_3d=points[j,[4,5,12,13,16,17]]+shift
        idx=surface.tree.query_ball_point(p[j,:,:2].mean(0),surface.radius+1.32,p=np.inf)
        a,rise,max_height=overlap(faces_3d.tolist(),surface.t[idx].tolist())
        check(abs(a-size[j])<.00001,'support area')
        if rise>.000001:hits.append([j,int(rows[j]),round(above[j],7),round(rise,7),round(max_height*1000,4)])
    write(out/'SleeperCover.csv','tie face before_m2 after_m2 max_mm',hits)
    print('covered after',len(hits),'area',sum(h[3] for h in hits))
    print('uncovered underside after 0, min burial mm',1000.*(.2-hi.max()))
    print('added bytes',new.stat().st_size-old.stat().st_size,'SHA-256',hashlib.sha256(new.read_bytes()).hexdigest())
    stats=[]
    for mm in (20.,10.,5.,2.5,1.25,.625,.3125):
        for rule,fn in [('even',np.rint),('up',lambda y:np.floor(y+.5))]:
            g=fn(points*(1000/mm))*(mm*.001)
            norm=np.cross(g[:,:,2]-g[:,:,0],g[:,:,1]-g[:,:,0])
            dots=np.sum(norm*normal,axis=2)
            stats.append((mm,rule,(dots==0).sum(),(dots<0).sum(),round(np.linalg.norm(norm,axis=2).min()*5000,6)))
            if mm<=10:check((dots>0).all(),'quantized winding')
    write(out/'SleeperRounding.csv','step_mm rule collapsed reversed min_cm2',stats)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--before',type=Path,default=Path('Saved/DoorKit/Combined/After'))
    parser.add_argument('--out',type=Path,default=Path('Saved/RailSurvey'))
    args=parser.parse_args()
    world=json.loads((DATA/'runtime/world.json').read_bytes())
    surface,network=source(world)
    survey(args.out,surface,network)
    after=args.out/'After'
    geometry(args.out,args.before,after,world,surface,network)
    rows=[]
    for name,folder in [('Source',DATA/'meshes'),('Station',args.before),('Sleeper',after)]:
        rows+=fasteners(name,folder)
    check(np.array_equal(np.array(rows[616:1232])[:,1:],np.array(rows[1232:])[:,1:]),'fastener change')
    write(args.out/'RailPlates.csv','stage index plate_minus_tie_mm head_minus_plate_mm',rows)
