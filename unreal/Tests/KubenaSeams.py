"""Проверка покрытия берега на выгрузке из Kubena.cpp.
Из unreal/ — python3 -B Tests/KubenaSeams.py --end Saved/NorthEnd --sites Saved/Pitch/Sites.csv --out Saved/RootWater
Путь к мешу — kubena_73.p35 в --out. © участники OpenStreetMap, ODbL 1.0.
"""
import csv
import hashlib
import json

import numpy as np

from ForestCells import coordinates
from KubenaContour import area, build, chain, intersects
from KubenaMap import clipped
from NorthPlants import DATA, check, parts, write
from RootWater import configure, distances, files, geometry167, segments, shore
from SpruceCollar import contacts, mix
from SpruceSoil import support
from TreeRoofs import geometry, matrix


def mesh(opt,origin,edge):
    path=opt.out/'kubena_73.p35'
    print('export',hashlib.sha256(path.read_bytes()).hexdigest())
    ((mi,v,f),)=parts(path)
    v+=origin
    check(mi==167 and (v[:,2]==-2.).all(),'water level')
    wet=chain(edge)
    expected,faces=build(wet,.25)
    q=v[:,:2]
    check(abs(q-expected).max()<1.e-8 and np.array_equal(f,faces),'source outline changed')
    bounds=segments(np.vstack((q,q[:1])))
    # Two ends cut by the original plane at X=-1990 are open map boundaries.
    banks=bounds[~(bounds[:,:,0]==-1990.).all(1)]
    old=edge.reshape(-1,2)
    check(not intersects(banks,edge).any(),'coast crosses mesh boundary')
    check(shore(old,np.vstack((q,q[0]))).max()<1.e-7,'exposed bank')
    delta=np.r_[distances(old,banks),distances(banks.reshape(-1,2),edge)]
    check(delta.min()>.04,'margin too small')
    print('coast margin endpoints m',np.percentile(delta,[0,50,95,100]).round(6))
    # Tests on final P35M indices. A shared edge must have opposite directed uses.
    ab=np.vstack([f[:,[i,(i+1)%3]] for i in range(3)])
    unique,count=np.unique(np.sort(ab,axis=1),axis=0,return_counts=True)
    check(count.max()==2 and (count==1).sum()==len(q),'edge sharing')
    e=q[unique]
    vector=e[:,1]-e[:,0]
    t=((q[:,None]-e[:,0])*vector).sum(2)/(vector*vector).sum(1)
    d=np.linalg.norm(q[:,None]-e[:,0]-np.clip(t,0.,1.)[:,:,None]*vector,axis=2)
    d[unique,np.arange(len(unique))[:,None]]=np.inf
    check(d.min()>.20,'thin mesh or T junction')
    print('shared edges',int((count==2).sum()),'minimum nonincident edge clearance m',round(d.min(),6))
    return wet,v,f


def cold(scene,box,wet,q,probe):
    # This station loads a contiguous near strip. Check all ground extents first.
    lo,hi=box.min(0),box.max(0)
    extent=[]
    for _,key,path,o in scene:
        if key!='mesh':continue
        for m,v,_ in parts(path):
            if m!=78:continue
            xy=v[:,:2]+o[:2]
            a=np.maximum(xy.min(0),lo)
            b=np.minimum(xy.max(0),hi)
            if (b>a).all():
                extent.append((a,b,abs(probe-o[:2]).max()<890.))
    cut=min(a[1] for a,b,live in extent if live)
    check(all((a[1]>=cut if live else b[1]<=cut) for a,b,live in extent),'terrain cutoff changed')
    check(abs(sum(np.prod(b-a) for a,b,live in extent)-np.prod(hi-lo))<1.e-5,'terrain tile coverage')
    def distant(points):
        return area(clipped(points,1,cut,False))
    old=(cut-lo[1])*(hi[0]-lo[0])-distant(wet)
    new=distant(q)-distant(wet)
    print('station 264, off-terrain surplus m²',round(old,2),'to',round(new,2))
    check(0.<=new<old*.002,'overspill')
    return old,new


def roots(opt,scene,world,water,new):
    sites=coordinates(opt.sites)
    with opt.sites.with_name('TreeResidual.csv').open(encoding='utf8') as stream:
        rows=[r for r in csv.DictReader(stream) if r['file']=='detail_73' and r['mi']=='167']
    check(len(rows)==6,'contact set')
    samples=[]
    for row in rows:
        j,i,name=int(row['tile']),int(row['instance']),row['name']
        tile=world['tiles'][j]
        pos=sites[tile['deco'] or f'tile_{j}',name,i]
        obj=next(g for g in tile['foliage'] if g['mesh']==name)['instances'][i]
        stem=geometry(opt.near,name)[0]@matrix(obj)+pos
        for tri in (water,new):
            lo=stem.min((0,1))
            hi=stem.max((0,1))
            local=tri[((tri.min(1)<=hi)&(tri.max(1)>=lo)).all(1)]
            left,_,u,_=contacts(stem,local)
            samples.append(mix(stem[left],u))
    groups=np.cumsum([0]+list(map(len,samples)))
    depth,_=support(scene,np.repeat(np.vstack(samples)[:,None],2,axis=1))
    out=[]
    for k,r in enumerate(rows):
        fields=[r['tile'],r['name'],r['instance']]
        exposed=[]
        for idx in [k*2,k*2+1]:
            h=-depth[groups[idx]:groups[idx+1],0]
            exposed.append(max(0.,float(h.max())) if len(h) else 0.)
            fields.extend([len(h),round(exposed[-1],6)])
        check(abs(exposed[0]-exposed[1])<1.e-6,'exposed height drift')
        out.append(fields)
    write(opt.out/'KubenaRoots.csv','tile name instance hits_before exposed_m_before hits_after exposed_m_after',out)
    print('root maxima retained at',len(out),'sites')


def main():
    opt=configure()
    check(opt.end and opt.sites,'pass --sites and --end')
    world=json.loads((DATA/'runtime/world.json').read_bytes())
    scene=list(files(opt,world))
    water,_,edges,box=geometry167(scene)
    old,origin=water['detail_73']
    wet,v,f=mesh(opt,origin,edges)
    cold(scene,box,wet,v[:,:2],np.array(world['roads'][264][0])*.01)
    probes=np.concatenate([edges,edges.mean(1)[:,None]],axis=1)
    depth,_=support(scene,np.dstack((probes,np.full(probes.shape[:2],-2.))))
    check(abs(depth).max()<1.e-6,'shore seam')
    print('terrain seam max delta m',abs(depth).max())
    roots(opt,scene,world,old,v[f])


if __name__=='__main__':
    main()
