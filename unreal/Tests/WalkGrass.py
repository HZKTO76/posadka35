"""Validate the C3 P35F mask against all 62 P35M faces in plan.
From unreal/ after RestoreData: python3 -B Tests/WalkGrass.py --out Saved/Walk
The report includes conservative grass card contacts before alpha and wind.
© OpenStreetMap contributors, ODbL 1.0.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
import tempfile

import numpy as np

from ForestCells import WORLD
from NorthPlants import DATA,check,parts,write
from ShrubSearch import heights
from SpruceCollar import contacts
from TreeMove import distance


def runtime(folder):
    with tempfile.TemporaryDirectory(dir=folder) as td:
        exe=Path(td)/'WalkGrass.exe'
        subprocess.run([os.getenv('CXX','g++'),'-std=c++20','-O2','-Werror','-Wall','-Wextra',
                        '-Wshadow','-pedantic','-ISource/Posadka35',Path(__file__).with_suffix('.cpp'),
                        '-o',exe],check=True)
        text=subprocess.check_output([exe,DATA/'runtime/flora.bin'],text=True)
    return np.fromstring(text,sep=' ').reshape(-1,8)


def border(walk):
    edge=walk[:,[[0,1],[1,2],[2,0]],:2].reshape(-1,2,2)
    reverse=edge[:,0,0]>edge[:,1,0]
    edge[reverse]=edge[reverse,::-1]
    key,count=np.unique(edge,axis=0,return_counts=True)
    rim=key[count==1]
    check(count.max()==2 and len(rim)==64,'MI70 topology')
    return rim[:,[0,1,1]]


def validate(folder):
    folder.mkdir(exist_ok=True,parents=True)
    world=json.loads(WORLD.read_bytes())
    tile=world['tiles'][4]
    source=DATA/'meshes'/(tile['mesh']+'.p35')
    _,v,f=next(s for s in parts(source) if s[0]==70)
    walk=v[f[136:198]]+np.array(tile['center'])*.01
    edge=border(walk)
    lengths=np.linalg.norm(walk[:,:,:2]-np.roll(walk[:,:,:2],1,axis=1),axis=2)
    check(len(walk)==62 and np.max(abs(lengths.min(1)-2.4))<.0001,'MI70 width')
    plants=runtime(folder)
    level=heights(walk,plants[:,:2])
    remove=np.isfinite(level)
    check(remove.sum()==113 and np.array_equal(remove,plants[:,7]==0),'wrong root filtering')
    gap=np.array([distance(q[:2],edge) for q in plants])
    check(gap.min()>.0001,'root at floating-point boundary')
    meshes=[np.vstack([v[f] for _,v,f in parts(DATA/'meshes'/(name+'.p35'))]) for name in world['meadow']]
    rows=[]
    for i,(x,y,z,a,w,h,k,keep) in enumerate(plants):
        tri=meshes[int(k)]
        if gap[i]>np.max(np.linalg.norm(tri[:,:,:2],axis=2))*w and keep:continue
        c,s=w*np.cos(a),w*np.sin(a)
        posed=tri@np.array([[c,s,0.],[-s,c,0.],[0.,0.,h]])+[x,y,z]
        hit=len(contacts(posed,walk)[0])
        check(keep or hit,'unconfirmed P35M crossing')
        if hit:
            rows.append([x,y,z,int(k),int(keep),gap[i],hit,
                         '' if keep else level[i],'' if keep else posed[:,:,2].max()-level[i]])
    write(folder/'WalkGrass.csv','x_m y_m z_m type kept edge_m card_hits path_z_m top_m',rows)
    print('P35M roots inside',remove.sum(),'outside',(~remove).sum(),'min inside and outside margins m',
          gap[remove].min(),gap[~remove].min(),'retained edge contacts before alpha',sum(r[4] for r in rows))


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--out',type=Path,default=Path('Saved/Walk'))
    validate(cli.parse_args().out)
