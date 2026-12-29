"""P35M world-space spruce soil contacts under static transforms.
Game data © OpenStreetMap contributors, ODbL 1.0. Metres unless marked.
Run from unreal/ after generating current city pairs and Near spruce LOD.
"""
import argparse
import csv
import json
from pathlib import Path
import os
import subprocess
import tempfile

import numpy as np
from scipy.spatial import cKDTree

from NorthPlants import DATA, EXPECTED, check, parts, write

SPECIES = ('nature_8','nature_9','nature_10')
NORTH = 'detail_96'
FILTER = r"""
#include "PosadkaNorthCanopy.h"
#include "PosadkaNorthPlants.h"
#include <iostream>
#include <iomanip>
int main() {
 using namespace PosadkaNorthRoad;
 double x,y,z;
 int m;
 std::cout<<std::setprecision(16);
 while(std::cin>>m>>x>>y>>z) {
  const bool skip=PlantOnRoad(x,y);
  bool changed=!skip&&(m==9||m==10)&&(PlaceSpruce(m,x,y,z)||PlaceEdgeSpruce(m,x,y,z));
  std::cout<<(skip ? -1 : int(changed))<<' '<<x<<' '<<y<<' '<<z<<'\n';
 }
 return std::cin.eof()&&std::cout ? 0 : 1;
}
"""


def layout(world,out):
    rows = [(j,g['mesh'],i,*row) for j,t in enumerate(world['tiles'])
            for g in t['foliage'] for i,row in enumerate(g['instances'])]
    north = [r for r in rows if world['tiles'][r[0]]['deco']==NORTH]
    payload = ''.join(f'{m.split("_")[-1]} {x} {y} {z}\n' for _,m,_,x,y,z,*_ in north)
    with tempfile.TemporaryDirectory(dir=out) as tmp:
        exe = Path(tmp)/'North.exe'
        subprocess.run([os.getenv('CXX','g++'),'-std=c++20','-O2','-ISource/Posadka35',
                        '-x','c++','-','-o',exe],input=FILTER,text=True,check=True)
        result = subprocess.check_output([exe],input=payload,text=True)
    flags = np.fromstring(result,sep=' ').reshape(-1,4)
    check(len(flags)==len(north),'incomplete position export')
    check({tuple(r[1:3]) for r,a in zip(north,flags) if a[0]<0}==EXPECTED,'unexpected exclusions')
    moved = {tuple(r[:3]):a[1:] for r,a in zip(north,flags) if a[0]>0}
    trees = [r for r in rows if r[1] in SPECIES and not
             (world['tiles'][r[0]]['deco']==NORTH and r[1:3] in EXPECTED)]
    check(len(trees)==31862 and len(moved)==6,'unexpected number of retained or moved spruces')
    xyz = np.array([moved.get(r[:3],r[3:6]) for r in trees])*.01
    return trees,xyz,moved


def files(opt,world):
    overrides = {18:opt.train,39:opt.station,36:opt.porches,82:opt.porches,95:opt.porches,96:opt.north}
    for j,t in enumerate(world['tiles']):
        for key in ('mesh','deco'):
            name = t[key]
            if not name:
                continue
            folder = overrides.get(int(name.split('_')[-1]),DATA/'meshes')
            if name=='city_95' and opt.end:
                folder = opt.end/'After'
            yield j,key,folder/(name+'.p35'),np.array(t['center'])*.01


def sample_points(trees,xyz,opt):
    meshes = []
    for name in SPECIES:
        (mi,v,f),(leaf,_,_) = parts(opt.near/(name+'.p35'))
        check((mi,leaf)==(61,62),'spruce material layout')
        ring = v[:4*29].reshape(4,29,3)
        check(np.allclose(ring[:,:,2],np.array([-.30,0.,.09,.23])[:,None]),'review spruce root rings')
        meshes.append(ring[:,:-1].reshape(-1,3))
    local = np.array(meshes)[[SPECIES.index(r[1]) for r in trees]]
    yaw,scale = np.array([r[-2:] for r in trees]).T
    c,s = np.cos(np.deg2rad(yaw)),np.sin(np.deg2rad(yaw))
    mat = np.zeros((len(trees),3,3))
    mat[:,0,0] = mat[:,1,1] = c
    mat[:,0,1] = s
    mat[:,1,0] = -s
    mat[:,2,2] = 1.
    points = xyz[:,None]+(local@mat)*scale[:,None,None]
    return np.concatenate((xyz[:,None],points),axis=1)


