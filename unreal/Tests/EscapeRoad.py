"""№58 «Город слышит». Два пути от банка к Роме. Из unreal/ после RestoreData:
  c++ -std=c++20 -O2 Tests/EscapeRoad.cpp -o Saved/EscapeRoad
  python3 -B Tests/EscapeRoad.py Content/PosadkaData Saved/Escape --samples Saved/EscapeRoad
С --ground Saved/TrafficGround переиспользуется собранная проба опор колёс.
Оси UE, метры, радианы. Проверка базовой геометрии P35M и кинематики,
без трафика, полиции и подвески UE. Места встреч вымышлены.
Дороги и контуры домов © участники OpenStreetMap, ODbL 1.0.
"""
import argparse
import io
import json
from pathlib import Path
import subprocess
import sys

import numpy as np
from BankYardRoad import guide, path, playback
from CafeRoute import drive, project as closest, right, unit
from CheckoutRoad import motion
from DawnRoad import wheel_test
from DebtRoute import chain
from DitchRoute import lanes
from GateRoute import table
from RiverRoute import clear, height, site
from StationRoad import HUBS, OFFSETS, buildings, ground, project
from WestRoute import candidates, collision


def segments(roads, route):
    # Та же задняя ось и посадка, что в №53 у банка и №34 у Ромы.
    a, b = roads[14][-2:-4:-1]
    f = unit(b-a)
    start = a+1.1*f+2.3*right(f)
    a, b = roads[247][2:0:-1]
    g = unit(b-a)
    end = closest(np.array([221.9, 627.3]), a, b)-4*g-1.25*right(g)

    if route == 1:
        main = chain(roads, [-14, -238, -61, -63, -13, -12, -11, -33])
        a, b = roads[63][1::-1]  # ул. Ленина
        shift, side = 65., 5.15
    else:
        main = chain(roads, [-14, -238, 93, -83, -15, -13, -12, -11, -33])
        a, b = roads[93]  # у магазина на Калинина, далее Октябрьская и Советская
        shift, side = 44., 1.56
    i, = np.flatnonzero((main == a).all(axis=1))
    assert np.array_equal(main[i+1], b) and np.array_equal(main[-1], roads[247][-1])
    h = unit(b-a)
    p = a+shift*h
    stop = p+side*right(h)
    main[np.all(main == roads[60][0], axis=1)] += (1.1, 1.4)
    first = [start+HUBS[2, 0]*f, start+6.*f, *main[2:i+1], p-22*h, stop-7*h, stop+HUBS[2, 0]*h]
    second = [stop+HUBS[2, 0]*h, stop+6*h, p+21*h, *main[i+1:], *roads[247][-2:1:-1],
              end-9*g, end+HUBS[2, 0]*g]
    # На Базарной OSM-ось пересекает угол дома. Сместить выезд севернее
    # и пройти между стеной и оградой по свободной полосе P35M.
    first[8:8] = [np.array([-264.95, -8.]), np.array([-264.95, 11.])]
    first[3:5] = [q+np.array([-.55, 0.]) for q in first[3:5]]
    return [first, second]


def walltest(data, world, osm, binary, samples):
    # Как в DawnRoad, с отдельным допуском для узкого места на Базарной.
    xy, fw = samples[:, :2], samples[:, 2:]
    yaw = np.arctan2(fw[:, 1], fw[:, 0])
    tiles = [t for t in world["tiles"] if t["mesh"] and
             np.any(np.max(abs(np.array(t["center"][:2])*.01-xy), axis=1)<300.)]
    blocks = []
    for j in range(0, len(xy), len(OFFSETS)):
        k = np.minimum(np.arange(len(OFFSETS))+j, len(xy)-1)
        blocks.append((0, None, xy[k], yaw[k], None))
    z = ground(binary, data, world, tiles, blocks, sys.stderr).reshape(-1, 3)[:len(xy)]
    assert np.isfinite(z).all()
    # Проверка точных треугольников P35M (габарит 4,50 × 2,22 м) и отдельно
    # описанной окружности кузова по OSM, где есть запас на шаг между пробами.
    boxes = collision(candidates(data, tiles, xy, z[:, 0]), np.full(len(xy), -1.), xy, fw, z)
    edge = buildings(osm["B"], xy)
    assert boxes>0 and edge.min()>.40
    narrow = xy[edge<1.5]
    assert np.all((narrow[:, 0]<-260.) & (abs(narrow[:, 1])<16.))
    levels = wheel_test(data, tiles, xy, fw)
    assert np.isfinite(levels).all()
    return boxes, edge.min(), levels


