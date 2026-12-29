"""After RestoreData and SpruceCollar, from unreal/ use:
python3 -B Tests/WalkRoots.py --out Saved/Walk --end Saved/NorthEnd
Read-only P35M and live placement test. Metres. No visibility or GPU claims.
Map data © OpenStreetMap contributors, ODbL 1.0.
"""
import json
import os
from pathlib import Path
import subprocess
import tempfile

import numpy as np
from scipy.spatial import ConvexHull,cKDTree

from FenceShrub import objects
from ForestCells import WORLD
from NorthPlants import check,parts,write
from SpruceCollar import contacts
from TreeMove import collect,configure,distance,files,geometry,matrix,roads,soil_z,split,static_pairs

KEYS=((4,'nature_10',0),(4,'nature_8',54),(4,'nature_6',2),(4,'nature_6',14),(4,'nature_9',50),(4,'nature_10',54))


def runtime(world,opt):
    rows=[(j,g['mesh'],i,*r) for j,tile in enumerate(world['tiles'])
          for g in tile['foliage'] for i,r in enumerate(g['instances'])]
    src=Path(__file__).with_suffix('.cpp')
    with tempfile.TemporaryDirectory(dir=opt.out) as folder:
        exe=Path(folder)/'WalkRoots.exe'
        subprocess.run([os.getenv('CXX','g++'),'-std=c++20','-Wall','-Wextra','-Werror','-Wshadow',
                        '-pedantic','-O2','-ISource/Posadka35',src,'-o',exe],check=True)
        txt=''.join(f'{j} {name[7:]} {i} {x} {y} {z}\n' for j,name,i,x,y,z,*_ in rows)
        out=subprocess.check_output([exe],input=txt,text=True)
    keep=np.fromstring(out,sep=' ').reshape(-1,4)
    ids=keep[:,0].astype(int)
    check(len(ids)==84883 and (np.diff(ids)>0).all(),'unexpected runtime ordering')
    live=[rows[i] for i in ids]
    xyz=keep[:,1:]*.01
    targets=[i for i,r in enumerate(live) if r[:3] in KEYS]
    check(len(targets)==6 and {live[i][:3] for i in targets}==set(KEYS),'unexpected path movements')
    targets.sort(key=lambda i:KEYS.index(live[i][:3]))
    return live,xyz,targets


def below(t,z):
    # All vertices below z and cuts with the plane for crossing edges.
    q=np.roll(t,1,axis=1)
    mask=(t[:,:,2]<=z)!=(q[:,:,2]<=z)
    a,b=t[mask],q[mask]
    cut=a+(b-a)*((z-a[:,2])/(b[:,2]-a[:,2]))[:,None]
    return np.vstack((t[t[:,:,2]<=z],cut))


def clear(plant,walk,z,margin):
    pts=below(plant,z)[:,:2]
    body=pts[ConvexHull(pts).vertices]
    for tri in walk[:,:,:2]:
        # The projection of the lower crown must be separated in XY.
        n=np.vstack((np.roll(body,1,axis=0)-body,np.roll(tri,1,axis=0)-tri))[:,::-1]*[-1.,1.]
        n=n[np.linalg.norm(n,axis=1)>1.e-6]
        n/=np.linalg.norm(n,axis=1)[:,None]
        x=body@n.T
        y=tri@n.T
        if max((x.min(0)-y.max(0)).max(),(y.min(0)-x.max(0)).max())<=margin:
            return False
    return True


def main():
    opt=configure()
    opt.out.mkdir(exist_ok=True,parents=True)
    world=json.loads(WORLD.read_bytes())
    live,xyz,ids=runtime(world,opt)
    scene=list(files(opt,world))
    path,origin=next((path,o) for j,k,path,o in scene if j==4 and k=='mesh')
    _,vertices,faces=next(row for row in parts(path) if row[0]==70)
    source=vertices[faces]+origin
    # Face range of the original 2.4 m wide strip.
    walk=source[136:198]
    check(len(walk)==62 and np.max(abs(np.linalg.norm(walk[:,:,:2]-np.roll(walk[:,:,:2],1,axis=1),
          axis=2).min(1)-2.4))<.0001,'review walkway')
    route=roads(world)
    tree=cKDTree(xyz[:,:2])
    moves,checks=[],[]
    for i,chunk in zip(ids,collect(scene,xyz[ids,:2])):
        r=live[i]
        old=np.array(r[3:6])*.01
        p=xyz[i]
        t=matrix(r)
        stem=geometry(opt.near,r[1])[0]@t
        prior=len(contacts(stem+old,source)[0])
        check((prior>0)==(r[:3] in KEYS[:4]) and not len(contacts(stem+p,source)[0]),'root/pavement contacts')
        blocks=split(chunk)
        depth=soil_z(p[:2],blocks['soil'])-p[2]
        check(abs(depth-.05)<1.e-5,'root depth')
        wood,leaf=objects(opt.near,r[1])
        body=wood[1]@t+p
        crown=leaf[1]@t+p
        wind=.09 if r[1]=='nature_6' else .04
        shape=np.vstack((body,crown))
        radius=np.linalg.norm(shape[:,:,:2]-p[:2],axis=2).max()+wind
        pathgap=distance(p[:2],walk)-.22*r[-1]
        edge=130.-abs(p[:2]-origin[:2]).max()
        road=min(44.,distance(p[:2],blocks['road']))-radius
        center=route.query(p[:2])[0]-radius-2.81
        check(min(pathgap,edge-radius,road,center)>.2,'road or streaming bound')
        near=walk[((walk[:,:,:2].max(1)>=p[:2]-radius-.2)&
                   (walk[:,:,:2].min(1)<=p[:2]+radius+.2)).all(1)]
        # Evaluate every nearby projected face and require 2.25 m of
        # vertical space even after worst-case wind. No alpha mask exemptions.
        ceiling=near[:,:,2].max(initial=p[2])+2.25+wind
        check(clear(shape,near,ceiling,.20+wind),'lower crown in path')
        solids=np.vstack([blocks[k] for k in ('mesh','road','deco','plane')])
        check(not static_pairs(shape,solids,wind+.03),'solid geometry')
        overlaps=0
        for j in tree.query_ball_point(p[:2],radius+7.2):
            if i==j:
                continue
            other=live[j]
            for kind,tri,pad in objects(opt.near,other[1]):
                q=tri@matrix(other)+xyz[j]
                check(not static_pairs(body,q,pad),'woody contact')
                count=static_pairs(crown,q,pad)
                check(not count or (kind=='leaf' and r[1]=='nature_6'),'crown touches solid')
                overlaps+=count
        moves.append([*r[:3],*[f'{v:.3f}' for v in np.r_[old,p]*100.]])
        checks.append([*r[:3],prior,np.linalg.norm((old-p)[:2]),depth,pathgap,road,center,edge,overlaps])
    check(sum(r[3] for r in checks)==458,'source intersections')
    write(opt.out/'WalkMoves.csv','tile name instance old_x_cm old_y_cm old_z_cm new_x_cm new_y_cm new_z_cm',moves)
    write(opt.out/'WalkClear.csv','tile name instance old_edge_hits shift_m depth_m capsule_walk_xy_m '
          'road_lower_m route_m tile_edge_m leaf_pairs_with_margin',checks)
    print('84,922 input sites, 39 exclusions, 48 previous moves, 6 new moves')
    print('458 root/pavement hits to zero, 2.25 m headroom for the six crowns')
    print('Conservative leaf / leaf pairs with wind',sum(row[-1] for row in checks))


if __name__=='__main__':
    main()