def support(scene,samples):
    surfaces,tiles = [],[]
    for j,key,path,origin in scene:
        if key!='mesh':
            continue
        for mi,v,f in parts(path):
            if mi==78:
                surfaces.append(v[f]+origin)
                tiles.append(np.full(len(f),j))
    g = np.concatenate(surfaces)
    source = np.concatenate(tiles)
    lo,hi = g[:,:,:2].min(1),g[:,:,:2].max(1)
    r = np.max(abs(samples[:,1:,:2]-samples[:,:1,:2]),axis=(1,2))
    centers = samples[:,0,:2]
    candidates = cKDTree((lo+hi)*.5).query_ball_point(centers,(hi-lo).max()*.5+r,p=np.inf)
    a = np.repeat(np.arange(len(samples)),list(map(len,candidates)))
    b = np.hstack(candidates).astype(int)
    use = ((lo[b]<=centers[a]+r[a,None])&(hi[b]>=centers[a]-r[a,None])).all(1)
    a,b = a[use],b[use]
    z = np.full(samples.shape[:2],-np.inf)
    owners = np.full(len(samples),-1)
    for k in range(0,len(a),1024):
        i,j = a[k:k+1024],b[k:k+1024]
        A,B,C = np.moveaxis(g[j],1,0)
        ex,ey,ez = (B-A).T[:,:,None]
        fx,fy,fz = (C-A).T[:,:,None]
        dx = samples[i,:,0]-A[:,0,None]
        dy = samples[i,:,1]-A[:,1,None]
        det = ex*fy-ey*fx
        det = np.where(abs(det)>1.e-12,det,np.nan)
        u = (dx*fy-dy*fx)/det
        v = (ex*dy-ey*dx)/det
        inside = (u>=-1.e-9)&(v>=-1.e-9)&(u+v<=1.+1.e-9)
        h = np.where(inside,A[:,2,None]+u*ez+v*fz,-np.inf)
        np.maximum.at(z,i,h)
        hits = inside[:,0]&(h[:,0]==z[i,0])
        owners[i[hits]] = source[j[hits]]
    print(len(g),'MI78 triangles on',len(tiles),'tiles,',len(a),'root / triangle box pairs')
    depth = z-samples[:,:,2]
    depth[~np.isfinite(depth)] = np.nan
    return depth,owners


def show(label,use,depth):
    d = depth[use]
    print(label,len(d),'missing centre, ring samples, affected trees',np.isnan(d[:,0]).sum(),
          np.isnan(d[:,1:]).sum(),np.isnan(d[:,1:]).any(1).sum())
    for name,b in [('origin',d[:,:1]),('bottom',d[:,1:29]),('zero',d[:,29:57]),('9cm',d[:,57:85]),('23cm',d[:,85:])]:
        print(name,'min,p5,median,p95,max depths cm',np.nanquantile(b,[0,.05,.5,.95,1])*100,
              'exposed any/all',np.any(b<0.,1).sum(),np.all(b<0.,1).sum())


def gaps(point,tri):
    # Exact distances from projected root centres to projected road triangles.
    q = tri[:,:,:2]
    e = np.roll(q,-1,axis=1)-q
    d = point[:,None,:2]-q
    cross = e[:,:,0]*d[:,:,1]-e[:,:,1]*d[:,:,0]
    inside = (cross.min(1)>0.)|(cross.max(1)<0.)
    t = np.clip((d*e).sum(2)/np.maximum((e*e).sum(2),1.e-15),0.,1.)
    return np.where(inside,0.,np.linalg.norm(d-t[:,:,None]*e,axis=2).min(1))


