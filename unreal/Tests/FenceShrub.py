"""Regenerate six shrub moves from P35M in unreal/ after Fence.cpp, ForestCells.py
and the terrain exports used by TreeStream.py. Run with --out Saved/FenceShrub
--sites Saved/FenceFinal4/Sites.csv --end Saved/NorthEnd. NumPy, Pillow and SciPy.
Uses the source MI57 mask before mip selection and BC7, not UE visibility.
Metres unless indicated. Map © OpenStreetMap contributors, ODbL 1.0.
"""
from functools import lru_cache
import json
import os
from pathlib import Path
import subprocess
import tempfile

import numpy as np
from PIL import Image
from scipy.ndimage import map_coordinates
from scipy.spatial import cKDTree, ConvexHull

from FenceProfile import section
from ForestCells import WORLD, coordinates
from KharovskPoints import cell
from NorthPlants import DATA, EXPECTED, parts, read, check, write
from ShrubSearch import heights, nearest
from SpruceCollar import contacts, mix
from TreeMove import (collect, configure, distance, files, matrix, roads, soil_z, split,
                      static_pairs)
from TreeStream import CHECK

SHRUB=('nature_0','nature_1','nature_11','nature_12')
KEYS=[(15,'nature_0',46),(15,'nature_1',29),(34,'nature_0',0),
      (34,'nature_0',2),(34,'nature_0',3),(34,'nature_1',1)]
FENCES=Path('Saved/Fences')
WIND=.09
GAP=WIND+.03


def positions(world,opt):
    sites=coordinates(opt.sites)
    original=[(j,g['mesh'],i,*r) for j,t in enumerate(world['tiles'])
              for g in t['foliage'] for i,r in enumerate(g['instances'])]
    rows=[]
    for j,name,i,x,y,z,yaw,scale in original:
        key=world['tiles'][j]['deco'] or f'tile_{j}'
        if key=='detail_96' and (name,i) in EXPECTED:
            continue
        p=sites[key,name,i] if 5<=int(name[7:])<=10 else np.array([x,y,z])*.01
        rows.append((j,name,i,*p,yaw,scale))
    check(len(rows)==84914 and len(original)==84922,'retained foliage count')
    return original,rows,np.array([r[3:6] for r in rows])


@lru_cache(maxsize=None)
def plant(name):
    (mi,v,f),=parts(DATA/'meshes'/(name+'.p35'))
    (_,vb,_),=read(DATA/'meshes'/(name+'.p35'))
    uv=np.frombuffer(vb,'<f4').reshape(-1,9)[:,6:8].astype(float)
    if name in SHRUB:
        check(mi==57 and v.shape==(81,3) and np.allclose(v[1::9,2],-.12),'MI57 roots')
    return v[f],uv[f],v[1::9]


@lru_cache(maxsize=None)
def alpha():
    mat=json.loads((DATA/'materials.json').read_bytes())[57]
    check(mat['canopy'] and mat['opacity']==1.,'MI57 source')
    img=np.array(Image.open(DATA/'textures'/(mat['base']+'.png')))[:,:,3]/255.
    check(img.shape==(1024,1024),'MI57 size')
    shader=Path('Content/Python/make_materials.py').read_text(encoding='utf-8')
    for line in ('CANOPY_CUT = 0.30','flex = tip*tip','flex*(4.7*gust+1.25*ripple+1.05)',
                 'float3(0.86*bend,0.47*bend,flex*ripple*0.85-0.007*bend*bend)'):
        check(line in shader,'review MI57 shader '+line)
    # Conservative vertex displacement in cm for |gust|,|ripple|,|flex| <= 1.
    check(np.linalg.norm([.86*7,.47*7,.85+.007*49])<7.,'review wind')
    return img


