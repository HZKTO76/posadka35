"""Проверка отделения обоих зеркал Нивы по RoofSlide, Python с bpy 4.3.
Параметры: after.csv.gz poses.csv каталог_панелей каталог_дверей_и_зеркал результат.csv.
Сравниваются треугольники P35M до WPO. Двери закрыты. Учитывается поза кузова.
Под --trial rack укажите экспедиционные панели и отделённые экспедиционные двери.
"""
import argparse
import csv
import gzip
from pathlib import Path
import struct

import bpy
from mathutils import Quaternion
from mathutils.bvhtree import BVHTree
import numpy as np


def sections(path):
    with path.open('rb') as f:
        magic,ver,count=struct.unpack('<4sII',f.read(12))
        if (magic,ver)!=(b'P35M',1) or not count:
            raise ValueError(path)
        for _ in range(count):
            mat,n,m=struct.unpack('<3I',f.read(12))
            v=np.fromfile(f,'<f',count=n*9).reshape(n,9)[:,:3]*.01
            t=np.fromfile(f,'<u4',count=m).reshape(m//3,3)
            if not m or m%3 or t.max()>=n or not np.isfinite(v).all():
                raise ValueError(path)
            yield mat,v,t
        if f.read(1):
            raise ValueError(path)


def samples(path,trial):
    opener=gzip.open if path.suffix=='.gz' else open
    with opener(path,'rt') as f:
        for row in csv.DictReader(f):
            if row['trial']==trial and row['hz']=='120':
                yield (int(row['side']),int(row['tick'])),row


def xyz(row,prefix):
    return np.array([float(row[prefix+i]) for i in 'xyz'])


def tree(v,t):
    return BVHTree.FromPolygons(v.tolist(),t.tolist(),all_triangles=True)


def geometry(src,split):
    body={}
    for k in range(15):
        path=(split if k in (10,11) else src)/f'klassik_{k}.p35'
        for mat,v,t in sections(path):
            key=f'{k}m{mat}'
            if key in body:
                raise ValueError(('duplicate section',key))
            body[key]=tree(v,t)
    heads={}
    for k,name in enumerate(('l','r'),10):
        (mat,v,t),=sections(split/f'niva_mirror_{name}.p35')
        if mat!=1:
            raise ValueError('Expected rigid MI_1')
        heads[k]=v,t
    return body,heads


def check(body,head,door,row,pose):
    vertices,faces=head
    q=Quaternion([float(row['q'+i]) for i in 'wxyz']).normalized()
    axes=np.stack([xyz(pose,k) for k in 'fru'])
    if not np.allclose(axes@axes.T,np.eye(3),atol=1.e-5) or np.linalg.det(axes)<.99999:
        raise ValueError('invalid mirror axes')
    world=vertices@axes+xyz(pose,'')
    local=(world-xyz(row,'body_'))@np.array(q.to_matrix())
    if not np.isfinite(local).all():
        raise ValueError('non-finite pose')
    moving=tree(local,faces)
    counts={k:len(moving.overlap(t)) for k,t in body.items()}
    # Вынос по оси Y из проникших вершин к боковому стеклу, в мм.
    depths=[]
    for k in (f'{door}m2',f'{door+2}m2'):
        depth=0.
        if counts[k]:
            for pt in local:
                _,_,_,d=body[k].ray_cast(pt.tolist(),[0.,-1. if door==10 else 1.,0.],.30)
                if d:
                    depth=max(d,depth)
        depths.append(round(1000*depth,3))
    return world[:,2].min()*1000,local.mean(0),{k:n for k,n in counts.items() if n},depths


def run(args):
    body,heads=geometry(args.src,args.split)
    poses={}
    for key,row in samples(args.poses,args.trial):
        where=(*key,int(row['door']))
        if where in poses:
            raise ValueError(('duplicate mirror pose',where))
        poses[where]=row
    rows=list(samples(args.body,args.trial))
    if sorted(k for k,_ in rows)!=[(s,t) for s in (-1,1) for t in range(1,541)]:
        raise ValueError('expected two complete 540-step traces at 120 Hz')
    released=set()
    errors=[]
    free=0
    low=float('inf')
    args.out.parent.mkdir(parents=True,exist_ok=True)
    with args.out.open('w',newline='') as f:
        w=csv.writer(f)
        w.writerow(['trial','side','hz','tick','door','mode','phase','low_mm','center_x','center_y','center_z',
                    'triangle_pairs','parts','front_glass_mm','rear_glass_mm'])
        for (side,tick),row in sorted(rows):
            for door,head in heads.items():
                pose=poses.pop((side,tick,door))
                mode=int(pose['mode'])
                gap,centre,counts,depths=check(body,head,door,row,pose)
                key=side,door
                phase='mounted'
                if mode>=2:
                    phase='free' if key in released else 'release'
                    released.add(key)
                    low=min(low,gap)
                elif key in released:
                    raise ValueError(('mirror reattached',key,tick))
                if phase=='free':
                    free+=1
                # До выхода из гнезда шток входит в пятку и край рамки.
                # На первом шаге срыва этот контакт ещё возможен.
                if any(phase=='free' or k not in (f'{door}m1',f'{door}m17') for k in counts):
                    errors.append((side,tick,door,counts))
                w.writerow([args.trial,side,120,tick,door,mode,phase,round(gap,3),*np.round(centre,5),
                            sum(counts.values()),' '.join(f'{k}:{n}' for k,n in counts.items()),*depths])
    if poses:
        raise ValueError('unexpected mirror samples')
    print(args.trial,'poses',2*len(rows),'released',sorted(released),'free steps',free,
          'min free/release Z mm',round(low,3) if released else None,'unexpected overlaps',len(errors))
    if not args.report:
        if args.trial in ('asphalt','rack','dirt') and released!={(-1,10),(1,11)}:
            raise ValueError('expected one torn-off mirror per rollover')
        if errors:
            raise ValueError(errors[:4])


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    for key in ('body','poses','src','split','out'):
        cli.add_argument(key,type=Path)
    cli.add_argument('--trial',default='asphalt')
    cli.add_argument('--report',action='store_true',help='сохранить диагностику прежней версии')
    run(cli.parse_args())
