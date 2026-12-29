"""Static and wind-bounded P35M checks for the two revised profiled fence meshes.
Run from unreal/ after Tests/Fence.cpp. No Unreal Engine run.
Map © OpenStreetMap contributors, ODbL 1.0.
"""
import argparse
from pathlib import Path
import json
import numpy as np
from scipy.spatial import cKDTree
from ForestCells import catalog,resolved,WORLD
from FenceProfile import section
from NorthCanopy import static_pairs
from NorthPlants import check,write
from TreeRoofs import BIRCH,SPECIES,matrix,geometry
from SpruceCollar import contacts
from NorthPlants import parts


def solid_hits(tri,scene):
    clipped=tri[((tri.min(1)<=scene.max((0,1)))&(tri.max(1)>=scene.min((0,1)))).all(1)]
    total=0
    if len(clipped):
        lo,hi=clipped.min((0,1)),clipped.max((0,1))
        near=scene[((scene.min(1)<=hi)&(scene.max(1)>=lo)).all(1)]
        for j in range(0,len(near),160):
            left=contacts(clipped,near[j:j+160])[0]
            total+=len(left)
    return total


def main():
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('folder',type=Path)
    cli.add_argument('--near',type=Path,default=Path('Saved/SpruceCollar/Final/Near'))
    cli.add_argument('--out',type=Path,default=Path('Saved/FenceMetal/FenceTrees.csv'))
    opt=cli.parse_args()
    trees=list(resolved(list(catalog()),before_pitch=True))
    check(len(trees)==50901,'wrong tree count')
    pos=np.array([r[3:6] for r in trees])*.01
    scale=np.array([r.scale for r in trees])
    names=['nature_'+str(r.species) for r in trees]
    world=json.loads(WORLD.read_bytes())
    radii = {name:max(np.linalg.norm(geometry(opt.near,name,lod)[1][:,:,:2],axis=2).max()
                      for lod in ('Near','Mid','Far')) for name in BIRCH+SPECIES}
    r=np.array([radii[n] for n in names])*scale
    pad=np.array([.09 if n in BIRCH else .04 for n in names])
    index=cKDTree(pos[:,:2])
    rows=[]
    for tile in (15,34):
        path=f'detail_{tile}.p35'
        origin=np.array(world['tiles'][tile]['center'])*.01
        old,_,faces=section(opt.folder/'Before'/path)
        source=old[faces,:3]*.01+origin
        v,_,f=section(opt.folder/'After'/path)
        points=v[f,:3]*.01+origin
        low,high=points.min(1),points.max(1)
        # Reject a whole panel only with a broad-phase safety margin > 25 cm.
        probes=source[:,:,:2].mean(1)
        limit=np.linalg.norm(source[:,:,:2]-probes[:,None],axis=2).max()
        broad=np.unique(np.hstack(index.query_ball_point(probes,limit+(r+pad).max()+.25))).astype(int)
        for i in broad:
            xy=pos[i,:2]
            name=names[i]
            radius=r[i]+pad[i]+.10
            subset=points[((low[:,:2]<=xy+radius)&(high[:,:2]>=xy-radius)).all(1)]
            if not len(subset):
                continue
            obj=trees[i]
            lods=('Near',) if name in BIRCH else ('Near','Mid','Far')
            for lod in lods:
                stem,mesh=geometry(opt.near,name,lod)
                def test(body,scene,margin):
                    tri=body@matrix(obj)+pos[i]
                    lo=scene.min((0,1))-margin
                    hi=scene.max((0,1))+margin
                    tri=tri[((tri.min(1)<=hi)&(tri.max(1)>=lo)).all(1)]
                    return static_pairs(tri,scene,margin) if len(tri) else 0
                row=[tile,obj.tile,name,obj.index,lod,test(stem,subset,0.),test(mesh,source,pad[i]),
                     test(mesh,subset,pad[i])]
                if row[-1] and name in SPECIES:
                    mi,verts,faces=next(iter(parts(opt.near.parent/lod/(name+'.p35'))))
                    check(mi==61,'wood material')
                    wood=verts[faces]@matrix(obj)+pos[i]
                    row += [solid_hits(wood,source),solid_hits(wood,subset)]
                else:
                    row += [0,0]
                print(*row)
                rows.append(row)
    check(rows,'no candidate trees checked')
    write(opt.out,'fence_tile tree_tile name idx lod current_stem prior_canopy_wpo current_canopy_wpo prior_wood_hits current_wood_hits',rows)
    print('candidates',len(set(tuple(r[1:4]) for r in rows)),'models',len(rows))
    check(not any(row[5] or row[7]>0 and not row[6] for row in rows),'review new tree contact')


if __name__=='__main__':
    main()
