"""Clearance of the Molodezhnaya link (D1), after baking P35M and filtering foliage.
From unreal/, after Porch and North road exports plus Tests/Flora.cpp:
s=Saved/NorthSurvey
mkdir -p "$s"
g++ -std=c++20 -O2 -ISource/Posadka35 Tests/NorthPlants.cpp -o "$s/NorthPlants"
g++ -std=c++20 -O2 Tests/Flora.cpp -o "$s/Flora"
"$s/Flora" Content/PosadkaData/runtime/flora.bin --json -1596 -1222 -1577 -1251 -1577 -1195 "$s/Flora.json"
python3 -B Tests/NorthPlants.py "$s/NorthPlants" "$s/Flora.json" Saved/North/Before "$s" --after Saved/North/After
© OpenStreetMap contributors, ODbL 1.0. Units are metres except where marked.
"""
import argparse
from collections import Counter
import csv
from functools import lru_cache
import json
from pathlib import Path
import subprocess

import numpy as np
from scipy.spatial import cKDTree

from KharovskReference import DATA
from StationSash import read

EXPECTED = {('nature_0',0),('nature_0',1),('nature_1',0),('nature_1',1),('nature_1',6),
            ('nature_6',0),('nature_8',63),('nature_9',80)}


def check(good, msg):
    if not good:
        raise ValueError(msg)


def catalog(world):
    for tile in world['tiles']:
        for group in tile['foliage']:
            for i,(x,y,z,yaw,scale) in enumerate(group['instances']):
                yield (tile['deco'],group['mesh'],i,group['trunk'],x,y,z,yaw,scale)


def alignment(exe, objects):
    # All original transforms in world.json order. No sorting or resampling.
    text = ''.join(f'{o[4]} {o[5]}\n' for o in objects)
    result = subprocess.check_output([str(exe.resolve())], input=text, text=True)
    line, flags = result.rstrip().rsplit('\n',1)
    path = np.fromstring(line,sep=' ').reshape(-1,2)
    check(len(flags)==len(objects) and set(flags)=={'0','1'},'invalid C++ mask')
    check(path.shape==(3401,2) and np.linalg.norm(np.diff(path,axis=0),axis=1).max()<=.020,
          'centreline spacing')
    return cKDTree(path), np.array(list(flags))=='1'


def parts(file):
    for mat,verts,indices in read(file):
        points = np.frombuffer(verts,'<f4').reshape(-1,9)[:,:3].astype(float)*.01
        faces = np.frombuffer(indices,'<u4').reshape(-1,3)
        check(np.isfinite(points).all() and faces.max()<len(points),file)
        yield mat,points,faces


@lru_cache(maxsize=None)
def model(name):
    blocks = list(parts(DATA/'meshes'/(name+'.p35')))
    radius = max(np.linalg.norm(v[:,:2],axis=1).max() for _,v,_ in blocks)
    return radius, blocks


def overlap(axis, p, f):
    """Conservative triangle/corridor intersection.

    The sample spacing is at most 20 mm. Grow the test disk by 10 mm to
    cover every intermediate axis point. Check triangle heights by bounds,
    then project the whole face, including vertical edges, onto the XY plane.
    Near the shoulder the test can reject a safe face. Wind is not simulated.
    """
    raw = p[f]
    use = (raw[:,:,2].min(1)<3.80)&(raw[:,:,2].max(1)>.85)
    tri = raw[use,:,:2]
    result = np.zeros(len(f),bool)
    if not len(tri):
        return result
    mid = tri.mean(1)
    extent = np.linalg.norm(tri-mid[:,None,:],axis=2).max(1)
    radius = 2.76
    cand = np.flatnonzero(axis.query(mid)[0]<=extent+radius)
    # Find the distance from the sampled centres to each closed triangle.
    # Chunk the Cartesian product to cap memory also on the tall firs.
    hits = np.zeros(len(tri),bool)
    for i in range(0,len(cand),96):
        ids = cand[i:i+96]
        c = mid[ids]
        distances = np.linalg.norm(axis.data-c.mean(0),axis=1)
        reach = (extent[ids]+np.linalg.norm(c-c.mean(0),axis=1)).max()+radius
        xy = axis.data[distances<=reach]
        a = tri[ids]
        edge = np.roll(a,-1,axis=1)-a
        v = xy[None,None,:,:]-a[:,:,None,:]
        cross = edge[:,:,None,0]*v[:,:,:,1]-edge[:,:,None,1]*v[:,:,:,0]
        internal = ((cross.min(1)>0.)|(cross.max(1)<0.)).any(1)
        segment = np.maximum(1.e-20,(edge*edge).sum(2))
        t = np.clip((v*edge[:,:,None,:]).sum(3)/segment[:,:,None],0.,1.)
        delta = v-t[:,:,:,None]*edge[:,:,None,:]
        hits[ids] = internal|((delta*delta).sum(3)<=radius*radius).any((1,2))
    result[use]=hits
    return result


