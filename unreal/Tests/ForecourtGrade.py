"""P35M grade and collision candidates, city_39 and detail_39.
From unreal/, python3 -B Tests/ForecourtGrade.py --before Saved/Platform/Truss/After
    --out Saved/Forecourt/Grade [--after Saved/Forecourt/West]
Distances in world metres unless marked. © OpenStreetMap contributors, ODbL 1.0.
"""
import argparse
import json
from pathlib import Path

import numpy as np

from CatenaryCheck import save
from NorthPlants import check,DATA,parts,read
from KharovskStation import area,clip,cross,plane
from RailSection import candidates
from SleeperEnds import section
from SouthEdges import spans
from SouthTies import compare
from StationRegression import classify
from StreamPlants import Surface


WORLD=json.loads((DATA/'runtime/world.json').read_bytes())
O=np.asarray(WORLD['tiles'][39]['center'])*.01
STOP=np.array([410.61,384.65])
RID=46
ROAD=np.asarray(WORLD['roads'][RID])*.01
IDS={'road':np.r_[0:1164,2866:2871],'main':np.r_[2068:2688,2871:2873],
     'west':np.arange(2688,2738)}
LOWER=[2486,2488,2490,2492,2496,2497,2498,2499]


def load(city):
    p,n,uv,f=section(city,63)
    check((len(p),len(f))==(2644,2873),'unexpected MI63')
    layers={name:p[f[idx]]+O for name,idx in IDS.items()}
    terrain,_,_,g=section(city,78)
    layers['soil']=terrain[g]+O
    # Confirm a consistent winding after the two corner diagonals change.
    t=layers['west']
    normal=np.cross(t[:,2]-t[:,0],t[:,1]-t[:,0])
    check(normal[:,2].min()>7.8,'west winding or size')
    for quant in (np.rint,lambda x:np.floor(x+.5)):
        q=quant(((t-O)*100).astype('f4').astype(float)*32.)
        check(np.cross(q[:,2]-q[:,0],q[:,1]-q[:,0])[:,2].min()>0,'precision 5')
    check(abs(normal[:,2].sum()*.5-196.)<.001,'west area')
    print('west max slope percent',(100*np.linalg.norm(normal[:,:2],axis=1)/normal[:,2]).max())
    return layers


def unchanged(before,after):
    old,new=[list(read(f)) for f in (before,after)]
    check(old[1:]==new[1:] and old[0][0]==new[0][0]==63,'changed sections')
    a,b=(np.frombuffer(x[0][1],'u1').reshape(-1,36) for x in (old,new))
    diff=np.where((a!=b).any(1))[0]
    check(np.array_equal(diff,LOWER) and np.array_equal(a[:,:8],b[:,:8]) and
          np.array_equal(a[:,12:],b[:,12:]),'edited vertex attributes')
    v,_,_,i=section(before,63)
    w,_,_,j=section(after,63)
    check(abs(v[LOWER,2]-w[LOWER,2]-.006).max()<.000001,'lowered rows')
    check(np.array_equal(np.flatnonzero((i!=j).any(1)),[2688,2689,2736,2737]),'other indices')
    def rim(faces):
        edges=np.column_stack((faces.ravel(),np.roll(faces,-1,axis=1).ravel()))
        rows,count=np.unique(np.sort(edges,axis=1),axis=0,return_counts=True)
        check(count.max()==2 and len(rows[count==1])==20,'grid boundary')
        return rows[count==1]
    x,y=[rim(f[IDS['west']]) for f in (i,j)]
    check(np.array_equal(x,y) and np.array_equal(v[x],w[y]),'boundary drift')


def band(a,b,rows,limit):
    """Include narrow strips too, by clipping at both heights ±limit."""
    total=0.
    for i,j,size,lo,hi,_ in rows[(rows[:,3]<=limit)&(rows[:,4]>=-limit)]:
        if max(abs(lo),abs(hi))<=limit:
            total+=size
            continue
        u=a[int(i)].tolist()
        z=plane(u)
        sign=1. if cross(*u)>0 else -1.
        q=b[int(j)].tolist()
        for x,y in zip(u,u[1:]+u[:1]):
            q=clip(q,lambda p:sign*cross(x,y,p))
        q=clip(q,lambda p:z(p)-p[2]+limit)
        q=clip(q,lambda p:p[2]-z(p)+limit)
        total+=area(q)
    return total