@lru_cache(maxsize=None)
def support_hull(uv):
    """Contain the bilinear source alpha >= .30. Any passing sample has at
    least one nearby passing texel. Expand each such centre by a texel in
    both directions, then take their convex hull in barycentric coordinates.
    """
    coords=np.array(uv).reshape(3,2)*1024.
    a,b,c=coords
    lo,hi=coords.min(0).astype(int),coords.max(0).astype(int)
    y,x=np.mgrid[lo[1]-1:hi[1]+1,lo[0]-1:hi[0]+1]
    use=alpha()[y%1024,x%1024]>=.30
    pts=np.c_[x[use],y[use]]+.5
    inv=np.linalg.inv([b-a,c-a])
    def bary(xy):
        two=(xy-a)@inv
        return np.c_[1-two.sum(1),two]
    # A texel centre may lie just outside the triangle.
    eps=np.max(abs(bary(np.array([a+[u,v] for u in (-1,1) for v in (-1,1)]))-[1,0,0]),0)
    pts=pts[(bary(pts)>=-eps-1.e-8).all(1)]
    if not len(pts):
        return None
    corners=pts[ConvexHull(pts).vertices,None]+[[-1,-1],[-1,1],[1,1],[1,-1]]
    corners=corners.reshape(-1,2)
    return bary(corners[ConvexHull(corners).vertices])


def transparent(tri,uv,active):
    for face,coords in zip(tri,uv):
        if not static_pairs(face[None],active,WIND):
            continue
        hull=support_hull(tuple(coords.ravel()))
        if hull is None:
            continue
        v=hull@face
        fan=np.stack((v[:-2],v[1:-1],np.repeat(v[-1][None],len(v)-2,axis=0)),axis=1)
        check(not static_pairs(fan,active,.07),'review opaque wind contact')


