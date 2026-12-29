"""Verify 13 yard corrections against a pre-yard ForestCells export.
python3 -B Tests/TreeYard.py --out Saved/TreeYard --sites Saved/TreeClear/Sites.csv --end Saved/NorthEnd
P35M geometry only, no UE render. Map © OpenStreetMap contributors, ODbL 1.0.
"""
import csv
import json
from pathlib import Path
import numpy as np
from scipy.spatial import cKDTree

from ForestCells import coordinates
from TreeMove import (DATA,BIRCH,check,configure,files,radii,roads,collect,split,geometry,matrix,
                      objects,static_pairs,STEP,CLEAR,LIMIT,occupied,soil_z,distance)


# Reviewed against TreeResidual.csv. Nine opaque vertical obstructions,
# three MI80 cutouts with opaque mip-zero samples and one overhead MI85.
YARD = ((4,9,66),(5,6,6),(15,6,12),(15,5,24),(34,9,11),(34,5,1),
        (51,7,12),(54,9,1),(66,5,37),(99,5,9),(106,10,4),(133,9,32),(133,7,6))


def baseline(world,opt):
    trees,_ = objects(world,opt)
    sites = coordinates(opt.sites)
    xyz = np.array([sites[world['tiles'][j]['deco'] or f'tile_{j}',name,i] for j,name,i,*_ in trees])
    check(len(trees)==len(xyz)==50901,'missing sites')
    check(np.any(abs(xyz-.01*np.array([t[3:6] for t in trees]))>1.e-6,axis=1).sum()==25,'not a 25-move baseline')
    return trees,xyz


def closer(opt,i,world,trees,xyz,blocks,r,route,lanes,limit):
    soil,road,solid,decor = (blocks[k] for k in ('soil','road','mesh','deco'))
    x,y = xyz[i,:2]
    center = np.array(world['tiles'][trees[i][0]]['center'][:2])*.01
    stat = np.vstack((road,solid))
    full = occupied(stat,xyz[i,:2])
    yard = occupied(decor,xyz[i,:2])
    xx,yy = np.meshgrid(np.arange(-320,321),np.arange(-320,321))
    # A high crown may safely project over low fences and benches. Keep a
    # projected trunk margin and verify every real triangle in all LODs.
    def trunk(j):
        obj = trees[j]
        return max(np.linalg.norm(geometry(opt.near,obj[1],s)[0][:,:,:2],axis=2).max()
                   for s in ('Near','Mid','Far'))*obj[-1]
    sr = trunk(i)
    tile = (abs(x+STEP*xx-center[0])<129.9)&(abs(y+STEP*yy-center[1])<129.9)
    ok = (full>=r[i])&(yard>=sr)&tile&(np.hypot(xx,yy)*STEP<limit)
    delta = np.column_stack((xx[ok],yy[ok]))
    candidate = xyz[i,:2]+STEP*delta[np.argsort((delta**2).sum(1),kind='stable')]
    usable = (route.query(candidate)[0]-r[i]-2.81>=.20)&(lanes.query(candidate)[0]-r[i]-2.75>=.20)
    candidate = candidate[usable]
    close = np.where((np.linalg.norm(xyz[:,:2]-xyz[i,:2],axis=1)<LIMIT*1.42+18.)&(np.arange(len(trees))!=i))[0]
    reserve = np.maximum(r[close]+sr,r[i]+np.array([trunk(j) for j in close]))
    name = trees[i][1]
    stages = ('Near',) if name in BIRCH else ('Near','Mid','Far')
    mesh = [geometry(opt.near,name,s)[1]@matrix(trees[i]) for s in stages]
    wpo = .09 if name in BIRCH else .04
    for q in candidate:
        gap = np.linalg.norm(xyz[close,:2]-q,axis=1)-reserve
        if gap.min(initial=999.)<.10 or distance(q,stat)-r[i]<CLEAR:
            continue
        local = decor[((decor[:,:,:2].min(1)<=q+r[i]+.3)&(decor[:,:,:2].max(1)>=q-r[i]-.3)).all(1)]
        if distance(q,local)-sr<CLEAR:
            continue
        z = soil_z(q,soil)
        if not np.isfinite(z):
            continue
        dest = np.round(np.array([*q,z-.05]),5)
        if len(blocks['plane']) and dest[2]-.30*trees[i][-1]-blocks['plane'][:,:,2].max()<.20:
            continue
        if any(static_pairs(m+dest,local,wpo+.10) for m in mesh):
            continue
        return dest
    return None


