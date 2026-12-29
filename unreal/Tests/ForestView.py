"""Repeat the road sweep of ForestResidency.py. Export one fixed pair of P35M views.
python3 -B Tests/ForestView.py Saved/FenceFinal4/Sites.csv Saved/ForestRange/Views
© OpenStreetMap contributors, ODbL 1.0.
"""
import argparse
from pathlib import Path
import hashlib,json,math
import numpy as np
from ForestCells import coordinates,WORLD,pitch_keys
from NorthPlants import DATA,EXPECTED,parts,check
from SpruceBudget import mesh,screens
cli=argparse.ArgumentParser(description=__doc__)
cli.add_argument('sites',type=Path)
cli.add_argument('out',type=Path)
cli.add_argument('--index',type=int,default=2374)
cli.add_argument('--kubena',type=Path,help='P35M from Kubena.cpp, camera at the start of road 264')
cli.add_argument('--bank',action='store_true',help='Second water camera nearer the road surface')
opt=cli.parse_args()
sites=coordinates(opt.sites)
skip=pitch_keys(sites)
world=json.loads(WORLD.read_bytes())
opt.out.mkdir(parents=True,exist_ok=True)
def project_file(path):
    return str(path.relative_to(Path.cwd()) if path.is_absolute() else path)
tiles=world['tiles']
centers=np.array([t['center'] for t in tiles])*.01
spruces=Path('Saved/SpruceCollar/Final')
overrides={15:'Fences/After',34:'Fences/After',18:'PrecisionFinal/P5',39:'DoorKit/Combined/After',
            36:'Porches/g++-out/After',82:'Porches/g++-out/After',95:'NorthEnd/After',96:'North/After'}
def asset(i,name):
    folder=Path('Saved')/overrides.get(i,'')
    p=folder/(name+'.p35')
    if p.exists():return p
    if i==95 and name.startswith('detail'):return Path('Saved/Porches/g++-out/After')/(name+'.p35')
    return DATA/'meshes'/(name+'.p35')
def on_road(p):
    surface=[]
    for j,t in enumerate(tiles):
        if not t['mesh'] or np.max(abs(centers[j,:2]-p))>600.:continue
        for mi,v,f in parts(asset(j,t['mesh'])):
            if mi not in (63,75):continue
            a,b,c=np.moveaxis(v[f]+centers[j],1,0)
            e,g=b-a,c-a
            x,y=(p-a[:,:2]).T
            det=e[:,0]*g[:,1]-e[:,1]*g[:,0]
            det=np.where(abs(det)<1.e-8,np.nan,det)
            u=(x*g[:,1]-y*g[:,0])/det
            w=(y*e[:,0]-x*e[:,1])/det
            ids=np.flatnonzero((u>=-.001)&(w>=-.001)&(u+w<=1.001))
            for i in ids:surface.append((a[i,2]+u[i]*e[i,2]+w[i]*g[i,2],j,mi,int(i)))
    check(surface,'road support')
    return max(surface)
def track(index):
    for j,line in enumerate(world['roads']):
        p=np.array(line)*.01
        p=p[np.r_[True,np.linalg.norm(np.diff(p,axis=0),axis=1)>1.e-6]]
        if len(p)<2:continue
        a=np.r_[0.,np.linalg.norm(np.diff(p,axis=0),axis=1).cumsum()]
        s=np.r_[np.arange(0,a[-1],5.9),a[-1]]
        if index>=2*len(s)-1:
            index-=2*len(s)-1
            continue
        pos=np.stack([np.interp(s,a,d) for d in p.T],axis=1)
        ix=np.clip(np.searchsorted(a,s)-1,0,len(a)-2)
        fwd=np.diff(p,axis=0)[ix]/np.diff(a)[ix,None]
        pos=np.vstack((pos,pos[-2::-1]))[:index+1]
        marks=[pos[0]]
        for point in pos:
            if np.sum((point-marks[-1])**2)>=144.:marks.append(point)
        return j,np.vstack(marks),pos[-1],np.vstack((fwd,-fwd[-2::-1]))[index]
    raise ValueError('road index')
if opt.kubena:
    road=264
    car=np.array(world['roads'][road][0])*.01
    ticks=car[None]
    heading=np.array([.70,.714] if opt.bank else [.985,.175])
    heading/=np.linalg.norm(heading)
    check(np.allclose(car,[-1577.3,212.8]) and max(abs(car-centers[73,:2]))>520.,'cold road station')
    opt.index=0
else:
    road,ticks,car,heading=track(opt.index)
z,owner,mi,face=on_road(car)
pitch=-11.
eye=np.r_[car-5.2*np.cos(np.deg2rad(pitch))*heading,z+2.65]
fov=73.
if opt.kubena:
    pitch=-7.5 if opt.bank else -24.
    eye=np.r_[car,z+(2.4 if opt.bank else 36.)]
def state(enter,hold):
    live=False
    for a,b in zip(enter,hold):
        live=bool(a or live and b)
    return live
