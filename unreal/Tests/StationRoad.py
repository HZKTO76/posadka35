"""Привокзальная сцена на дорожной сетке UE. Координаты в метрах, оси UE.
Из unreal/ после RestoreData (Python, NumPy, Pillow)
  c++ -std=c++20 -O2 Tests/TrafficGround.cpp -o TrafficGround
  python -B Tests/StationRoad.py Content/PosadkaData --ground ./TrafficGround > road.csv
С --summary только краткая сводка без таблицы.
Без --ground компилирует TrafficGround во временной папке. В stderr краткая сводка.
© Участники OpenStreetMap, ODbL 1.0. Это геометрическая проверка, без живого потока.
"""
import argparse
import csv
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

import numpy as np

from StationSash import read
from TrafficEndSurface import support


# PosadkaCivilCar::Build, PosadkaLineup::Hub для штатной «Торпеды».
HUBS = np.array([(1.29,-.70,.2808), (1.29,.70,.2808), (-1.17,-.685,.2808), (-1.17,.685,.2808)])
OFFSETS = np.arange(-188.,160.5,.5)
PHOTO = (-44.5 <= OFFSETS) & (OFFSETS <= -29.)
STOPS = (6.5 <= OFFSETS) & (OFFSETS <= 12.)


def project(line, point):
    v = np.diff(line,axis=0)
    length = np.linalg.norm(v,axis=1)
    t = np.clip(np.sum((point-line[:-1])*v,axis=1)/length**2,0.,1.)
    d = np.linalg.norm(line[:-1]+v*t[:,None]-point,axis=1)
    i = d.argmin()
    return d[i], length[:i].sum()+t[i]*length[i]


def lanes(path, point):
    with path.open('rb') as src:
        if struct.unpack('<4sII',src.read(12)) != (b'P35T',1,10):
            raise ValueError('expected stock traffic.bin')
        for i in range(10):
            n,loop = struct.unpack('<II',src.read(8))
            values = np.array(list(struct.iter_unpack('<fffII',src.read(n*20))))
            if i not in (4,5):
                continue
            line = values[:,:2]
            d,s0 = project(line,point)
            s = np.r_[0.,np.cumsum(np.linalg.norm(np.diff(line,axis=0),axis=1))]
            samples = s0+OFFSETS
            if loop or not 1.5 < d < 1.8 or samples[0]<2 or samples[-1]>s[-1]-2:
                raise ValueError(f'review lane {i} near station')
            if np.any(values[(s>=samples[0])&(s<=samples[-1]),3]):
                raise ValueError(f'junction on lane {i}')
            # Route::At, Route::Bearing, обе полосы не затронуты NorthLanes::Extend.
            def at(stations):
                return np.stack([np.interp(stations,s,v) for v in line.T],axis=1)
            tangent = at(samples+1.32)-at(samples-1.32)
            yaw = np.arctan2(tangent[:,1],tangent[:,0])
            yield i,samples,at(samples),yaw,np.interp(samples,s,values[:,2])


def buildings(rectangles, xy):
    # Нижняя оценка зазора до прямоугольников osm.B по описанной окружности
    # Parked (216×85 см от центра). Стены P35M отдельно проверяет TrafficGround.
    gap = np.full(len(xy),np.inf)
    for e,s,w,h,a in rectangles:
        x,y = (xy-(s,-e)).T
        u = abs(-np.sin(a)*x-np.cos(a)*y)-w*.5
        v = abs(np.cos(a)*x-np.sin(a)*y)-h*.5
        gap = np.minimum(gap,np.hypot(np.maximum(0,u),np.maximum(0,v)))
    return gap-np.hypot(2.16,.85)


def triangles(folder, tiles, xy):
    lower,upper = xy.min(0)-3,xy.max(0)+3
    paving,scene = [],[]
    for tile in tiles:
        for mi,v,f in read(folder/(tile['mesh']+'.p35')):
            p = (np.frombuffer(v,'<f4').reshape(-1,9)[:,:3]+tile['center'])*.01
            tri = p[np.frombuffer(f,'<u4').reshape(-1,3)]
            q = tri[:,:,:2]
            tri = tri[((q.max(1)>=lower)&(q.min(1)<=upper)).all(1)]
            scene.append(tri)
            if mi in (63,75,78):
                paving.extend((mi,t) for t in tri)
    return paving,np.concatenate(scene)


