"""Compare the city-facing stair and handrails on full station P35M exports.
From unreal/ run python3 -B Tests/Forecourt.py Saved/Platform/Truss/After Saved/Forecourt/After Saved/Forecourt/QA
Map attribution © OpenStreetMap contributors, ODbL 1.0.
"""
import argparse
import csv
from pathlib import Path
import numpy as np
from KharovskStation import check
from StationRegression import EPS,check_pairs
from StationSash import read


def save(folder,name,columns,rows):
    with (folder/(name+'.csv')).open('w',newline='',encoding='utf8') as f:
        w=csv.writer(f,lineterminator='\n')
        w.writerow(columns.split())
        w.writerows(rows)


def get(path,key):
    return list(read(path/(key+'_39.p35')))


def arrays(part):
    m,v,f=part
    return (np.frombuffer(v,'<f4').reshape(-1,9)[:,:8].astype(float),
            np.frombuffer(f,'<u4').reshape(-1,3).astype(int))


def verify(before,after,city):
    key='city' if city else 'detail'
    a,b=map(lambda p:get(p,key),(before,after))
    k=5 if city else 1
    check(len(a)==len(b) and all(x==y for j,(x,y) in enumerate(zip(a,b)) if j!=k),key)
    first,last=(1686,1798) if city else (1168,1408)
    old,faces=arrays(a[k])
    new,tri=arrays(b[k])
    x,y=a[k][1],b[k][1]
    base,left=(len(old),len(faces)) if city else (23416,14410)
    nv,nf=len(new)-len(old),len(tri)-len(faces)
    check(nf==(336 if city else 2760),'unexpected geometry count')
    check(x[:36*first]==y[:36*first] and x[36*last:36*base]==y[36*last:36*base]
          and x[36*base:]==y[36*(base+nv):],key+' changed other attributes')
    check(np.array_equal(faces[:left],tri[:left]) and np.array_equal(faces[left:]+nv,tri[left+nf:]),key+' indices')
    ids=np.r_[842:898] if city else np.r_[584:704]
    ids=np.r_[ids,left:left+nf]
    check(np.array_equal(np.unique(tri[ids]),np.r_[first:last,base:base+nv]),key+' unused vertices')
    uv=new[tri[ids],6:8]
    check(np.min(abs(np.linalg.det(uv[:,1:]-uv[:,:1])))>1.e-10,key+' UV')
    print(key,'vertices',nv,'faces',nf,'bytes',36*nv+12*nf,flush=True)
    return ids


def surface(tri,x,y):
    points=tri[:,:,:2]
    sel=((points.min(1)<=[x,y])&(points.max(1)>=[x,y])).all(1)
    p=tri[sel]
    a=(p[:,1:,:2]-p[:,:1,:2]).transpose(0,2,1)
    ok=np.abs(np.linalg.det(a))>1.e-9
    if not ok.any():return -np.inf
    p=p[ok]
    uv=np.linalg.solve(a[ok],([x,y]-p[:,0,:2])[:,:,None])[:,:,0]
    w=np.c_[1.-uv.sum(1),uv]
    return np.max((w*p[:,:,2]).sum(1)[np.min(w,axis=1)>=-1.e-6],initial=-np.inf)


def audit(before,after,out):
    city,detail=map(lambda k:get(after,k),('city','detail'))
    steps=verify(before,after,True)
    bars=verify(before,after,False)
    slab,faces=arrays(city[5])
    anchor=slab[1684:1686,:3]*.01
    dx,dy,_=(anchor[1]-anchor[0])/11.2
    def coords(v):
        return (v[:,:3]*.01-anchor.mean(0))@np.array([[dx,-dy,0],[dy,dx,0],[0,0,1]])
    def mesh(part):
        v,f=arrays(part)
        return coords(v)[f]
    stair=mesh(city[5])[steps]
    rail=mesh(detail[1])[bars]
    check_pairs(stair,stair)
    check_pairs(rail,rail)
    other,allowed=[],[]
    low=rail.min((0,1))-EPS
    high=rail.max((0,1))+EPS
    for parts in (city,detail):
        for j,part in enumerate(parts):
            tri=mesh(part)
            mask=((tri.max(1)>=low)&(tri.min(1)<=high)).all(1)
            if parts is detail and j==1:mask[bars]=False
            other.append(tri[mask])
            allowed.extend(parts is city and j==5 and (i in (840,841) or i in steps)
                           for i in np.flatnonzero(mask))
    check_pairs(rail,np.concatenate(other),np.array(allowed))
    pavement=mesh(city[0])
    ground=mesh(city[17])
    axis=np.linspace(-2.499,2.499,101)
    results=[]
    for state,part in [('before',get(before,'city')[5]),('after',city[5])]:
        t=mesh(part)
        heights=[]
        for x in axis:
            z=[surface(t,x,.136+j*.311) for j in range(7)]
            z.append(max(surface(pavement,x,2.1761),surface(ground,x,2.1761)))
            rise=-np.diff(z)*1000
            heights.append(rise)
            results.append([state,round(x,5),*[round(v,5) for v in rise]])
        print(state,'height mm',np.min(heights),np.max(heights))
        if state=='after':
            check(np.min(heights)>149 and np.max(heights)<154,'uneven risers')
    save(out,'Rises','state across_m r1_mm r2_mm r3_mm r4_mm r5_mm r6_mm r7_mm',results)
    legs=[]
    for side in (-2.41,2.41):
        for depth in (-.76,.07,2.02):
            d=np.linalg.norm(rail[:,:,:2]-[side,depth],axis=-1)
            ring=np.unique(rail[abs(d-.04)<.00004],axis=0)
            bottom=ring[ring[:,2]<ring[:,2].min()+.001]
            error=[(z-surface(mesh(city[5]),x,y))*1000 for x,y,z in bottom]
            print('leg',side,depth,len(bottom),'ring clearance mm',min(error),max(error))
            check(len(bottom)==24 and np.max(np.abs(error))<.05,'floating flange')
            legs.append([side,depth,len(bottom),min(error),max(error)])
    save(out,'Supports','across_m run_m points min_gap_mm max_gap_mm',legs)


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    for key in ('before','after','out'):cli.add_argument(key,type=Path)
    options=cli.parse_args()
    options.out.mkdir(parents=True,exist_ok=True)
    audit(options.before,options.after,options.out)
