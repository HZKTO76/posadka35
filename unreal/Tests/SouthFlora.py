"""P35M vegetation compared with two rail surfaces and a swept rectangular envelope.
From unreal/ run python3 -B Tests/SouthFlora.py
Original map data © OpenStreetMap contributors, ODbL 1.0. All lengths in metres.
"""
import argparse
import csv
from functools import lru_cache
import json
import os
from pathlib import Path
import subprocess
import tempfile

import numpy as np

from KharovskStation import clip
from NorthPlants import DATA,check,parts,write
from StationRegression import classify,EPS
from TreeRoofs import matrix
from TreeStream import CHECK

XY=np.array([555.,325.])
RADIUS=60.
RULES=[(1.75,5.3),(2.,5.5)]


def positions(world,opt):
    # Same C++ replay as BankRuntime, including ground cover absent from Sites.csv.
    all_sites=[(j,g['mesh'],i,*r) for j,t in enumerate(world['tiles'])
               for g in t['foliage'] for i,r in enumerate(g['instances'])]
    text=''.join(f'{k} {int(j==96)} {m[7:]} {x} {y} {z}\n'
                 for k,(j,m,_,x,y,z,*_) in enumerate(all_sites))
    with tempfile.TemporaryDirectory(dir=opt.out) as tmp:
        exe=Path(tmp)/'Place'
        subprocess.run([os.getenv('CXX','g++'),'-std=c++20','-O2','-Wall','-Wextra','-Werror',
                        '-ISource/Posadka35','-x','c++','-','-o',exe],input=CHECK,text=True,check=True)
        result=subprocess.check_output([exe],input=text,text=True)
    changes=np.fromstring(result,sep=' ').reshape(-1,5)
    valid=np.ones(len(all_sites),bool)
    xyz=np.array([r[3:6] for r in all_sites])*.01
    ids=changes[:,0].astype(int)
    valid[ids]=changes[:,1].astype(bool)
    xyz[ids]=changes[:,2:]*.01
    rows=[r for i,r in enumerate(all_sites) if valid[i]]
    check(len(all_sites)==84922 and len(rows)==84883,'placement count')
    xyz=xyz[valid]
    with opt.sites.open(encoding='utf8') as stream:
        roots={(row['tile'],int(row['species']),int(row['index'])):
               [float(row[k]) for k in ('x','y','z','yaw','scale')] for row in csv.DictReader(stream)}
    n=0
    for i,(j,m,instance,*r) in enumerate(rows):
        kind=int(m[7:])
        if not 5<=kind<=10:continue
        key=world['tiles'][j]['deco'] or f'tile_{j}'
        rec=roots[key,kind,instance]
        check(max(abs(np.r_[xyz[i]*100,r[-2:]]-rec))<1.e-5,'tree site mismatch')
        n+=1
    check(n==len(roots)==50878,'tree count')
    print('C++ replay',len(rows),'plants,',n,'trees checked against Sites.csv',flush=True)
    return rows,xyz


def load(world,folder,west):
    segments=[]
    layers=[]
    for tile,path,first,cuts in [(39,west,96,[0,44,88,132,176,220]),
                                 (40,folder,0,[0,44,88,129,170,211])]:
        o=np.array(world['tiles'][tile]['center'])*.01
        for name in ('city','detail'):
            for mi,v,f in parts(path/f'{name}_{tile}.p35'):
                if mi not in ((71,75) if name=='city' else (76,)):continue
                tri=v[f]+o
                dist=np.maximum(0.,np.maximum(tri[:,:,:2].min(1)-XY,XY-tri[:,:,:2].max(1)))
                index=np.flatnonzero(np.linalg.norm(dist,axis=1)<=RADIUS+.01)
                q=tri[index]
                layers.append((tile,mi,index,q,q.min(1),q.max(1)))
                if mi!=71:continue
                for k,(a,b) in enumerate(zip(cuts,cuts[1:])):
                    heads=tri[first+12*a:first+12*b].reshape(-1,2,6,3,3)
                    starts=heads[:,:,0,:2].mean((1,2))
                    ends=heads[:,:,1,1:].mean((1,2))
                    for slot,(p,r) in enumerate(zip(starts,ends)):
                        if np.linalg.norm(.5*(p[:2]+r[:2])-XY)>RADIUS+6.:continue
                        d=r-p
                        length=np.linalg.norm(d[:2])
                        d/=length
                        e=np.array([-d[1],d[0]])
                        basis=np.array([[d[0],e[0],-d[0]*d[2]],
                                        [d[1],e[1],-d[1]*d[2]],[0.,0.,1.]])
                        segments.append((tile,k,slot,p,length,basis))
    return segments,layers


