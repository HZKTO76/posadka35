"""Traffic bounds on both approaches to the restored link and all samples of 6/7.
From unreal/, after check_north.py, check_north_lanes.py and check_north_canopy.py.
Use Porches.cpp for city_95 and detail_95 as in NorthCanopy.md.
Map data © OpenStreetMap contributors, ODbL 1.0.
"""
import argparse
import json
import math
import os
import subprocess
import tempfile
from pathlib import Path

import numpy as np
from scipy.spatial import cKDTree

from NorthCanopy import positions, static_pairs, z_at
from NorthContinuation import segments, sources
from NorthPlants import DATA, EXPECTED, catalog, check, parts, write

BODY = np.array([2.34,.95])
RADIUS = math.hypot(*BODY)
NAMES = ('nature_8','nature_9','nature_10')


def scene(world,porches,north,xy):
    # Include neighbouring tiles when their actual geometry extends into the area.
    lo,hi = xy.min(0)-9.,xy.max(0)+9.
    static,decor,soil = [],[],[]
    for layer,file,center in sources(world,porches,north).values():
        for material,v,f in parts(file):
            if layer=='mesh' and material in (63,75):
                continue
            if (v[:,:2].max(0)+center[:2]<lo).any() or (v[:,:2].min(0)+center[:2]>hi).any():
                continue
            p = (v+center)[f]
            use = ((p[:,:,:2].max(1)>=lo)&(p[:,:,:2].min(1)<=hi)).all(1)
            if layer=='mesh' and material==78:
                soil.append(p[use])
            else:
                (static if layer=='mesh' else decor).append(p[use])
    return np.concatenate(static),np.concatenate(decor),np.concatenate(soil)


def car_gap(tree,poses,root,radius):
    # A positive projection gap along *either* body axis separates the whole
    # card from the vehicle. Test all heights, even transparent parts and tops.
    broad = np.linalg.norm(poses[:,2:4]-root[:2],axis=1)-radius-RADIUS
    best = max(1.,broad.min())
    for _,_,x,y,h,_ in poses[broad<best]:
        c,s = math.cos(h),math.sin(h)
        q = (tree[:,:,:2]-[x,y])@np.array([[c,-s],[s,c]])
        gap = np.maximum(q.min(1),-q.max(1))-BODY
        best = min(best,gap.max(1).min())
    return best


def replacements(world,out):
    payload = ''.join(f'{m} {i} {x} {y} {z}\n' for tile,m,i,_,x,y,z,_,_ in catalog(world)
                      if tile=='detail_96')
    with tempfile.TemporaryDirectory(dir=out) as folder:
        exe = Path(folder)/'SpruceEdge.exe'
        subprocess.run([os.getenv('CXX','g++'),'-std=c++20','-O2','-Wall','-Wextra','-Wshadow',
                        '-Werror','-pedantic','-ISource/Posadka35',Path(__file__).with_name('SpruceEdge.cpp'),
                        '-o',exe],check=True)
        text = subprocess.check_output([exe],input=payload,text=True)
    changes = {}
    for line in text.splitlines():
        name,i,x,y,z = line.split()
        changes[name,int(i)] = np.array([float(x),float(y),float(z)])*.01
    check(len(changes)==3,'missing edge placements')
    (out/'Edge.txt').write_text(text,encoding='utf-8')
    return changes


