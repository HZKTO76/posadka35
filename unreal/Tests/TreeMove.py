"""Resolve confirmed stem/roof conflicts on a 10 cm lattice. Regenerate the C++ header in --out."""
import csv
import json
from pathlib import Path

import numpy as np
from PIL import Image,ImageDraw
from scipy.ndimage import distance_transform_edt
from scipy.spatial import cKDTree

from TreeRoofs import BIRCH, SPECIES, DATA, check, configure, files, gaps, geometry, matrix, objects, parts, roofscan, write
from NorthCanopy import static_pairs
from SpruceCollar import ray

STEP = .10
CLEAR = .20
LIMIT = 32.


def collect(scene,xy):
    chunks = [[] for _ in xy]
    reach = LIMIT+12.
    for _,key,path,base in scene:
        for mi,v,f in parts(path):
            xy0 = v[:,:2]+base[:2]
            use = ((xy0.max(0)>=xy-reach)&(xy0.min(0)<=xy+reach)).all(1)
            if not use.any():
                continue
            tri = v[f]+base
            lo,hi = tri[:,:,:2].min(1),tri[:,:,:2].max(1)
            for j in np.where(use)[0]:
                selected = ((hi>=xy[j]-reach)&(lo<=xy[j]+reach)).all(1)
                if selected.any():
                    kind = ('soil' if mi==78 and key=='mesh' else 'road' if mi in (63,69,75) else 'plane' if mi==167 else key)
                    chunks[j].append((kind,tri[selected]))
    return chunks


def split(t):
    return {key:np.vstack([v for k,v in t if k==key]) if any(k==key for k,_ in t) else np.empty((0,3,3))
            for key in ('soil','road','mesh','deco','plane')}


def occupied(tri,origin):
    # Raster acts as a cheap candidate screen only. Exact triangle distances
    # below always decide whether a proposed location is valid.
    center = int((LIMIT+12.)/STEP)
    image = Image.new('1',(2*center+1,2*center+1))
    painter = ImageDraw.Draw(image)
    for p in np.rint((tri[:,:,:2]-origin)/STEP+center).astype(int).reshape(-1,6).tolist():
        painter.polygon(p,fill=1)
    delta = int(LIMIT/STEP)
    sl = slice(center-delta,center+delta+1)
    return distance_transform_edt(~np.array(image))[sl,sl]*STEP


def soil_z(xy,tri):
    z,_ = ray(np.array([*xy,0.]),np.array([0.,0.,1.]),tri)
    return np.nanmax(z) if np.isfinite(z).any() else -np.inf


def distance(xy,tri):
    if not len(tri):
        return np.inf
    return gaps(np.broadcast_to(xy,(len(tri),2)),tri).min()


def radii(opt,trees):
    radius = {}
    for name in SPECIES+BIRCH:
        radius[name] = max(np.linalg.norm(geometry(opt.near,name,stage)[1][:,:,:2],axis=2).max()
                           for stage in ('Near','Mid','Far'))
    return np.array([radius[row[1]]*row[-1]+(.09 if row[1] in BIRCH else .04) for row in trees])


def adjust(opt,i,world,trees,xyz,blocks,r,route,lanes):
    soil,road,solid,decor = (blocks[k] for k in ('soil','road','mesh','deco'))
    x,y = xyz[i,:2]
    center = np.array(world['tiles'][trees[i][0]]['center'][:2])*.01
    stat = np.vstack((road,solid,decor))
    xx,yy = np.meshgrid(np.arange(-320,321),np.arange(-320,321))
    dist = occupied(stat,xyz[i,:2])
    tile = (abs(x+STEP*xx-center[0])<129.9)&(abs(y+STEP*yy-center[1])<129.9)
    ok = (dist>=r[i]+CLEAR-.21)&tile
    delta = np.column_stack((xx[ok],yy[ok]))
    candidate = xyz[i,:2]+STEP*delta[np.argsort((delta**2).sum(1),kind='stable')]
    route_margin = route.query(candidate)[0]-r[i]-2.75-.06
    road_use = route_margin>=.20
    candidate = candidate[road_use]
    route_margin = route_margin[road_use]
    close = np.where((np.linalg.norm(xyz[:,:2]-xyz[i,:2],axis=1)<LIMIT*1.42+18.)&(np.arange(len(trees))!=i))[0]
    def trunk(j):
        obj = trees[j]
        return max(np.linalg.norm(geometry(opt.near,obj[1],s)[0][:,:,:2],axis=2).max()
                   for s in ('Near','Mid','Far'))*obj[-1]
    clearance = np.maximum(r[close]+trunk(i),r[i]+np.array([trunk(j) for j in close]))
    for j,q in enumerate(candidate):
        tree_gap = np.linalg.norm(xyz[close,:2]-q,axis=1)-clearance
        if tree_gap.min(initial=999.)<.10:
            continue
        gap = distance(q,stat)-r[i]
        if gap<CLEAR:
            continue
        z = soil_z(q,soil)
        if not np.isfinite(z):
            continue
        dest = np.round(np.array([*q,z-.05]),5)
        if len(blocks['plane']) and dest[2]-.30*trees[i][-1]-blocks['plane'][:,:,2].max()<.20:
            continue
        dr = np.linalg.norm(dest[:2]-xyz[i,:2])
        road_gap = distance(q,road)-r[i]
        lane_gap = lanes.query(q)[0]-r[i]-2.75
        return dest,dr,gap,tree_gap.min(initial=999.),road_gap,route_margin[j],lane_gap
    return None