def contact(tri,uv,active,soil):
    i,j,w,_=contacts(tri,active)
    check(len(i)>0 and len(i)%2==0 and (i[::2]==i[1::2]).all() and
          (j[::2]==j[1::2]).all(),'expected segment witnesses')
    def sample(x):
        pts=mix(x[i],w)
        t=((np.arange(21)+.5)/21.)[:,None]
        return pts[::2,None,:]*(1-t)+pts[1::2,None,:]*t
    uvw=sample(uv)
    rc=uvw[:,:,::-1]*alpha().shape-.5
    mask=map_coordinates(alpha(),rc.transpose(2,0,1),mode='grid-wrap',order=1)
    pts=sample(tri).reshape(-1,3)
    above=pts[:,2]-heights(soil,pts[:,:2])
    check(np.isfinite(above).all(),'missing terrain')
    use=(mask.ravel()>.90)&(above>.15)
    if not use.any():
        check(mask.max()==0.,'ambiguous transparency')
        transparent(tri,uv,active)
    return [len(i)//2,mask.max(),use.sum(),above[use].max(initial=0.)]


def discover(world,rows,xyz):
    # Scan every shrub in the city against the two modified MI79 volumes.
    ids=np.array([i for i,r in enumerate(rows) if r[1] in SHRUB])
    points=xyz[ids]
    radii=np.array([np.abs(plant(rows[i][1])[0]).max()*rows[i][-1] for i in ids])
    for tile in (15,34):
        origin=np.array(world['tiles'][tile]['center'])*.01
        src,_,_=section(FENCES/'Before'/f'detail_{tile}.p35')
        sheets=src[:,:3].reshape(-1,4,3)*.01+origin
        dst,_,f=section(FENCES/'After'/f'detail_{tile}.p35')
        fence=dst[f,:3]*.01+origin
        a,b=sheets[:,0,:2],sheets[:,1,:2]
        d=b-a
        lo,hi=fence.min(1),fence.max(1)
        close=((points+radii[:,None]+WIND>=lo.min(0))&(points-radii[:,None]-WIND<=hi.max(0))).all(1)
        for i in ids[close]:
            row=rows[i]
            p=xyz[i]
            tri=plant(row[1])[0]@matrix(row)+p
            active=fence[((hi>=tri.min((0,1))-WIND)&(lo<=tri.max((0,1))+WIND)).all(1)]
            if not len(active) or not static_pairs(tri,active,WIND):
                continue
            t=np.clip(((p[:2]-a)*d).sum(1)/(d*d).sum(1),0.,1.)
            delta=p[:2]-a-t[:,None]*d
            k=np.linalg.norm(delta,axis=1).argmin()
            n=np.array([-d[k,1],d[k,0]])
            n*=np.sign(n@delta[k])/np.linalg.norm(n)
            gap=(tri[:,:,:2]@n).min()-(active[:,:,:2]@n).max()
            yield i,k,n,GAP-gap,active
    print(len(ids),'retained shrubs scanned at both fences')


@lru_cache(maxsize=None)
def objects(near,name):
    if name not in ('nature_5','nature_6','nature_7','nature_8','nature_9','nature_10'):
        return [('plant',plant(name)[0],WIND*2)]
    birch=int(name[7:])<8
    folders=[DATA/'meshes'] if birch else [near.parent/k for k in ('Near','Mid','Far')]
    wood,leaf=[],[]
    for folder in folders:
        (mi,v,f),(mj,w,g)=parts(folder/(name+'.p35'))
        check((mi,mj)==((60,57) if birch else (61,62)),'tree materials')
        wood.append(v[f])
        leaf.append(w[g])
    return [('wood',np.vstack(wood),GAP),('leaf',np.vstack(leaf),WIND+(.09 if birch else .04))]


def obstacles(near,i,rows,xyz,tree,blocks):
    for key in ('road','mesh','deco','plane'):
        yield key,blocks[key],GAP
    # Search radius includes a 4 m move + 4.4 m shrub + 7 m neighbour + wind.
    for j in sorted(tree.query_ball_point(xyz[i,:2],16.)):
        if i!=j:
            r=rows[j]
            for kind,tri,pad in objects(near,r[1]):
                yield kind,tri@matrix(r)+xyz[j],pad


def emit(path,trees,ids,old,xyz):
    header = """// UE world centimetres. Six MI57 shrubs at the profiled MI79 panels.
// Map data © OpenStreetMap contributors, ODbL 1.0.
#pragma once
#include "PosadkaTreeMoves.h"

namespace PosadkaShrubFence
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


def replay(opt,original,rows,xyz):
    check((opt.out/'PosadkaShrubFence.h').read_bytes()==
          Path('Source/Posadka35/PosadkaShrubFence.h').read_bytes(),'generated header mismatch')
    # TreeStream also verifies repeated Place, disables and ordering.
    negative="""
    for(const auto& M:PosadkaShrubFence::Changes)
    {
        for(int j=0;j<4;++j)
        {
            double a=M.X+(j==0),b=M.Y+(j==1),c=M.Z+(j==2);
            if(PosadkaShrubFence::Place(j==3 ? 1-M.Kind : M.Kind,a,b,c)) return 3;
            if(a!=M.X+(j==0) || b!=M.Y+(j==1) || c!=M.Z+(j==2)) return 4;
        }
    }
"""
    check('int index, north, kind;' in CHECK,'review C++ replay')
    source=CHECK.replace('PosadkaForest::Place','PosadkaForest::Align').replace('int index, north, kind;',negative+'    int index, north, kind;')
    data=''.join(f'{i} {int(j==96)} {name[7:]} {x} {y} {z}\n'
                 for i,(j,name,_,x,y,z,*_) in enumerate(original))
    with tempfile.TemporaryDirectory(dir=opt.out) as folder:
        exe=Path(folder)/'Shrubs.exe'
        subprocess.run([os.getenv('CXX','g++'),'-std=c++20','-Wall','-Wextra','-Werror','-O2',
                        '-ISource/Posadka35','-x','c++','-','-o',exe],input=source,text=True,check=True)
        out=subprocess.check_output([exe],input=data,text=True)
    changes=np.fromstring(out,sep=' ').reshape(-1,5)
    moved={original[int(i)][:3]:np.array(q)*.01 for i,flag,*q in changes if flag}
    dropped={original[int(i)][:3] for i,flag,*_ in changes if not flag}
    check(dropped=={(96,*r) for r in EXPECTED},'exclusions')
    check(len(moved)==48 and set(KEYS)=={key for key in moved if key[1] in SHRUB},'unexpected moves')
    baseline={r[:3]:np.array(r[3:6])*.01 for r in original}
    applied=np.array([moved.get(t[:3],baseline[t[:3]]) for t in rows])
    check(np.max(abs(applied-xyz))<1.e-7,'C++ scene or supplied tree sites mismatch')
    print(len(original),'placements,',len(moved),'runtime moves,',len(dropped),'excluded, no cascades')


def main():
    opt=configure()
    check(opt.sites is not None,'pass --sites from ForestCells.py')
    opt.out.mkdir(parents=True,exist_ok=True)
    world=json.loads(WORLD.read_bytes())
    original,rows,old=positions(world,opt)
    # Rotation preserves radial reach. Verify the fixed neighbourhood bound.
    for name in {r[1] for r in rows}:
        scale=max(r[-1] for r in rows if r[1]==name)
        for _,tri,_ in objects(opt.near,name):
            reach=np.linalg.norm(tri[:,:,:2],axis=2).max()*scale
            check(reach<=(4.4 if name in SHRUB else 7.),'enlarge neighbourhood')
    scene=[(j,k,FENCES/'After'/path.name if path.stem in ('detail_15','detail_34') else path,o)
           for j,k,path,o in files(opt,world)]
    cases=list(discover(world,rows,old))
    check(len(cases)==9,'review nearby shrub count')
    chunks=collect(scene,old[[i for i,*_ in cases],:2])
    near=cKDTree(old[:,:2])
    work={}
    evidence=[]
    for (i,k,n,minimum,active),chunk in zip(cases,chunks):
        blocks=split(chunk)
        r=rows[i]
        tri,uv,_=plant(r[1])
        tri=tri@matrix(r)+old[i]
        result=contact(tri,uv,active,blocks['soil'])
        evidence.append([*r[:3],k,*result])
        if result[2]:
            work[i]=(blocks,k,n,minimum)
    write(opt.out/'ShrubContacts.csv','tile name instance panel segments max_alpha '
          'above_15cm_alpha90_samples highest_m',evidence)
    ids=list(work)
    check([rows[i][:3] for i in ids]==KEYS,'review significant MI57 contacts')
    xyz=old.copy()
    for i,(blocks,k,n,minimum) in work.items():
        r=rows[i]
        local=plant(r[1])[0]@matrix(r)
        tests=list(obstacles(opt.near,i,rows,old,near,blocks))
        xyz[i]=nearest(local,old[i],n,minimum,blocks['soil'],tests)
        print(r[:3],old[i],'->',xyz[i])
    # Check the complete new layout, independently of the search.
    route=roads(world)
    lanes=cKDTree(np.loadtxt(opt.paths,delimiter=',',skiprows=1)[:,2:4])
    moves=[]
    clearance=[]
    near=cKDTree(xyz[:,:2])
    for i,(blocks,k,n,minimum) in work.items():
        r=rows[i]
        p=xyz[i]
        tri,_,roots=plant(r[1])
        tri=tri@matrix(r)+p
        roots=roots@matrix(r)+p
        soil=blocks['soil']
        depth=soil_z(p[:2],soil)-p[2]
        depth9=heights(soil,roots[:,:2])-roots[:,2]
        check(abs(depth-.05)<1.e-5 and depth9.min()>.12,'unsupported card root')
        center=np.array(world['tiles'][r[0]]['center'][:2])*.01
        bound=130.-np.abs(tri[:,:,:2]-center).max()-WIND
        check(bound>0. and cell(*p[:2])==cell(*old[i,:2]),'tile or cell changed')
        for key,other,margin in obstacles(opt.near,i,rows,xyz,near,blocks):
            check(not static_pairs(tri,other,margin),f'{r[:3]} contact with {key}')
        rad=np.linalg.norm(tri[:,:,:2]-p[:2],axis=2).max()+WIND
        road=distance(p[:2],blocks['road'])-rad
        line=route.query(p[:2])[0]-rad-2.75-.06
        lane=lanes.query(p[:2])[0]-rad-2.75
        check(min(road,line,lane)>.2,'road clearance')
        delta=p[:2]-old[i,:2]
        gap=n@delta-minimum+GAP-WIND
        check(gap>=.03-1.e-5,'panel separation')
        moves.append([*r[:3],*np.round(np.r_[old[i],p]*100.,3),np.linalg.norm(delta),depth])
        clearance.append([*r[:3],cell(*p[:2]),k,*n,gap,bound,depth9.min(),depth9.max(),road,line,lane])
    unchanged={i for i,*_ in cases}-set(ids)
    check({i for i,*_ in discover(world,rows,xyz)}==unchanged,'unexpected residual cards')
    emit(opt.out/'PosadkaShrubFence.h',rows,ids,old,xyz)
    write(opt.out/'ShrubMoves.csv','tile name instance old_x_cm old_y_cm old_z_cm '
          'new_x_cm new_y_cm new_z_cm shift_m depth_m',moves)
    write(opt.out/'ShrubClear.csv','tile name instance cell panel nx ny normal_gap_m tile_gap_m '
          'min_root_depth_m max_root_depth_m road_m route_m lanes_m',clearance)
    replay(opt,original,rows,xyz)
    print('Six shrubs corrected. Three transparent margins verified on the source alpha mask.')


if __name__=='__main__':
    main()
