"""City-scale contacts of trunk triangles and tile loading bounds for PosadkaForest::Place.
Run from unreal/ via python3 -B Tests/TreeStream.py after TreeMove.py, TreeYard.py, FenceBranches.py and the six ShrubMoves.csv adjustments.
Use model positions in metres, not camera positions. This is not a UE run.
Map data © OpenStreetMap contributors, ODbL 1.0.
"""
import csv
import json
import os
from pathlib import Path
import subprocess
import tempfile

import numpy as np
from scipy.spatial import cKDTree
from PIL import Image

from NorthPlants import DATA, EXPECTED, check, write
from SpruceCollar import contacts, mix
from SpruceSoil import NORTH, SPECIES, configure, files, support
from StationSash import read
from TreeMove import radii
from PitchSurvey import excluded
from TreeRoofs import BIRCH, geometry, matrix, objects, roofscan

CHECK = r"""
#include "PosadkaForest.h"
#include <iomanip>
#include <iostream>
int main()
{
    int index, north, kind;
    double x,y,z;
    std::cout<<std::setprecision(16);
    while(std::cin>>index>>north>>kind>>x>>y>>z)
    {
        const double a=x,b=y,c=z;
        if(!PosadkaForest::Place(north,kind,x,y,z))
        {
            std::cout<<index<<" 0 0 0 0\n";
            continue;
        }
        const double X=x,Y=y,Z=z;
        if(!PosadkaForest::Place(north,kind,x,y,z) ||
           X!=x || Y!=y || Z!=z) return 2;
        if(x!=a || y!=b || z!=c) std::cout<<index<<" 1 "<<x<<' '<<y<<' '<<z<<'\n';
    }
    return std::cin.eof()&&std::cout ? 0 : 1;
}
"""


def replay(world,opt,trees,old,before_walk=False,before_square=False,before_bank=False):
    rows = [(j,g['mesh'],i,*r) for j,t in enumerate(world['tiles']) for g in t['foliage']
            for i,r in enumerate(g['instances'])]
    north = [int(world['tiles'][r[0]]['deco']==NORTH) for r in rows]
    inp = ''.join(f'{i} {north[i]} {m.split("_")[-1]} {x} {y} {z}\n'
                  for i,(_,m,_,x,y,z,*_) in enumerate(rows))
    with tempfile.TemporaryDirectory(dir=opt.out) as tmp:
        exe = Path(tmp)/'Forest.exe'
        stage = ('::ClearPitch' if before_walk else '::ClearWalk' if before_square
                 else '::ClearSquare' if before_bank else '::Place')
        subprocess.run([os.getenv('CXX','g++'),'-std=c++20','-O2','-Wall','-Wextra','-Werror',
                        '-ISource/Posadka35','-x','c++','-','-o',exe],
                       input=CHECK.replace("::Place",stage),text=True,check=True)
        result = subprocess.check_output([exe],input=inp,text=True)
    changes = np.fromstring(result,sep=' ').reshape(-1,5)
    disabled = {rows[int(i)][:3] for i,flag,*_ in changes if not flag}
    check(disabled==excluded()|{(96,*k) for k in EXPECTED},'exclusion drift')
    moved = {rows[int(i)][:3]:np.array(p)*.01 for i,flag,*p in changes if flag}
    def read_moves(name):
        with (opt.out/name).open(encoding='utf-8') as stream:
            return list(csv.DictReader(stream))
    def positions(table):
        requested = {(int(r['tile']),r['name'],int(r['instance'])):
                        np.array([float(r['new_'+s+'_cm']) for s in 'xyz'])*.01
                     for r in table}
        return requested
    roofs = positions(read_moves('TreeMoves.csv'))
    yard = positions(read_moves('YardMoves.csv'))
    check(len(roofs)==19 and len(yard)==13 and not (roofs.keys()&yard.keys()),'unexpected overlap')
    branches = positions(read_moves('BranchMoves.csv'))
    shrubs = positions(read_moves('ShrubMoves.csv'))
    check(len(shrubs)==6 and all(key[1] in ('nature_0','nature_1') and key in moved and
          np.array_equal(moved[key],value) for key,value in shrubs.items()),'wrong shrub placements')
    walk = {} if before_walk else positions(read_moves('WalkMoves.csv'))
    check(before_walk or set(walk)=={(4,'nature_10',0),(4,'nature_8',54),(4,'nature_6',2),(4,'nature_6',14),(4,'nature_9',50),(4,'nature_10',54)},
          'unexpected path corrections')
    square = {} if before_walk or before_square else positions(read_moves('SquareMoves.csv'))
    check(before_walk or before_square or set(square)=={(15,'nature_'+str(k),i) for k,i in
          ((8,4),(10,4),(5,6),(5,10),(5,12),(5,43),(5,44),(6,15),(6,34),(9,3))},
          'unexpected square corrections')
    previous = before_walk or before_square or before_bank
    bank = {} if previous else positions(read_moves('BankMoves.csv'))
    stems = {k:p for k,p in bank.items() if 5<=int(k[1][7:])<=10}
    check(previous or (len(bank)==22 and len(stems)==11 and
          all(k in moved and np.array_equal(moved[k],p) for k,p in bank.items())),
          'wrong bank placements')
    requested = {**roofs,**yard,**branches,**walk,**square,**stems}
    check(len(branches)==4,'missing four branch movements')
    applied = np.array([moved.get(t[:3],np.array(t[3:6])*.01) for t in trees])
    ids = np.where(np.any(applied!=old,axis=1))[0]
    check(len(rows)==84922 and len(moved)==48+len(walk)+len(square)+len(bank) and
          len(ids)==len(requested)==36+len(walk)+len(square)+len(stems),'unexpected changes')
    check(all(np.array_equal(applied[i],requested[trees[i][:3]]) for i in ids),'wrong coordinates')
    roof_ids = [i for i in ids if trees[i][:3] in roofs]
    return applied,ids,roof_ids


