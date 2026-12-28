"""Из unreal после проверки PorchAudit.py вызвать python -B Tests/PorchLane.py Saved/Porches.
Проверка проезда 4-метровой коробки со смещением к крыльцу. Без Chaos.
© участники OpenStreetMap, ODbL 1.0.
"""
import math
import re
from pathlib import Path
import sys
import numpy as np

from CityLinks import interval, write
from CityWalls import PORCHES
from KharovskPoints import cell, sections
from KharovskScale import calibration, OSM
import xml.etree.ElementTree as XML
from MolodezhnayaClearance import clip


def location(data, side, line, width):
    # Центр внешней стенки шаблонного крыльца, затем проекция на ось дороги.
    e, s, w, d, yaw = data
    a, b = math.sin(yaw), math.cos(yaw)
    wall = np.array([s, -e])+side*np.array([-a*(w/2+2)-b*.12*d, -b*(w/2+2)+a*.12*d])
    p = np.array(line, float)*.01
    candidates = []
    for start, end in zip(p, p[1:]):
        delta = end-start
        t = np.clip((wall-start)@delta/(delta@delta),0.,1.)
        x = start+delta*t
        candidates.append((math.dist(x,wall), x, delta/np.linalg.norm(delta)))
    _, x, along = min(candidates,key=lambda v:v[0])
    across = np.array([along[1], -along[0]])
    offset = math.copysign(width/2-1.35,(wall-x)@across)
    return x+offset*across, np.array([along,across]).T


def nearby(tiles, folder, targets):
    local = [[] for _ in targets]
    for tile in tiles:
        name = tile['mesh']
        if not name:
            continue
        for _,mat,points,faces in sections(tile,folder if (folder/(name+'.p35')).is_file() else None):
            p=np.asarray(points)
            if not len(p):
                continue
            lo,hi = p[:,:2].min(0),p[:,:2].max(0)
            for items,(origin,axes) in zip(local,targets):
                if (lo > origin+6.).any() or (hi < origin-6.).any():
                    continue
                v=p.copy()
                v[:,:2]=(p[:,:2]-origin)@axes
                tri=v[np.array(faces)]
                reach=[4.,1.1]
                keep=((tri[:,:,:2].min(1)<=reach)&(tri[:,:,:2].max(1)>=np.negative(reach))).all(1)
                items.extend((mat,name,t.tolist()) for t in tri[keep])
    return local


def probe(mesh):
    road=[(name,tri) for m,name,tri in mesh if m in (63,75)]
    elevations=[]
    for i in range(-16,17):
        for j in (-.9,0.,.9):
            p=(i*.25,j)
            hits=[(a[2],name) for name,tri in road if (a:=interval(p,p,tri))]
            if not hits:
                raise ValueError(('road gap',p))
            elevations.append(max(hits))
    low,high=min(elevations)[0],max(elevations)[0]
    centre,eid=elevations[len(elevations)//2]
    # Весь путь 4 x 2,2 x 1,7 м от -2 до +2 м вокруг станции.
    obstacles=[]
    for m,name,t in mesh:
        if clip(clip(clip(t,0,-4.,4.),1,-1.1,1.1),2,high+.15,high+1.85):
            obstacles.append((m,name))
    return (centre,low,high,eid),obstacles


def run(root):
    *_,city,world=calibration()
    keys=[151,151,270,270,270,261]
    targets=[location(city['B'][k],sg,world['roads'][edge],city['E'][edge][5])
             for (_,_,k,sg,_),edge in zip(PORCHES,keys)]
    before,after=(nearby(world['tiles'],root/state,targets) for state in ['Before','After'])
    fixture = Path("Source/Posadka35/PosadkaPorchChecks.h").read_text(encoding="utf-8")
    stations = re.findall(r"^    [{]([0-9.,-]+)[}],$", fixture, re.M)
    if len(stations)!=len(targets):
        raise ValueError("Unexpected number of probe sites")
    ways={int(w.get('id')): w.get('timestamp') for w in XML.parse(OSM).getroot().iter('way')}
    report=[]
    for (_,_,k,_,_),key,(p,rot),prior,current in zip(PORCHES,keys,targets,before,after):
        a,x=probe(prior)
        b,y=probe(current)
        print(k,key,p,rot[:,0],a,len(x),len(y),set(y))
        expected=[float(v) for v in stations[len(report)].split(",")]
        actual=[k,int(a[3][5:]),*p,*rot[:,0],a[0],a[2]]
        if not np.allclose(expected,actual,atol=1.e-6,rtol=0.):
            raise ValueError(("stale UE probe",expected,actual))
        # На месте проверяемого в UE вертикального луча верхнее попадание
        # должно приходиться на то же дорожное покрытие, включая слои грунта.
        hits = [(hit[2],name,mat) for mat,name,tri in current
                if (hit:=interval((0.,0.),(0.,0.),tri)) and abs(hit[2]-a[0])<=.5]
        z, name, mat = max(hits)
        if abs(z-a[0])>.0001 or name!=a[3] or mat not in (63,75):
            raise ValueError(("support obstructed",k,hits))
        if a!=b or not x or y:
            raise ValueError(("road changed or sweep obstructed",k,x[:4],y[:6]))
        way=PORCHES[len(report)][4]
        report.append([k,key,*p,*rot[:,0],*a,len(x),len(y),cell(*p),way,ways[way]])
    write(root/'Lane.csv','B edge x_m y_m dx dy z_m low_m high_m surface before after cell way way_edit_utc',report)


if __name__=='__main__':
    run(Path(sys.argv[1]) if len(sys.argv)>1 else Path('Saved/Porches'))