def details(folder, station):
    # Проверяем и декор, и растения. Все точки фотографирования на city_39.
    def mesh(name):
        for _,v,f in read(folder/(name+'.p35')):
            p = np.frombuffer(v,'<f4').reshape(-1,9)[:,:3].astype(float)
            yield p[np.frombuffer(f,'<u4').reshape(-1,3)]*.01
    for part in mesh(station['deco']):
        yield part+np.array(station['center'])*.01
    for group in station['foliage']:
        local = np.concatenate(list(mesh(group['mesh'])))
        for x,y,z,angle,size in group['instances']:
            a = np.deg2rad(angle)
            c,h = np.cos(a),np.sin(a)
            yield local@np.array([[c,h,0],[-h,c,0],[0,0,1]])*size+np.array([x,y,z])*.01


def body_point(route, surface, local):
    # FRotator(Pitch,Yaw,Roll), локальный x вперёд, y вправо, z вверх.
    _,_,xy,yaw,_ = route
    z,pitch,roll = surface.T
    x,y,h = local
    v = y*np.cos(roll)+h*np.sin(roll)
    w = h*np.cos(roll)-y*np.sin(roll)
    u = x*np.cos(pitch)-w*np.sin(pitch)
    height = x*np.sin(pitch)+w*np.cos(pitch)
    return np.c_[xy[:,0]+u*np.cos(yaw)-v*np.sin(yaw),
                 xy[:,1]+u*np.sin(yaw)+v*np.cos(yaw),z+height]


def photo(scene, eyes, plates, heading, forward, normal):
    # Как StationLens::Inspect, центр и четыре угла внутри рамки.
    # С входа в зону проверяем только открытость лучей. Снимок ещё далеко.
    entry = np.searchsorted(OFFSETS,-54.5)
    sources = np.vstack((eyes[entry],eyes[PHOTO]))
    targets = plates[STOPS].reshape(-1,3)
    bounds = np.vstack((sources,targets))
    scene = scene[((scene.max(1)>=bounds.min(0))&(scene.min(1)<=bounds.max(0))).all(1)]
    if not all(visible(scene,p,q) for p in sources for q in targets):
        raise ValueError('blocked view to front plate')
    delta = plates[None,STOPS,0,:]-eyes[PHOTO,None,:]
    d = np.linalg.norm(delta,axis=2)
    dx,dy,dz = delta.transpose(2,0,1)
    angle = np.arctan2(dy,dx)-heading[PHOTO,None]
    yaw = np.degrees(np.arctan2(np.sin(angle),np.cos(angle)))
    pitch = np.degrees(np.arctan2(dz,np.hypot(dx,dy)))
    aim = (delta*forward[PHOTO,None,:]).sum(2)/d
    face = -(delta*normal[None,STOPS,:]).sum(2)/d
    # На самых дальних парах виден номер, но он ещё за пределами 34 м.
    # Проверяем геометрию для всех. В статистику снимков берём только доступные.
    valid = (d>=4.5)&(d<=34.)
    if not valid.any(axis=0).all() or not valid.any(axis=1).all():
        raise ValueError('no photo within reach at a sample')
    if aim[valid].min()<.75 or face[valid].min()<.78:
        raise ValueError('station lens rejects photo')
    return (f'{valid.sum()}/{d.size} in range, {(~valid).sum()} out of range, '
            f'{5*valid.sum()} photo rays, {5*(~valid).sum()} distant rays, {len(targets)} entry rays, '
            f'{d[valid].min():.2f}…{d[valid].max():.2f} m, yaw Δ{yaw[valid].min():.2f}…{yaw[valid].max():.2f}°, '
            f'pitch {pitch[valid].min():.2f}…{pitch[valid].max():.2f}°')


def visible(scene,eye,target):
    # Двустороннее пересечение отрезка с треугольниками, включая выносные детали.
    a,b,c = scene.transpose(1,0,2)
    u,v,w = b-a,c-a,eye-a
    ray = target-eye
    p,q = np.cross(ray,v),np.cross(w,u)
    det = (u*p).sum(1)
    scale = np.divide(1.,det,where=abs(det)>1e-10,out=np.zeros_like(det))
    x,y,t = (w*p).sum(1)*scale,(q*ray).sum(1)*scale,(v*q).sum(1)*scale
    return not np.any((x>=0)&(y>=0)&(x+y<=1)&(t>0)&(t<1))


