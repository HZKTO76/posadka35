"""From unreal/ after P35M and ForestCells exports:
g++ -std=c++20 -O2 -ISource/Posadka35 Tests/ForestResidency.cpp -o Saved/ForestResidency
python3 -B Tests/ForestResidency.py Saved/ForestResidency Saved/FenceFinal4/Sites.csv Saved/ForestRange
Map © OpenStreetMap contributors, ODbL 1.0. CPU geometry/registration proxy, no UE timings.
"""
import csv
import json
from pathlib import Path
import re
import subprocess
import sys

import numpy as np
from ForestCells import WORLD,coordinates,pitch_keys
from NorthPlants import DATA,EXPECTED,parts,check
from TreeRoofs import geometry

exe,path,out=map(Path,sys.argv[1:])
out.mkdir(exist_ok=True,parents=True)
sites=coordinates(path)
skip=pitch_keys(sites)
world=json.loads(WORLD.read_bytes())
near=Path('Saved/SpruceCollar/Final/Near')
radius={i:max(np.linalg.norm(geometry(near,f'nature_{i}',s)[1][:,:,:2],axis=2).max()
              for s in ('Near','Mid','Far')) for i in range(5,11)}
overrides={15:'Fences/After',34:'Fences/After',18:'PrecisionFinal/P5',39:'DoorKit/Combined/After',36:'Porches/g++-out/After',
           82:'Porches/g++-out/After',95:'Porches/g++-out/After',96:'North/After'}
data=[str(len(world['tiles']))]
for j,t in enumerate(world['tiles']):
    plants=components=models=triangles=0
    deco=t['deco']
    if deco:
        folder=Path('Saved')/overrides[j] if j in overrides else DATA/'meshes'
        triangles=sum(len(tris) for _,_,tris in parts(folder/(deco+'.p35')))
    groups=[]
    for g in t['foliage']:
        m=g['mesh']
        kind=int(m[7:])
        keep=[(k,r) for k,r in enumerate(g['instances']) if (deco,m,k) not in skip and (deco!='detail_96' or (m,k) not in EXPECTED)]
        check(bool(keep),'empty group')
        if not g['trunk']:
            models|=1<<kind
            components+=1
            plants+=len(keep)
            continue
        rows=[f'{kind} {len(keep)}']
        for k,r in keep:
            x,y,_=sites[deco or f'tile_{j}',m,k]
            rows.append(f'{x} {y} {radius[kind]*r[4]+(.09 if kind<8 else .04)}')
        groups.append('\n'.join(rows))
    x,y=t['center'][:2]
    data.append(f'{x*.01} {y*.01} {plants} {components} {models} {int(bool(deco))} {triangles} {len(groups)}')
    data.extend(groups)

def vector(a):
    return np.array([np.cos(a),np.sin(a)])
def point(p,d,arm=5.2*np.cos(np.deg2rad(11.)),fov=73.,first=False,force=False):
    data.append(f'{int(first)} {int(force)} {p[0]} {p[1]} {d[0]} {d[1]} {arm} {fov}')

stages={}
def stage(name):
    stages[name]=len(data)-base
def path_roundtrip(p):
    p=p[np.r_[True,np.linalg.norm(np.diff(p,axis=0),axis=1)>1.e-6]]
    if len(p)<2: return
    a=np.r_[0.,np.linalg.norm(np.diff(p,axis=0),axis=1).cumsum()]
    s=np.r_[np.arange(0,a[-1],5.9),a[-1]]
    pos=np.stack([np.interp(s,a,d) for d in p.T],axis=1)
    ix=np.clip(np.searchsorted(a,s)-1,0,len(a)-2)
    fwd=np.diff(p,axis=0)[ix]/np.diff(a)[ix,None]
    for j,(x,d) in enumerate(zip(pos,fwd)): point(x,d,first=j==0)
    for x,d in zip(pos[-2::-1],fwd[-2::-1]): point(x,-d)