def stream(world,scene,opt,trees,old,xyz,ids):
    # Tile builder is called for states sampled every 12 m of player travel.
    # At all instants where the renderer may still show a tree, its supporting
    # active terrain tile must already exist. Consider relative owner centres.
    mode = Path('Source/Posadka35/PosadkaMode.cpp').read_text(encoding='utf-8')
    for text in ('TreeGroups.FindRef','RootWanted(','PosadkaForestRange::Wanted(',
                 'Gap < Radius','Gap > Radius+6000','-13000','33000 : 76000','Square(1200.0)',
                 'SetCullDistances(31000, 39000)','Point-Center'):
        check(text in mode,'review BuildTile/Stream constants '+text)
    gate = Path('Source/Posadka35/PosadkaForestRange.h').read_text(encoding='utf-8')
    for text in ('Enter=42800.', 'Hold=45000.', 'RootEnter=42400.', 'Half=13000.'):
        check(text in gate,'review forest range '+text)
    centers = np.array([t['center'][:2] for t in world['tiles']])*.01
    radius = radii(opt,trees)
    rows = []
    for state,pos in [('before',old),('after',xyz)]:
        # Full map of actual terrain triangles, including adjacent tiles.
        depth,owners = support(scene,np.repeat(pos[ids,None,:],2,axis=1))
        for k,i in enumerate(ids):
            t = trees[i]
            j = t[0]
            q = pos[i,:2]
            delta = q-centers[j]
            offset = abs(delta).max()
            embed = depth[k,0]
            edge = 130.-offset
            # Bounds in metres from camera to stem at the tick before a
            # new stream update, accounting for both tile and group gates.
            spill = np.linalg.norm(np.maximum(abs(delta)-130.,0.))
            load = min(424.,428.-spill)-12.-6.09-9.00
            hold = 450.-spill-12.-6.09-9.00
            ground = 760.+130.-abs(q-centers[owners[k]]).max()-12.-6.09-9.00
            # Margin over a full 390 m cull range including the crown radius.
            surface = ground-390.-radius[i]
            # At the point an ISM tile is still active under hysteresis a
            # neighbouring ground tile also needs to remain loaded.
            concurrent = (760.+130.)-(450.+130.)-abs(centers[j]-centers[owners[k]]).max()
            # Quantisation of tile-local transforms to floats.
            err = abs((delta*100.).astype(np.float32).astype(float)*.01-delta).max()
            check(edge>0. and load>390.+radius[i] and hold>load and surface>0. and concurrent>0.,'stream gap')
            reference = .06 if state=='before' and t[:3] in {(66,'nature_5',37),(110,'nature_10',41)} else .05
            check(abs(embed-reference)<.0002 and err<.00001,'root offset')
            rows.append([state,*t[:3],owners[k],edge,load,hold,surface,concurrent,
                         load-390.,err*1000.,embed])
    write(opt.out/'TreeStream.csv','state tile name instance soil_tile edge_m load_lower_m hold_lower_m '
          'support_beyond_cull_m simultaneous_tile_margin_m load_minus_end_m float_xy_error_mm depth_m',rows)
    for state in ('before','after'):
        m = np.array([r[5:] for r in rows if r[0]==state])
        print(state,'min',np.round(m.min(0),5),'max',np.round(m.max(0),5))
    return rows


def alpha_mask(materials):
    with Image.open(DATA/'textures'/(materials[80]['base']+'.png')) as source:
        mask = np.array(source.convert('RGBA'))[:,:,3].astype(float)/255.
    def sample(uv):
        h,w = mask.shape
        ij = uv*[w,h]-.5
        i,j = np.floor(ij).astype(int).T
        x,y = (ij-np.floor(ij)).T
        return ((1.-x)*(1.-y)*mask[j%h,i%w]+x*(1.-y)*mask[j%h,(i+1)%w]+
                y*(1.-x)*mask[(j+1)%h,i%w]+x*y*mask[(j+1)%h,(i+1)%w])
    return sample