def overlap(stage,layers,summaries,near):
    for x,y in [('main','road'),('main','soil'),('west','soil'),('west','main')]:
        a,b=layers[x],layers[y]
        r=compare(a,b)
        check(len(r)>0,'no overlap '+x+' '+y)
        delta=abs(r[:,3:5]).max(1)
        # Count only overlaps where the whole clipped area lies within tolerance.
        close=[r[delta<=eps,2].sum() for eps in (.00003,.0003,.001)]
        thin=[band(a,b,r,d) for d in (.00003,.0003,.001)]
        crosses=((r[:,3]<-.00003)&(r[:,4]>.00003)).sum()
        row=[stage,x,y,len(r),r[:,2].sum(),r[:,5].sum(),1000*r[:,3].min(),
             1000*r[:,4].max(),crosses,*close,*thin]
        print(*row)
        summaries.append(row)
        for i,j,size,lo,hi,neg in r[delta<=.001]:
            i,j=int(i),int(j)
            near.append([stage,x,IDS[x][i],y,IDS[y][j] if y!='soil' else j,size,1000*lo,
                         1000*hi,*a[i].mean(0)])
        if x=='west':
            if stage=='after':check(close[-1]==0.,'residual coincident faces')
            if stage=='before':
                check(abs(close[0]-(3.920009 if y=='soil' else 37.162711))<.00001,'reference')


def approach(spot):
    a,d=ROAD[:-1],np.diff(ROAD,axis=0)
    u=np.clip(((spot-a)*d).sum(1)/(d*d).sum(1),0,1)
    q=a+u[:,None]*d
    j=np.argmin(np.linalg.norm(q-spot,axis=1))
    check(j==1,'nearest segment')
    return q[j],spot


def envelope(g):
    # Lines start at Z=0. The negative gap to the triangle is its height.
    # Divide at triangle boundaries and at *all* intersections of affine heights.
    z0,z1=-g[::2,-1],-g[1::2,-1]
    l,h=g[::2,2],g[1::2,2]
    slope=(z1-z0)/(h-l)
    bias=z0-l*slope
    a,b=np.triu_indices(len(l),1)
    den=slope[a]-slope[b]
    meet=np.divide(bias[b]-bias[a],den,out=np.full(len(a),-1.),where=abs(den)>1.e-12)
    hit=(meet>np.maximum(l[a],l[b]))&(meet<np.minimum(h[a],h[b]))
    ends=np.unique(np.r_[0.,1.,l,h,meet[hit]])
    x,y=ends[:-1],ends[1:]
    keep=y-x>1.e-10
    x,y=x[keep],y[keep]
    centre=(x+y)*.5
    ok=(l[:,None]<=centre)&(h[:,None]>=centre)
    check(ok.any(0).all(),'missing ground')
    idx=np.argmax(np.where(ok,bias[:,None]+slope[:,None]*centre,-np.inf),axis=0)
    start=bias[idx]+slope[idx]*x
    end=bias[idx]+slope[idx]*y
    jump=np.r_[0.,start[1:]-end[:-1]]
    return idx,x,y,slope[idx],start,end,jump


def trace(stage,name,offset,line,indices,g,summary,samples):
    idx,x,y,slope,start,end,jump=envelope(g)
    length=np.linalg.norm(line[0]-line[1])
    grade=slope/length*100.
    summary.append([stage,name,offset,*line[0,:2],*line[1,:2],length,start[0],end[-1],
                    grade.min(),grade.max(),abs(jump).max()*1000])
    for i,j in enumerate(idx):
        surface,face=indices[int(g[2*j,1])]
        samples.append([stage,name,offset,x[i]*length,y[i]*length,surface,face,start[i],end[i],
                        grade[i],1000*jump[i]])
    return abs(jump).max()


def profiles(stage,layers,city,summary,samples):
    p,_,_,f=section(city,70)
    step=p[f[890,:2]]+O
    target=step[:,:2].mean(0)
    v=STOP-target
    target+=.15*v/np.linalg.norm(v)
    lines={'stop':approach(STOP),'steps':(STOP,target),
           'middle':approach(np.array([395.,376.])),
           'west':approach(np.array([377.,371.])),
           'corner':approach(np.array([383.65,366.65]))}
    keys=[]
    coords=[]
    for name,(start,end) in lines.items():
        d=end-start
        side=np.array([-d[1],d[0]])/np.linalg.norm(d)
        for offset in (-.73,0.,.73):
            keys.append((name,offset))
            coords.append([np.r_[a+offset*side,0.] for a in (start,end)])
    tags=[(name,j) for name,layer in layers.items() for j in IDS.get(name,range(len(layer)))]
    support=np.concatenate(list(layers.values()))
    records=spans(np.array(coords),support)
    peak=0.
    for k,(name,offset) in enumerate(keys):
        peak=max(peak,trace(stage,name,offset,np.array(coords[k]),tags,
                             records[records[:,0]==k],summary,samples))
    surf=Surface(support)
    height=surf.height(STOP[None])[0]
    clearance=height-Surface(layers['soil']).height(STOP[None])[0]
    print(stage,'stop Z',height,'gap mm',1000*clearance,'max upper jump mm',peak*1000)
    line=step.copy()
    line[:,2]=0.
    _,_,_,_,a,b,_=envelope(spans(line[None],support))
    burial=1000*(np.r_[a,b]-step[0,2])
    check(burial.min()>50.,'lower stair exposed')
    print(stage,'stair front embedment mm',burial.min(),burial.max())
    check(peak<.0001,'vertical step on surveyed section')
    return peak


