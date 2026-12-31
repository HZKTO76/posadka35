"""№47 «Проверка звука». Каменная, рабочая колонна у игрового лесосклада.
  python3 -B Tests/SoundcheckRoad.py Content/PosadkaData Saved/Soundcheck --ground Saved/TrafficGround
После RestoreData. C++20, NumPy, SciPy, Pillow. Ключ --write пересобирает заголовок.
Проверка P35M в координатах UE, метры и радианы. Без движения других машин.
Дороги © участники OpenStreetMap, ODbL 1.0. Название площадки вымышленное.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess

import numpy as np
from scipy.ndimage import gaussian_filter1d

from CafeRoute import right
from CheckoutRoad import motion
from DawnRoad import checks, HEADER
from DitchRoute import distance, lanes
from GateRoute import table
from StationRoad import project
from WestRoute import candidates, collision, ground_test, wheel_probe

ROAD = HEADER.with_name("PosadkaSoundcheckRoad.h")
GAP = 13.
CHORD = 2.2


def ease(x):
    t = np.clip(x,0.,1.)
    return t**3*(10.+t*(-15.+6.*t))


def guide(road):
    # Станции вдоль ломаной world.roads, до скругления. Колонна едет
    # в сторону леспрома. На встречной стороне открытые съезды разделяют столбы.
    s = distance(road)
    arc = np.arange(0.,740.01,.10)
    xy = np.column_stack([np.interp(arc,s,u) for u in road.T])
    xy = gaussian_filter1d(xy,sigma=120.,axis=0,mode="nearest")
    fw = np.gradient(xy,axis=0)
    fw /= np.linalg.norm(fw,axis=1)[:,None]
    # На каждом съезде 42 м от оси своей полосы до прямой площадки.
    offset = np.full(len(arc),1.83)
    for a,b,width in [(-50.,65.,7.),(306.,343.,6.80),(480.,521.,6.95),(605.,822.,7.)]:
        offset += (width-1.83)*ease((arc-a+42.)/42.)*ease((b-arc+42.)/42.)
    path = xy+offset[:,None]*right(fw)
    ready = path[390]
    # Обе остановки — отдельные узлы, не доля длины округлённого маршрута.
    nodes = np.round(path[np.unique(np.r_[520:6221:20,5050])],6)
    swap,failure = distance(nodes)[[139,227]]
    assert np.allclose(nodes[[139,227]],path[[3300,5050]],atol=1.e-6,rtol=0.)
    return nodes,np.round(ready,6),round(swap,6),round(failure,6)


def basis(nodes):
    s = distance(nodes)
    def point(d):
        return np.column_stack([np.interp(d,s,u) for u in nodes.T])
    def heading(d):
        v = point(d+CHORD)-point(d-CHORD)
        return v/np.linalg.norm(v,axis=1)[:,None]
    return s,point,heading


def header(nodes, ready, swap, failure, z):
    lines = ["// №47. Каменная в сторону леспрома. Старый лесосклад — игровая адаптация.",
             "// Из Tests/SoundcheckRoad.py, оси UE, метры. Z опоры фургона из TrafficGround.",
             "// Дороги © участники OpenStreetMap, ODbL 1.0.",
             "#pragma once",'#include "PosadkaSidingRoad.h"', "",
             "namespace PosadkaSoundcheck::Road","{",
             "using Point=PosadkaSiding::Road::Point;",
             "struct Sample {double X,Y,Z;};",
             f"inline constexpr Point Ready{{{ready[0]:.6f},{ready[1]:.6f}}};",
             f"inline constexpr double Swap={swap:.6f},Failure={failure:.6f};",
             "inline constexpr Sample Path[]={"]
    lines.extend(f"    {{{x:.6f},{y:.6f},{h:.6f}}}," for (x,y),h in zip(nodes,z))
    return "\n".join(lines+["};","}",""])


def verify(nodes,ready,swap,failure):
    test = f"""
