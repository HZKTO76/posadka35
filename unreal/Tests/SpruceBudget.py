"""From unreal/ run after RestoreData with NumPy and SciPy.
python3 -B Tests/SpruceBudget.py Saved/Spruce [--screen .54 .20]
P35M proxies only. Select all spruce roots in a horizontal 390 m disk.
No frustum, depth, alpha, shadows or GPU timings. MI62 area counted once.
World geometry © OpenStreetMap contributors, ODbL 1.0.
"""
import argparse
import csv
import json
import math
from pathlib import Path
import re

import numpy as np
from scipy.spatial import cKDTree

from StationSash import read

DATA = Path('Content/PosadkaData')
DOCS = Path('Docs/Handoff/Kharovsk')
NAMES = ('nature_8','nature_9','nature_10')


def rows(path):
    with path.open(encoding='utf-8') as stream:
        return list(csv.DictReader(stream))


def forest(edge=None,sites=None):
    from ForestCells import coordinates,pitch_keys
    resolved = coordinates(sites)
    skip_pitch = pitch_keys(resolved)
    world = json.loads((DATA/'runtime/world.json').read_bytes())
    skip = {(r['tile'],r['mesh'],int(r['instance'])) for r in rows(DOCS/'Bend/Plants.csv') if r['skip']=='1'}
    moved = {(r['tree'],int(r['instance'])):[float(r[k]) for k in ('root_x','root_y','root_z')]
             for r in rows(DOCS/'Canopy/Trees.csv') if r['after']=='1'}
    if len(moved)!=3:
        raise ValueError('check first three positions')
    if edge:
        for line in edge.read_text(encoding='utf-8').splitlines():
            name,index,x,y,z = line.split()
            moved[name,int(index)] = np.array((float(x),float(y),float(z)))*.01
    instances = []
    for tile_id,tile in enumerate(world['tiles']):
        for group in tile['foliage']:
            name = group['mesh']
            if name not in NAMES:
                continue
            for k,(x,y,z,yaw,scale) in enumerate(group['instances']):
                if (tile['deco'],name,k) in skip or (tile['deco'],name,k) in skip_pitch:
                    continue
                p = np.array((x,y,z))*.01
                if tile['deco']=='detail_96':
                    p = moved.get((name,k),p)
                if resolved:
                    p = resolved[tile['deco'] or f'tile_{tile_id}',name,k]
                instances.append([*p,math.radians(yaw),scale,tile_id,NAMES.index(name)])
    if len(instances)!=(31857 if skip_pitch else 31862) or len(moved)!=(6 if edge else 3):
        raise ValueError('check tree count, moved roots and excluded instances')
    tiles = np.array([t['center'][:2] for t in world['tiles']])*.01
    return np.array(instances),tiles


def mesh(root,name):
    parts = list(read(root/(name+'.p35')))
    if [s[0] for s in parts]!=[61,62]:
        raise ValueError(f'{name}: expected bark MI61 and cutout MI62')
    vertices = [np.frombuffer(v,'<f4').reshape(-1,9)[:,:3].astype(float)*.01 for _,v,_ in parts]
    faces = [np.frombuffer(i,'<u4').reshape(-1,3) for _,_,i in parts]
    p = np.vstack(vertices)
    if not np.isfinite(p).all() or any(f.max()>=len(v) for v,f in zip(vertices,faces)):
        raise ValueError(name)
    center = .5*(p.min(0)+p.max(0))
    radius = np.linalg.norm(p-center,axis=1).max()
    a,b,c = vertices[1][faces[1]].transpose(1,0,2)
    area = .5*np.linalg.norm(np.cross(b-a,c-a),axis=1).sum()
    if not radius>0. or not area>0.:
        raise ValueError('empty card area or bounds '+name)
    return center,radius,sum(map(len,faces)),len(faces[1]),area


def cameras(trees,tiles):
    # Exact peak at initial Stream(), Gap<330 m for a 260 m tile.
    count = np.bincount(trees[:,5].astype(int),minlength=len(tiles))
    bounds = [np.unique(np.r_[a+460.,a-460.]) for a in tiles.T]
    x,y = [(q[:-1]+q[1:])*.5 for q in bounds]
    active = ((abs(x[:,None]-tiles[:,0])<460.)*count)@(abs(y-tiles[:,1,None])<460.)
    print(f'Tiles {len(count)}, max {count.max()} spruces/tile, max loaded at first stream {active.max()}')
    doc = json.loads((DOCS/'Canopy/Pairs.json').read_bytes())
    for key,cam in doc['views'].items():
        eye = np.array(cam['eye'])@doc['basis']+doc['origin_m']
        yield key,eye,18./cam['lens_mm']
    text = Path('Source/Posadka35/PosadkaShotPlan.h').read_text(encoding='utf-8')
    match = re.search(r'"05_forest",\s*Space::City,\s*\{([^}]+)\},\s*\{([^}]+)\},\s*([.\d]+)',text)
    eye = np.fromstring(match[1],sep=',')*.01
    slope = math.tan(math.radians(float(match[3])*.5))
    yield '05_forest',eye,slope

    # Every centre within the map is at most sqrt(50) metres from a grid point.
    # Exterior centres can be projected back to the bounding box without losing roots.
    tree = cKDTree(trees[:,:2])
    grid = np.stack(np.meshgrid(*[np.arange(math.floor(c.min()/10),math.ceil(c.max()/10)+1)*10
                                  for c in trees[:,:2].T]),axis=-1).reshape(-1,2)
    counts = tree.query_ball_point(grid,390.,return_length=True)
    upper = tree.query_ball_point(grid,398.,return_length=True).max()
    xy = grid[counts.argmax()]
    print(f'390 m root disk, 10 m grid max {counts.max()} at {xy}, upper bound {upper}')
    # Synthetic location using the closest tree's foot height, not a street camera.
    eye = np.r_[xy,trees[tree.query(xy)[1],2]+1.6]
    yield 'density_grid',eye,slope