def residual(scene,opt,trees,xyz,ids):
    materials = json.loads((DATA/'materials.json').read_bytes())
    alpha = alpha_mask(materials)
    mesh = {k:geometry(opt.near,k)[0] for k in SPECIES+BIRCH}
    radius = {k:np.linalg.norm(v[:,:,:2],axis=2).max() for k,v in mesh.items()}
    r = np.array([radius[t[1]]*t[-1] for t in trees])
    high = np.array([mesh[t[1]][:,:,2].max()*t[-1] for t in trees])
    low = xyz[:,2]-.3001*np.array([t[-1] for t in trees])
    points = cKDTree(xyz[:,:2])
    events,sections = [],[]
    for _,key,path,origin in scene:
        for mi,vertices,faces in read(path):
            if mi==78:
                continue
            v = np.frombuffer(vertices,'<f4').reshape(-1,9)[:,:8].astype(float)
            f = np.frombuffer(faces,'<u4').reshape(-1,3)
            tri = (v[:,:3]*.01+origin)[f]
            lo,hi = tri.min(1),tri.max(1)
            center = (lo[:,:2]+hi[:,:2])*.5
            limit = (hi[:,:2]-lo[:,:2]).max(1)*.5+r.max()
            valid = points.query_ball_point(center,limit,p=np.inf,return_length=True)>0
            if not valid.any():
                continue
            near = points.query_ball_point(center[valid],limit[valid],p=np.inf)
            a = np.hstack(near).astype(int)
            b = np.repeat(np.where(valid)[0],list(map(len,near)))
            keep = ((lo[b,:2]<=xyz[a,:2]+r[a,None])&(hi[b,:2]>=xyz[a,:2]-r[a,None])).all(1)
            keep &= (lo[b,2]<=xyz[a,2]+high[a])&(hi[b,2]>=low[a])
            a,b = a[keep],b[keep]
            for i in np.unique(a):
                obj = trees[i]
                stem = mesh[obj[1]]@matrix(obj)+xyz[i]
                active = b[a==i]
                left,right,u,w = contacts(stem,tri[active])
                if not len(left):
                    continue
                check(i not in ids,'unexpected post-move contact')
                chosen = active[right]
                hit = mix(stem[left],u)
                normal = np.cross(tri[chosen,1]-tri[chosen,0],tri[chosen,2]-tri[chosen,0])
                vertical = abs(normal[:,2])<.1*np.linalg.norm(normal,axis=1)
                mask = np.ones(len(hit))
                if mi==80:
                    mask = alpha(mix(v[f[chosen],6:8],w))
                events.append([*obj[:3],path.stem,mi,materials[mi]['type'],len(hit),
                               ' '.join(map(str,np.unique(chosen)))])
                sections.append(np.column_stack((hit,vertical,mask)))
    q = np.concatenate(sections)
    depth,_ = support(scene,np.repeat(q[:,None,:3],2,axis=1))
    h = -depth[:,0]
    start = 0
    for row,x in zip(events,sections):
        heights = h[start:start+len(x)]
        solid = (x[:,3]>0.)&(x[:,4]>.90)&(heights>.15)
        row.extend([heights.min(),heights.max(),int(solid.sum()),heights[solid].max() if solid.any() else '',
                    x[:,4].max()])
        start += len(x)
    write(opt.out/'TreeResidual.csv','tile name instance file mi type hits faces min_above_ground_m '
          'max_above_ground_m exposed_vertical_hits high_vertical_m max_alpha',events)
    print(len(events),'contacts at',len(set(tuple(e[:3]) for e in events)),'instances')
    for r in events:
        if r[-3]:
            print(r[:7],round(r[-2],3),round(r[-1],3))


def main():
    opt = configure(walk=True)
    world = json.loads((DATA/'runtime/world.json').read_bytes())
    trees,old = objects(world,opt)
    omitted = excluded()
    keep = [k for k,r in enumerate(trees) if r[:3] not in omitted]
    trees,old = [trees[k] for k in keep],old[keep]
    check(len(trees)==50878,'unexpected pitch population')
    xyz,ids,roof_ids = replay(world,opt,trees,old,opt.before_walk,opt.before_square,opt.before_bank)
    scene = list(files(opt,world))
    baseline = roofscan(opt,scene,trees,old)
    changed = roofscan(opt,scene,trees,xyz)
    check(len(baseline)==19 and {r[0] for r in baseline}==set(roof_ids),'unexpected original roof contacts')
    check(not changed,'remaining roof contacts after PosadkaForest::Place')
    rows = []
    for name,events in [('before',baseline),('after',changed)]:
        for group,models in [('spruce',SPECIES),('birch',BIRCH)]:
            hits = [e for e in events if e[2] in models]
            rows.append([name,group,sum(t[1] in models for t in trees),len(hits),sum(t[10] for t in hits)])
    write(opt.out/'TreeRuntime.csv','state species trunks confirmed_roofs edge_hits',rows)
    print('PosadkaForest::Place',len(trees),'trunks, roof crossings',len(baseline),'to',len(changed))
    stream(world,scene,opt,trees,old,xyz,ids)
    residual(scene,opt,trees,xyz,ids)


if __name__=='__main__':
    main()
