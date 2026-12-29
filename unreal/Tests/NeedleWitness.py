"""Before and after moving the detail_15 spruce. CPU mip 0, no BC or visibility test.
Run from unreal/ with --out Saved/FenceTrees and --near Saved/SpruceCollar/Final/Near.
Map © OpenStreetMap contributors, ODbL 1.0.
"""
from pathlib import Path
import json
import numpy as np
from PIL import Image
from scipy.ndimage import map_coordinates
from FenceProfile import section
from ForestCells import WORLD,catalog,resolved
from NorthPlants import check,write,DATA
from SpruceCollar import contacts,mix
from SpruceShader import wind
from SpruceSoil import configure
from StationSash import read
from TreeRoofs import matrix


def main():
    opt=configure()
    mat=json.loads((DATA/'materials.json').read_bytes())[62]
    with Image.open(DATA/'textures'/(mat['base']+'.png')) as file:
        alpha=np.asarray(file.convert('RGBA'),dtype=float)[:,:,3]/255.
    world=json.loads(WORLD.read_bytes())
    origin=np.array(world['tiles'][15]['center'])*.01
    v,_,f=section(Path('Saved/Fences/After/detail_15.p35'))
    fence=v[f,:3]*.01+origin
    lo,hi=fence.min(1),fence.max(1)
    original=list(catalog())
    result=[]
    for label,trees in [('before',original),('after',resolved(original))]:
        obj,=[o for o in trees if (o.tile,o.species,o.index)==('detail_15',8,3)]
        rows=[]
        for lod in ('Near','Mid','Far'):
            (vb,ib),=[(vb,ib) for mi,vb,ib in read(opt.near.parent/lod/'nature_8.p35') if mi==62]
            vert=np.frombuffer(vb,'<f4').reshape(-1,9)
            tri=np.frombuffer(ib,'<u4').reshape(-1,3)
            p=vert[:,:3]@matrix(obj)+np.array(obj[3:6])
            uv=vert[:,6:8].astype(float)
            a=p[tri]*.01
            selected=fence[((hi>=a.min((0,1))-.04)&(lo<=a.max((0,1))+.04)).all(1)]
            l,r=selected.min(1),selected.max(1)
            use=((a.min(1)<=r.max(0,initial=-np.inf)+.04)&(a.max(1)>=l.min(0,initial=np.inf)-.04)).all(1)
            idx=tri[use]
            valid=(((a[use].min(1)[:,None]<=r+.04)&(a[use].max(1)[:,None]>=l-.04)).all(2)).any(0)
            target=selected[valid]
            for step in range(-1,64):
                moved=p if step<0 else p+wind(p,uv,step*.125)
                if len(idx) and len(target):
                    left,right,u,w=contacts(moved[idx]*.01,target)
                else:
                    left=[]
                hits=solid=0
                high=0.
                if len(left):
                    check(len(left)%2==0 and (left[::2]==left[1::2]).all() and (right[::2]==right[1::2]).all(),'segment')
                    pairs=mix(uv[idx[left]],u)
                    t=np.linspace(0.,1.,17)
                    q=(pairs[::2,None,:]*(1.-t[:,None])+pairs[1::2,None,:]*t[:,None]).reshape(-1,2)
                    rc=q[:,::-1]*alpha.shape-.5
                    passes=map_coordinates(alpha,rc.T,mode='nearest',order=1)*mat['opacity']
                    hits=len(passes)
                    high=passes.max()
                    solid=int((passes>=.33).sum())
                rows.append([lod,step,step*.125,len(left)//2,hits,solid,high])
            print(lod, 'of 65 poses crossing',sum(r[3]>0 for r in rows if r[0]==lod),
                  'passing .33',sum(r[5]>0 for r in rows if r[0]==lod),'max alpha',max(r[6] for r in rows if r[0]==lod))
        check(len(rows)==195 and all((r[5]>0 if label=='before' else r[3]==0) for r in rows),
              'unexpected alpha or geometry contact '+label)
        result.extend([[label,*row] for row in rows])
    write(opt.out/'NeedleWitness.csv','state lod step seconds intersections samples passing max_alpha',result)


if __name__=='__main__':
    main()