def roads(world):
    pts = []
    for line in world['roads']:
        q = np.array(line)*.01
        for a,b in zip(q,q[1:]):
            pts.append(np.linspace(a,b,max(2,int(np.ceil(np.linalg.norm(a-b)/.1))+1)))
    return cKDTree(np.vstack(pts))


def emit(path,targets,trees,old,new):
    text = """// UE cm, measured against the project P35M. Not a survey of individual trees.
// © OpenStreetMap contributors, ODbL 1.0.
#pragma once
#include <cmath>
#include <cstddef>

namespace PosadkaTreePlacement
{
struct Change
{
    int Kind;
    double X,Y,Z,ToX,ToY,ToZ;
};

inline constexpr Change Roofs[]={
"""
    for i in targets:
        tile,name,instance = trees[i][:3]
        coord = ','.join(f'{v:.3f}' for v in np.r_[old[i],new[i]]*100.)
        text += f'    {{{name.split("_")[1]},{coord}}}, // detail_{tile}, {instance}\n'
    text += """};

template<std::size_t N>
inline bool Apply(const Change (&Moves)[N],int Kind,double& X,double& Y,double& Z)
{
    if(!std::isfinite(X) || !std::isfinite(Y) || !std::isfinite(Z)) return false;
    for(const auto& M:Moves)
    {
        if(Kind!=M.Kind || std::abs(X-M.X)>.001 || std::abs(Y-M.Y)>.001 || std::abs(Z-M.Z)>.001) continue;
        X=M.ToX;
        Y=M.ToY;
        Z=M.ToZ;
        return true;
    }
    return false;
}

inline bool Place(int Kind,double& X,double& Y,double& Z)
{
    return Apply(Roofs,Kind,X,Y,Z);
}
}
"""
    path.write_text(text,encoding='utf-8')


def replay(path,targets,trees,old,new):
    import os
    import subprocess
    import tempfile
    cpp = r"""
#include "TreeMoves.h"
#include "PosadkaNorthPlants.h"
#include <iostream>
#include <iomanip>
int main()
{
    using PosadkaTreePlacement::Place;
    int i,m;
    double x,y,z;
    std::cout<<std::fixed<<std::setprecision(3);
    while(std::cin>>i>>m>>x>>y>>z)
    {
        const auto a=x,b=y,c=z;
        if(!Place(m,x,y,z))
        {
            if(x!=a || y!=b || z!=c) return 1;
            continue;
        }
        if(PosadkaNorthRoad::PlantOnRoad(x,y) || Place(m,x,y,z)) return 2;
        std::cout<<i<<' '<<x<<' '<<y<<' '<<z<<'\n';
        for(int k=0;k<4;++k)
        {
            x=a+(k==0);
            y=b+(k==1);
            z=c+(k==2);
            if(Place(k==3 ? 0 : m,x,y,z)) return 3;
        }
    }
    return std::cin.eof() && std::cout ? 0 : 4;
}
"""
    with tempfile.TemporaryDirectory(dir=path.parent) as tmp:
        exe = Path(tmp)/'Replay.exe'
        subprocess.run([os.getenv('CXX','g++'),'-std=c++20','-Wall','-Wextra','-Werror','-O2',
                        '-ISource/Posadka35','-I'+str(path.parent),'-x','c++','-','-o',exe],
                       input=cpp,text=True,check=True)
        data = ''.join(f'{i} {t[1].split("_")[1]} {x} {y} {z}\n' for i,(t,(x,y,z)) in enumerate(zip(trees,old*100.)))
        result = subprocess.check_output([exe],input=data,text=True)
    rows = np.fromstring(result,sep=' ').reshape(-1,4)
    ids = rows[:,0].astype(int)
    check(sorted(targets)==ids.tolist(),'unexpected moved trees')
    applied = old.copy()
    applied[ids] = rows[:,1:]*.01
    check(np.max(abs(applied-new))<1.e-7,'wrong C++ destination')
    print(len(trees),'placements,',len(ids),'C++ changes, no cascades')
    return applied


