"""№46 «Старая смена». От двора Мамы к переезду на Пустораменской.
  python3 -B Tests/SidingRoad.py Content/PosadkaData Saved/Siding --ground Saved/TrafficGround
Оси UE, метры и радианы. Проверка статических P35M и Читырки, без динамического
потока и поездов. Дороги © участники OpenStreetMap, ODbL 1.0.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess

import numpy as np

from BoxRoute import contacts
from CafeRoute import drive, project as snap, right, unit
from CheckoutRoad import motion
from DawnRoad import HEADER, checks
from DebtRoute import chain
from DitchRoute import distance, lanes
from FreightRoute import bypass
from GateRoute import table, turn
from ShrubSearch import heights
from StationRoad import HUBS, project, visible
from StationSash import read
from TrafficEndSurface import paving
from WarmRoad import depart
from RiverRoute import clear, height, site as survey
from WestRoute import around

RADIUS = 1.3


def site(roads, osm):
    # Та же точка, что в LetterRoad, без накопления погрешности по маршруту.
    house, = [np.array([s, -e]) for e, s, *_ in osm["B"] if (s, e)==(-63.1, 322.6)]
    a, b = roads[96][::-1]
    yard = snap(house, a, b)+1.2*right(unit(b-a))-4.*unit(b-a)
    a, b = roads[13][-1:-3:-1]
    f = unit(b-a)
    bay = a+42.*f-9.4*right(f)
    assert osm["E"][13][-1]=="Пустораменская ул."
    source = f"""