def run(args):
    check(math.isfinite(args.wpo) and args.wpo>=0.,'negative or non-finite wind limit')
    if args.wpo:
        # Two parallel faces with overlapping boxes. Only the unnormalised
        # triangle normal can show a gap on this oblique plane.
        a = np.array([[[0.,0.,0.],[2.,-2.,0.],[2.,0.,-2.]]])
        b = a+.03/math.sqrt(3.)
        check(static_pairs(a,b,.029)==0 and static_pairs(a,b,.031)==1,'projection margin')
        print('All post-Bake vertices buffered by',args.wpo,'m after placement changes')
    world = json.loads((DATA/'runtime/world.json').read_bytes())
    lines = list(segments(world))
    from ForestCells import coordinates,pitch_keys
    sites = coordinates(args.sites)
    omitted = pitch_keys(sites)
    moved = positions(args.after)
    file = args.out or args.folder/'Clearance.csv'
    edge = replacements(world,file.parent)
    tile96, = [np.array(t['center'][:2])*.01 for t in world['tiles'] if t['deco']=='detail_96']
    stages = [DATA/'meshes',*[args.folder/level for level in ('Near','Mid','Far')]]
    meshes = {}
    for name in NAMES:
        for stage in stages:
            blocks = list(parts(stage/(name+'.p35')))
            check([b[0] for b in blocks]==[61,62],'unexpected material')
            meshes[name,stage] = np.concatenate([v[f] for _,v,f in blocks])
    poses = np.loadtxt(args.paths,delimiter=',',skiprows=1)
    lanes = [poses[poses[:,0]==i] for i in (6,7)]
    check(len(poses)==sum(map(len,lanes)) and min(map(len,lanes))>=1400,'missing traffic samples')
    # Half-step Lipschitz bound for linear centre interpolation and shortest yaw.
    pad = max((np.linalg.norm(np.diff(p[:,2:4],axis=0),axis=1)+
               RADIUS*np.abs(np.diff(np.unwrap(p[:,4])))).max()*.5 for p in lanes)
    check(pad<.16,'review pose spacing')
    approaches = [np.concatenate([np.linspace(a,b,math.ceil(length/.05)+1)
                                  for road,_,a,b,_,length in lines if road==target]) for target in (151,229)]
    neighbourhood = cKDTree(np.vstack((*approaches,poses[:,2:4])))
    trees,trunks = [],[]
    def indexed():
        for j,t in enumerate(world['tiles']):
            for tile,*rest in catalog({'tiles':[t]}):
                yield tile or f'tile_{j}',*rest
    for tile,name,i,trunk,x,y,z,yaw,scale in indexed():
        if tile=='detail_96' and (name,i) in EXPECTED:
            continue
        root = np.array([x,y,z])*.01
        if tile=='detail_96':
            root = moved.get((name,i),root)
        dest = edge.get((name,i),root) if tile=='detail_96' else root
        # Preserve the three historical edge tests. Any other relocation
        # uses the current site in both passes, including the traffic bounds.
        if (tile,name,i) in omitted: continue
        if sites and trunk:
            current = np.array(sites[tile,name,i])
            if tile=='detail_96' and (name,i) in edge:
                check(np.allclose(dest,current,rtol=0.,atol=.00001),'edge moved twice')
            else:
                root = dest = current
        if trunk:
            trunks.append([*dest[:2],.22*scale])
        if name in NAMES:
            trees.append((tile,name,i,root,dest,yaw,scale))
    trunks = np.array(trunks)
    all_roots = np.array([obj[3][:2] for obj in trees])
    max_r = max(np.linalg.norm(mesh[:,:,:2],axis=2).max() for mesh in meshes.values())
    check(len(trees)==(31857 if omitted else 31862) and max_r*max(t[-1] for t in trees)<8.,'review spruce bounds')
    chosen = neighbourhood.query(all_roots)[0]<=15.
    destinations = np.array([obj[4][:2] for obj in trees])
    changed = np.flatnonzero((destinations!=all_roots).any(1))
    check(len(changed)==3,'review selection')
    chosen[changed] = True
    roots = all_roots[chosen]
    city,decor,soil = scene(world,args.porches,args.north,np.vstack((roots,destinations[chosen])))
    for idx in changed:
        tile,name,i,root,dest,yaw,scale = trees[idx]
        depth = [z_at(p[:2],soil)-p[2] for p in (root,dest)]
        gap = np.linalg.norm(trunks[:,:2]-dest[:2],axis=1)-trunks[:,2]-.22*scale
        check(abs(depth[1]-depth[0])<1.e-5 and .049<depth[1]<.051,'root depth')
        check(np.max(abs(dest[:2]-tile96))<130. and np.partition(gap,1)[1]>.25,'tile/trunk')
        print('tree',i,'shift m',round(math.dist(dest[:2],root[:2]),4),'depth m',round(depth[1],6),
              'trunk gap m',round(np.partition(gap,1)[1],4))
    print(len(roots),'spruces within 15 m, poses',*map(len,lanes),'interpolation pad',round(pad,5))
    rows = []
    for stage,after in [(stages[0],False),(stages[1],False),*[(p,True) for p in stages]]:
        label = stage.name if stage!=stages[0] or not after else 'Replanted'
        if stage==stages[1] and not after:
            label='NearBefore'
        for idx in np.flatnonzero(chosen):
            tile,name,i,old,dest,yaw,scale = trees[idx]
            root = dest if after else old
            c,s = math.cos(math.radians(yaw)),math.sin(math.radians(yaw))
            tree = meshes[name,stage]@(scale*np.array([[c,s,0],[-s,c,0],[0,0,1.]]))+root
            radius = np.linalg.norm(tree[:,:,:2]-root[:2],axis=2).max()
            gaps = [np.linalg.norm(axis-root[:2],axis=1).min()-radius-2.75-.025
                    for axis in approaches]
            bounds = [car_gap(tree,p,root,radius) for p in lanes]
            # Expanding even the stationary wood is deliberately conservative.
            margin = args.wpo if after and stage!=stages[0] else 0.
            city_pairs,decor_pairs = static_pairs(tree,city,margin),static_pairs(tree,decor,margin)
            gaps = [g-margin for g in gaps]
            bounds = [b-margin for b in bounds]
            rows.append([label,tile,name,i,*gaps,*bounds,min(bounds)-pad,city_pairs,decor_pairs])
        block = rows[-len(roots):]
        print(label,'min 151,229,6,7,swept m',*[round(min(r[k] for r in block),4) for k in range(4,9)])
        for r in block:
            if any(r[-2:]):
                print('SAT',*r[:4],*r[-2:])
    write(file,
          'stage tile name index strip151_m strip229_m path6_m path7_m swept_m city_pairs decor_pairs',rows)
    check(min(min(r[4],r[5],r[8]) for r in rows)>0.,'possible intrusion')
    base = {(r[2],r[3]) for r in rows if r[0]=='meshes' and any(r[-2:])}
    prior = {(r[2],r[3]) for r in rows if r[0]=='NearBefore' and any(r[-2:])}
    check(base==prior==set(edge) and all(not any(r[-2:]) for r in rows if r[0] not in ('meshes','NearBefore')),
          'review decor or city conflict')


if __name__=='__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('folder',type=Path)
    cli.add_argument('--porches',type=Path,default=Path('Saved/North/Porches/After'))
    cli.add_argument('--north',type=Path,default=Path('Saved/North/After'))
    cli.add_argument('--after',type=Path,default=Path('Saved/North/Canopy/After.txt'))
    cli.add_argument('--paths',type=Path,default=Path('Saved/North/Lanes/Paths.csv'))
    cli.add_argument('--out',type=Path)
    cli.add_argument('--sites',type=Path,help='Use resolved ForestCells Sites.csv for trees outside the three edge cases')
    cli.add_argument('--wpo',type=float,default=0.,help='max WPO distance in metres, e.g. 0.04')
    run(cli.parse_args())
