"""Диагностика 18 контактов MI167 на исходных P35M и опоре MI78.
Из unreal/ после TreeStream.py, ForestCells и экспорта NorthEnd —
python3 -B Tests/RootWater.py --sites Saved/ShrubRun/Sites.csv --end Saved/NorthEnd --out Saved/RootWater
Берём TreeResidual.csv рядом с Sites.csv. Даты относятся к объектам OSM,
высоты только игровые. © участники OpenStreetMap, ODbL 1.0.
"""
import csv
import hashlib

import numpy as np

from ForestCells import coordinates
from KharovskReference import OSM, XML
from KharovskScale import calibration
from NorthPlants import check, parts, write
from SpruceCollar import contacts, mix
from SpruceSoil import configure, files, support
from TreeRoofs import geometry, matrix


def segments(v):
    return np.stack((v[:-1],v[1:]),axis=1)


def distances(points,edges):
    a=edges[:,0]
    d=edges[:,1]-a
    result=[]
    for k in range(0,len(points),256):
        diff=points[k:k+256,None]-a
        t=np.clip((diff*d).sum(2)/np.maximum(1.e-15,(d*d).sum(1)),0.,1.)
        result.extend(np.linalg.norm(diff-t[:,:,None]*d,axis=2).min(1))
    return np.array(result)


def shore(points,polygon):
    # Signed metres. Positive on the dry side, negative inside the mapped ring.
    check(np.array_equal(polygon[0],polygon[-1]),'open outline')
    a,b=polygon[:-1],polygon[1:]
    x,y=points.T[:,:,None]
    dy=b[:,1]-a[:,1]
    xx=a[:,0]+(y-a[:,1])*(b[:,0]-a[:,0])/np.where(dy==0.,1.,dy)
    wet=(((y<a[:,1])!=(y<b[:,1]))&(x<xx)).sum(1)%2==1
    return np.where(wet,-1.,1.)*distances(points,segments(polygon))