def plants(axis, objects, flags, out):
    coords=np.array([o[4:6] for o in objects])*.01
    distance=axis.query(coords)[0]
    check(len(objects)==84922 and np.array_equal(distance<3.95,flags),'unexpected root filters')
    check(np.abs(distance-3.95).min()>.02,'ambiguous verge')
    hidden=[o for o,skip in zip(objects,flags) if skip]
    check(len(hidden)==8 and all(o[0]=='detail_96' for o in hidden)
          and {(o[1],o[2]) for o in hidden}==EXPECTED,'review changed foliage')
    collision=np.array([o[3] for o in objects])
    gap=distance-2.75-.22*np.array([o[-1] for o in objects])
    check((collision&flags).sum()==3 and min(gap[collision&~flags])>.02,'trunk collision')
    radius=np.array([model(o[1])[0]*o[-1] for o in objects])
    rows=[]
    for j in np.flatnonzero(distance<=radius+3.95+.01):
        tile,name,i,solid,x,y,z,yaw,scale=objects[j]
        a=np.deg2rad(yaw)
        c,s=np.cos(a),np.sin(a)
        matrix=scale*np.array([[c,s,0.],[-s,c,0.],[0.,0.,1.]])
        count=hits=0
        for _,v,f in model(name)[1]:
            p=v@matrix+np.array([x,y,z])*.01
            hits+=int(overlap(axis,p,f).sum())
            count+=len(f)
        check(bool(hits)==flags[j],('unexpected plant conflict',name,i,hits))
        rows.append([tile,name,i,int(solid),x,y,z,yaw,scale,round(distance[j],5),
                     round(gap[j],5) if solid else '',count,hits,int(flags[j])])
    check(sum(r[-3] for r in rows if r[-1])==6689 and sum(r[-2] for r in rows)==1410,
          'review vegetation geometry')
    write(out/'Plants.csv','tile mesh instance trunk x_cm y_cm z_cm yaw_deg scale axis_m trunk_to_asphalt_m '
          'triangles conservative_hits skip',rows)
    print('Static plants',len(objects),'omitted',len(hidden),'trunks',sum(o[3] for o in hidden),
          'triangles',sum(r[-3] for r in rows if r[-1]),'conflicts',sum(r[-2] for r in rows),
          'nearest retained trunk gap m',min(gap[collision&~flags]))


def meadow(axis, world, file):
    data=np.array(json.loads(file.read_bytes()))
    check(data.shape==(3739,7),'export Flora.json with all three views')
    margins=axis.query(data[:,:2])[0]-3.95
    for kind,name in enumerate(world['meadow']):
        use=data[:,6]==kind
        margins[use]-=model(name)[0]*data[use,4]
    check(margins.min()>.02,'grass at verge')
    print('Meadow',len(data),'minimum gap from shoulder m',margins.min())


def tiles(axis, world, base, patch):
    materials=json.loads((DATA/'materials.json').read_bytes())
    counts=Counter()
    lo=axis.mins-2.76
    hi=axis.maxes+2.76
    for tile in world['tiles']:
        for key in ('mesh','deco'):
            name=tile[key]
            if not name:
                continue
            file=name+'.p35'
            path=next(folder/file for folder in (patch,base,DATA/'meshes') if (folder/file).is_file())
            for mat,v,f in parts(path):
                if key=='mesh' and (materials[mat].get('roadSurface') or materials[mat].get('ground')):
                    continue
                p=v+np.array(tile['center'])*.01
                if np.any((p[:,:2].max(0)<lo)|(p[:,:2].min(0)>hi)):
                    continue
                tri=p[f,:2]
                ff=f[((tri.max(1)>=lo)&(tri.min(1)<=hi)).all(1)]
                if len(ff):
                    n=int(overlap(axis,p,ff).sum())
                    if n:
                        counts[name,mat]+=n
    return counts


def write(file, headings, rows):
    with file.open('w',encoding='utf8',newline='') as stream:
        writer=csv.writer(stream,lineterminator='\n')
        writer.writerow(headings.split())
        writer.writerows(rows)


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    for name in ('exe','flora','before','out'):
        ap.add_argument(name,type=Path)
    ap.add_argument('--after',type=Path)
    args=ap.parse_args()
    args.out.mkdir(parents=True,exist_ok=True)
    world=json.loads((DATA/'runtime/world.json').read_bytes())
    objects=list(catalog(world))
    axis,flags=alignment(args.exe,objects)
    plants(axis,objects,flags,args.out)
    meadow(axis,world,args.flora)
    for layer,points in [('lights',[p for tile in world['tiles'] for p in tile['lights']]),
                         ('starts',[p['position'] for p in world['starts']]),
                         ('poi',[p['position'] for p in world['poi']])]:
        gap=axis.query(np.array([p[:2] for p in points])*.01)[0].min()-3.95
        check(gap>.02,('review',layer))
        print(layer,len(points),'nearest gap from shoulder m',gap)
    for folder in (args.before,args.after):
        if folder:
            check(all((folder/f'{prefix}_96.p35').is_file() for prefix in ('city','detail')),folder)
    before=tiles(axis,world,args.before,args.before)
    check(before==Counter({('detail_96',78):184,('detail_96',80):28}),('baseline changed',before))
    print('Conservative pavement hits before',before)
    if args.after:
        after=tiles(axis,world,args.before,args.after)
        print('Conservative pavement hits after',after)
        check(not after,'solid or detail layer obstruction')


if __name__=='__main__':
    main()