def parking(data, world, p, f, radius):
    terrain, scene = site(data, world, p)
    trials = []
    # Допуски к остановке как в HomeRoad. Проверяем также обе точки выхода.
    for shift in (-radius, -.5*radius, 0., .5*radius, radius):
        for angle in np.radians([-6., 0., 6.]):
            axis = np.cos(angle)*f+np.sin(angle)*right(f)
            for side in ([0.] if abs(shift) == radius else [-.12, 0., .12]):
                q = p+shift*f+side*right(f)
                trials.append(np.r_[q, axis])
                clear(scene, q, axis, height(terrain, q), (2.25, 1.11, 1.2))
                for door in (q+.08*axis-1.485*right(axis), q-.65*axis+1.60*right(axis)):
                    clear(scene, door, axis, height(terrain, door)+.04, (.39, .39, .93))
    return np.array(trials)


def sight(data, world, road, p, f):
    terrain, scene = site(data, world, p)
    offset = project(road, p)[0]
    assert 1.5<offset<5.2
    # Луч с высоты глаз за рулём с середины улицы до отметки во дворе.
    start = p-offset*right(f)-12.*f
    assert project(road, start)[0]<.001
    for q in np.linspace(start, p, 140):
        clear(scene, q, f, height(terrain, q)+1., (.08, .08, .05))
    return offset


def drive_knots(track):
    xy, _, s, yaw = track[:4]
    k = np.diff(yaw)/np.diff(s)
    speed = motion(s, yaw, track[-1], [0, len(s)-1])[0]/3.6
    time = np.r_[0., np.cumsum(2.*np.diff(s)/(speed[1:]+speed[:-1]))]
    accel = np.diff(speed**2)/(2.*np.diff(s))
    change = (abs(np.diff(k))>1.e-6) | (abs(np.diff(accel))>1.e-5)
    return np.c_[time, xy, yaw, speed][np.r_[True, change, True]]


def write_drive(out, knots):
    lines = ['// №58. Тестовый водитель, узлы смены кривизны и ускорения. Tests/EscapeRoad.py.',
             '// Метры UE, секунды, радианы, м/с. Дороги © участники OpenStreetMap, ODbL 1.0.',
             '#pragma once', '#include <algorithm>', '#include <cmath>', '#include <span>',
             '', 'namespace EscapeDrive', '{', 'struct Sample {double X,Y,Yaw,Speed;};',
             'struct Key {double T; Sample P;};']
    for (r,k), values in knots.items():
        lines.append(f'inline constexpr Key Trip{r}{k}[]={{')
        lines.extend(f'    {{{t:.9f},{{{x:.9f},{y:.9f},{a:.11f},{v:.9f}}}}},' for t,x,y,a,v in values)
        lines.append('};')
    lines.extend(r"""
inline std::span<const Key> Trip(int Route,bool Second)
{
    if (Route==1) return Second ? std::span<const Key>(Trip12):std::span<const Key>(Trip11);
    return Second ? std::span<const Key>(Trip22):std::span<const Key>(Trip21);
}
inline double Duration(int Route,bool Second) {return Trip(Route,Second).back().T;}

inline Sample At(int Route,bool Second,double Seconds)
{
    const auto Path=Trip(Route,Second);
    if (!(Seconds>0.)) return Path.front().P;
    if (Seconds>=Path.back().T) return Path.back().P;
    const auto Upper=std::upper_bound(Path.begin(),Path.end(),Seconds,
        [](double T,const Key& K){return T<K.T;});
    const Key& L=*(Upper-1);
    const Key& H=*Upper;
    const auto A=L.P,B=H.P;
    const double U=(Seconds-L.T)/(H.T-L.T);
    const double V=A.Speed+(B.Speed-A.Speed)*U;
    // Доля пути при равнопеременном движении. Центр проходит дугу вокруг
    // той же точки, что и задняя ось. Радиус извлекаем из хорды.
    const double S=U*(A.Speed+V)/(A.Speed+B.Speed);
    const double D=B.Yaw-A.Yaw;
    const double Dx=B.X-A.X,Dy=B.Y-A.Y;
    if (std::abs(D)<1.e-7) return {A.X+S*Dx,A.Y+S*Dy,A.Yaw+S*D,V};
    const double Scale=std::sin(S*D*.5)/std::sin(D*.5);
    const double Angle=(S-1.)*D*.5;
    const double C=Scale*std::cos(Angle),F=Scale*std::sin(Angle);
    return {A.X+C*Dx-F*Dy,A.Y+C*Dy+F*Dx,A.Yaw+S*D,V};
}
}
""".splitlines())
    (out/'EscapeDrive.h').write_text('\n'.join(lines)+'\n',encoding='utf-8')


