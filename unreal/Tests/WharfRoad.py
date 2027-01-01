"""№83 «Чужая бронза». От «Привала» к проходной Дома судоходства.
  python3 -B Tests/WharfRoad.py Content/PosadkaData Saved/Wharf [--ground Saved/TrafficGround]
C++20, NumPy, SciPy, Pillow. Геометрия P35M и статические оси движения,
без симуляции трафика. Дороги © участники OpenStreetMap, ODbL 1.0.
Название проходной у Кубены вымышлено. Метры UE, дельты высоты в мм.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import numpy as np
from BankYardRoad import path
from CafeRoute import drive, unit, right
from DawnRoad import HEADER, checks
from DebtRoute import chain
from FreightRoute import bypass
from GateRoute import table, turn
from HeirRoad import bank, playback
from LineRoad import course, park
from RiverRoute import clear, site
from ShrubSearch import heights
from SpoolRoad import map_line
from StationRoad import HUBS, project


def drive_to_wharf(roads, dk):
    # Выезд от «Привала». Все ветки №81 заканчиваются на одной обочине
    # с одинаковым курсом. Выезжаем одной непрерывной дугой без задней.
    previous, _ = course(roads, dk, 1)
    rear, f = previous[5][-1], previous[1][-1]
    entry = rear+15.*f
    yield from drive([rear, entry])
    out = yield from turn(entry, f, -8.4)

    main = chain(roads, [23, 22, 21, 20, 19, -283, -96, -95, -70, 78, 77, 76])
    # Начало и конец объезда у Y=-1380 м зеркальны проезду №81.
    a, b = main[:2]
    nodes = [out, out-6.*f, out-34.*f+4.3*right(f), roads[151][1], a]
    for y, move in [(-1413., 0.), (-1390., 1.04), (-1371., 1.04), (-1350., 0.)]:
        nodes.append(a+(b-a)*((y-a[1])/(b[1]-a[1]))-[move, 0.])
    # Последняя дуга до стоянки №65 остаётся перед пандусом моста.
    finish = main[-3]+HUBS[2, 0]*unit(main[-3]-main[-4])
    # По Ленинградской тянется поперечный стык у X=-822. Проходим
    # чуть левее оси как в №15. Автобуса на этом участке теперь нет.
    u = unit(roads[76][1]-roads[76][0])
    mid = roads[76][0]
    assert np.array_equal(main[-9], mid)
    seam = [mid+u*station-offset*right(u) for station,offset in
            [(42.,0.), (59.,1.55), (131.,1.55), (157.,0.)]]
    yield from drive(bypass([*nodes, *main[1:-8], *seam, *main[-8:-3], finish], "A"))


def navigation(line, poses):
    # Сверяем скомпилированные узлы, указатель и расстояние на дуге
    # и у моста. Боковое смещение на метр относится только к стрелке.
    source = r"""