ranges=np.abs(centers[:,None,:2]-ticks)-130.
gap=ranges.max(2)
dist=np.linalg.norm(ranges.clip(min=0),axis=2)
static=[]
plants=[]
before=after=batches_before=batches_after=0
forest_before=forest_after=0
detail_tris=0
changed=0
meshes={i:mesh(spruces/'Near','nature_'+str(i)) for i in (8,9,10)}
thresholds=np.array(screens())
for j,t in enumerate(tiles):
    old=state(gap[j]<330.,gap[j]<=390.)
    ground=state(gap[j]<760.,gap[j]<=820.)
    for name,allowed in ((t['mesh'],ground),(t['deco'],old)):
        if allowed and name:
            file=asset(j,name)
            if name==t['deco']:detail_tris+=sum(len(f) for _,v,f in parts(file))
            static.append([project_file(file),*centers[j]])
    for g in t['foliage']:
        name=g['mesh']
        species=int(name[7:])
        coords=[]
        for i,(x,y,zz,yaw,scale) in enumerate(g['instances']):
            if (t['deco'],name,i) in skip:continue
            if t['deco']=='detail_96' and (name,i) in EXPECTED:continue
            point=np.array([x,y,zz])*.01
            if g['trunk']:
                root=np.array(sites[t['deco'] or f'tile_{j}',name,i])
                changed+=int(max(abs(point-root))>.000001)
                point=root
            coords.append([*point,np.deg2rad(yaw),scale,i])
        if not ground:continue
        points=np.array(coords)
        live=old
        if g['trunk']:
            nearest=np.linalg.norm(points[None,:,:2]-ticks[:,None,:],axis=2).min(axis=1)
            live=state((gap[j]<330.)|((dist[j]<428.)&(nearest<424.)),
                       (gap[j]<=390.)|((dist[j]<=450.)&(nearest<=450.)))
            check(not old or live,'lost legacy group')
            forest_before+=old*len(points)
            forest_after+=live*len(points)
        batches_before+=old
        batches_after+=live
        before+=old*len(points)
        after+=live*len(points)
        for x,y,zz,yaw,scale,i in points:
            dx=np.array([x,y])-eye[:2]
            distance=np.linalg.norm(dx)
            if distance>390.:continue
            check(live or not g['trunk'],'hole in 390 m disk')
            fwd=bool(dx@heading>=distance*math.cos(math.radians(fov*.5)))
            folder=DATA/'meshes'
            if species in meshes:
                (a,b,h),r,*_=meshes[species]
                cs,sn=np.cos(yaw),np.sin(yaw)
                center=np.array([x,y,zz])+np.array([a*cs-b*sn,a*sn+b*cs,h])*scale
                projected=scale*r/(np.linalg.norm(eye-center)*math.tan(math.radians(fov*.5))*9/16.)
                folder=spruces/['Near','Mid','Far'][np.sum(projected<thresholds)]
            plants.append([project_file(folder/(name+'.p35')),x,y,zz,yaw,scale,
                           live if opt.kubena else old,live,g['trunk'],fwd,j,int(i)])
walk=abs(sites['detail_4','nature_6',2][0]+31.5163)<1.e-6
square=abs(sites['detail_15','nature_5',6][0]+209.7)<1.e-6
bank=abs(sites['detail_33','nature_8',3][0]-367.2621)<1.e-6
check(changed==(69 if bank else 58 if square else 48 if walk else 42),'Review placement correction count')
trees=[p for p in plants if p[8]]
extra=[p for p in trees if not p[6] and p[9]]
summary=dict(thresholds_m=[428,424,450],road=road,index=opt.index,car=car.tolist(),eye=eye.tolist(),heading=heading.tolist(),
    pitch=pitch,fov=fov,origin=ticks[-1].tolist(),history=ticks.tolist(),surface=[owner,mi,face,z],changed=changed,
    stems=[forest_before,forest_after],registered=[before,after],components=[batches_before,batches_after],
    root_disk=[sum(p[6] for p in trees),len(trees)],sector=[sum(p[6] and p[9] for p in trees),sum(p[9] for p in trees)],
    distances=[float(v) for v in np.percentile([np.linalg.norm(np.array(p[1:3])-eye[:2]) for p in extra],[0,100])] if extra else [],
    static_detail_tris=detail_tris,sites_sha256=hashlib.sha256(opt.sites.read_bytes()).hexdigest())
print('Road',road,'sample',opt.index,'eye',summary['eye'],'sector',summary['sector'],'instances',summary['registered'])
if opt.kubena:
    check(tiles[73]['deco']=='detail_73' and all(Path(s[0]).stem!='detail_73' for s in static),'water owner')
    check(len(sites)==50878 and (opt.sites.parent/'t_tree_cells.png').exists(),'post-pitch trees')
    import csv
    with (opt.sites.parent/'ShrubMoves.csv').open(encoding='utf8') as fp:
        shifts={(int(row['tile']),row['name'],int(row['instance'])) for row in csv.DictReader(fp)}
    check(len(shifts)==6 and all((p[-2],Path(p[0]).stem,p[-1]) not in shifts for p in plants),'shrub shift in view')
    check(all(p[6]==p[7] for p in plants) and not extra,'vegetation changed between views')
    summary.update(water=[str(opt.kubena),*centers[73]],cells=str(opt.sites.parent/'t_tree_cells.png'))
    for key in ('stems','components','registered'):
        summary[key]=[summary[key][-1]]*2
summary.update(static=static,plants=plants)
(opt.out/'View.json').write_text(json.dumps(summary,ensure_ascii=False),encoding='utf-8')