base=len(data)
src=Path('Source/Posadka35')
plan=(src/'PosadkaShotPlan.h').read_text(encoding='utf-8')
cross=np.fromstring(re.search(r'Occupant CrossingStart\{([^}]+)',(src/'PosadkaTraffic.h').read_text(encoding='utf-8')).group(1),sep=',')
views=re.findall(r'"((?:0[1-5]|1[12])_\w+)",\s*Space::(\w+),\s*\{([^}]+)\},\s*\{([^}]+)\},\s*(\d+)',plan)
check(len(views)==7 and views[4][0]=='05_forest' and views[-1][0]=='12_overview','review shot plan')
for j,t in enumerate(world['starts']):
    stage(f'start{j}')
    point(np.array(t['position'][:2])*.01,vector(np.deg2rad(t['yaw'])),first=True)
initial=world['starts'][0]
# Workshop shots 06–10 don't call Stream. Keep the 05 state until shot 11.
# Each street view forces one update at GoToStart and another at the eye.
for i,(name,anchor,eye,aim,fov) in enumerate(views):
    origin,yaw=(cross[:2],cross[2]) if anchor=='Crossing' else (
        np.array(initial['position'][:2])*.01,np.deg2rad(initial['yaw']))
    stage(name+'_start')
    point(origin,vector(yaw),0.,first=i==0,force=True)
    def transform(s):
        x,y=np.fromstring(s,sep=',')[:2]*.01
        if anchor=='City': return np.array([x,y])
        return origin+vector(yaw)*x+vector(yaw+np.pi*.5)*y
    p=transform(eye)
    d=transform(aim)-p
    stage(name+'_history')
    if i==4: forest=p,d/np.linalg.norm(d),0.,float(fov)
    point(p,d/np.linalg.norm(d),0.,float(fov),force=True)
stage('05_forest_cold')
point(*forest,first=True)
stage('lanes')
traces=np.loadtxt('Saved/Lanes/GCC/Paths.csv',delimiter=',',skiprows=1)
for lane in np.unique(traces[:,0]): path_roundtrip(traces[traces[:,0]==lane,2:4])
stage('roads')
for r in world['roads']: path_roundtrip(np.asarray(r)[:,:2]*.01)
stage('grid20')
centers=np.array([t['center'][:2] for t in world['tiles']])*.01
for x in np.arange(min(centers[:,0])-130,max(centers[:,0])+131,20):
    for y in np.arange(min(centers[:,1])-130,max(centers[:,1])+131,20):
        point([x,y],[1.,0.],0.,first=True)

payload='\n'.join(data)+'\n'
response=subprocess.check_output([str(exe.resolve())],input=payload,text=True)
v=np.fromstring(response,sep=' ',dtype=int).reshape(-1,19)
check(len(v)==len(data)-base,'missing rows')
stages['end']=len(v)
rows=[]
for name,lo,hi in zip(stages,stages.values(),list(stages.values())[1:]):
    a=v[lo:hi]
    tick,t0,t1,b,g0,g1,m0,m1,u0,u1,checks,deco,tris,disk,miss,wedge,hidden,now,crown=a.T
    r=dict(case=name,poses=len(a),ticks=tick.sum(),gaps_before=np.count_nonzero(miss),
           misses_before=max(miss),misses_after=max(now),missing_crowns_after=max(crown),sector_misses_before=max(hidden),
           disk_avg=round(disk.mean(),2),sector_avg=round(wedge.mean(),2),
           old_add_peak=max(u0),new_add_peak=max(u1),
           probes_per_tick=round(checks.sum()/tick.sum(),2),probe_peak=max(checks))
    for key,arr in [('trees_before',t0),('trees_after',t1),('instances_before',t0+b),('instances_after',t1+b),
                    ('ism_before',g0),('ism_after',g1),('models_before',m0),('models_after',m1),
                    ('decor',deco),('decor_tris',tris)]:
        r[key+'_avg']=round(arr.mean(),2)
        r[key+'_peak']=max(arr)
    print(name,r['poses'],'missing',r['misses_before'],'→',max(now),'instances',r['instances_before_avg'],'→',r['instances_after_avg'])
    rows.append(r)
with (out/'ForestResidency.csv').open('w',newline='',encoding='utf-8') as f:
    table=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n')
    table.writeheader()
    table.writerows(rows)
check(v[:,-2:].max()==0,'unloaded root or crown in the 390 m disk')
check(np.all(v[:,2]>=v[:,1]),'lost a legacy group')