def write_header(out,tracks):
    lines = ['// №58 «Город слышит». Tests/EscapeRoad.py. Метры UE, углы в радианах.',
             '// Дороги © участники OpenStreetMap, ODbL 1.0. Места встреч вымышлены.',
             '#pragma once','#include "PosadkaBusStopRun.h"','#include "PosadkaHomeRoad.h"',
             '#include <cmath>','#include <span>','','namespace PosadkaEscape::Road','{',
             'using PosadkaBankYard::Road::Point;',
             'inline constexpr Point Start=PosadkaBusStop::Venue;',
             'inline constexpr double StartYaw=PosadkaBankYard::Road::FinishYaw;',
             'inline constexpr Point Finish{PosadkaHome::Road::Roma.X,PosadkaHome::Road::Roma.Y};',
             f'inline constexpr double FinishYaw={tracks[1,2][1]:.15f};',
             'inline constexpr double Radius=4.;',
             'inline double Distance(Point A,Point B){return std::hypot(B.X-A.X,B.Y-A.Y);}',
             'inline constexpr const char* Name(int Route){return Route==1 ? "Двор на Ленина":"Двор на Калинина";}',
             '']
    for (plan,leg),(route,yaw) in tracks.items():
        title=('Lenin' if plan==1 else 'Kalinin')+('In' if leg==1 else 'Out')
        lines.append(f'inline constexpr Point {title}[]={{')
        lines.extend(f'    {{{x:.6f},{y:.6f}}},' for x,y in route)
        lines.append('};')
    lines.extend(['','inline constexpr Point Yard(int Route){return Route==1 ? LeninOut[0]:KalininOut[0];}',
        f'inline constexpr double YardYaw(int Route){{return Route==1 ? {tracks[1,1][1]:.15f}:{tracks[2,1][1]:.15f};}}',
        'inline constexpr std::span<const Point> Path(int Route,bool Second)',
        '{','    if (Route==1) return Second ? std::span<const Point>(LeninOut):std::span<const Point>(LeninIn);',
        '    return Second ? std::span<const Point>(KalininOut):std::span<const Point>(KalininIn);','}',
        'inline double Length(int Route,bool Second)','{','    const auto Line=Path(Route,Second);',
        '    double Total=0.;','    for (std::size_t I=1;I<Line.size();++I) Total+=Distance(Line[I-1],Line[I]);',
        '    return Total;','}','}',''])
    (out/'PosadkaEscapeRoad.h').write_text('\n'.join(lines),encoding='utf-8')