#include "PosadkaSoundcheckRoad.h"
#include <iterator>
using namespace PosadkaSoundcheck::Road;
static_assert(std::size(Path)=={len(nodes)} && Swap=={swap} && Failure=={failure});
static_assert(Ready.X=={ready[0]} && Ready.Y=={ready[1]});
"""
    subprocess.run([os.environ.get("CXX","c++"),"-std=c++20","-pipe","-fsyntax-only",
                    "-I",HEADER.parent,"-x","c++","-"],input=test,text=True,check=True)


def hitch(point, heading, failure):
    # Пройти со стороны дороги и вернуться в карман носом, только потом
    # осадить к фургону. Прямой срез к крюку занял бы габарит второй машины.
    forward = np.linspace(-26.,32.,581)
    back = np.linspace(32.,9.,231)[1:]
    station = np.r_[forward,back]
    d = failure+station
    off = -2.55*ease((station+26.)/19.)*ease((16.-station)/11.)
    off[len(forward):] = 0.
    xy = point(d)+off[:,None]*right(heading(d))
    u = np.gradient(xy[:len(forward)],axis=0)
    u /= np.linalg.norm(u,axis=1)[:,None]
    fw = np.vstack([u,heading(d[len(forward):])])
    axis = heading(failure)[0]
    direction = np.array([axis,right(axis)])
    rel = abs((xy-point(failure))@direction.T)
    # Проекция двух коробок 4,50 × 2,22 на продольную и боковую оси
    # неподвижного фургона. Положительный зазор хотя бы по одной оси.
    size = np.array([2.25,1.11])
    body = abs(fw@direction.T)*size[0]+abs(right(fw)@direction.T)*size[1]
    separation = (rel-size-body).max(1)
    assert separation.min()>.30 and np.allclose(rel[-1],[9.,0.],atol=.001)
    assert np.max(abs(np.diff(np.unwrap(np.arctan2(u[:,1],u[:,0]))) /
                      np.diff(distance(xy[:len(forward)]))))<1./6.
    return xy,fw,d,off,separation,len(forward)-1


def drive_time(xy,fw,halt,reverse=None):
    s = distance(xy)
    yaw = np.unwrap(np.arctan2(fw[:,1],fw[:,0]))
    gear = np.ones(len(s)-1)
    if reverse is not None:
        gear[reverse:] = -1.
    stops = [0,*halt,len(xy)-1]
    speed,dt = motion(s,yaw,gear,stops)
    assert np.array_equal(np.flatnonzero(speed==0.),stops)
    return speed,dt


def stops(data,point,heading,stations,ready):
    flow = list(lanes(data/"runtime/traffic.bin"))
    rows = []
    for label,d in stations.items():
        for vehicle,pos in [("Van",d),("Torp",d-(10. if label=="Swap" else GAP))]:
            target = ready if pos<0 else point(pos)[0]
            u = heading(max(0.,pos))[0]
            yaw = np.arctan2(*u[::-1])
            lane,i,arc = min((gap,i,s) for i,track in enumerate(flow) for gap,s in [project(track,target)])
            assert lane>4.8 and i==2
            rows.append([label,vehicle,round(pos,6),*target,yaw,i,arc,lane])
    return flow,rows


def draw(file,xy,flow,rail,depot,rows,bypass,fw,rev,separation):
    # Верхняя схема в одной шкале вдоль и поперёк пути. Внизу реальный
    # план участка, за ноль принята остановившаяся машина со звуком.
    paper,dim,green,gold = "#f5f1e9","#b0c8d5","#65e2c2","#ffc071"
    blue,road,white = "#89bcff","#304756","#e4f2fc"
    svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="1160" height="728" viewBox="0 0 1160 728">',
           '<title>Проверка звука. Каменная, маршрут колонны и манёвр зацепа</title>',
           '<rect width="1160" height="728" fill="#091722"/>',
           '<g font-family="DejaVu Sans,sans-serif" stroke-linejoin="round" stroke-linecap="round">']

    def label(x,y,text,size=15,color=paper,weight=400,anchor="start"):
        svg.append(f'<text x="{x:.1f}" y="{y:.1f}" fill="{color}" font-size="{size}" '
                   f'font-weight="{weight}" text-anchor="{anchor}">{text}</text>')

    def line(points,color,width,dash=""):
        coords=" ".join(f"{x:.1f},{y:.1f}" for x,y in points)
        svg.append(f'<polyline points="{coords}" stroke="{color}" stroke-width="{width}" fill="none" '
                   f'stroke-dasharray="{dash or "none"}"/>')

    def dot(point,color,r=6):
        svg.append(f'<circle cx="{point[0]:.1f}" cy="{point[1]:.1f}" r="{r}" fill="{color}" stroke="#091722" stroke-width="2"/>')

    def arrow(point,vector,color,width=3):
        u = vector/np.linalg.norm(vector)
        line([point-9*u-5*right(u),point,point-9*u+5*right(u)],color,width)

    def panel(name,y,h):
        rect=f'<rect x="24" y="{y}" width="1112" height="{h}" rx="12" fill="#142835"/>'
        svg.append(f'<defs><clipPath id="{name}">{rect}</clipPath></defs><g clip-path="url(#{name})">{rect}')

    def lanes_on_map(plot,scale):
        for i in (2,3):
            p=plot(flow[i])
            line(p,road,3.7*scale)
            line(p,"#758e9c",1.3,"7,7")
        a=plot(rail)
        line(a,"#6c8392",4)
        line(a,"#1d3140",2,"4,3")

    label(25,40,"47   /   Проверка звука",28,paper,700)
    label(25,70,"Харовск   ·   по Каменной к леспрому",17,dim)
    label(1133,39,"572,2 м    /    ВАЗ-2114 и фургон БПАН",18,white,700,"end")
    label(1133,69,"Площадки заезда вымышлены",15,dim,400,"end")
    panel("way",90,195)
    u = (xy[-1]-xy[0])/np.linalg.norm(xy[-1]-xy[0])
    def plot(p):
        return [99.,203.]+(p-xy[0])@np.array([u,right(u)]).T*1.77
    lanes_on_map(plot,1.77)
    line(plot(xy[::4]),green,4.)
    for j in [560,1990]:
        arrow(plot(xy[j]),plot(xy[j])-plot(xy[j-3]),green)
    for i,(title,arc) in enumerate(zip(["Старт","Смена водителя","Поломка","Финиш"],["0","278,7","454,6","572,2"])):
        a=plot(np.array(rows[2*i][3:5]))
        b=plot(np.array(rows[2*i+1][3:5]))
        x=a[0] if i<3 else 1085
        line([a,[x,154.]],dim,1.)
        label(x,120,title,17,paper,700,"middle")
        label(x,142,arc+" м",14,dim,400,"middle")
        dot(a,gold)
        dot(b,blue,5)
    point=plot(depot)
    dot(point,paper,4)
    line([point,[1048,242]],paper,1.)
    label(1041,246,"Леспром",14,paper,400,"end")
    label(54,260,"Каменная",14,dim)
    line([[687,255],[864,255]],dim,2)
    label(879,260,"100 м",14,dim)
    svg.append("</g>")
    label(26,330,"Объезд и зацеп",23,paper,700)
    for x,text,color in [(350,"Фургон",gold),(510,"Читырка",blue),(690,"Вперёд",green),(849,"Задний ход",paper)]:
        dot([x,323],color)
        label(x+16,329,text,15,color,700)
    panel("detail",352,289)
    here=np.array(rows[4][3:5])
    direction=np.array([np.cos(rows[4][5]),np.sin(rows[4][5])])
    def detail(p):
        return [497.,552.]+(p-here)@np.array([direction,right(direction)]).T*16.9
    lanes_on_map(detail,16.9)
    label(53,399,"Встречная",15,dim)
    label(53,464,"Попутная",15,dim)
    line(detail(bypass[:rev+1]),green,4)
    line(detail(bypass[rev:]),paper,2.7,"8,6")
    for j in (165,255,395):
        arrow(detail(bypass[j]),detail(bypass[j])-detail(bypass[j-1]),green)
    for j in (rev+54,rev+145):
        arrow(detail(bypass[j]),detail(bypass[j])-detail(bypass[j-1]),paper)

    def box(p,axis,color):
        x,y=detail(p)
        turn=np.degrees(np.arctan2(axis@right(direction),axis@direction))
        svg.append(f'<g transform="translate({x:.1f},{y:.1f}) rotate({turn:.2f})">'
                   f'<rect x="-38" y="-18.8" rx="6" width="76" height="37.6" fill="{color}" stroke="#071721" stroke-width="2"/>'
                   '<rect x="12" y="-15" width="10" height="30" rx="3" fill="#1a3241"/></g>')
    box(here,direction,gold)
    box(bypass[-1],fw[-1],blue)
    line([detail(here+2.25*direction),detail(bypass[-1]-2.25*direction)],gold,2.4,"5,4")
    dot(detail(bypass[rev]),paper)
    label(1100,558,"Выбор",16,paper,700,"end")
    label(1100,579,"+32 м",14,dim,400,"end")
    label(497,601,"Поломка",15,gold,700,"middle")
    label(650,601,"Зацеп",15,blue,700,"middle")
    label(650,622,"+9 м",14,dim,400,"middle")
    label(53,602,f"Зазор от {separation.min()*100:.0f} см",18,white,700)
    label(53,625,"Габариты обеих машин с запасом",14,dim)
    svg.append("</g>")
    label(25,681,"P35M и TrafficGround    ·    Кинематический расчёт вне UE",16,paper,700)
    label(25,707,"Без движущегося транспорта. На попутной полосе нужно пропускать поток.",14,dim)
    label(1133,708,"© OpenStreetMap contributors, ODbL 1.0",14,dim,400,"end")
    svg.append("</g></svg>")
    file.write_text("\n".join(svg)+"\n",encoding="utf-8")


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("data",type=Path)
    cli.add_argument("out",type=Path)
    cli.add_argument("--ground",type=Path,required=True)
    cli.add_argument("--write",action="store_true")
    args = cli.parse_args()
    data,out = args.data,args.out
    out.mkdir(exist_ok=True,parents=True)
    world = json.loads((data/"runtime/world.json").read_bytes())
    osm = json.loads((data/"osm.json").read_bytes())
    poi = {q["id"]:np.array(q["position"][:2])*.01 for q in world["poi"]}
    assert world["vehicles"][3]["body"]=="torp" and "localOverride" not in world["vehicles"][3]
    road = np.array(world["roads"][52])*.01
    assert osm["E"][52][-1]=="Каменная ул." and project(road,poi["леспром"])[0]<.01
    nodes,ready,swap,failure = guide(road)
    s,point,heading = basis(nodes)
    assert s[-1]-failure>=90. and np.linalg.norm(nodes[-1]-poi["леспром"])<10.
    assert abs(np.linalg.norm(ready-nodes[0])-GAP)<.01
    tiles = [t for t in world["tiles"] if t["mesh"] and
             (abs(np.array(t["center"][:2])*.01-nodes).max(1)<300.).any()]
    static = ground_test(data,tiles,args.ground,nodes,heading(s))[:,0]
    expected = header(nodes,ready,swap,failure,static)
    if args.write:
        ROAD.write_text(expected,encoding="utf-8")
    assert expected==ROAD.read_text(encoding="utf-8"), "Проверьте ось и высоты. Для экспорта есть --write."
    verify(nodes,ready,swap,failure)
    places = {"Start":0.,"Swap":swap,"Failure":failure,"Finish":s[-1]}
    flow,rows = stops(data,point,heading,places,ready)
    # Расстояния вдоль проекции, без округления точек остановки к шагу сетки.
    travel = np.unique(np.r_[np.arange(0.,s[-1],.2),list(places.values()),failure+9.])
    xy,fw = point(travel),heading(travel)
    z = ground_test(data,tiles,args.ground,xy,fw)
    # Проверяем не только city, но и detail и растения. Габарит
    # PosadkaWest. Расширение для скорой в этом эпизоде не используется.
    tested = collision(candidates(data,tiles,xy,z[:,0]),np.full(len(xy),-1.),xy,fw,z)
    assert tested>0
    levels,kinds = wheel_probe(data,tiles,xy,fw)
    step = abs(np.diff(levels[:,1:],axis=0)).max()
    error = abs(np.interp(travel,s,static)-z[:,0]).max()
    assert step<.05 and error<.03
    radius = np.min(np.diff(travel)/np.maximum(1.e-10,abs(np.diff(np.unwrap(np.arctan2(fw[:,1],fw[:,0]))))))
    assert radius>30.
    stops_v = np.searchsorted(travel,[swap,failure])
    speed,elapsed = drive_time(xy,fw,stops_v)
    lane = np.array([project(flow[2],p)[0] for p in xy])
    assert lane.min()<.1
    # Трасса лежит на попутной полосе №2, при живом потоке требуется уступать.
    # Встречная полоса №3 остаётся свободной даже в изгибах.
    other = np.array([project(flow[3],p)[0] for p in xy])
    assert other.min()>3.
    rail = np.array(osm["rail"])[:,::-1]*[1,-1]
    to_rail = min(project(rail,p)[0] for p in xy)
    assert to_rail>7.
    # Читырка на 13 м сзади при старте, на 10 м при смене водителя.
    path = np.unique(np.r_[np.arange(-GAP,s[-1],.2),swap-10.,failure-GAP,s[-1]])
    car,front = point(path),heading(np.maximum(0.,path))
    use = path<0.
    car[use] = ready+(nodes[0]-ready)*((path[use]+GAP)/GAP)[:,None]
    assert np.allclose(car[0],ready)
    car_speed,car_time = drive_time(car,front,np.searchsorted(path,[swap-10.,failure-GAP]))
    for d in np.arange(0.,s[-1],.2):
        before = point(d-GAP)[0] if d>=GAP else ready+(nodes[0]-ready)*d/GAP
        assert np.linalg.norm(point(d)[0]-before)>12.7
    pass_xy,pass_fw,pass_d,side,separation,rev = hitch(point,heading,failure)
    pass_speed,pass_time = drive_time(pass_xy,pass_fw,[rev],rev)
    # Полный контроль Читырки на основной линии и отдельном манёвре.
    samples = np.vstack([np.c_[car,front],np.c_[pass_xy,pass_fw]])
    support,walls,h = checks(data,world,args.ground,samples)
    car_step = max(abs(np.diff(t,axis=0)).max() for t in np.split(h,[len(car)]))
    assert car_step<.05 and walls.min()>5.
    passing_lane = min(project(flow[2],p)[0] for p in pass_xy)
    assert passing_lane>2.5
    draw(out/"soundcheck-road.svg",xy,flow,rail,poi["леспром"],rows,pass_xy,pass_fw,rev,separation)
    print(f"SoundcheckRoad van {s[-1]:.3f} m, {elapsed:.2f} s, {len(xy)} poses, R>={radius:.2f} m, "
          f"support error {error*1000:.2f} mm, max step {step*1000:.2f} mm")
    print(f"SoundcheckRoad car {car_time:.2f} s, {len(car)} poses, max step {car_step*1000:.2f} mm, "
          f"buildings {walls.min():.2f} m, to rail axis {to_rail:.2f} m")
    print(f"SoundcheckRoad hitch {pass_time:.2f} s, gap {separation.min():.3f} m, lane {passing_lane:.3f} m")
    table(out/"soundcheck-stops.csv","site vehicle arc_m x_m y_m yaw_rad lane lane_station_m lane_m",rows)
    table(out/"soundcheck-hitch.csv","arc_m side_m x_m y_m z_m yaw_rad speed_kph gap_m",
          np.round(np.c_[pass_d,side,pass_xy,support[len(car):,0],np.arctan2(pass_fw[:,1],pass_fw[:,0]),
                         pass_speed,separation],6))
    keep = np.unique(np.r_[0:len(xy):5,stops_v,len(xy)-1])
    table(out/"soundcheck-van.csv","arc_m x_m y_m z_m yaw_rad speed_kph lane2_m lane3_m fl fr rl rr",
          np.round(np.c_[travel,xy,z[:,0],np.arctan2(fw[:,1],fw[:,0]),speed,lane,other,kinds[:,1:]][keep],6))
    keep = np.unique(np.r_[0:len(car):5,np.searchsorted(path,[swap-10.,failure-GAP]),len(car)-1])
    table(out/"soundcheck-car.csv","arc_m x_m y_m z_m yaw_rad speed_kph",
          np.round(np.c_[path,car,support[:len(car),0],np.arctan2(front[:,1],front[:,0]),car_speed][keep],6))


if __name__=="__main__":
    main()
