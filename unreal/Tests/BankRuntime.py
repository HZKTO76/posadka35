"""Read-only replay of the full planting pipeline against the fitted stream.
From unreal/ after ForestCells, BankSites and StreamFit:
python3 -B Tests/BankRuntime.py --out Saved/Bank --end Saved/NorthEnd --stream Saved/StreamVerify
Metres. Map data © OpenStreetMap contributors, ODbL 1.0.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

import numpy as np

from BankSites import live_sites,surface
from NorthPlants import DATA,check,parts,write
from SpruceCollar import contacts,mix
from SpruceSoil import configure,files
from StadiumPreview import entries
from StreamPlants import Surface
from TreeRoofs import geometry,matrix
from TreeStream import CHECK


def runtime(world,opt):
    records=[(j,g['mesh'],i,*r) for j,t in enumerate(world['tiles']) for g in t['foliage']
             for i,r in enumerate(g['instances'])]
    text=''.join(f'{k} {int(j==96)} {m[7:]} {x} {y} {z}\n'
                 for k,(j,m,_,x,y,z,*_) in enumerate(records))
    with tempfile.TemporaryDirectory(dir=opt.out) as tmp:
        exe=Path(tmp)/'BankRuntime.exe'
        subprocess.run([os.getenv('CXX','g++'),'-std=c++20','-O2','-Wall','-Wextra','-Werror',
                        '-ISource/Posadka35','-x','c++','-','-o',exe],input=CHECK,text=True,check=True)
        output=subprocess.check_output([exe],input=text,text=True)
    changes=np.fromstring(output,sep=' ').reshape(-1,5)
    live=np.ones(len(records),bool)
    xyz=np.array([r[3:6] for r in records])*.01
    ids=changes[:,0].astype(int)
    live[ids]=changes[:,1].astype(bool)
    xyz[ids]=changes[:,2:]*.01
    rows,previous=live_sites(world,opt.out/'Before')
    check(len(records)==84922 and live.sum()==84883 and len(changes)==39+64+22,'unexpected forest totals')
    check([r[:3] for i,r in enumerate(records) if live[i]]==[r[:3] for r in rows],'exclusion drift')
    actual=xyz[live]
    bank=entries(opt.out/'BankMoves.csv')
    expected=previous.copy()
    for i,r in enumerate(rows):
        if r[:3] not in bank:continue
        rec=bank[r[:3]]
        old,new=(np.array([float(rec[s+'_'+a+'_cm']) for a in 'xyz'])*.01 for s in ('old','new'))
        check(np.array_equal(previous[i],old),'old placement mismatch')
        expected[i]=new
    check(len(bank)==22 and np.array_equal(actual,expected),'unexpected live placement')
    return rows,previous,actual


def main(opt,folder):
    world=json.loads((DATA/'runtime/world.json').read_bytes())
    rows,old,xyz=runtime(world,opt)
    scene=list(files(opt,world))
    water,ground,_=surface(scene,folder)
    rail=Surface(np.vstack([v[f]+o for _,key,path,o in scene if key!='deco'
                            for mi,v,f in parts(path) if mi==75]))
    near=np.linalg.norm(xyz[:,:2]-[546.9525,343.3273],axis=1)<23.
    previous=np.linalg.norm(old[:,:2]-[546.9525,343.3273],axis=1)<23.
    check(np.isfinite(rail.height(old[previous,:2])).sum()==2,'invalid MI75 baseline')
    check(not near.any() or not np.isfinite(rail.height(xyz[near,:2])).any(),'centre on MI75')
    hits=[]
    ids=water.tree.query_ball_point(xyz[:,:2],water.radius,p=np.inf)
    scan=xyz[np.array(list(map(bool,ids))),:2]
    z=water.height(scan)
    valid=np.isfinite(z)
    soil=ground.height(scan[valid])
    check(np.isfinite(soil).all() and (z[valid]<=soil).all(),'wet plant centre')
    bounds={n:np.linalg.norm(geometry(opt.near,'nature_'+str(n))[0][:,:,:2],axis=2).max() for n in range(5,11)}
    distance=water.tree.query(xyz[:,:2],p=np.inf)[0]
    for i,r in enumerate(rows):
        species=int(r[1][7:])
        if species not in bounds or distance[i]>water.radius+bounds[species]*r[-1]:continue
        p=xyz[i]
        stem=geometry(opt.near,r[1])[0]@matrix(r)+p
        group=water.tree.query_ball_point(p[:2],water.radius+np.abs(stem[:,:,:2]-p[:2]).max(),p=np.inf)
        if not group:continue
        tri,_,w,_=contacts(stem,water.t[group])
        if not len(tri):continue
        wet=mix(stem[tri],w)
        depth=wet[:,2]-ground.height(wet[:,:2])
        if (depth>0.).any():
            hits.append([*r[:3],int((depth>0.).sum()),round(float(depth.max())*1000.,4)])
    check(len(hits)==1 and hits[0][:4]==[139,'nature_7',16,2] and hits[0][4]<3.,'new bark contacts')
    write(opt.out/'BankResidual.csv','tile name instance wet_hits depth_mm',hits)
    print('84883 live centres, 50878 trees, zero centres on wet MI167 or MI75 within crossing')
    print('One retained contact',hits[0])


if __name__=='__main__':
    parser=argparse.ArgumentParser(add_help=False)
    parser.add_argument('--stream',type=Path,default=Path('Saved/StreamVerify'))
    extra,rest=parser.parse_known_args()
    sys.argv[1:]=rest
    main(configure(),extra.stream)