def ground(binary, data, world, tiles, routes, log):
    entries = []
    for car in world['vehicles'][1:6]:
        hubs = np.array([w['position'] for w in car['wheels']])*.01
        if car['body']=='torp':
            hubs = HUBS
        entries.append((car['body'],*hubs.ravel()))
    entries.append((len(tiles),))
    entries.extend((t['mesh'],*t['center']) for t in tiles)
    for i,_,xy,yaw,_ in routes:
        entries.extend((i,0,3,x,y,a) for (x,y),a in zip(xy,yaw))
    stdin = ''.join(' '.join(map(str,row))+'\n' for row in entries)
    with tempfile.TemporaryDirectory() as tmp:
        if binary is None:
            binary = Path(tmp)/'TrafficGround'
            src = Path(__file__).with_name('TrafficGround.cpp')
            subprocess.run(['c++','-O2','-std=c++20',src,'-o',binary],check=True)
        proc = subprocess.run([binary.resolve(),data,'--heights'],input=stdin,text=True,
                              stdout=subprocess.PIPE,stderr=subprocess.PIPE)
        print(proc.stderr,end='',file=log)
        proc.check_returncode()
    return np.fromstring(proc.stdout,sep=' ').reshape(len(routes),len(OFFSETS),3)


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('data',type=Path)
    cli.add_argument('--ground',type=Path)
    cli.add_argument('--summary',action='store_true')
    args = cli.parse_args()
    log = sys.stdout if args.summary else sys.stderr
    data = args.data
    world = json.loads((data/'runtime/world.json').read_bytes())
    houses = json.loads((data/'osm.json').read_bytes())['B']
    point = next(np.array(p['position'][:2])*.01 for p in world['poi'] if p['id']=='привокзал')
    roads = sorted((project(np.array(r)*.01,point)[0],i) for i,r in enumerate(world['roads']) if len(r)>1)
    car = world['vehicles'][3]
    if car['body']!='torp' or 'localOverride' in car or roads[0][1]!=46 or roads[1][0]<55.:
        raise ValueError('expected stock torp and isolated Архангельская')
    routes = list(lanes(data/'runtime/traffic.bin',point))
    tiles = [t for t in world['tiles'] if t['mesh'] and np.linalg.norm(np.array(t['center'][:2])*.01-point)<450.]
    paving,scene = triangles(data/'meshes',tiles,np.concatenate([r[2] for r in routes]))
    station, = (t for t in tiles if t['mesh']=='city_39')
    scene = np.concatenate([scene,*details(data/'meshes',station)])
    surfaces = ground(args.ground,data,world,tiles,routes,log)
    eyes = [body_point(r,s,(-.24,.36,1.15)) for r,s in zip(routes,surfaces)]
    forward = [body_point(r,s,(1,0,0))-body_point(r,s,(0,0,0)) for r,s in zip(routes,surfaces)]
    plate = [(2.15,0,.419)]+[(2.15,y,.419+h) for y in (-.23,.23) for h in (-.04,.04)]
    plates = [np.stack([body_point(r,s,p) for p in plate],axis=1) for r,s in zip(routes,surfaces)]
    print(f'road 46, nearest other road {roads[1][1]} at {roads[1][0]:.2f} m',file=log)
    if not args.summary:
        table = csv.writer(sys.stdout,lineterminator='\n')
        table.writerow(['lane','offset_m','s_m','x_m','y_m','z_m','yaw_deg','limit_mps','pitch_rad','roll_rad',
                        'fl_m','fr_m','rl_m','rr_m','building_gap_min_m','eye_x','eye_y','eye_z','plate_x','plate_y','plate_z'])
    for k,(lane,s,xy,yaw,limit) in enumerate(routes):
        z,pitch,roll = surfaces[k].T
        c,h = np.cos(yaw),np.sin(yaw)
        basis = np.array([[c,h],[-h,c]]).transpose(2,0,1)
        wheels = xy[:,None]+HUBS[:,:2]@basis
        heights = support(paving,wheels.reshape(-1,2))
        step = np.max(abs(np.diff(heights,axis=0)))*1000.
        gap = buildings(houses,xy)
        if gap.min()<=0 or step>50 or not np.isfinite(surfaces[k]).all():
            raise ValueError(f'review building gap and road level on lane {lane}')
        view = photo(scene,eyes[1-k],plates[k],routes[1-k][3],forward[1-k],forward[k])
        i = np.searchsorted(OFFSETS,10.)
        print(f'lane {lane} +10 m: S={s[i]:.4f} XYZ={xy[i,0]:.3f},{xy[i,1]:.3f},{z[i]:.3f} '
              f'yaw={np.degrees(yaw[i]):.2f}°, stop gap ≥{gap[STOPS].min():.2f} m, '
              f'max wheel step {step:.2f} mm\n  {view}',file=log)
        if not args.summary:
            for row in np.c_[OFFSETS,s,xy,z,np.degrees(yaw),limit,pitch,roll,heights,gap,eyes[k],plates[k][:,0]]:
                table.writerow([lane,*row.round(7)])


if __name__=='__main__':
    main()