#include "PosadkaLineup.h"
#include "PosadkaWharfRoad.h"
#include <cstdio>
int main()
{
    namespace X=PosadkaWharf;
    static_assert(X::Route.front().X==PosadkaLine::Venue.X && X::Route.front().Y==PosadkaLine::Venue.Y);
    static_assert(X::Route.back().X==X::Venue.X && X::Route.back().Y==X::Venue.Y && X::Radius==2.2);
    constexpr auto car=PosadkaLineup::Layout(PosadkaLineup::Torp);
    std::printf("%.9f %.9f\n",car.TrafficLength,car.TrafficWidth);
    for (auto p:X::Route) std::printf("%.9f %.9f\n",p.X,p.Y);
    double x,y,fx,fy;
    while (std::scanf("%lf %lf %lf %lf",&x,&y,&fx,&fy)==4)
        for (double side:{0.,-1.,1.})
        {
            const double a=x-side*fy,b=y+side*fx;
            const auto h=X::Guide(a,b,fx,fy);
            std::printf("%.9f %.9f %d %d\n",h.Metres,h.Angle,h.OnRoute,X::Distance(a,b)<=X::Radius);
        }
}
"""
    with TemporaryDirectory() as tmp:
        cmd = Path(tmp)/"WharfGuide"
        subprocess.run([os.environ.get("CXX", "c++"), "-std=c++20", "-O1", "-pipe", "-I", HEADER.parent,
                        "-x", "c++", "-", "-o", cmd], input=source, text=True, check=True)
        feed = "".join(f"{x:.9f} {y:.9f} {fx:.9f} {fy:.9f}\n" for x, y, fx, fy in poses)
        found = np.fromstring(subprocess.check_output([cmd], input=feed, text=True), sep=" ")
    size, found = found[:2], found[2:]
    assert np.allclose(found[:line.size].reshape(line.shape), line, atol=1.e-7, rtol=0.)
    result = found[line.size:].reshape(len(poses), 3, 4)
    assert np.isfinite(result).all()
    near = result[:, :, 3].astype(bool)
    assert not near[0].any() and near[-1].all() and (np.diff(near, axis=0).sum(axis=0) == 1).all()
    assert result[:, :, 2][~near].all()
    assert (np.diff(result[~near[:, 0], 0, 0]) <= .001).all()
    angle = np.degrees(result[:, :, 1])
    assert np.abs(angle[~near]).max() < 90.
    return result[0, 0, 0], angle, near, size


def bank_stop(data, world, p, f):
    coast, deck = bank(data, world)
    building = json.loads((data/"osm.json").read_bytes())["B"][2387]
    e, s = building[:2]
    hall = np.array([s, -e])
    assert np.allclose(hall, [-1051.1, -417.7], atol=1.e-5, rtol=0.)
    water = min(project(edge, p)[0] for edge in coast)
    assert 35. < water < 42.
    # От пассажирской двери до крыльца у detail_65. Перила и
    # пандус между парковкой и зданием обходим с юга по земле.
    door = p-.65*f+1.60*right(f)
    points = np.array([door, [-1039., -389.2], [-1027.5, -389.2], [-1027.5, -394.],
                       [-1043., -405.], [-1051., -411.4]])
    assert np.linalg.norm(points[-1]-hall)<6.5
    centre = np.array([-1041., -401.])
    terrain, scene = site(data, world, centre)
    walk = np.vstack([door, *(np.linspace(a, b, 1+int(np.ceil(np.linalg.norm(a-b)*20.)))[1:]
                              for a, b in zip(points, points[1:]))])
    assert np.abs(walk-centre).max()<15.
    assert not np.isfinite(heights(deck, walk)).any()
    z = heights(terrain, walk)
    step = np.abs(np.diff(z)).max()
    assert np.isfinite(z).all() and step<.05
    for q, h in zip(walk, z):
        clear(scene, q, np.array([1., 0.]), h, (.4, .4, .96))
    return [water, np.linalg.norm(hall-p), np.linalg.norm(np.diff(walk, axis=0),axis=1).sum(),
            len(walk), step*1000.]


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("data", type=Path)
    cli.add_argument("out", type=Path)
    cli.add_argument("--ground", type=Path)
    args = cli.parse_args()
    world = json.loads((args.data/"runtime/world.json").read_bytes())
    assert world["vehicles"][3]["body"] == "torp" and "localOverride" not in world["vehicles"][3]
    roads = [np.array(r)*.01 for r in world["roads"]]
    dk = next(np.array(p["position"][:2])*.01 for p in world["poi"] if p["id"] == "дк")
    xy, fw, s, yaw, radius, rear, gear = path(drive_to_wharf(roads, dk))
    assert (gear == 1.).all() and abs(radius).min() >= 4.2-1.e-7
    # На стыке у X=-315 м на 30 Гц перепад больше 6 см при скорости
    # 50 км/ч. Тестовый водитель снижает скорость до 22 км/ч как в №65.
    times, speed, angle, poses, _ = playback(rear, fw, s, yaw, radius, gear)
    assert np.allclose(poses[[0,-1], :2], xy[[0,-1]], atol=1.e-6, rtol=0.)
    assert abs(speed[0])+abs(speed[-1]) < 1.e-6 and speed[1:-1].min()>0.
    line, error = map_line(xy, poses)
    start, arrow, near, size = navigation(line, poses)
    parked, clearance = park(args.data, world, xy[-1], fw[-1], *size)
    stop = bank_stop(args.data, world, xy[-1], fw[-1])
    samples = np.vstack([np.c_[xy, fw], poses, parked])
    _, gap, wheel = checks(args.data, world, args.ground, samples)
    n = len(xy)
    assert abs(np.diff(wheel[:n], axis=0)).max() < .05
    rows = []
    for hz in (30, 60, 120):
        k = np.r_[np.arange(0, len(times)-1, 120//hz), len(times)-1]
        assert np.diff(times[k]).max() <= 1./hz+1.e-7
        assert abs(np.diff(angle[k])).max() <= .73/hz
        assert np.linalg.norm(np.diff(poses[k,:2], axis=0), axis=1).max() <= 50./3.6/hz+1.e-6
        step = abs(np.diff(wheel[n+k], axis=0)).max()*1000.
        assert step < 50., step
        visible = arrow[k, 0][~near[k, 0]]
        rows.append([hz, len(k), n, len(parked), 4*(n+len(k)+len(parked)), len(line), *np.round([
            s[-1], start, times[-1], speed[k].max()*3.6, abs(radius).min(), step, gap.min(),
            clearance, error[k].max(), abs(visible).max(), abs(np.diff(visible)).max(),
            abs(arrow[k][~near[k]]).max(), *stop], 6)])
        print(f"WharfRoad: {hz} Hz, {len(k)} frames, {s[-1]:.3f} m, road {step:.2f} mm")
    args.out.mkdir(exist_ok=True, parents=True)
    table(args.out/"wharf-road.csv", "hz poses nodes parked contacts map_nodes metres guide_m seconds max_kph "
          "radius_m road_mm gap_m parking_gap_m deviation_m arrow_deg arrow_step_deg offset_deg "
          "bank_m building_m walk_m walk_samples walk_mm", rows)


if __name__ == "__main__":
    main()
