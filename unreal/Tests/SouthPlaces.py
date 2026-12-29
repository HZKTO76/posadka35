"""Харовская, южный участок. Проверка исходных P35M, без правок данных.
Из unreal после RestoreData, с NumPy и SciPy — python -B Tests/SouthPlaces.py
© Участники OpenStreetMap, ODbL 1.0. Не является независимой топосъёмкой.
"""
import csv
import hashlib
from itertools import permutations
from pathlib import Path
import sys
import xml.etree.ElementTree as ET

import numpy as np

from KharovskPlaces import SOURCE_SHA
from KharovskPoints import cell, walls
from KharovskScale import DATA, OSM, ROOT, calibration, save
from NorthPlants import check, parts
from PlaceApproaches import between

DOC=ROOT/'Docs/Handoff/Kharovsk'
CROSS={7017762416:(6,40,[750547861]),5478732835:(7,42,[750547862,750658409])}



def table(name):
    with (DOC/name).open(encoding='utf8') as f:
        return list(csv.DictReader(f))


def distance(t,p):
    # До полных треугольников, включая отрезки в проекции вертикальных граней.
    a=t[:,:,:2]-p
    b=np.roll(a,-1,axis=1)
    h=a[:,:,0]*b[:,:,1]-a[:,:,1]*b[:,:,0]
    d=b-a
    u=np.clip(-np.sum(d*a,axis=2)/np.maximum((d*d).sum(2),1.e-20),0.,1.)
    result=np.linalg.norm(a+u[:,:,None]*d,axis=2).min(1)
    result[((h.min(1)>=0)|(h.max(1)<=0))&(abs(h.sum(1))>1.e-10)]=0.
    return result


def asphalt(tri,p):
    # Верхнее покрытие в точке с учётом возможного наложения MI63.
    a=tri[:,:,:2]-p
    b=np.roll(a,-1,axis=1)
    h=np.roll(a[:,:,0]*b[:,:,1]-a[:,:,1]*b[:,:,0],-1,axis=1)
    ids=np.where(((h.min(1)>=0)|(h.max(1)<=0))&(abs(h.sum(1))>1.e-9))[0]
    check(len(ids)>0,('no road',p))
    z=(h[ids]*tri[ids,:,2]).sum(1)/h[ids].sum(1)
    return float(z.max())


