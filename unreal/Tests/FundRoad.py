"""№59 «Общак». Двор Ромы → бокс, затем по желанию к стадиону и обратно.
  python3 -B Tests/FundRoad.py Content/PosadkaData Saved/Fund [--ground Saved/TrafficGround]
Стоковая Читырка. Кинематика и статические P35M, без потока и живой подвески.
Метры UE. Дороги © участники OpenStreetMap, ODbL 1.0.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import numpy as np

from AdvanceRoad import sample, simplify, yard_check
from BankYardRoad import path, playback, segments
from BoxRoute import course
from CafeRoute import drive, right, unit
from DawnRoad import HEADER, checks
from DebtRoute import chain
from DeliveryRoad import points, route
from DitchRoute import lanes
from FreightRoute import bypass
from GateRoute import table
from StationRoad import HUBS, project


def markers():
    source = r"""
#include "PosadkaFundRun.h"
#include <cstdio>
int main()
{
    using namespace PosadkaFund;
    constexpr auto a=PosadkaHome::Road::Roma;
    std::printf("%.9f %.9f %.9f %.9f %.9f %.9f %.9f %.9f %.9f",a.X,a.Y,PosadkaHome::Road::Radius,
                Venue.X,Venue.Y,Radius,Stadium.X,Stadium.Y,MeetRadius);
}
"""
    with TemporaryDirectory() as folder:
        binary = Path(folder)/"ReadFund"
        subprocess.run([os.environ.get("CXX", "c++"), "-std=c++20", "-pipe", "-I", HEADER.parent,
                        "-x", "c++", "-", "-o", binary], input=source, text=True, check=True)
        return np.fromstring(subprocess.check_output([binary], text=True), sep=" ").reshape(3, 3)


def paths(roads, poi, osm, stadium):
    # Вход на площадку повторяет прямой проезд из двора в №35. Между
    # всеми этапами совмещаем и ось автомобиля, и направление в точке стоп.
    yard = course()
    start = route(roads, poi, points(roads, poi, osm, yard), yard, False)
    yield "roma", zip(start[:, :2]+HUBS[2, 0]*start[:, 2:], start[:, 2:])

    def match():
        # Разворот у боксов до кармана на Советской, как в №53.
        _, run = next(segments(roads))
        for rear, axis in run:
            yield rear, axis
        main = chain(roads, [-16, 83, -93, 60, 69])
        assert np.array_equal(main[0], roads[17][0])
        main[np.all(main==roads[60][0], axis=1)] += (1.1, 1.4)
        assert np.array_equal(main[-2:], roads[69][-2:])
        # На краю дороги не закрываем центр полосы у ворот стадиона.
        yield from drive([rear, rear+5.*axis, main[0]-9.*axis, *main[:-1],
                          stop-31.*f-offset, stop-9.*f, stop])

    f = unit(roads[69][-1]-roads[69][-2])
    offset = 3.85*right(f)
    stop = stadium+offset+HUBS[2, 0]*f
    yield "rally", match()

    def back():
        # Кольцо по северной дороге №3. Левый поворот на Энергетиков.
        main = chain(roads, [69, 296, 70, 71, 72, 73, 74, 120, 121, -22, -23])
        assert np.array_equal(main[-1], roads[151][0])
        fixed = bypass(main[::-1], "A")[::-1]
        nodes = [stop, stop+9.*f, stop+32.*f-offset, *fixed[2:-1]]
        a, b = main[-2:]
        for y, shift in ((-1350., 0.), (-1371., 1.04), (-1390., 1.04), (-1413., 0.)):
            nodes.append(a+(b-a)*((y-a[1])/(b[1]-a[1]))-[shift, 0.])
        box, facing, _ = yard
        axis = box+HUBS[2, 0]*facing
        yield from drive([*nodes, b, [84.3, box[0, 1]], axis[0]])
        yield from zip(axis, facing)

    yield "return", back()


def check_leg(name, route_nodes, a, b, args, world):
    state = path(route_nodes)
    xy, fw, s, yaw, radius, rear, gear = state
    assert (gear==1.).all() and np.abs(radius).min()>4.2-1.e-7
    if name=="rally":
        times, v, alpha, poses = playback("Approach", *state)
    else:
        times, v, alpha, poses = sample(rear, fw, s, yaw, radius, gear)
        yard_check(poses)
    assert np.allclose(poses[[0, -1], :2], xy[[0, -1]], rtol=0., atol=1.e-7)
    assert abs(v[0])+abs(v[-1])<1.e-7 and v[1:-1].min()>0.
    n = len(xy)
    _, gap, wheel = checks(args.data, world, args.ground, np.vstack([np.c_[xy, fw], poses]))
    node = abs(np.diff(wheel[:n], axis=0))
    assert node.max()<.05, (node.max(), xy[1:][node.max(axis=1)>.049][:10])
    results = []
    for hz in (30, 60, 120):
        k = np.r_[np.arange(0, len(times)-1, 120//hz), len(times)-1]
        t, pos, angle = times[k], poses[k, :2], alpha[k]
        step = np.linalg.norm(np.diff(pos, axis=0), axis=1)
        turn = np.abs(np.diff(np.unwrap(angle)))
        assert np.diff(t).max()<1./hz+1.e-7 and step.max()<50./(3.6*hz)+1.e-6
        assert turn.max()<.70/hz and (step>0.).all()
        for marker, finish in ((a, False), (b, True)):
            inside = np.linalg.norm(pos-marker[:2], axis=1)<=marker[2]
            assert np.count_nonzero(inside[1:]!=inside[:-1])==1 and inside[-1]==finish
        height = abs(np.diff(wheel[n+k], axis=0)).max(axis=0)*1000.
        assert np.all(height<50.), (hz, height)
        results.append([name, hz, n, len(k), 4*len(k), *np.round([s[-1], t[-1], v[k].max()*3.6,
                        np.abs(radius).min(), step.max(), turn.max(), gap.min(), node.max()*1000.,
                        np.linalg.norm(pos[-1]-b[:2]), b[2], height.max()], 6)])
        print(f"FundRoad: {name} {hz} Hz, {len(k)} poses, {s[-1]:.3f} m, {t[-1]:.3f} s, "
              f"max wheel step {height.max():.2f} mm")
    line, error = simplify(xy, poses[:, :2])
    print(f"FundRoad: {name}, {len(line)} map points, max error {error:.5f} m")
    return poses, results, line


def navigation(traces, out):
    # Проверяем направление фактической стрелки по всем положениям центра машины.
    code = r"""