def crossings(scene,trees,xyz,opt):
    from NorthCanopy import static_pairs
    from SpruceCollar import STEM, contacts, mix
    from collections import Counter
    # First six spans through Z=+110 cm. Check the rest of the stem
    # separately, so a neighbouring roof is not mistaken for a surface.
    meshes = {}
    for name in SPECIES:
        (_,v,f),_ = parts(opt.near/(name+'.p35'))
        meshes[name] = v[f[(f<STEM).all(1)]]
        check(len(meshes[name])==812,'unexpected stem geometry')
    scales = np.array([r[-1] for r in trees])
    def extent(measure):
        values = {k:measure(v) for k,v in meshes.items()}
        return np.array([values[row[1]] for row in trees])*scales
    r = extent(lambda v:np.linalg.norm(v[:,:,:2],axis=2).max())
    low_r = extent(lambda v:np.linalg.norm(v[:336,:,:2],axis=2).max())
    high = extent(lambda v:v[:,:,2].max())
    roots = cKDTree(xyz[:,:2])
    counts,events,points = Counter(),[],[]
    margin = 3.
    road_gap = np.full(len(trees),margin)
    for j,key,path,origin in scene:
        for mi,v,f in parts(path):
            if mi==78 and key=='mesh':
                continue
            tri = v[f]+origin
            lo,hi = tri.min(1),tri.max(1)
            center = (lo[:,:2]+hi[:,:2])*.5
            road = mi in (63,75,69)
            radius = (hi[:,:2]-lo[:,:2]).max(1)*.5+r.max()+(margin if road else 0.)
            # One broad phase over ALL stems, independent of tile ownership.
            broad = roots.query_ball_point(center,radius,p=np.inf,return_length=True)>0
            if not broad.any():
                continue
            near = roots.query_ball_point(center[broad],radius[broad],p=np.inf)
            a = np.hstack(near).astype(int)
            b = np.repeat(np.where(broad)[0],list(map(len,near)))
            if road:
                np.minimum.at(road_gap,a,gaps(xyz[a],tri[b])-low_r[a])
            use = ((lo[b,:2]<=xyz[a,:2]+r[a,None])&(hi[b,:2]>=xyz[a,:2]-r[a,None])).all(1)
            z = xyz[a,2]
            use &= (lo[b,2]<=z+high[a])&(hi[b,2]>=z-.30*scales[a])
            a,b = a[use],b[use]
            counts[key,mi] += len(a)
            for i in np.unique(a):
                obj = trees[i]
                c,s = np.cos(np.deg2rad(obj[-2])),np.sin(np.deg2rad(obj[-2]))
                rot = scales[i]*np.array([[c,s,0.],[-s,c,0.],[0.,0.,1.]])
                stem = meshes[obj[1]]@rot+xyz[i]
                blocks = tri[b[a==i]]
                low = static_pairs(stem[:336],blocks)
                upper = static_pairs(stem[336:],blocks)
                if low or upper:
                    left,_,u,_ = contacts(stem,blocks)
                    events.append([int(i),path.stem,mi,low,upper,len(left)])
                    points.append(mix(stem[left],u))
    if points:
        # Distinguish contacts hidden under the terrain from exposed overlaps.
        hits = np.concatenate(points)
        samples = np.repeat(hits[:,None],2,axis=1)
        depth,_ = support(scene,samples)
        start = 0
        for row,section in zip(events,points):
            heights = -depth[start:start+len(section),0]
            row.extend([heights.min(),heights.max()] if len(heights) else ['',''])
            start += len(section)
    print('stem contacts',len(events),len(set(c[0] for c in events)),
          Counter((c[1].split('_')[0],c[2]) for c in events))
    print('near ground',len(set(c[0] for c in events if c[3])),'min road gap m',road_gap.min())
    return events,road_gap


def report(opt,world,trees,xyz,depth,owners,pick,contacts,road_gap):
    parent = np.array([t[0] for t in trees])
    root = depth[:,0]
    base = depth[:,1:29].min(1)
    shoulder = depth[:,29:57].min(1)
    nine = -depth[:,57:85].max(1)
    top = -depth[:,85:].max(1)
    touch = np.zeros(len(trees),bool)
    low = touch.copy()
    for r in contacts:
        touch[r[0]] = True
        low[r[0]] |= r[3]>0
    def describe(use):
        return [int(use.sum()),int((owners[use]!=parent[use]).sum()),
                root[use].min(),root[use].max(),base[use].min(),shoulder[use].min(),
                int((shoulder[use]<0).sum()),int((nine[use]<=0).sum()),top[use].min(),
                road_gap[use].min(),int(low[use].sum()),int(touch[use].sum())]
    rows = [['all','',*describe(parent>=0)],['Molodezhnaya','',*describe(pick)]]
    for i in np.unique(parent):
        rows.append([i,world['tiles'][i]['k'],*describe(parent==i)])
    write(opt.out/'Support.csv','tile k count adjacent_mesh root_min_depth_m root_max_depth_m '
          'min_bottom_depth_m min_zero_depth_m exposed_zero buried_9cm min_23cm_height_m '
          'road_gap_lower_m lower_contacts any_contacts',rows)
    outliers = []
    for i in np.where((shoulder<0)|(nine<=0)|touch|pick|(abs(root-.05)>.001)|(road_gap<1.))[0]:
        outliers.append([parent[i],*trees[i][1:3],*xyz[i],world['tiles'][owners[i]]['mesh'],
                         int(pick[i]),root[i],base[i],shoulder[i],nine[i],top[i],road_gap[i],int(touch[i])])
    write(opt.out/'SoilReview.csv','tile species instance x y z supporting_mesh approach root_depth_m '
          'bottom_min_depth_m zero_min_depth_m nine_min_height_m top_min_height_m road_gap_lower_m '
          'static_contact',outliers)
    check(base.min()>.10 and top.min()>.03,'open trunk bottom or buried flare')
    check(.049<root.min() and root.max()<.061,'unexpected root offset')
    check(not touch[pick].any() and np.all(owners[pick]==95),'review road approaches')
    check(road_gap.min()>.25 and road_gap[pick].min()>2.8,'road clearance regression')
    check(not any(r[2] in (63,69,75) for r in contacts),'road contact')
    check(touch.sum()<=57 and low.sum()<=53,'new trunk conflict count')