def verify(opt,world,scene,trees,targets,chunks,old,xyz,r,route,lanes):
    check(not roofscan(opt,scene,trees,xyz),'remaining roof intersections')
    rows,summary = [],[]
    tree_kind = np.array([t[1] in BIRCH for t in trees])
    radii = {name:max(np.linalg.norm(geometry(opt.near,name,s)[0][:,:,:2],axis=2).max()
                      for s in ('Near','Mid','Far')) for name in BIRCH+SPECIES}
    stem_r = np.array([radii[t[1]]*t[-1] for t in trees])
    for i,chunk in zip(targets,chunks):
        obj = trees[i]
        tile,name,idx = obj[:3]
        local = xyz[i]-np.array(world['tiles'][tile]['center'])*.01
        check(abs(local[:2]).max()<130.,'outside streaming tile')
        wpo = .09 if tree_kind[i] else .04
        blocks = split(chunk)
        static = np.vstack([blocks[k] for k in ('mesh','deco','plane')])
        others = np.arange(len(trees))!=i
        spacing = np.linalg.norm(xyz[others,:2]-xyz[i,:2],axis=1)
        gap = np.min(spacing-np.maximum(r[i]+stem_r[others],r[others]+stem_r[i]))
        check(gap>.0999,'trunk crossing')
        road = min(distance(xyz[i,:2],blocks['road']),LIMIT+12.-abs(xyz[i,:2]-old[i,:2]).max())-r[i]
        lane = lanes.query(xyz[i,:2])[0]-r[i]-2.75
        center = route.query(xyz[i,:2])[0]-r[i]-2.75-.06
        check(min(road,lane,center)>.19,'path obstruction')
        depth = soil_z(xyz[i,:2],blocks['soil'])-xyz[i,2]
        check(abs(depth-.05)<.00001,'wrong root depth')
        moved = np.linalg.norm(xyz[i,:2]-old[i,:2])
        summary.append([tile,name,idx,*(old[i]*100.),*(xyz[i]*100.),moved,depth,r[i],gap,road,center,lane])
        for stage in (('Near',) if tree_kind[i] else ('Near','Mid','Far')):
            stem,mesh = geometry(opt.near,name,stage)
            branch = mesh@matrix(obj)
            trunk = stem@matrix(obj)
            bottom = trunk.reshape(-1,3)
            bottom = bottom[bottom[:,2]<bottom[:,2].min()+.0001]+xyz[i]
            depths = np.array([soil_z(v[:2],blocks['soil'])-v[2] for v in bottom])
            check(depths.min()>.1,'floating trunk')
            old_stem = static_pairs(trunk+old[i],static)
            old_tree = static_pairs(branch+old[i],static)
            now = static_pairs(branch+xyz[i],static,wpo)
            check(not now,'new geometry conflict')
            rows.append([tile,name,idx,stage,old_stem,old_tree,now,wpo,depths.min()])
    write(opt.out/'TreeMoves.csv','tile name instance old_x_cm old_y_cm old_z_cm new_x_cm new_y_cm new_z_cm '
          'shift_m depth_m crown_radius_wpo_m trunk_gap_m road_gap_lower_m route_gap_lower_m lane_gap_lower_m',summary)
    write(opt.out/'TreeProof.csv','tile name instance lod prior_stem_pairs prior_whole_pairs '
          'proposed_buffered_pairs wpo_m min_depth_m',rows)
    print('checks',len(rows),'old/new total pairs',sum(r[5] for r in rows),sum(r[6] for r in rows))


def main():
    opt = configure()
    opt.out.mkdir(exist_ok=True,parents=True)
    world = json.loads((DATA/'runtime/world.json').read_bytes())
    trees,xyz = objects(world,opt)
    old = xyz.copy()
    scene = list(files(opt,world))
    records = roofscan(opt,scene,trees,xyz)
    targets = sorted(set(row[0] for row in records),key=lambda i:(trees[i][0]!=96,i))
    check(len(targets)==19,'review changed roofs')
    route = roads(world)
    lanes = cKDTree(np.loadtxt(opt.paths,delimiter=',',skiprows=1)[:,2:4])
    chunks = collect(scene,xyz[targets,:2])
    r = radii(opt,trees)
    for i,chunk in zip(targets,chunks):
        p = adjust(opt,i,world,trees,xyz,split(chunk),r,route,lanes)
        check(p is not None,'no candidate for '+str(trees[i][:3]))
        print(i,trees[i][:3],p[0],np.round(p[1:4],3))
        xyz[i] = p[0]
    header = opt.out/'TreeMoves.h'
    emit(header,targets,trees,old,xyz)
    actual = replay(header,targets,trees,old,xyz)
    verify(opt,world,scene,trees,targets,chunks,old,actual,r,route,lanes)


if __name__=='__main__':
    main()