def measure(camera,trees,tiles,models,thresholds):
    key,eye,slope = camera
    loaded = np.max(abs(tiles-eye[:2]),axis=1)<460.
    sel = trees[np.linalg.norm(trees[:,:2]-eye[:2],axis=1)<=390.]
    streamed = int(loaded[sel[:,5].astype(int)].sum())
    counts = np.zeros(3,int)
    triangles = masked = area = 0.
    for i,lods in enumerate(models):
        group = sel[sel[:,6]==i]
        xyz,angle,scale = group[:,:3],group[:,3],group[:,4]
        (x,y,z),radius,*_ = lods[0]
        c,s = np.cos(angle),np.sin(angle)
        center = xyz+np.column_stack((x*c-y*s,x*s+y*c,np.full_like(c,z)))*scale[:,None]
        # UE sphere projection approximation, 16:9 maintain horizontal FOV.
        # Actual ISM thresholds, temporal transitions and culling may vary.
        dist = np.maximum(1.,np.linalg.norm(center-eye,axis=1))
        fraction = radius*scale/(dist*slope*9./16.)
        levels = (fraction[:,None]<np.array(thresholds)).sum(1)
        for j,(_,_,tris,cards,surface) in enumerate(lods):
            use = levels==j
            counts[j] += use.sum()
            triangles += use.sum()*tris
            masked += use.sum()*cards
            area += surface*np.square(scale[use]).sum()
    if counts.sum()!=len(sel):
        raise ValueError('missing LOD')
    return [key,len(sel),streamed,*counts,int(triangles),int(masked),round(float(area),2)]


def screens():
    header = Path('Source/PosadkaBake/Private/P35Spruce.h').read_text(encoding='utf-8')
    spec = re.search(r'\bScreen\s*\{([^}]+)\}',header)
    if not spec:
        raise ValueError('review Screen thresholds in P35Spruce.h')
    first,*thresholds = [float(x.strip().rstrip('f')) for x in spec[1].split(',')]
    if first!=1. or len(thresholds)!=2:
        raise ValueError('expected three detail levels')
    return thresholds


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder',type=Path,help='Near, Mid and Far folders with nature_{8,9,10}.p35')
    parser.add_argument('--before',type=Path,default=DATA/'meshes')
    parser.add_argument('--screen',nargs=2,type=float,help='override P35Spruce.h for a trial')
    parser.add_argument('--out',type=Path)
    parser.add_argument('--sites',type=Path,help='Use effective ForestCells Sites.csv coordinates for all stages')
    parser.add_argument('--edge',type=Path,help='SpruceClearance.py Edge.txt for post-placement costs')
    args = parser.parse_args()
    if args.screen is None:
        args.screen = screens()
    if not 0.<args.screen[1]<args.screen[0]<=1.:
        raise ValueError('invalid LOD thresholds')
    trees,tiles = forest(args.edge,args.sites)
    views = list(cameras(trees,tiles))
    output = [['stage','camera','roots_390m','in_initial_tiles','lod0','lod1','lod2',
               'triangles','mi62_triangles','mi62_m2']]
    paths = [args.folder/x for x in ('Near','Mid','Far')]
    print('LOD thresholds',*args.screen)
    for stage,dirs,thresholds in [('before',[args.before],()),('after',paths,args.screen)]:
        models = [[mesh(d,n) for d in dirs] for n in NAMES]
        for name,lods in zip(NAMES,models):
            print(stage,name,'(triangles, MI62 m²)',[(m[2],round(float(m[4]),2)) for m in lods])
        for view in views:
            row = measure(view,trees,tiles,models,thresholds)
            print(stage,*row)
            output.append([stage,*row])
    file = args.out or args.folder/'Budget.csv'
    with file.open('w',encoding='utf-8',newline='') as f:
        csv.writer(f,lineterminator='\n').writerows(output)


if __name__=='__main__':
    main()