def emit(path,trees,ids,old,xyz):
    header = """// Placement corrections in world cm against static P35M, not a tree survey.
// Map data © OpenStreetMap contributors, ODbL 1.0.
#pragma once
#include "PosadkaTreeMoves.h"

namespace PosadkaTreeYard
{
inline constexpr PosadkaTreePlacement::Change Changes[]={
"""
    for i in ids:
        tile,name,k = trees[i][:3]
        values = ','.join(f'{v:.3f}' for v in np.r_[old[i],xyz[i]]*100.)
        header += f'    {{{name[7:]},{values}}}, // detail_{tile}, {k}\n'
    path.write_text(header+"""};

inline bool Place(int Kind,double& X,double& Y,double& Z)
{
    return PosadkaTreePlacement::Apply(Changes,Kind,X,Y,Z);
}
}
""",encoding='utf-8')


def replay(opt,trees,ids,old,xyz):
    import os
    import subprocess
    import tempfile
    cpp = r"""
#include "PosadkaTreeYard.h"
#include "PosadkaNorthPlants.h"
#include <iomanip>
#include <iostream>
int main()
{
    int i,k;
    double x,y,z;
    std::cout<<std::fixed<<std::setprecision(3);
    while(std::cin>>i>>k>>x>>y>>z)
    {
        const double a=x,b=y,c=z;
        if(!PosadkaTreeYard::Place(k,x,y,z))
        {
            if(a!=x || b!=y || c!=z) return 1;
            continue;
        }
        if(PosadkaNorthRoad::PlantOnRoad(x,y) || PosadkaTreeYard::Place(k,x,y,z)) return 2;
        std::cout<<i<<' '<<x<<' '<<y<<' '<<z<<'\n';
        for(int m=0;m<4;++m)
        {
            x=a+(m==0);
            y=b+(m==1);
            z=c+(m==2);
            if(PosadkaTreeYard::Place(m==3?0:k,x,y,z)) return 3;
        }
    }
    return std::cin.eof() && std::cout ? 0 : 4;
}
"""
    text = ''.join(f'{i} {t[1][7:]} {x} {y} {z}\n' for i,(t,(x,y,z)) in enumerate(zip(trees,old*100.)))
    with tempfile.TemporaryDirectory(dir=opt.out) as folder:
        exe = Path(folder)/'Replay.exe'
        subprocess.run([os.getenv('CXX','g++'),'-std=c++20','-O2','-Wall','-Wextra','-Werror',
                        '-I'+str(opt.out),'-ISource/Posadka35','-x','c++','-','-o',exe],
                       text=True,input=cpp,check=True)
        rows = np.fromstring(subprocess.check_output([exe],text=True,input=text),sep=' ').reshape(-1,4)
    check(rows[:,0].astype(int).tolist()==sorted(ids),'wrong changed tree list')
    actual = old.copy()
    actual[rows[:,0].astype(int)] = rows[:,1:]*.01
    check(np.max(abs(actual-xyz))<1.e-7,'C++ mismatch')
    print(len(trees),'trees,',len(ids),'C++ moves, no cascade')
    return actual


def stream(world,scene,opt,trees,old,xyz,ids):
    from SpruceSoil import support
    from NorthPlants import write
    centers = np.array([t['center'][:2] for t in world['tiles']])*.01
    rows = []
    for state,pos in [('before',old),('after',xyz)]:
        depth,owners = support(scene,np.repeat(pos[ids,None,:],2,axis=1))
        for k,i in enumerate(ids):
            t = trees[i]
            owner = centers[t[0]]
            edge = 130.-abs(pos[i,:2]-owner).max()
            embed = depth[k,0]
            # Old tree detail_66, nature_5 #37 sits 6 cm below the soil.
            reference = .06 if state=='before' and t[:3]==(66,'nature_5',37) else .05
            check(abs(embed-reference)<.0002,'root depth')
            ground = (760.+130.)-(450.+130.)-abs(owner-centers[owners[k]]).max()
            # All these moved trees are inside their owning tile.
            load,hold = 424.-12.-6.09-9.00,450.-12.-6.09-9.00
            check(edge>0. and load>390.+6.56 and hold>load and ground>0.,'streaming margin')
            rows.append([state,*t[:3],owners[k],edge,load,hold,ground,embed])
    write(opt.out/'TreeStream.csv','state tile name instance soil_tile edge_m load_lower_m hold_lower_m '
          'simultaneous_tile_margin_m depth_m',rows)