def geometry167(scene):
    water={}
    spans=[]
    terrain=[]
    for j,key,path,o in scene:
        for mi,v,f in parts(path):
            if mi==78 and key=='mesh':
                terrain.append(v[f]+o)
            if mi!=167:
                continue
            check(key=='deco' and path.stem not in water,'unexpected water')
            v+=o
            water[path.stem]=(v[f],o)
            if j==73:
                check(v.shape==(4,3) and (v[:,2]==-2.).all(),'Kubena extent')
            else:
                check(len(v)%6==0 and np.array_equal(f.reshape(-1,12)-np.arange(len(v)//6)[:,None]*6,
                    np.tile([0,1,2,1,3,2,1,4,3,4,5,3],(len(v)//6,1))),'stream topology')
                spans.append(v.reshape(-1,6,3)[:,[[0,1,4],[2,3,5]]])
    r=np.concatenate(spans)
    check(len(water)==17 and len(r)==375 and
          abs(np.linalg.norm(r[:,:,0,:2]-r[:,:,2,:2],axis=2)-4.8).max()<.0001,'water layout')
    # Exact level segments in terrain triangles. Only segments inside the plane count.
    g=np.concatenate(terrain)
    e=np.roll(g,-1,axis=1)
    use=(g[:,:,2]<-2.)!=(e[:,:,2]<-2.)
    check(not (g[:,:,2]==-2.).any(),'review exact level vertices')
    a,b=g[use],e[use]
    edge=(a[:,:2]+(b[:,:2]-a[:,:2])*(-2.-a[:,2:])/(b[:,2:]-a[:,2:])).reshape(-1,2,2)
    box=water['detail_73'][0].reshape(-1,3)[:,:2]
    # Clip level segments at the actual four boundaries of the water plane.
    a=edge[:,0]
    v=edge[:,1]-a
    den=np.where(v==0.,1.,v)
    lo=(box.min(0)-a)/den
    hi=(box.max(0)-a)/den
    left=np.maximum(0.,np.where(v==0.,0.,np.minimum(lo,hi)).max(1))
    right=np.minimum(1.,np.where(v==0.,1.,np.maximum(lo,hi)).min(1))
    keep=(left<right)&~((v==0.)&((a<box.min(0))|(a>box.max(0)))).any(1)
    edge=np.stack((a+left[:,None]*v,a+right[:,None]*v),axis=1)
    return water,r,edge[keep],box


def mapways(reg,coords):
    xml=XML.parse(OSM).getroot()
    print('k.osm',hashlib.sha256(OSM.read_bytes()).hexdigest(),'latest edit',max(n.get('timestamp','') for n in xml))
    ways={}
    for way in xml.iter('way'):
        i=int(way.get('id'))
        if i not in (480863746,199525769,115455050):
            continue
        ids=[int(n.get('ref')) for n in way.iter('nd')]
        ll=[coords[n] for n in ids]
        tags={t.get('k'):t.get('v') for t in way.iter('tag')}
        print(i,way.get('timestamp'),tags,len(ids))
        # Metric tangent projection and the original local transform of the road export.
        ways[i]=(np.array([reg.metric(*p) for p in ll]),
                 np.array([reg.original(*p) for p in ll])[:,::-1]*[1.,-1.])
    return ways


def main():
    opt=configure()
    opt.out.mkdir(exist_ok=True,parents=True)
    check(opt.sites and opt.end,'pass --sites and --end')
    sites=coordinates(opt.sites)
    reg,coords,_,_,_,city,world=calibration()
    ways=mapways(reg,coords)
    river,stream=[np.array(city[k])[:,::-1]*[1.,-1.] for k in ('river','stream')]
    river=np.vstack((river,river[0]))
    scene=list(files(opt,world))
    water,r,coast,box=geometry167(scene)
    def show(name,x):
        print(name,'min / median / p95 / max (m)',np.percentile(x,[0,50,95,100]).round(4))
    axis=r[:,0,1,:2]
    for name,line in [('osm.json',stream),('WGS84',ways[480863746][0]),('local',ways[480863746][1])]:
        show('stream start nodes to '+name,distances(axis,segments(line)))
    print('stream length m',np.linalg.norm(r[:,0,1,:2]-r[:,1,1,:2],axis=1).sum())
    with opt.sites.with_name('TreeResidual.csv').open(encoding='utf8') as f:
        raw=[row for row in csv.DictReader(f) if row['mi']=='167']
    check(len(raw)==18,'review new contacts')
    hits=[]
    roots=[]
    gaps=[]
    for row in raw:
        j,name,i=int(row['tile']),row['name'],int(row['instance'])
        tile=world['tiles'][j]
        root=np.array(sites[tile['deco'] or f'tile_{j}',name,i])
        obj=next(g for g in tile['foliage'] if g['mesh']==name)['instances'][i]
        stem=geometry(opt.near,name)[0]@matrix(obj)+root
        tri,origin=water[row['file']]
        left,right,u,_=contacts(stem,tri)
        check(len(left)==int(row['hits']) and ' '.join(map(str,np.unique(right)))==row['faces'],'hit count')
        hits.append(mix(stem[left],u))
        roots.append(root)
        gaps.append(abs(root[:2]-origin[:2]).max()-130.)
    # Probe two outer edges and centre along the real MI167 mesh (3 x 375 samples).
    probes=r.mean(1).reshape(-1,3)
    samples=np.vstack([np.array(roots),probes,*hits])
    depth,_=support(scene,np.repeat(samples[:,None],2,axis=1))
    ground=depth[:,0]
    h=ground[len(raw):len(raw)+len(probes)].reshape(-1,3)
    print('MI78 missing',np.isnan(h).sum(0),'MI167 raised > 10 cm, left/mid/right',(h<-.1).sum(0))
    show('stream relative heights',-h[np.isfinite(h)])
    out=[]
    k=len(raw)+len(probes)
    for i,row in enumerate(raw):
        n=len(hits[i])
        lo,hi=-ground[k:k+n].max(),-ground[k:k+n].min()
        k+=n
        check(abs(lo-float(row['min_above_ground_m']))<1.e-6 and
              abs(hi-float(row['max_above_ground_m']))<1.e-6,'terrain delta')
        p=roots[i][None,:2]
        if row['file']=='detail_73':
            line=distances(p,segments(ways[115455050][0]))[0]
            geo,local,game=(shore(p,w)[0] for w in (*ways[199525769],river))
            edge=distances(p,coast)[0]
            check(edge<abs(box-p).min(),'clipped shore')
            edge*=np.sign(roots[i][2]+ground[i]+2.)
            kind='Kubena'
        else:
            line=distances(p,segments(ways[480863746][0]))[0]
            geo=local=game=''
            edge=distances(p,r[:,:,1,:2])[0]
            kind='stream'
        gap=gaps[i]
        out.append([row['tile'],row['name'],row['instance'],row['file'],kind,*roots[i],lo,hi,line,geo,local,game,
                    edge,gap,'yes' if gap<330. else 'warm' if gap<=390. else 'no'])
    fields='tile name instance file water x y z min_hit_m max_hit_m axis_wgs_m bank_wgs_m bank_local_m bank_export_m edge_or_axis_m gap_m at_root'
    write(opt.out/'RootWater.csv',fields,[[round(v,4) if isinstance(v,float) else v for v in row] for row in out])
    print('verified',len(out),'roots,',sum(map(len,hits)),'intersection endpoints')


if __name__=='__main__':
    main()