def map_table(out,roads,osm,tracks):
    rows=[]
    def add(kind,index,path):
        if (np.max(path,axis=0)<[-420.,-250.]).any() or (np.min(path,axis=0)>[380.,800.]).any():
            return
        rows.extend([kind,index,*p] for p in path.round(6))
    for i,road in enumerate(roads):
        add("road",i,road)
    corners=np.array([[1,1],[-1,1],[-1,-1],[1,-1],[1,1]])
    for i,(e,s,w,h,a) in enumerate(osm["B"]):
        axes=np.array([[-np.sin(a),-np.cos(a)],[np.cos(a),-np.sin(a)]])
        add("house",i,[s,-e]+(corners*[w*.5,h*.5])@axes)
    for (r,k),(line,_) in tracks.items():
        add(f"plan{r}",k,line)
    table(out/"escape-map.csv","kind id x_m y_m",rows)


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("data", type=Path)
    cli.add_argument("out", type=Path)
    cli.add_argument("--ground", type=Path)
    cli.add_argument("--samples", type=Path, help="собранный Tests/EscapeRoad.cpp")
    args = cli.parse_args()
    data, out = args.data, args.out
    out.mkdir(parents=True, exist_ok=True)
    world = json.loads((data/"runtime/world.json").read_bytes())
    osm = json.loads((data/"osm.json").read_bytes())
    assert world["vehicles"][3]["body"] == "torp"
    roads = [np.array(r)*.01 for r in world["roads"]]
    traffic = list(lanes(data/"runtime/traffic.bin"))
    if args.samples:
        cpp = np.loadtxt(io.BytesIO(subprocess.check_output([args.samples.resolve(), "--samples"])))
    tracks, knots, rows = {}, {}, []
    for route in (1, 2):
        for leg, nodes in enumerate(segments(roads, route), 1):
            track = path(drive(nodes))
            xy, fw, s, yaw, radius = track[:5]
            times, speed, alpha, poses = playback("Escape", *track)
            tracks[route, leg] = guide(xy, poses), yaw[-1]
            knots[route, leg] = drive_knots(track)
            if args.samples:
                ref = cpp[(cpp[:, 0] == route) & (cpp[:, 1] == leg-1), 2:]
                err = np.abs(ref-np.c_[times, poses[:, :2], alpha, speed])
                print("C++ max Δt, Δx, Δy, Δyaw, Δv", err.max(axis=0))
                assert err.max()<1.e-5

            parked = parking(data, world, xy[-1], fw[-1], 4.)
            lane = min(project(line, xy[-1])[0] for line in traffic)
            assert lane>3.
            if leg == 1:
                offset = sight(data, world, roads[63 if route == 1 else 93], xy[-1], fw[-1])
                print(route, "yard road offset", offset, "lane", lane)
            samples = np.vstack([np.c_[xy, fw], poses, parked])
            boxes, gap, wheels = walltest(data, world, osm, args.ground, samples)
            assert np.abs(np.diff(wheels[:len(xy)], axis=0)).max()<.05
            print(route, leg, "m, s, min gap, P35M pairs", s[-1], times[-1], gap, boxes)
            for hz in (30, 60, 120):
                i = np.r_[np.arange(0, len(times)-1, 120//hz), len(times)-1]
                dt = np.diff(times[i])
                assert 0.<dt.min() and dt.max()<=1./hz+1.e-7
                step = np.linalg.norm(np.diff(poses[i, :2], axis=0), axis=1)
                turn = np.abs(np.diff(alpha[i]))
                dh = np.abs(np.diff(wheels[len(xy)+i], axis=0)).max(axis=0)*1000.
                assert dh.max()<50. and np.all(step<=50./3.6*dt+1.e-6)
                assert np.all(turn<=.73*dt+1.e-6)
                rows.append([route, leg, hz, len(i), 4*len(i), len(parked), 2*len(parked), boxes,
                             *np.round([s[-1], times[-1], speed[i].max()*3.6, np.abs(radius).min(),
                                        step.max(), turn.max(), gap, lane, *dh], 6)])
    write_header(out, tracks)
    write_drive(out, knots)
    map_table(out, roads, osm, tracks)
    table(out/"escape-road.csv", "route leg hz frames contacts parked exits pairs m seconds max_kph "
          "rear_radius_m max_step_m max_turn_rad osm_gap_m lane_m fl_mm fr_mm rl_mm rr_mm", rows)


if __name__ == "__main__":
    main()