def near_disk(poly):
    # Minimum XY distance to a convex projected polygon. Include boundary cuts.
    q=np.asarray(poly)[:,:2]-XY
    if (np.linalg.norm(q,axis=1)<=RADIUS).any():return True
    d=np.roll(q,-1,axis=0)-q
    s=np.clip(-(q*d).sum(1)/np.maximum((d*d).sum(1),1.e-20),0.,1.)
    if (np.linalg.norm(q+d*s[:,None],axis=1)<=RADIUS).any():return True
    side=d[:,0]*q[:,1]-d[:,1]*q[:,0]
    return bool((side<0.).all() or (side>0.).all())


def envelope(tri,segments,p,radius,width,height):
    best=np.inf
    loc=(-1,-1,-1)
    hits=set()
    for tile,k,j,a,length,basis in segments:
        c=(p-a)@basis
        if c[0]<-radius or c[0]>length+radius or abs(c[1])-radius>max(width,best):continue
        if abs(c[1])-radius>12:continue  # leave distant non-critical gaps blank
        b=(tri-a)@basis
        low=b.min(1)
        high=b.max(1)
        lateral=np.maximum(0.,np.maximum(low[:,1],-high[:,1]))
        valid=(low[:,0]<=length)&(high[:,0]>=0)&(low[:,2]<=height)&(high[:,2]>=0)
        order=np.flatnonzero(valid)
        for idx in order[np.argsort(lateral[order])]:
            if lateral[idx]>max(best,width):break
            poly=list(b[idx])
            for cut in (lambda x:x[0],lambda x:length-x[0],lambda x:x[2],lambda x:height-x[2]):
                poly=clip(poly,cut)
                if not poly:break
            if not poly:continue
            lo=min(v[1] for v in poly)
            hi=max(v[1] for v in poly)
            gap=max(lo,-hi,0.)
            if gap<best:
                best,loc=gap,(tile,k,j)
            if gap>width:continue
            poly=clip(clip(poly,lambda x:x[1]+width),lambda x:width-x[1])
            if poly and near_disk(np.array(poly)@np.linalg.inv(basis)+a):
                hits.add((tile,k,int(idx)))
    return best,loc,hits


def surface(tri,layers):
    low=tri.min(1)
    high=tri.max(1)
    contacts=set()
    for tile,mi,index,q,lo,hi in layers:
        valid=np.flatnonzero(((low.min(0)<=hi+EPS)&(high.max(0)>=lo-EPS)).all(1))
        if not len(valid):continue
        i,j=np.where(((low[:,None]<=hi[valid]+EPS)&(high[:,None]>=lo[valid]-EPS)).all(2))
        if not len(i):continue
        j=valid[j]
        hit,_,_=classify(tri[i],q[j])
        for a,b in zip(i[hit],j[hit]):
            if near_disk(tri[a]):contacts.add((tile,mi,int(a),int(index[b])))
    return contacts