def configure(walk=False):
    cli = argparse.ArgumentParser(description=__doc__)
    if walk:
        prior = cli.add_mutually_exclusive_group()
        prior.add_argument('--before-walk',action='store_true',help='replay pitch stage before C3')
        prior.add_argument('--before-square',action='store_true',help='replay C3 before the square')
        prior.add_argument('--before-bank',action='store_true',help='replay the square before bank adjustments')
    for name,default in [('out','Saved/SoilCheck'),('near','Saved/SpruceCollar/Final/Near'),
                         ('train','Saved/PrecisionFinal/P5'),('station','Saved/DoorKit/Combined/After'),
                         ('north','Saved/North/After'),('porches','Saved/Porches/g++-out/After'),
                         ('paths','Saved/Lanes/GCC/Paths.csv'),('coverage','Saved/SpruceCollar/Compare/Clearance.csv')]:
        cli.add_argument('--'+name,type=Path,default=Path(default))
    cli.add_argument('--sites',type=Path,help='SpruceSoil only, override the six-move baseline with ForestCells Sites.csv')
    cli.add_argument('--end',type=Path,help='NorthEnd output with city_95.p35 in After/')
    return cli.parse_args()


def main():
    opt = configure()
    opt.out.mkdir(exist_ok=True,parents=True)
    world = json.loads((DATA/'runtime/world.json').read_bytes())
    materials = json.loads((DATA/'materials.json').read_bytes())
    check([(i,m.get('roadSurface')) for i,m in enumerate(materials) if m.get('roadSurface')]==
          [(63,'road'),(69,'mark'),(75,'dirt')],'review road materials')
    check([i for i,m in enumerate(materials) if m.get('ground')]==[78],'review ground materials')
    trees,xyz,_ = layout(world,opt.out)
    if opt.sites:
        from ForestCells import coordinates,pitch_keys
        sites = coordinates(opt.sites)
        omitted = pitch_keys(sites)
        trees = [r for r in trees if (world['tiles'][r[0]]['deco'],r[1],r[2]) not in omitted]
        xyz = np.array([sites[world['tiles'][j]['deco'] or f'tile_{j}',name,i] for j,name,i,*_ in trees])
    scene = list(files(opt,world))
    samples = sample_points(trees,xyz,opt)
    depth,owners = support(scene,samples)
    check(np.isfinite(depth).all() and (owners>=0).all(),'missing ground triangle')
    with opt.coverage.open(encoding='utf-8') as f:
        north = {(r['tile'],r['name'],int(r['index'])) for r in csv.DictReader(f) if r['stage']=='Near'}
    names = [world['tiles'][r[0]]['deco'] for r in trees]
    pick = np.array([(name,r[1],r[2]) in north for name,r in zip(names,trees)])
    check(pick.sum()==len(north) and pick.sum()>=15,'review coverage')
    show('North',pick,depth)
    show('all',np.ones(len(trees),bool),depth)
    print('parents',len(set(r[0] for r in trees)),'foreign support',sum(o!=r[0] for o,r in zip(owners,trees)))
    contacts,road_gap = crossings(scene,trees,xyz,opt)
    report(opt,world,trees,xyz,depth,owners,pick,contacts,road_gap)
    def row(i,*fields):
        return [i,world['tiles'][trees[i][0]]['k'],*trees[i][1:3],*xyz[i],*fields]
    print('North',sum(pick[c[0]] for c in contacts),'min road gap',road_gap[pick].min())
    print('closest',row(int(road_gap.argmin())))
    write(opt.out/'Contacts.csv','row k species instance x y origin_z mesh mi low_pairs upper_pairs '
          'edge_hits low_above_ground_m high_above_ground_m',[row(*c) for c in contacts])


if __name__=='__main__':
    main()