#include "PosadkaSidingRoad.h"
#include "PosadkaChapters.h"
using namespace PosadkaSiding::Road;
constexpr double A=Start.X-({yard[0]:.12f}),B=Start.Y-({yard[1]:.12f});
constexpr double X=Stop.X-({bay[0]:.12f}),Y=Stop.Y-({bay[1]:.12f});
static_assert(A*A+B*B<1.e-12 && X*X+Y*Y<1.e-12 && Radius=={RADIUS});
constexpr double R=Heading-({np.arctan2(*(-right(f))[::-1]):.15f});
static_assert(R*R<1.e-26);
static_assert(PosadkaChapters::Cards[45].Role=='U' && PosadkaChapters::Cards[46].Role=='T');
"""
    subprocess.run([os.environ.get("CXX", "c++"), "-std=c++20", "-pipe", "-fsyntax-only",
                    "-I", HEADER.parent, "-x", "c++", "-"], input=source, text=True, check=True)
    return yard, bay, f


def approach(roads, poi, yard, stop, f, station):
    # Старт на Ворошилова из №42–45. Прямой путь через Советскую.
    # Для заезда с другой стороны пересекаем пути, разворачиваемся на свободной
    # привокзальной площадке из №7 и возвращаемся по Пустораменской.
    ids = [-96,-107,104,19,-283] if station else [96]
    line = chain(roads, ids+[-18,-17,-16,-15])
    u = unit(line[1]-line[0])
    merge = snap(yard, *line[:2])+34.*u
    yield from depart(yard, u, merge, u)
    nodes = [merge, *line[1:]]
    if station:
        nodes = bypass(nodes, "R")
        station_road = roads[46]
        station_f = unit(station_road[2]-station_road[1])
        centre = snap(poi["привокзал"], *station_road[1:3])
        pivot = centre-6.*station_f+2.05*right(station_f)
        nodes.extend([*chain(roads, [-13,-12])[1:], station_road[1], pivot-12.*station_f, pivot])
        yield from drive(nodes)
        back = yield from turn(pivot, station_f, -8.4)
        bus = centre-16.*station_f-6.35*right(station_f)
        nodes = [back, bus-HUBS[2,0]*station_f, bus-6.*station_f, station_road[1],
                 *chain(roads,[12,13])[:-1]]
    nodes.extend([stop+9.4*right(f), stop-HUBS[2,0]*right(f)])
    yield from drive(nodes,radius=5.5)


def route(*args):
    rear, fw = np.array(list(approach(*args))).transpose(1,0,2)
    poses = np.c_[rear-HUBS[2,0]*fw, fw]
    return poses[np.r_[True, np.linalg.norm(np.diff(poses[:,:2],axis=0),axis=1)>1.e-5]]


def parking(data, world, stop, f):
    # С любой ориентацией и в любой точке диска габарит 4,50 × 2,22 м
    # со смещением вписывается в проверяемый квадрат 9 × 9 м.
    terrain, scene = survey(data, world, stop)
    axis = -right(f)
    base = height(terrain, stop)
    assert RADIUS+np.hypot(2.25,1.11)<4.5
    clear(scene, stop, axis, base-.04, (4.5,4.5,1.48))
    traffic = list(lanes(data/"runtime/traffic.bin"))
    margin = min(project(line, stop)[0] for line in traffic)-RADIUS-np.hypot(2.25,1.11)
    assert margin>3.
    offsets = [np.zeros(2)]
    for theta in np.arange(0.,360.,22.5)*np.pi/180:
        offsets.append(RADIUS*np.array([np.cos(theta),np.sin(theta)]))
    points, rows = [], []
    for offset in offsets:
        q = stop+offset
        for angle in np.arange(0.,360.,15.)*np.pi/180:
            u = axis*np.cos(angle)+right(axis)*np.sin(angle)
            points.append(np.r_[q,u])
            for door in (q+.08*u-1.485*right(u),q-.65*u+1.6*right(u)):
                clear(scene,door,u,height(terrain,door)+.04,(.39,.39,.93))
            rows.append([*q,np.arctan2(*u[::-1]),np.linalg.norm(offset)])
    return np.array(points),rows,margin


def rail_view(data, world, stop, f, out):
    # Четыре головки, фактические верхние грани MI71. Отбрасываем
    # стойки из detail. Условный створ X=53 проходит через оба пути.
    tile, = [t for t in world["tiles"] if t["mesh"]=="city_10"]
    heads = []
    deck = []
    for material, v, ix in read(data/"meshes"/"city_10.p35"):
        if material not in (70,71,1):
            continue
        p = (np.frombuffer(v,"<f4").reshape(-1,9)[:,:3]+tile["center"])*.01
        tri = p[np.frombuffer(ix,"<u4").reshape(-1,3)]
        deck.append((material,tri))
        if material!=71:
            continue
        a,b,c = tri.transpose(1,0,2)
        top = np.cross(b-a,c-a)[:,2] < -1.e-6
        use = ((tri[:,:,:2].max(1)>=[53.,260.])&(tri[:,:,:2].min(1)<=[53.,275.])).all(1)
        heads.extend(tri[top & use])
    assert len(heads)==8
    # Пары треугольников одной головки. Точки на верхней плоскости,
    # по центру рельса. Измеряем межосевые расстояния поперёк пути.
    pairs = np.array(sorted(heads,key=lambda t:t[:,1].mean())).reshape(4,6,3)
    centres = pairs.mean(1)
    # Диагональ грани не является осью. Берём центры обоих торцов.
    low = pairs[:,:,0]<53.
    assert (low.sum(1)==3).all()
    start,end = [pairs[mask].reshape(4,3,3).mean(1) for mask in (low,~low)]
    along = unit((end-start).mean(0)[:2])
    gaps = np.diff(centres[:,:2]@right(along))
    assert np.allclose(gaps,[1.52,3.28,1.52],atol=.001)
    eye = np.r_[stop+4.*right(f)+4.*f,-.42]
    target = centres.mean(0)
    target[2]+=1.6
    aim = target-eye
    yaw,pitch = np.arctan2(aim[1],aim[0]),np.arctan2(aim[2],np.linalg.norm(aim[:2]))
    assert aim[1]>0. and abs(yaw-np.pi*.5)<.3
    tiles = [t for t in world["tiles"] if t["mesh"] and
             np.linalg.norm(np.array(t["center"][:2])*.01-stop)<390.]
    nearby = []
    for faces,_ in around(data,tiles,np.linspace(eye[:2],target[:2],32)):
        use = ((faces[:,:,:2].max(1)>=[39.,193.])&(faces[:,:,:2].min(1)<=[79.,278.])).all(1)
        if use.any():
            nearby.append(faces[use])
    scene = np.concatenate(nearby)
    # Проверяем лучи до рельсов с учётом декора и деревьев.
    for mark in [target,*(centres+[0.,0.,.09])]:
        assert visible(scene,eye,mark),mark
    table(out/"siding-rails.csv","head x_m y_m z_m to_stop_m",
          [[i+1,*row,np.linalg.norm(row[:2]-stop)] for i,row in enumerate(centres)])
    table(out/"siding-camera.csv","x_m y_m z_m aim_x_m aim_y_m aim_z_m yaw_rad pitch_rad triangles",
          [[*eye,*target,yaw,pitch,len(scene)]])
    print("SidingRoad camera",eye,"to",target,"yaw/pitch",yaw,pitch,"rail spacings",gaps)
    # Ближайшее расстояние до прямой первого рельса, без завышения
    # до середины шестиметрового пролёта.
    return deck,(centres[0,:2]-stop)@right(along),centres[:,:2],along


def crossing(deck,xy,fw,levels,enter,out):
    # TrafficGround берёт верхнюю грань всей плитки. Повторяем пробу
    # на MI1, MI70 и MI71 отдельно от асфальта, балласта и грунта.
    rows=[]
    for number,i in enumerate(enter,1):
        q=slice(i-48,i+112)
        wheels=contacts(xy[q],fw[q]).reshape(-1,2)
        layers=[levels[q].ravel(),*(heights(tri,wheels) for _,tri in deck)]
        top=np.maximum.reduce(layers).reshape(-1,4)
        material=np.array([0,*(mi for mi,_ in deck)])[np.argmax(layers,axis=0)]
        counts=[int(np.count_nonzero(material==mi)) for mi in (1,70,71)]
        step=abs(np.diff(top,axis=0)).max(axis=0)*1000.
        assert step.max()<50. and counts[0]>0 and counts[1]>0
        rows.append([number,*counts,*np.round(step,3)])
    assert sum(row[3] for row in rows)>0
    table(out/"siding-crossing.csv","pass mi1 mi70 mi71 max_fl_mm max_fr_mm max_rl_mm max_rr_mm",rows)


def materials(data,world,poses,levels):
    # Разделяем грунт (78), асфальт (63) и балласт (75). У рельсов
    # декор и верх рельса отдельно от тройки покрытий, как в FirstJobs.
    xy=poses[:,:2]
    wheels=contacts(xy,poses[:,2:])
    cuts=[slice(i,i+380) for i in range(0,len(xy),380)]
    tiles=[t for t in world["tiles"] if t["mesh"] and
           np.any(np.max(abs(np.array(t["center"][:2])*.01-xy),axis=1)<300.)]
    parts=paving({"tiles":tiles},[(xy[k],None) for k in cuts],[data/"meshes"])
    kinds=[]
    for part,k in zip(parts,cuts):
        points=wheels[k].reshape(-1,2)
        layers=[]
        for mi in (63,75,78):
            tri=[q for m,q in part if m==mi]
            layers.append(heights(np.array(tri),points) if tri else np.full(len(points),-np.inf))
        assert np.allclose(np.max(layers,axis=0),levels[k].ravel())
        kinds.extend(np.array([63,75,78])[np.argmax(layers,axis=0)])
    return np.array(kinds).reshape(-1,4)


def draw(file, roads, cases, rows, stop, along, heads):
    # Север сверху, запад слева. Справа деталь въезда и реальные оси
    # рельсов MI71, проложенные до краёв вставки по направлению пролёта.
    white,dim,green,orange="#f3f0e9","#aac0ce","#6ee4c1","#ffb960"
    svg=['<svg xmlns="http://www.w3.org/2000/svg" width="1072" height="592" viewBox="0 0 1072 592">',
         '<title>Старая смена. Две траектории к переезду на Пустораменской</title>',
         '<rect width="1072" height="592" fill="#0c1720"/>',
         '<g font-family="DejaVu Sans,sans-serif" stroke-linecap="round" stroke-linejoin="round">']

    def label(x,y,text,size=15,color=white,weight=400):
        svg.append(f'<text x="{x}" y="{y}" font-size="{size}" fill="{color}" font-weight="{weight}">{text}</text>')

    def line(points,color,width):
        coords=" ".join(f"{x:.1f},{y:.1f}" for x,y in points)
        svg.append(f'<polyline points="{coords}" fill="none" stroke="{color}" stroke-width="{width}"/>')

    def dot(point,color,r=5):
        svg.append(f'<circle cx="{point[0]:.1f}" cy="{point[1]:.1f}" r="{r}" fill="{color}" stroke="#0c1720" stroke-width="2"/>')

    label(24,40,"46   /   Старая смена",26,white,700)
    label(24,69,"От двора Мамы до переезда на Пустораменской",16,dim)
    for i,(x,w,xy,centre,scale) in enumerate([(24,612,[115.,-55.],[330.,285.],.545),
                                              (652,396,[58.,235.],[850.,285.],4.18)]):
        def plot(p):
            return centre+(np.asarray(p)-xy)[...,::-1]*[-scale,scale]
        rect=f'<rect x="{x}" y="90" width="{w}" height="378" rx="10" fill="#142837"/>'
        svg.append(f'<defs><clipPath id="p{i}">{rect}</clipPath></defs><g clip-path="url(#p{i})">{rect}')
        for road in roads:
            a=plot(road)
            if (a.max(0)>[x,90]).all() and (a.min(0)<[x+w,468]).all():
                line(a,"#314a5a",4 if not i else 39)
        if i:
            for q in heads:
                line(plot([q-60.*along,q+60.*along]),"#8a9ca7",1.4)
        for j in [1,0]:
            path=cases[j][1][:,:2]
            if i:
                path=path[np.abs(path[:,1]-235.)<62.]
                if j:
                    path=path[np.abs(path[:,0]-58.)<64.]
                    path=path[np.argmax(np.linalg.norm(np.diff(path,axis=0),axis=1))+1:]
            k=np.unique(np.r_[0:len(path):(3 if i else 12),len(path)-1])
            line(plot(path[k]),[green,orange][j],[3,6][j])
            if i:
                a,b=plot(path[[-52,-51]])
                d=unit(b-a)
                line([b-10*d+6*right(d),b,b-10*d-6*right(d)],[green,orange][j],3)
        dot(plot(stop),white,6)
        if i:
            label(805,121,"Переезд    /    2 пути",17,white,700)
            label(827,357,"Стоянка Читырки",15)
            label(827,382,"Радиус 1,3 м",14,dim)
        else:
            dot(plot(cases[0][1][0,:2]),white)
            label(43,123,"↑ С",17,white,700)
            label(364,165,"Двор Мамы")
            label(106,442,"Вокзал")
            label(222,237,"У переезда")
        label(x+w-96,447,"10 м" if i else "100 м",13,dim)
        line([[x+w-96,454],[x+w-96+(10 if i else 100)*scale,454]],dim,2)
        svg.append("</g>")
    for i,row in enumerate(rows):
        text=["Через Советскую","С разворотом у вокзала"][i]
        label(24+i*535,510,f"{text}    ·    {row[1]:.1f} м    ·    {row[2]:.1f} с".replace(".",","),18,[green,orange][i],700)
    label(24,563,"Кинематический расчёт по P35M, без потока машин и поездов. Вне UE.",14,dim)
    label(714,563,"© OpenStreetMap contributors, ODbL 1.0",14,dim)
    svg.append("</g></svg>")
    file.write_text("\n".join(svg)+"\n",encoding="utf-8")


def main():
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("data",type=Path)
    cli.add_argument("out",type=Path)
    cli.add_argument("--ground",type=Path,required=True)
    args=cli.parse_args()
    data,out=args.data,args.out
    out.mkdir(exist_ok=True,parents=True)
    world=json.loads((data/"runtime/world.json").read_bytes())
    osm=json.loads((data/"osm.json").read_bytes())
    car=world["vehicles"][3]
    assert car["body"]=="torp" and "localOverride" not in car
    roads=[np.array(r)*.01 for r in world["roads"]]
    poi={p["id"]:np.array(p["position"][:2])*.01 for p in world["poi"]}
    yard,stop,f=site(roads,osm)
    deck,nearest,heads,along=rail_view(data,world,stop,f,out)
    parked,stops,margin=parking(data,world,stop,f)
    cases=[(name,route(roads,poi,yard,stop,f,name=="Station")) for name in ("Direct","Station")]
    poses=np.vstack([cases[0][1],cases[1][1],parked])
    z,gap,levels=checks(data,world,args.ground,poses)
    kind=materials(data,world,poses,levels)
    rows,traces=[],[]
    offset=0
    for name,path in cases:
        n=len(path)
        k=slice(offset,offset+n)
        offset+=n
        xy,fw=path[:,:2],path[:,2:]
        assert np.allclose(xy[[0,-1]],[yard,stop]) and np.allclose(fw[-1],-right(f))
        s=distance(xy)
        yaw=np.unwrap(np.arctan2(fw[:,1],fw[:,0]))
        theta=abs(np.diff(yaw))
        step=np.abs(np.diff(levels[k],axis=0)).max(axis=0)*1000.
        assert step.max()<50. and np.diff(s).max()<.26 and theta.max()<.06
        chord=np.linalg.norm(np.diff(xy+HUBS[2,0]*fw,axis=0),axis=1)
        radius=(chord/np.maximum(1.e-9,2.*np.sin(.5*theta))).min()
        assert radius>=4.2-1.e-7
        gear=np.sign(np.sum(np.diff(xy,axis=0)*fw[:-1],axis=1))
        assert (gear==1.).all()
        gravel=(kind[k]==75).any(axis=1)
        enter=np.flatnonzero(gravel[1:] & ~gravel[:-1])+1
        assert len(enter)==(2 if name=="Station" else 0)
        if len(enter):
            crossing(deck,xy,fw,levels[k],enter,out)
        # В расчётном профиле останавливаемся заранее. Движение поездов не моделируем.
        halt=[0,*np.searchsorted(s,s[enter]-14.),n-1]
        speed,duration=motion(s,yaw,gear,halt)
        assert np.array_equal(np.flatnonzero(speed==0.),halt)
        reach=np.linalg.norm(xy-stop,axis=1)
        inside=reach<=RADIUS
        assert inside[-1] and np.count_nonzero(inside[1:]!=inside[:-1])==1
        keep=np.unique(np.r_[0:n:16,halt,inside.argmax(),np.flatnonzero(gravel),np.flatnonzero(theta>.02)])
        track=np.c_[s,xy,z[k,0],yaw,speed,reach,kind[k]]
        traces.extend([[name,*row] for row in np.round(track[keep],6)])
        counts=[int(np.count_nonzero(kind[k]==v)) for v in (63,75,78)]
        rows.append([name,*np.round([s[-1],duration,gap[k].min(),radius],4),n,4*n,
                     *counts,len(enter),*np.round(step,2)])
        print(f"SidingRoad {name} {s[-1]:.3f} m, {duration:.3f} s, gap {gap[k].min():.3f} m, "
              f"max step {step.max():.2f} mm, materials 63/75/78 {counts}")
    assert (kind[offset:]==78).all() and len(stops)==len(poses)-offset
    rail_gap=nearest-RADIUS-np.hypot(2.25,1.11)
    assert rail_gap>50.
    print(f"SidingRoad {len(stops)} stops, {2*len(stops)} exits, lane margin {margin:.3f} m")
    draw(out/"siding-road.svg",roads,cases,rows,stop,along,heads)
    table(out/"siding-stops.csv","x_m y_m yaw_rad offset_m z_m building_gap_m",
          np.round(np.c_[stops,z[offset:,0],gap[offset:]],6))
    table(out/"siding-road.csv","route total_m moving_s building_gap_m rear_radius_m poses contacts "
          "asphalt gravel soil crossings max_fl_mm max_fr_mm max_rl_mm max_rr_mm",rows)
    table(out/"siding-path.csv","route arc_m x_m y_m z_m yaw_rad speed_kph to_stop_m fl fr rl rr",traces)


if __name__=="__main__":
    main()