def candidate(opt,world,rows,xyz,scenes):
    from BankSites import extent,objects,nearest
    from FenceShrub import plant,alpha
    from TreeMove import collect,distance,split,roads
    from StreamPlants import Surface
    from SpruceCollar import contacts,mix
    from scipy.ndimage import map_coordinates

    # Derive the proposal from the uncorrected input, even when checking
    # a future corrected runtime placement. Do not apply it to any resource.
    key=(39,'nature_1',17)
    i=next(n for n,r in enumerate(rows) if r[:3]==key)
    r=rows[i]
    old=np.array(r[3:6])*.01
    original=xyz.copy()
    original[i]=old
    tri,uv,root=plant(r[1])
    tri=tri@matrix(r)
    probes=[]
    for tile,mi,index,active,lo,hi in scenes[1][1]:
        f,g,w,_=contacts(tri+old,active)
        if not len(f):continue
        tex=mix(uv[f],w)
        pair=np.column_stack((f,g)).reshape(-1,2,2)
        check(np.array_equal(pair[:,0],pair[:,1]),'unpaired witness')
        intensity=[]
        for t in np.linspace(.001,.999,51):
            rc=(tex[::2]*(1-t)+tex[1::2]*t)[:,::-1]*1024-.5
            intensity.append(map_coordinates(alpha(),rc.T,mode='grid-wrap',order=1))
        samples=np.max(intensity,axis=0)
        probes.append([tile,mi,len(samples),int(sum(samples>=.3))])
    check({r[1] for r in probes if r[-1]>0}=={71,75,76},'old shrub alpha contact')
    write(opt.out/'ShrubSamples.csv','tile mi intersecting_pairs with_alpha_030',probes)
    scene=[]
    for j,tile in enumerate(world['tiles']):
        org=np.array(tile['center'])*.01
        if np.max(abs(old[:2]-org[:2]))>245:continue
        for k in ('mesh','deco'):
            if not tile[k]:continue
            path=opt.after if j==40 else opt.west if j==39 else DATA/'meshes'
            scene.append((j,k,path/(tile[k]+'.p35'),org))
    widths={n:extent(objects(opt.near,n)) for n in set(r[1] for r in rows)}
    radius=np.array([widths[m]*a[-1]+(.04 if 8<=int(m[7:])<=10 else .09) for _,m,_,*a in rows])
    check(radius.max()<10.,'initial search radius')
    q=split(collect(scene,old[None,:2])[0])
    q['water']=q['plane']
    route=roads(world)
    target=nearest(opt,world,i,rows,original,q,route,radius)
    check(target is not None,'manual review of shrub relocation')
    check(np.max(abs(xyz[i]-(target if opt.relocated else old)))<1.e-7,'runtime shrub placement')
    soil=Surface(q['soil'])
    points=root@matrix(r)+target
    depth=(soil.height(points[:,:2])-points[:,2]).min()
    tile=130.-abs(target[:2]-np.array(world['tiles'][39]['center'][:2])*.01).max()-radius[i]
    gap=np.linalg.norm(original[:,:2]-target[:2],axis=1)-radius-radius[i]
    gap[i]=np.inf
    solids=np.vstack([q[n] for n in ('road','mesh','deco')])
    solid=distance(target[:2],solids)-radius[i]
    # Report only the local clearance tested by collect(), with a cap at 20 m.
    stream=min(20.,distance(target[:2],q['water'])-radius[i])
    paths=[]
    for lane in json.loads((DATA/'osm.json').read_bytes())['L']:
        line=np.array(lane[3])[:,::-1]*[1,-1]
        paths.extend(zip(line,line[1:]))
    lane=distance(target[:2],np.array(paths)[:,[0,1,1]])-2.75-radius[i]
    for segments,layers in scenes:
        track,_,hits=envelope(tri+target,segments,target,radius[i],2.,5.5)
        check(not hits and not surface(tri+target,layers),'new candidate contact')
    check(min(tile,gap.min(),solid,stream,lane)>.199 and depth>.02,'candidate clearance')
    print('proposal',old,'to',target,'root depth',depth,'static clearance',solid,'train side',track-2.)
    write(opt.out/'Candidate.csv','tile name instance old_x_m old_y_m old_z_m new_x_m new_y_m new_z_m '
          'embed_m tile_gap_m plant_gap_m object_gap_m water_gap_capped_m lane_gap_m train_gap_m',
          [[*key,*old,*target,depth,tile,gap.min(),solid,stream,lane,track-2]])


def previews(opt,world,rows,xyz,scenes):
    from FenceShrub import support_hull,plant
    from NorthPlants import read
    results=[]
    for name,index in [('nature_0',34),('nature_1',25)]:
        i=next(n for n,r in enumerate(rows) if r[:3]==(40,name,index))
        row=rows[i]
        old=np.array(row[3:6])*.01
        check(not np.array_equal(old,xyz[i]),'bank correction missing')
        for k,(segments,layers) in enumerate(scenes):
            for label,p in [('source',old),('runtime',xyz[i])]:
                tri=plant(name)[0]@matrix(row)+p
                best,_,hits=envelope(tri,segments,p,10.,2.,5.5)
                pairs=surface(tri,layers)
                check(bool(pairs) and bool(hits) if label=='source' else not pairs and not hits,
                      'review bank geometry')
                results.append([name,index,('Posts','After')[k],label,*p,len(pairs),len(hits),best-2.])
    write(opt.out/'PreviewSites.csv','name instance stage positions x_m y_m z_m surface_pairs envelope_faces '
          'side_gap_m',results)

    # A birch card grazes the wider analytical envelope. Check a conservative
    # hull of all base-level bilinear samples capable of meeting the cutoff.
    i=next(n for n,r in enumerate(rows) if r[:3]==(40,'nature_6',12))
    _,raw,faces=list(read(DATA/'meshes/nature_6.p35'))[1]
    verts=np.frombuffer(raw,'<f4').reshape(-1,9)[:,:8].astype(float)
    cards=np.frombuffer(faces,'<u4').reshape(-1,3)
    fv=cards[5]
    leaves=verts[cards,:3]*.01@matrix(rows[i])+xyz[i]
    tri=verts[fv,:3]*.01@matrix(rows[i])+xyz[i]
    hull=support_hull(tuple(verts[fv,6:8].ravel()))
    p=hull@tri
    fan=np.stack((p[:-2],p[1:-1],np.repeat(p[-1][None],len(p)-2,axis=0)),axis=1)
    clipped=[]
    for k,(segments,_) in enumerate(scenes):
        _,_,near=envelope(leaves,segments,xyz[i],10.,2.07,5.57)
        check(near=={(40,4,5)},'review adjacent leaf cards')
        gap,_,hits=envelope(fan,segments,xyz[i],10.,2.07,5.57)
        check(not hits and gap>2.07,'opaque birch leaf contact')
        clipped.append([('Posts','After')[k],40,'nature_6',12,5,gap,gap-2.,gap-2.07])
    write(opt.out/'LeafHull.csv','stage tile name instance card min_axis_m side_gap_m after_wind_m',clipped)


