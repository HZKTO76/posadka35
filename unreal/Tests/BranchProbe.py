"""Walkway MI70, city_4. Verify 2.25 m headroom against all retained trees.
From unreal/ after ForestCells.py --before-walk and the current ForestCells.py:
python3 -B Tests/BranchProbe.py --out Saved/Walk
Exact static P35M geometry including each spruce LOD. Evaluate all foliage
cards as opaque unless a conservative source MI57 alpha bound excludes them.
No UE, compression, mip selection or dynamic scene simulation.
© OpenStreetMap contributors, ODbL 1.0.
"""
import argparse
import json
from functools import lru_cache
from pathlib import Path

import numpy as np

from FenceShrub import alpha
from ForestCells import coordinates,WORLD
from NorthPlants import DATA,check,read,write
from TreeMove import distance,matrix

HEIGHT=2.25
LOD=('Near','Mid','Far')
BIRCH=('nature_5','nature_6','nature_7')


@lru_cache(maxsize=None)
def mesh(folder,name,lod):
    path=(DATA/'meshes' if name in BIRCH else folder/lod)/(name+'.p35')
    result=[]
    for mi,vb,ib in read(path):
        v=np.frombuffer(vb,'<f4').reshape(-1,9)[:,:8].astype(float)
        f=np.frombuffer(ib,'<u4').reshape(-1,3)
        result.append((mi,v[f,:3]*.01,v[f,6:8]))
    check([m for m,_,_ in result]==([60,57] if name in BIRCH else [61,62]),'review tree sections')
    return result


def cut(planes):
    # Clip a tree triangle, in its barycentric domain, by five linear
    # inequalities. Works with vertical and nearly edge-on triangles.
    p=np.eye(3)
    for side in planes.T:
        dist=p@side
        if dist.min()>=0.:continue
        if dist.max()<0.:return None
        poly=[]
        for i,v in enumerate(p):
            a,b=dist[i-1],dist[i]
            if (a>=0.)!=(b>=0.):
                poly.append(p[i-1]+(v-p[i-1])*(a/(a-b)))
            if b>=0.:poly.append(v)
        p=np.array(poly)
    return p


def probe(tri,walk,pad=0.):
    # Reject by projected AABB. The prism sides come from projected
    # barycentric coordinates. Height is relative to the actual MI70 face.
    lo=tri.min(1)
    hi=tri.max(1)
    for face,g in enumerate(walk):
        low,high=g.min(0),g.max(0)
        selected=np.flatnonzero(((lo[:,:2]<=high[:2]+pad)&(hi[:,:2]>=low[:2]-pad)).all(1)&
                                 (lo[:,2]<=high[2]+HEIGHT+pad)&(hi[:,2]>=low[2]-pad))
        if not len(selected):continue
        inv=np.linalg.inv(np.c_[g[:,:2],np.ones(3)])
        bary=tri[selected,:,:2]@inv[:2]+inv[2]
        h=tri[selected,:,2]-bary@g[:,2]
        # Independent displacement bound. The plane slopes are included
        # in the vertical margin and each side's outward offset.
        side=bary+pad*np.linalg.norm(inv[:2],axis=0)
        z=pad*(1.+np.linalg.norm(inv[:2]@g[:,2]))
        planes=np.dstack((side,h+z,HEIGHT-h+z))
        for j in np.flatnonzero((planes.max(1)>=0.).all(1)):
            poly=cut(planes[j])
            if poly is None:continue
            i=selected[j]
            yield i,136+face,poly,(poly@h[j]).min()


def max_alpha(uv):
    # A bilinear value cannot exceed any of the four source samples' maximum.
    # Cover the whole clipped polygon, plus full support of the interpolation.
    img=alpha()
    rc=uv[:,::-1]*img.shape-.5
    lo=np.floor(rc.min(0)).astype(int)
    hi=np.floor(rc.max(0)).astype(int)+2
    y,x=np.mgrid[lo[0]:hi[0],lo[1]:hi[1]]
    return img[y%img.shape[0],x%img.shape[1]].max()


