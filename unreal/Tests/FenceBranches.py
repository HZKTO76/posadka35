"""Clear three wooden branches and one spray of needles from profiled fences.
From unreal/ after Tests/Fence.cpp. Run with --out Saved/FenceTrees --end Saved/NorthEnd.
No UE visibility test or external survey. Map © OpenStreetMap contributors, ODbL 1.0.
"""
from hashlib import sha256
import csv
import json
import os
from pathlib import Path
import subprocess
import tempfile
from types import SimpleNamespace
import numpy as np
from scipy.spatial import cKDTree

from FenceProfile import section
from ForestCells import WORLD, catalog, resolved, grid, png
from KharovskPoints import cell
from NorthPlants import write, check
from TreeMove import (adjust, roads, radii, geometry, matrix, files, collect, verify,
                      split, soil_z, configure, CLEAR)
from TreeYard import stream

KEYS = ((15,'nature_8',3),(34,'nature_9',4),(34,'nature_8',2),(34,'nature_8',6))
WIND = .04


def positions():
    # Only the four reviewed instances revert to their world.json positions.
    # This also regenerates the baseline after installing the new C++ header.
    original = list(catalog())
    current = list(resolved(original,before_pitch=True))
    def key(s):
        return int(s.tile.split('_')[1]),'nature_'+str(s.species),s.index
    raw = {key(s):s for s in original}
    sites = [raw[key(s)] if key(s) in KEYS else s for s in current]
    check(len(sites)==50901 and sum(s!=raw[key(s)] for s in sites)==38,'previous tree placements')
    trees = [(*key(s),*s[3:]) for s in sites]
    ids = [i for i,t in enumerate(trees) if t[:3] in KEYS]
    check([trees[i][:3] for i in ids]==list(KEYS),'expected reviewed trees')
    old = np.array([s[3:6] for s in sites])*.01
    return current,sites,trees,ids,old


def profile(root,origin,j):
    base,_,_ = section(root/f'Before/detail_{j}.p35')
    sheets = base[:,:3].reshape(-1,4,3)*.01+origin
    panel,_,f = section(root/f'After/detail_{j}.p35')
    return sheets,panel[f,:3]*.01+origin


def shift(t,start,soil,source,fence,near,radius):
    # The old sheet centreline fixes the direction. The real front flange,
    # cap and posts determine the clearance, including their Z range.
    p = start[:2]
    a,b = source[:,0,:2],source[:,1,:2]
    d = b-a
    frac = np.clip(((p-a)*d).sum(1)/(d*d).sum(1),0.,1.)
    delta = p-a-frac[:,None]*d
    k = np.linalg.norm(delta,axis=1).argmin()
    check(.01<frac[k]<.99,'expected perpendicular foot on the sheet')
    n = delta[k]/np.linalg.norm(delta[k])
    check(abs(n@d[k])<1.e-6,'not normal to the sheet')
    mask = ((fence[:,:,:2].min(1)<p+radius+.50)&(fence[:,:,:2].max(1)>p-radius-.50)).all(1)
    active = fence[mask]
    top = active[:,:,2].max()
    facing = (active[:,:,:2]@n).max()
    body = np.concatenate([geometry(near,t[1],lod)[1]@matrix(t) for lod in ('Near','Mid','Far')])
    floor = body[:,:,2].min(1)
    tip = (body[:,:,:2]@n).min(1)
    # Shortest centimetre step satisfying an axis-separation certificate.
    # Includes whole needle cards and no texel-level alpha exemptions.
    previous = None
    for cm in range(301):
        q = p+n*(cm/100.)
        z = soil_z(q,soil)-.05
        check(np.isfinite(z),'missing support')
        low = floor+z<=top+WIND+CLEAR+.00001
        gap = q@n+tip[low].min()-facing-WIND
        if gap>=CLEAR+.00001:
            check(previous is not None and previous<CLEAR,'not the first admissible step')
            dest = np.round(np.r_[q,z],5)
            check(cell(*p)==cell(*dest[:2]),'crossed survey cell')
            return dest,[*t[:3],cell(*p),k,*n,cm,top,facing,previous,gap]
        previous = gap
    raise ValueError('no local solution')


def emit(path,trees,ids,old,xyz):
    header = """// World centimetres. Clearance to the profiled MI79 in detail_15 and detail_34.
// Map data © OpenStreetMap contributors, ODbL 1.0.
#pragma once
#include "PosadkaTreeMoves.h"

namespace PosadkaTreeFence
{
inline constexpr PosadkaTreePlacement::Change Changes[]={
"""
    for i in ids:
        tile,name,idx = trees[i][:3]
        coords = ','.join(f'{v:.3f}' for v in np.r_[old[i],xyz[i]]*100.)
        header += f'    {{{name[7:]},{coords}}}, // detail_{tile}, {idx}\n'
    path.write_text(header+"""};

inline bool Place(int Kind,double& X,double& Y,double& Z)
{
    return PosadkaTreePlacement::Apply(Changes,Kind,X,Y,Z);
}
}
""",encoding='utf-8')


