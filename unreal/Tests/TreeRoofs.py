"""Find real P35M stem/roof intersections and resolve only confirmed cases.
Use after SpruceSoil.py with the same paired city exports. No UE or visibility
assumptions. Map data © OpenStreetMap contributors, ODbL 1.0.
"""
from functools import lru_cache
import csv
import json
from pathlib import Path

import numpy as np
from scipy.spatial import cKDTree

from NorthCanopy import static_pairs
from NorthPlants import DATA, EXPECTED, check, parts, write
from SpruceCollar import STEM, contacts, mix
from SpruceSoil import NORTH, SPECIES, configure, files, gaps, layout

BIRCH = ('nature_5','nature_6','nature_7')


def objects(world,opt):
    trees,xyz,moved = layout(world,opt.out)
    extra = [(j,g['mesh'],k,*r) for j,t in enumerate(world['tiles']) for g in t['foliage']
             for k,r in enumerate(g['instances']) if g['mesh'] in BIRCH and
             not (t['deco']==NORTH and (g['mesh'],k) in EXPECTED)]
    check(len(extra)==19039,'unexpected birch count')
    return trees+extra,np.vstack((xyz,np.array([r[3:6] for r in extra])*.01))


@lru_cache(maxsize=None)
def geometry(folder,name,stage='Near'):
    path = DATA/'meshes' if name in BIRCH else folder.parent/stage
    (bark,v,f),(leaves,w,g) = parts(path/(name+'.p35'))
    birch = name in BIRCH
    check((bark,leaves)==((60,57) if birch else (61,62)),'material grouping')
    n = 281 if birch else {'Near':STEM,'Mid':154,'Far':67}[stage]
    selected = (f<n).all(1)
    check(not ((f<n).any(1)&~selected).any(),'cross-section face')
    return v[f[selected]],np.concatenate((v[f],w[g]))


def matrix(obj):
    a = np.deg2rad(obj[-2])
    c,s = np.cos(a),np.sin(a)
    return obj[-1]*np.array([[c,s,0.],[-s,c,0.],[0.,0.,1.]])


def roofscan(opt,scene,trees,xyz):
    # Roof planes in the original city batches, not adjacent gable walls.
    # Keep a face only where its edge pierces the stem or vice versa.
    radii = {k:np.linalg.norm(geometry(opt.near,k)[0][:,:,:2],axis=2).max() for k in SPECIES+BIRCH}
    r = np.array([radii[t[1]]*t[-1] for t in trees])
    grid = cKDTree(xyz[:,:2])
    records = []
    for j,key,path,origin in scene:
        if key!='mesh':
            continue
        for mi,v,f in parts(path):
            if mi not in (65,68,70):
                continue
            tri = v[f]+origin
            n = np.cross(tri[:,1]-tri[:,0],tri[:,2]-tri[:,0])
            faces = np.where((abs(n[:,2])>.5*np.linalg.norm(n,axis=1))&(abs(n[:,2])>1.))[0]
            tri = tri[faces]
            if not len(tri):
                continue
            lo,hi = tri[:,:,:2].min(1),tri[:,:,:2].max(1)
            near = grid.query_ball_point((lo+hi)*.5,(hi-lo).max(1)*.5+r.max(),p=np.inf)
            a = np.hstack(near).astype(int)
            b = np.repeat(np.arange(len(tri)),list(map(len,near)))
            ids = gaps(xyz[a],tri[b])<r[a]
            a,b = a[ids],b[ids]
            for i in np.unique(a):
                obj = trees[i]
                stem = geometry(opt.near,obj[1])[0]@matrix(obj)+xyz[i]
                selected = b[a==i]
                left,right,u,_ = contacts(stem,tri[selected])
                points = mix(stem[left],u)
                use = points[:,2]>xyz[i,2]+1.6
                if not use.any():
                    continue
                height = points[use,2]-xyz[i,2]
                touched = np.unique(faces[selected[right[use]]])
                records.append([int(i),obj[0],obj[1],obj[2],*xyz[i],path.stem,mi,
                    ' '.join(str(k) for k in touched),int(use.sum()),height.min(),height.max()])
    return records


def main():
    opt = configure()
    opt.out.mkdir(exist_ok=True,parents=True)
    world = json.loads((DATA/'runtime/world.json').read_bytes())
    trees,xyz = objects(world,opt)
    scene = list(files(opt,world))
    records = roofscan(opt,scene,trees,xyz)
    write(opt.out/'Roofs.csv','row tile species instance x y origin_z mesh mi faces crossings '
          'low_relative_m high_relative_m',records)
    for row in records:
        print(row[:4],row[7:10],np.round(row[-2:],2))
    print('total',len(records),'spruce',sum(row[2] in SPECIES for row in records))


if __name__=='__main__':
    main()