def buildings(stage,city,detail,layers,contacts):
    # Collision candidates on the city tile. The secondary tile is visual.
    pairs=set()
    for mesh in (city,detail):
        for k,(mi,p,f) in enumerate(parts(mesh)):
            if mi in (63,78):continue
            for name in ('main','west'):
                a=layers[name]
                b=p[f]+O
                lo,hi=a.min((0,1)),a.max((0,1))
                use=((b.min(1)<=hi)&(b.max(1)>=lo)).all(1)
                if not use.any():continue
                rows=list(candidates(a,b[use]))
                if not rows:continue
                i,j=np.concatenate(rows).T
                j=np.flatnonzero(use)[j]
                hit,cut,same=classify(a[i],b[j])
                if not hit.any():continue
                contacts.append([stage,name,mesh.stem,k,mi,hit.sum(),cut.sum(),same.sum(),
                                 j[hit].min(),j[hit].max()])
                for h in np.flatnonzero(hit):
                    pairs.add((mesh.stem,k,IDS[name][i[h]],j[h],cut[h],same[h]))
                print('contacts',*contacts[-1])
    return pairs


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--before',type=Path,default=Path('Saved/Platform/Truss/After'))
    ap.add_argument('--after',type=Path)
    ap.add_argument('--out',type=Path,default=Path('Saved/Forecourt/Grade'))
    args=ap.parse_args()
    args.out.mkdir(exist_ok=True,parents=True)
    detail=args.before/'detail_39.p35'
    summaries,near,sections,samples,contact=[],[],[],[],[]
    jump=[]
    pairs=[]
    for stage,path in [('before',args.before),('after',args.after)]:
        if path is None:continue
        city=path/'city_39.p35'
        if stage=='after':unchanged(args.before/city.name,city)
        layers=load(city)
        overlap(stage,layers,summaries,near)
        jump.append(profiles(stage,layers,city,sections,samples))
        pairs.append(buildings(stage,city,detail,layers,contact))
        if stage=='before':point=layers['west'][-1].mean(0)
        corner=Surface(layers['west']).height(point[None,:2])[0]
        base=Surface(layers['soil']).height(point[None,:2])[0]
        print(stage,'old 2737 centroid',point[:2],'paving minus terrain mm',1000*(corner-base))
        if stage=='after':check(corner-base>.025,'corner buried')
    save(args.out,'ForecourtLayers','stage a b pairs area_m2 a_under_m2 min_mm max_mm crossings '
         'within_003_mm_m2 within_030_mm_m2 within_100_mm_m2 band003_m2 band030_m2 band100_m2',summaries)
    save(args.out,'ForecourtClose','stage a face_a b face_b area_m2 min_mm max_mm '
         'a_centre_x_m a_centre_y_m a_centre_z_m',near)
    save(args.out,'ForecourtTracks','stage trace offset_m x0_m y0_m x1_m y1_m length_m z0_m z1_m '
         'min_grade_pct max_grade_pct max_jump_mm',sections)
    save(args.out,'ForecourtIntervals','stage trace offset_m start_m end_m top face z0_m z1_m '
         'grade_pct jump_mm',samples)
    save(args.out,'ForecourtContacts','stage area mesh section mi hit cut coplanar first last',contact)
    if args.after:
        check(jump[-1]<=jump[0]+.00001,'new approach step')
        check(pairs[0]==pairs[1],'changed building contacts')
        for a,b in zip(summaries[:4],summaries[4:]):
            if b[1]=='west':
                check(all(x<y for x,y in zip(b[-3:],a[-3:])),'wider near-coincident strip')


if __name__=='__main__':
    main()