def replay(opt,trees,ids,old,xyz):
    cpp = """
#include "PosadkaTreeFence.h"
#include "PosadkaNorthPlants.h"
#include "PosadkaTreeYard.h"
#include <iostream>
#include <iomanip>
int main()
{
    int i,k;
    double x,y,z;
    std::cout<<std::fixed<<std::setprecision(3);
    while(std::cin>>i>>k>>x>>y>>z)
    {
        const auto a=x,b=y,c=z;
        if(!PosadkaTreeFence::Place(k,x,y,z))
        {
            if(a!=x || b!=y || c!=z) return 1;
            continue;
        }
        if(PosadkaNorthRoad::PlantOnRoad(x,y) || PosadkaTreeFence::Place(k,x,y,z)
           || PosadkaTreePlacement::Place(k,x,y,z) || PosadkaTreeYard::Place(k,x,y,z)) return 2;
        std::cout<<i<<' '<<x<<' '<<y<<' '<<z<<'\\n';
        for(int m=0;m<4;++m)
        {
            x=a+(m==0); y=b+(m==1); z=c+(m==2);
            if(PosadkaTreeFence::Place(m==3 ? 0 : k,x,y,z)) return 3;
        }
    }
    return std::cin.eof() && std::cout ? 0 : 4;
}
"""
    with tempfile.TemporaryDirectory(dir=opt.out) as folder:
        exe = Path(folder)/'Trees.exe'
        subprocess.run([os.getenv('CXX','g++'),'-std=c++20','-Wall','-Wextra','-Werror','-O2',
                        '-I'+str(opt.out),'-ISource/Posadka35','-x','c++','-','-o',exe],
                       input=cpp,text=True,check=True)
        data = ''.join(f'{i} {t[1][7:]} {x} {y} {z}\n' for i,(t,(x,y,z)) in enumerate(zip(trees,old*100.)))
        result = subprocess.check_output([exe],input=data,text=True)
    rows = np.fromstring(result,sep=' ').reshape(-1,4)
    changed = rows[:,0].astype(int)
    check(ids==changed.tolist(),'unexpected moved trees')
    applied = old.copy()
    applied[changed] = rows[:,1:]*.01
    check(np.max(abs(applied-xyz))<1.e-7,'wrong C++ destination')
    print(len(trees),'placements,',len(ids),'C++ changes, no cascades')
    return applied


def main():
    opt = configure()
    opt.out.mkdir(exist_ok=True,parents=True)
    folder = Path('Saved/Fences')
    source = json.loads(WORLD.read_bytes())
    current,sites,trees,ids,old = positions()
    xyz = old.copy()
    scene = [(j,k,folder/'After'/path.name if path.stem in ('detail_15','detail_34') else path,o)
             for j,k,path,o in files(opt,source)]
    chunks = collect(scene,old[ids,:2])
    r = radii(opt,trees)
    panels = {j:profile(folder,np.array(source['tiles'][j]['center'])*.01,j) for j in (15,34)}
    lanes = cKDTree(np.loadtxt(opt.paths,delimiter=',',skiprows=1)[:,2:4])
    route = roads(source)
    rows=[]
    for i,c in zip(ids,chunks):
        if trees[i][0]==15:
            # The normal alone leaves the spruce inside the envelope of birch 11.
            # Find the nearest decimetre-grid position clearing both birches and fence.
            result = adjust(opt,i,source,trees,old,split(c),r,route,lanes)
            check(result and result[1]<3.,'no local solution near birch 11')
            xyz[i] = result[0]
            check(cell(*xyz[i,:2])==cell(*old[i,:2]),'crossed survey cell')
            write(opt.out/'NeedleStep.csv','tile name instance cell shift_m geometry_gap_m stem_gap_m',
                  [[*trees[i][:3],cell(*xyz[i,:2]),*result[1:4]]])
            continue
        sheets,fence = panels[trees[i][0]]
        xyz[i],row = shift(trees[i],old[i],split(c)['soil'],sheets,fence,opt.near,r[i])
        rows.append(row)
        print(row,old[i],'->',xyz[i])
    write(opt.out/'BranchSteps.csv','tile name instance cell panel nx ny shift_cm max_z_m '
          'face_projection_m prior_step_gap_m current_gap_m',rows)
    emit(opt.out/'PosadkaTreeFence.h',trees,ids,old,xyz)
    xyz = replay(opt,trees,ids,old,xyz)
    for i in ids:
        sites[i] = sites[i]._replace(**dict(zip('xyz',xyz[i]*100.)))
    runtime = np.array([s[3:6] for s in current])*.01
    if 'PosadkaTreeFence' in Path('Source/Posadka35/PosadkaForest.h').read_text(encoding='utf-8'):
        check(np.max(abs(runtime-xyz))<1.e-7,'integrated runtime mismatch')
    else:
        check(np.max(abs(runtime-old))<1.e-7,'prior runtime mismatch')
    raw,bins = grid(sites)
    (opt.out/'t_tree_cells.png').write_bytes(png(raw,sha256(WORLD.read_bytes()).hexdigest().encode('ascii')))
    print(dict(sorted(bins.items())))
    with tempfile.TemporaryDirectory(dir=opt.out) as tmp:
        test = SimpleNamespace(**vars(opt))
        test.out = Path(tmp)
        verify(test,source,scene,trees,ids,chunks,old,xyz,r,route,lanes)
        stream(source,scene,test,trees,old,xyz,ids)
        for suffix in ('Moves','Proof','Stream'):
            (test.out/f'Tree{suffix}.csv').replace(opt.out/f'Branch{suffix}.csv')


if __name__=='__main__':
    main()