def verify(folder,spruces):
    world=json.loads(WORLD.read_bytes())
    before=coordinates(folder/'Before/Sites.csv')
    after=coordinates(folder/'Sites.csv')
    check(before.keys()==after.keys() and len(after)==50878,'population mismatch')
    changed={k for k in before if before[k]!=after[k]}
    check(changed=={('detail_4','nature_'+str(s),n) for s,n in
          [(6,2),(6,14),(8,54),(10,0),(9,50),(10,54)]},'unexpected change')
    tile=world['tiles'][4]
    vb,ib=next((v,f) for m,v,f in read(DATA/'meshes/city_4.p35') if m==70)
    vertices=np.frombuffer(vb,'<f4').reshape(-1,9)[:,:3].astype(float)*.01
    faces=np.frombuffer(ib,'<u4').reshape(-1,3)
    walk=vertices[faces[136:198]]+np.array(tile['center'])*.01
    check(len(walk)==62,'missing MI70')
    bounds={}
    for name in sorted({k[1] for k in after}):
        bounds[name]=max(np.linalg.norm(t[:,:,:2],axis=2).max()
                         for lod in LOD for _,t,_ in mesh(spruces,name,lod))
    transforms={(t['deco'] or f'tile_{j}',g['mesh'],i):r for j,t in enumerate(world['tiles'])
                for g in t['foliage'] if g['trunk'] for i,r in enumerate(g['instances'])}
    def candidates(sites):
        rows=list(sites)
        xy=np.array(list(sites.values()))[:,:2]
        r=np.array([bounds[k[1]]*transforms[k][-1]+.09 for k in rows])
        delta=np.maximum(0.,np.maximum(walk[:,:,:2].min((0,1))-xy,xy-walk[:,:,:2].max((0,1))))
        return [rows[j] for j in np.flatnonzero(np.linalg.norm(delta,axis=1)<=r)
                if distance(xy[j],walk)<=r[j]]
    wood,leaves=[],[]
    for state,sites in [('before',before),('after',after)]:
        near=candidates(sites)
        print(state,len(sites),'trees,',len(near),'within full crown reach')
        for key in near:
            name=key[1]
            p=np.array(sites[key])
            transform=matrix(transforms[key])
            for lod in (('Near',) if name in BIRCH else LOD):
                (mi,t,_),(mj,f,uv)=mesh(spruces,name,lod)
                hits=list(probe(t@transform+p,walk))
                wood.append([state,*key,lod,mi,len(hits),min((max(0.,r[-1]) for r in hits),default='')])
                if state=='before':continue
                posed=f@transform+p
                for pad in (0.,.09 if mj==57 else .04):
                    for i,j,q,h in probe(posed,walk,pad):
                        opacity=max_alpha(q@uv[i]) if mj==57 else 1.
                        leaves.append([*key,lod,mj,pad,i,j,h,opacity])
    write(folder/'WalkWood.csv','stage tile name instance lod mi pairs floor_m',wood)
    write(folder/'WalkLeaves.csv','tile name instance lod mi pad_m tree_face path_face min_height_m max_alpha',leaves)
    old={tuple(r[1:4]) for r in wood if r[0]=='before' and r[6]}
    check(old==changed and not any(r[6] for r in wood if r[0]=='after'),'remaining wood over MI70')
    check(leaves and all(r[-1]<.30 for r in leaves),'potential opaque canopy over MI70')
    print('Six wood obstructions cleared,',sum(r[5]==0 for r in leaves),'static leaf contacts,',
          'maximum source alpha including motion margin',max(r[-1] for r in leaves))


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--out',type=Path,default=Path('Saved/Walk'))
    cli.add_argument('--spruces',type=Path,default=Path('Saved/SpruceCollar/Final'))
    args=cli.parse_args()
    verify(args.out,args.spruces)