def run(opt):
    opt.out.mkdir(exist_ok=True,parents=True)
    world=json.loads((DATA/'runtime/world.json').read_bytes())
    rows,xyz=positions(world,opt)
    scenes=[load(world,folder,opt.west) for folder in (opt.before,opt.after)]
    @lru_cache(None)
    def model(name,stage):
        src=opt.near.parent/stage if 8<=int(name[7:])<=10 else DATA/'meshes'
        return [(mi,v[f],np.linalg.norm(v[:,:2],axis=1).max()) for mi,v,f in parts(src/(name+'.p35'))]
    data=[]
    hits=[]
    for row,p in zip(rows,xyz):
        tile,m,index,*r=row
        kind=int(m[7:])
        distance=np.linalg.norm(p[:2]-XY)
        if distance>RADIUS+10.:continue
        for stage in (('Near','Mid','Far') if 8<=kind<=10 else ('Near',)):
            for mi,q,rad in model(m,stage):
                radius=rad*r[-1]
                if distance>RADIUS+radius:continue
                tri=q@matrix(row)+p
                if distance+radius>RADIUS:
                    tri=tri[[near_disk(t) for t in tri]]
                if not len(tri):continue
                pre=[tile,m,index,stage,mi,*p]
                result=[surface(tri,scene[1]) for scene in scenes]
                counts=[len(a) for a in result]
                check(result[0]==result[1],('changed rail contacts',pre))
                bush=(tile,m,index)==(39,'nature_1',17) and not opt.relocated
                check(counts[0]==(287 if bush else 0),('unexpected contacts',pre))
                for label,ex in zip(('Posts','After'),result):
                    for a,b,c,d in sorted(ex):hits.append(pre+[label,'surface',a,b,c,d])
                for width,height in RULES:
                    env=[envelope(tri,s[0],p,radius,width,height) for s in scenes]
                    leaf=(tile,m,index,mi)==(40,'nature_6',12,57) and width==2.
                    check(env[0][2]==env[1][2],('changed swept contacts',pre))
                    check(len(env[1][2])==(66 if bush else int(leaf)),('unexpected sweep',pre))
                    if leaf:check(env[1][2]=={(40,4,5)},'review the birch leaf hull')
                    for label,(_,_,ex) in zip(('Posts','After'),env):
                        for a,b,c in sorted(ex):hits.append(pre+[label,'train',a,b,c,width])
                    data.append(pre+[distance,len(tri),width,height,*counts,*[len(e[2]) for e in env],
                                     len(env[1][2]-env[0][2]),*[e[0]-width if np.isfinite(e[0]) else '' for e in env],
                                     *env[1][1]])
    header='tile name idx stage mi x_m y_m z_m '
    write(opt.out/'PlantRail.csv',header+'distance_m faces half_width height contacts_before contacts_after '
          'envelope_before envelope_after new_faces side_gap_before_m side_gap_after_m tile_track track span',data)
    write(opt.out/'PlantHits.csv',header+'case type tile_track material_or_track plant_face track_face_or_width',hits)
    sites=len({tuple(d[:3]) for d in data})
    check(sites==19 and len(data)==66,'review local population')
    print('local instances',sites,'paired comparisons',len(data),'no new contacts')
    candidate(opt,world,rows,xyz,scenes)
    previews(opt,world,rows,xyz,scenes)


if __name__=='__main__':
    ap=argparse.ArgumentParser()
    for key,path in [('out','Saved/SouthFlora'),('before','Saved/South/Posts'),('after','Saved/South/After'),
                     ('west','Saved/Platform/Truss/After'),('near','Saved/SpruceCollar/Final/Near'),
                     ('sites','Saved/BankVerify/Sites.csv')]:
        ap.add_argument('--'+key,type=Path,default=Path(path))
    ap.add_argument('--relocated',action='store_true',help='require the proposed shrub location in live C++')
    run(ap.parse_args())