def verify_all(opt,world,scene,trees,ids,chunks,old,xyz,r,route,lanes):
    from copy import copy
    from tempfile import TemporaryDirectory
    from TreeMove import verify
    import ForestCells
    with TemporaryDirectory(dir=opt.out) as folder:
        temp = copy(opt)
        temp.out = Path(folder)
        verify(temp,world,scene,trees,ids,chunks,old,xyz,r,route,lanes)
        stream(world,scene,temp,trees,old,xyz,ids)
        for key in ('Moves','Proof','Stream'):
            (temp.out/f'Tree{key}.csv').replace(opt.out/f'Yard{key}.csv')
    # The forest-contact lookup has a fixed cap on nearby seeds.
    changed = {(world['tiles'][trees[i][0]]['deco'],trees[i][1][7:],str(trees[i][2])):xyz[i]*100.
               for i in ids}
    sites = []
    with opt.sites.open(encoding='utf-8') as stream_in:
        for row in csv.DictReader(stream_in):
            key = row['tile'],row['species'],row['index']
            pos = changed.get(key,[float(row[axis]) for axis in 'xyz'])
            sites.append(ForestCells.Tree(key[0],int(key[1]),int(key[2]),*pos,float(row['yaw']),float(row['scale'])))
    import hashlib
    raw,bins = ForestCells.grid(sites)
    png = ForestCells.png(raw,hashlib.sha256(ForestCells.WORLD.read_bytes()).hexdigest().encode('ascii'))
    (opt.out/'t_tree_cells.png').write_bytes(png)
    print('forest cells',dict(sorted(bins.items())))


def main():
    from TreeMove import adjust
    opt = configure()
    check(opt.sites,'pass the pre-yard 25-move Sites.csv as --sites')
    check(opt.out!=opt.sites.parent,'keep outputs separate from the baseline')
    opt.out.mkdir(exist_ok=True,parents=True)
    world = json.loads((DATA/'runtime/world.json').read_bytes())
    trees,xyz = baseline(world,opt)
    old = xyz.copy()
    scene = list(files(opt,world))
    keys = {(tile,'nature_'+str(kind),index) for tile,kind,index in YARD}
    ids = [i for i,t in enumerate(trees) if t[:3] in keys]
    check(len(ids)==len(keys)==13,'review yard trees')
    route = roads(world)
    lanes = cKDTree(np.loadtxt(opt.paths,delimiter=',',skiprows=1)[:,2:4])
    chunks = collect(scene,xyz[ids,:2])
    r = radii(opt,trees)
    for i,c in zip(ids,chunks):
        area = split(c)
        # Prefer conservative XY clearance over the full static silhouette.
        # Where this would shift a tree by more than 15 m, first try a nearer
        # location with an exact vertical clearance over low detail geometry.
        if trees[i][:3]==(15,'nature_6',12):
            q = closer(opt,i,world,trees,xyz,area,r,route,lanes,15.)
            check(q is not None,'review low clearance')
        else:
            option = adjust(opt,i,world,trees,xyz,area,r,route,lanes)
            check(option and option[1]<15.,'review yard clearance '+str(trees[i][:3]))
            q = option[0]
        print(*trees[i][:3],np.round(q,5),'shift',round(np.linalg.norm(q[:2]-xyz[i,:2]),3))
        xyz[i] = q
    emit(opt.out/'PosadkaTreeYard.h',trees,ids,old,xyz)
    actual = replay(opt,trees,ids,old,xyz)
    verify_all(opt,world,scene,trees,ids,chunks,old,actual,r,route,lanes)


if __name__=='__main__':
    main()