def drive(out,world,node):
    # Два подхода по оси roads[46]. Не моделируем трафик, листву или свет.
    points=np.array(world['roads'][46])*.01
    chain=np.r_[0.,np.cumsum(np.linalg.norm(np.diff(points,axis=0),axis=1))]
    targets={i:node(i) for i in [*CROSS,7017762420]}
    nearest={i:(float('inf'),) for i in targets}
    mesh={i:set() for i in CROSS}
    scene=[]
    labels=[]
    for tile in world['tiles']:
        for key in ('mesh','deco'):
            name=tile[key]
            if not name:continue
            for m,v,f in parts(DATA/'meshes'/(name+'.p35')):
                v+=np.asarray(tile['center'])*.01
                low,high=v.min(0)[:2],v.max(0)[:2]
                for i,p in targets.items():
                    lower=np.linalg.norm(np.maximum(np.maximum(low-p,p-high),0.))
                    if m==71 and key=='mesh' and lower<nearest[i][0]:
                        ds=distance(v[f],p)
                        j=ds.argmin()
                        nearest[i]=min(nearest[i],(ds[j],name,int(j)))
                    if i not in CROSS or lower>60:continue
                    tri=v[f]
                    if lower<=12 and distance(tri,p).min()<=12:
                        mesh[i].add((name,m))
                    use=((tri[:,:,:2].min(1)<p+60)&(tri[:,:,:2].max(1)>p-60)).all(1)
                    if use.any():
                        scene.append(tri[use])
                        labels.append(np.full(use.sum(),m))
    t=np.concatenate(scene)
    labels=np.concatenate(labels)
    road=t[labels==63]
    obstacles=(t.min(1),t.max(1),t,labels)
    # MI71 встречается и на других металлических деталях. Во всех трёх
    # ближайших парах проверяем фактические кромки и ширину головки.
    for i,(distance_m,model,j) in nearest.items():
        v,f=next((v,f) for m,v,f in parts(DATA/'meshes'/(model+'.p35')) if m==71)
        a,b=v[f[j:j+2]]
        widths=np.linalg.norm([a[1]-a[0],b[2]-b[1]],axis=1)
        check(np.array_equal(a[[0,2]],b[[0,1]]) and abs(widths-.07).max()<.0001
              and abs(np.linalg.norm(a[2,:2]-a[1,:2])-6.)<.001 and distance_m>12.,('MI71',i))
    crossings,views=[],[]
    for i,(k,tile,_) in CROSS.items():
        p=targets[i]
        err=np.linalg.norm(points[k]-p)
        check(err<.05 and int(np.linalg.norm(points-p,axis=1).argmin())==k,('axis',i))
        check({m for _,m in mesh[i]}=={63,78} and (f'city_{tile}',63) in mesh[i],('crossing',i))
        goal=np.r_[p,asphalt(road,p)]
        crossings.append([i,k,tile,*goal.round(5),round(err,5),*nearest[i][1:],round(nearest[i][0],5),
                          ' '.join(f'{name}/MI{m}' for name,m in sorted(mesh[i]))])
        for s in [-40.,40.]:
            q=np.array([np.interp(chain[k]+s,chain,a) for a in points.T])
            eye=np.r_[q,asphalt(road,q)+1.45]
            aim=goal+[0.,0.,.02]
            x,y,z=aim-eye
            yaw,pitch=np.degrees([np.arctan2(y,x),np.arctan2(z,np.hypot(x,y))])
            views.append([i,46,s,*np.round(eye*100,2),round(yaw,3),round(pitch,3),between(eye,aim,obstacles)])
    save(out/'Crossings.csv','node road46_index tile x_m y_m road_z_m axis_error_m closest_city_MI71 face '
         'distance_to_MI71_m sections_within_12m',crossings)
    save(out/'Approaches.csv','node road offset_m X_cm Y_cm Z_cm yaw_deg pitch_deg blocker_MI',views)
    check(all(r[-1]=='' for r in views),'review crossing views')
    print('along road (m)',round(chain[7]-chain[6],4),'MI71 near spur root',nearest[7017762420])
    print('approach rays without city/detail P35M blockers',sum(r[-1]=='' for r in views),'of 4')