#include "PosadkaFundGuide.h"
#include <cstdio>
int main()
{
    int leg;
    double x,y;
    while (std::scanf("%d %lf %lf",&leg,&x,&y)==3)
    {
        PosadkaFund::Order o;
        o.Trip=leg==1;o.Rally=leg==2;
        if (leg) o.Seen=3;
        const auto h=PosadkaFund::Road::Guide(o,x,y);
        std::printf("%d %.8f %.8f %.8f\n",int(h.OnRoute),h.Ahead.X,h.Ahead.Y,h.Metres);
    }
}
"""
    results = []
    with TemporaryDirectory() as folder:
        binary = Path(folder)/"FundArrow"
        subprocess.run([os.environ.get("CXX", "c++"), "-std=c++20", "-pipe", "-O1", "-I", HEADER.parent,
                        "-x", "c++", "-", "-o", binary], input=code, text=True, check=True)
        for i, (name, poses, b) in enumerate(traces):
            feed = "".join(f"{i} {x:.8f} {y:.8f}\n" for x, y in poses[:, :2])
            data = subprocess.check_output([binary], input=feed, text=True)
            hint = np.fromstring(data, sep=" ").reshape(len(poses), 4)
            delta = hint[:,1:3]-poses[:,:2]
            direct = np.linalg.norm(poses[:,:2]-b[:2], axis=1)
            view = direct > b[2]
            routed = hint[:,0] == 1.
            assert np.isfinite(hint).all() and np.all(hint[view,3]>0.)
            assert np.allclose(hint[~routed,3], direct[~routed], rtol=0., atol=1.e-6)
            assert routed[direct>16.].all() and not routed[-1]
            ahead = (delta*poses[:,2:]).sum(axis=1)
            cross = delta[:,1]*poses[:,2]-delta[:,0]*poses[:,3]
            drift = np.abs(np.rad2deg(np.arctan2(cross,ahead)))
            for hz in (30,60,120):
                k = np.flatnonzero(view)[::120//hz]
                assert ahead[k].min()>0., (name, hz, ahead[k].min(), drift[k].max())
                results.append([name,hz,len(k), int(routed[k].sum()), round(drift[k].max(), 3)])
    table(out/"fund-guide.csv", "leg hz frames guided max_angle_deg", results)


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("data", type=Path)
    cli.add_argument("out", type=Path)
    cli.add_argument("--ground", type=Path)
    args = cli.parse_args()
    world = json.loads((args.data/"runtime/world.json").read_bytes())
    osm = json.loads((args.data/"osm.json").read_bytes())
    car = world["vehicles"][3]
    assert car["body"]=="torp" and "localOverride" not in car
    roads = [np.array(r)*.01 for r in world["roads"]]
    poi = {p["id"]:np.array(p["position"][:2])*.01 for p in world["poi"]}
    roma, venue, meet = markers()
    assert meet[2]==4. and np.linalg.norm(poi["стадион"]-meet[:2])<.1
    args.out.mkdir(exist_ok=True, parents=True)
    previous, stops, results, traces = None, [], [], []
    header = ["// №59. Маршруты из Tests/FundRoad.py, метры UE.",
              "// Дороги © участники OpenStreetMap, ODbL 1.0.",
              "#pragma once", "", "namespace PosadkaFund::Road", "{", "struct Node {double X,Y;};"]
    plans = paths(roads, poi, osm, meet[:2])
    for (name, nodes), (a, b) in zip(plans, ((roma, venue), (venue, meet), (meet, venue)), strict=True):
        poses, rows, line = check_leg(name, nodes, a, b, args, world)
        title = {"roma":"FromRoma", "rally":"ToStadium", "return":"Home"}[name]
        header.append(f"inline constexpr Node {title}[]={{")
        header.extend(f"    {{{x:.6f},{y:.6f}}}," for x,y in line)
        header.append("};")
        if previous is not None:
            assert np.allclose(previous, poses[0], rtol=0., atol=1.e-7)
        else:
            assert np.linalg.norm(poses[0, :2]-roma[:2])<1.e-6
        if name=="roma":
            garage = poses[-1]
        if name=="return":
            assert np.allclose(garage, poses[-1], rtol=0., atol=1.e-7)
        traces.append((name, poses, b))
        previous = poses[-1]
        lane = min(project(line, previous[:2])[0] for line in lanes(args.data/"runtime/traffic.bin"))
        assert lane>(1.95 if name=="rally" else 7.5)
        stops.append([name, *np.round([*previous, lane, np.linalg.norm(previous[:2]-b[:2]), b[2]], 6)])
        results.extend(rows)
    (args.out/"PosadkaFundRoad.h").write_bytes("\n".join(header+["}", ""]).encode("utf-8"))
    navigation(traces, args.out)
    table(args.out/"fund-road.csv", "leg hz nodes frames contacts distance_m moving_s max_kph rear_radius_m "
          "max_step_m max_turn_rad building_gap_m node_max_mm stop_error_m radius_m frame_max_mm", results)
    table(args.out/"fund-stops.csv", "leg x_m y_m front_x front_y lane_m stop_error_m radius_m", stops)


if __name__=="__main__":
    main()