def main(out):
    out.mkdir(exist_ok=True,parents=True)
    check(hashlib.sha256(OSM.read_bytes()).hexdigest()==SOURCE_SHA,'OSM snapshot')
    reg,coords,_,_,_,city,world=calibration()
    tiles=world['tiles']
    centres=np.array([t['center'][:2] for t in tiles])*.01
    check(np.array_equal(centres[40],[650.,390.]) and tiles[40]['deco']=='detail_40','tile 40')
    neighbours=np.flatnonzero((abs(centres-centres[40])<=260).all(1))
    check(neighbours.tolist()==[33,39,40,41,42,54,55,56,138],'neighbours')
    doc=ET.parse(OSM).getroot()
    ways={int(e.get('id')):e for e in doc.iter('way')}
    nodes={int(e.get('id')):e for e in doc.iter('node')}
    def tags(e):return {t.get('k'):t.get('v') for t in e.iter('tag')}
    def refs(i):return [int(n.get('ref')) for n in ways[i].iter('nd')]
    def node(i):
        east,x=reg.original(*coords[i])
        return np.array([x,-east])
    def points(i):return np.array([node(n) for n in refs(i)])
    def tile(p):return int(np.linalg.norm(centres-p,axis=1).argmin())

    rows=[]
    def record(label,key,xy,delta=''):
        src=(nodes if key[0]=='n' else ways)[int(key[1:])]
        url=f"https://www.openstreetmap.org/{src.tag}/{key[1:]}/history/{src.get('version')}"
        rows.append([label,key,src.get('timestamp'),url,*xy.round(5),tile(xy),cell(*xy),delta])

    places=table('Places/Places.csv')
    check(len(places)==44,'places register')
    primary=table('Places/PlaceNodes.csv')
    nearby=[]
    for place in places:
        p=np.array([float(place['x_south_m']),float(place['y_west_m'])])
        if np.linalg.norm(np.maximum(np.abs(p-centres[40])-130.,0.))>300:continue
        key=place['source']
        seq=[r for r in primary if r['role']=='primary' and r['source']==key]
        ids=[int(r['node']) for r in seq]
        check(ids==([int(key[1:])] if key[0]=='n' else list(dict.fromkeys(refs(int(key[1:]))))),key)
        check(all(nodes[n].get('timestamp')==r['node_utc'] for n,r in zip(ids,seq)),key)
        q=np.mean([node(n) for n in ids],axis=0)
        check(np.linalg.norm(q-p)<1.e-5,key)
        record(place['label'],key,q)
        check(place['osm_utc']==rows[-1][2] and place['osm_url']==rows[-1][3],key)
        nearby.append(int(place['id']))
    check(nearby==[1,2,3,4],nearby)
    a,b=points(1131208679)
    check(tile(a)==40 and 260<min(a[1],b[1])<=max(a[1],b[1])<520 and b[0]<520, 'platform')
    print('OSM line 2 in tile, m',np.linalg.norm(b-a)*(a[0]-520.)/(a[0]-b[0]))

    nearby_crossings={j for j,n in nodes.items() if tags(n).get('railway')=='level_crossing'
                      and np.linalg.norm(np.maximum(abs(node(j)-centres[40])-130.,0.))<100.}
    check(nearby_crossings==set(CROSS),'review crossing coverage')
    for j,(_,index,spur) in CROSS.items():
        check(tags(nodes[j])['railway']=='level_crossing' and j in refs(722838459)
              and all(j in refs(i) and tags(ways[i])['service']=='spur' for i in spur),j)
        check(tile(node(j))==index and city['E'][46][4]=='Архангельская ул.',j)
        record('Переезд','n'+str(j),node(j))
    check(7017762408 in set(refs(750547861))&set(refs(750547862)) and
          7017762420 in set(refs(750547862))&set(refs(232434570)),'spur connection')
    for j in [7017762408,7017762420,10543506778,10543506783,5654151265]:
        info=tags(nodes[j])
        record(info.get('name',info.get('railway','Соединение путей')),'n'+str(j),node(j))
    for j,bld in [(730783003,2292),(730783004,2310)]:
        p=points(j)[:-1]
        s,m,corners=walls(tiles[40],city['B'][bld])
        err=min(np.linalg.norm(p-np.array(c),axis=1).max() for c in permutations(corners))
        check(m==64 and s==1 and err<.1 and tags(ways[j])=={'building':'yes'},j)
        record(f'B{bld} MI64','w'+str(j),p.mean(0),round(err,5))
    for row in table('StreamFit/StreamBridges.csv'):
        j=int(row['bridge'])
        check(tags(ways[j])['bridge']=='yes' and ways[j].get('timestamp')==row['date'],j)
        a,b=points(j)
        p,q=[node(int(row[key])) for key in ('stream_a','stream_b')]
        u,v=np.linalg.solve(np.column_stack((b-a,p-q)),p-a)
        ids=refs(480863746)
        check(0<=u<=1 and 0<=v<=1 and abs(ids.index(int(row['stream_a']))-
              ids.index(int(row['stream_b'])))==1,j)
        xy=a+u*(b-a)
        delta=np.linalg.norm(xy-np.array([float(row['game_x']),float(row['game_y'])]))
        check(abs(delta-float(row['crossing_local_m']))<.0002,j)
        record(row['name'],'w'+str(j),xy,round(delta,5))
    save(out/'SouthPoints.csv','feature id osm_date source x_m y_m nominal_tile cell delta_m',rows)
    links=[]
    for j in (722838459,750547861,750547862,750658409,232434570,113941976,722838461,113942011):
        e=ways[j]
        for n in refs(j):
            links.append([j,e.get('version'),e.get('timestamp'),n,nodes[n].get('version'),
                          nodes[n].get('timestamp'),*coords[n],*node(n).round(5)])
    save(out/'Links.csv','way v date node node_version node_date lat lon x_m y_m',links)
    drive(out,world,node)


if __name__=='__main__':
    main(Path(sys.argv[1]) if len(sys.argv)>1 else ROOT/'Saved/SouthPlaces')
