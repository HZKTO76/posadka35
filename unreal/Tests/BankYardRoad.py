"""№53 «Низко пошёл». Из гаража к банку через двор или через Октябрьскую.
  python3 -B Tests/BankYardRoad.py Content/PosadkaData Saved/BankYard [--ground Saved/TrafficGround]
Дороги © участники OpenStreetMap, ODbL 1.0. Вымышленные стройка и банк.
Кинематика в метрах UE по P35M базового города без трафика, живой подвески и накладного декора.
"""
import argparse
import json
from pathlib import Path

import numpy as np
from BoxRoute import course
from CafeRoute import drive, right, unit
from DebtRoute import chain
from DitchRoute import distance, lanes
from FreightRoute import bypass
from GateRoute import table, turn
from RowRoute import departure
from StationRoad import HUBS, project
from DawnRoad import checks
from CheckoutRoad import motion
from ShrubSearch import heights
from TrafficEndSurface import paving


REPAIR = np.array([-216., -132.])


def segments(roads):
    yard, dirs, _ = course()
    start = yard[-1]+HUBS[2, 0]*dirs[-1]
    rear = np.array([30.5, start[1]])

    # Разворот с финиша №52 по дуге радиуса 4,2 м, как на выезде из боксов в №10.
    def exit_bay():
        yield from drive([start, rear])
        back = yield from turn(rear, dirs[-1], -8.4)
        main = chain(roads, [23, 22, 21, 20, 19, -283, -18, -17])

        def seam(y):
            return main[0]+(main[1]-main[0])*(y-main[0, 1])/(main[1, 1]-main[0, 1])

        nodes = [back, back+[6., 0.], main[0], seam(-1413.), seam(-1390.)-[1.04, 0.],
                 seam(-1371.)-[1.04, 0.], seam(-1350.), *main[1:-1], fork-28.*f-3.80*r, fork-5.*f, fork]
        yield from drive(bypass(nodes, 'R'))
    # Карман на Советской. Последняя точка задней оси также задаёт старт обеих веток.
    f = unit(roads[17][0]-roads[17][-1])
    r = right(f)
    fork = roads[17][0]-48.*f+3.80*r
    yield "Approach", exit_bay()
    a, b = roads[14][-2:-4:-1]
    g = unit(b-a)
    bay = a+1.1*g+2.3*right(g)
    for name, ids in (("Across", [80, 277, -90]), ("Around", [-16, 83, 88])):
        main = chain(roads, ids)
        assert np.array_equal(main[0], roads[17][0])
        assert np.array_equal(main[-1], roads[14][-1])
        nodes = [fork, fork+5.*f, main[0]-9.*f, *main, bay-4.1*g, bay+HUBS[2, 0]*g]
        if name == "Across":
            # С Ленинградской съезжаем на грунт вдоль Октябрьской площади.
            # После ремонта входим в общий с №50 карман на Базарной.
            nodes[6:6] = [REPAIR-[0., 13.5], REPAIR+[0., 13.], REPAIR+[-8., 22.]]
        yield name, drive(nodes)


def path(nodes):
    rear, fw = np.array(list(nodes)).transpose(1, 0, 2)
    keep = np.r_[True, np.linalg.norm(np.diff(rear, axis=0), axis=1)>1.e-7]
    rear, fw = rear[keep], fw[keep]
    xy = rear-HUBS[2, 0]*fw
    s = distance(xy)
    yaw = np.unwrap(np.arctan2(fw[:, 1], fw[:, 0]))
    theta = np.diff(yaw)
    chord = np.linalg.norm(np.diff(rear, axis=0), axis=1)
    radius = np.divide(chord, 2.*np.sin(theta*.5), out=np.full_like(chord, np.inf),
                       where=np.abs(theta)>1.e-7)
    gear = np.sign(np.sum(np.diff(xy, axis=0)*fw[:-1], axis=1))
    return xy, fw, s, yaw, radius, rear, gear


def playback(name, xy, fw, s, yaw, radius, rear, gear):
    # Скорость ограничена сцеплением на поворотах и огибающей разгона/торможения №33.
    assert np.all(gear == 1.) and np.abs(radius).min() >= 4.2-1.e-7
    ds = np.diff(s)
    assert ds.max() < .27 and np.abs(np.diff(yaw)).max() < .06
    speed, _ = motion(s, yaw, gear, [0, len(s)-1])
    speed /= 3.6
    if name == "Approach":
        departure(xy, fw, s, yaw)
        # Внутри гаражного ряда скорость до 12 км/ч.
        speed = np.minimum(speed, np.sqrt((12./3.6)**2+3.2*np.maximum(0., s-73.)))
    if name == "Across":
        # Сбрасываем скорость до выезда на грунт. Ограничение относится к тестовому водителю.
        k = np.linalg.norm(xy-REPAIR, axis=1).argmin()
        assert np.linalg.norm(xy[k]-REPAIR) < .13
        active = abs(s-s[k]) < 10.8
        assert np.max(np.abs(xy[active, 0]-REPAIR[0])) < 1.e-5
        speed = np.minimum(speed, np.sqrt((12./3.6)**2+4.8*np.maximum(0., s[k]-s-24.)))
    accel = np.diff(speed**2)/(2.*ds)
    assert accel.min() >= -2.80001 and accel.max() <= 1.60001
    at = np.r_[0., np.cumsum(2.*ds/(speed[1:]+speed[:-1]))]
    times = np.r_[np.arange(0., at[-1], 1./120), at[-1]]
    i = np.searchsorted(at, times, side="right").clip(1, len(s)-1)-1
    dt = times-at[i]
    velocity = speed[i]+accel[i]*dt
    u = (speed[i]*dt+.5*accel[i]*dt*dt)/ds[i]
    assert u.min() > -1.e-7 and u.max() < 1.+1.e-7
    alpha = yaw[i]+u*np.diff(yaw)[i]
    axis = np.c_[np.cos(alpha), np.sin(alpha)]
    back = rear[i]+u[:, None]*np.diff(rear, axis=0)[i]
    bend = np.isfinite(radius[i])
    back[bend] = rear[i[bend]]+radius[i[bend], None]*right(fw[i[bend]]-axis[bend])
    poses = np.c_[back-HUBS[2, 0]*axis, axis]
    assert np.allclose(poses[[0, -1], :2], xy[[0, -1]], atol=1.e-7, rtol=0.)
    assert abs(velocity[0])+abs(velocity[-1]) < 1.e-7 and velocity[1:-1].min() > 0.
    if name == "Across":
        in_work = np.linalg.norm(poses[:, :2]-REPAIR, axis=1) <= 10.
        assert in_work.any() and velocity[in_work].max()*3.6 < 12.00001
    return times, velocity, alpha, poses


def guide(xy, poses):
    # Упрощение Дугласа — Пекера. Проверяем отклонение на всех кадрах после округления.
    def error(points, a, b):
        v = b-a
        t = np.clip((points-a)@v/(v@v), 0., 1.)
        return np.linalg.norm(points-a-t[:, None]*v, axis=1)

    def knots(points):
        if len(points) > 2:
            d = error(points[1:-1], points[0], points[-1])
            if d.max() > .23:
                k = 1+d.argmax()
                return knots(points[:k+1])+knots(points[k:])
        return [points[0]]
    rounded = xy.round(6)
    route = np.array(knots(rounded)+[rounded[-1]])
    delta = np.full(len(poses), np.inf)
    for a, b in zip(route, route[1:]):
        delta = np.minimum(delta, error(poses[:, :2], a, b))
    assert delta.max() < .24
    return route


def write_header(out, markers, routes):
    lines = ["// №53. Метры UE, радианы. Tests/BankYardRoad.py.",
             "// Дороги © участники OpenStreetMap, ODbL 1.0.", "#pragma once", "",
             "namespace PosadkaBankYard::Road", "{", "struct Point {double X,Y;};"]
    for name, (p, yaw) in markers.items():
        lines.append(f"inline constexpr Point {name}{{{p[0]:.6f},{p[1]:.6f}}};")
        lines.append(f"inline constexpr double {name}Yaw={yaw:.15f};")
    for name, route in routes.items():
        lines.append(f"inline constexpr Point {name}[]={{")
        lines.extend(f"    {{{x:.6f},{y:.6f}}}," for x, y in route)
        lines.append("};")
    (out/"PosadkaBankYardRoad.h").write_text("\n".join([*lines, "}", ""]), encoding="utf-8")


def grid(data, world, out):
    # Шаг 5 см по месту ремонта. Ось +Y направлена по ходу, -X вправо.
    along = np.arange(-240, 241)*.05
    side = np.arange(-75, 76)*.05
    points = np.array(np.meshgrid(-side, along)).reshape(2, -1).T+REPAIR
    parts, = paving(world, [(points, None)], [data/"meshes"])
    base = heights(np.array([t for m, t in parts if m == 78]), points)
    assert np.isfinite(base).all()
    assert np.allclose(base, heights(np.array([t for _, t in parts]), points))
    np.savetxt(out/"repair-grid.csv", np.c_[points[:, 1]-REPAIR[1], REPAIR[0]-points[:, 0], base],
               delimiter=",", fmt=["%.2f", "%.2f", "%.7f"], header="s_m,right_m,z_m", comments="")


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("data", type=Path)
    cli.add_argument("out", type=Path)
    cli.add_argument("--ground", type=Path)
    args = cli.parse_args()
    out = args.out
    out.mkdir(parents=True, exist_ok=True)
    world = json.loads((args.data/"runtime/world.json").read_bytes())
    roads = [np.array(r)*.01 for r in world["roads"]]
    assert world["vehicles"][3]["body"] == "torp"
    a, b = roads[83][2:4]
    samples, routes, markers = {}, {}, {}
    for name, nodes in segments(roads):
        track = path(nodes)
        xy, fw, s, yaw, radius = track[:5]
        times, v, alpha, poses = playback(name, *track)
        samples[name] = xy, fw, s, radius, times, v, alpha, poses
        routes[name] = guide(xy, poses)
        if name == "Approach":
            markers = dict(Start=(xy[0], yaw[0]), Fork=(xy[-1], yaw[-1]),
                           Repair=(REPAIR, np.pi/2), Detour=((a+b)*.5, np.arctan2(*(b-a)[::-1])))
        else:
            assert np.linalg.norm(xy[0]-markers["Fork"][0]) < 1.e-6
            assert abs(yaw[0]-markers["Fork"][1]) < 1.e-6
            if name == "Across":
                markers["Finish"] = xy[-1], yaw[-1]
            else:
                assert np.linalg.norm(xy[-1]-markers["Finish"][0]) < 1.e-6
                assert abs(yaw[-1]-markers["Finish"][1]) < 1.e-6
                assert s[-1] > samples["Across"][2][-1]+100.
        print(name, len(xy), len(times), s[-1], times[-1])
        np.savetxt(out/f"bank-yard-{name.lower()}-120.csv", np.c_[times, poses[:, :2], alpha, v*3.6],
                   fmt="%.9f", delimiter=",", header="time_s,x_m,y_m,yaw_rad,kph", comments="")
    write_header(out, markers, routes)
    grid(args.data, world, out)
    rows = []
    traffic = list(lanes(args.data/"runtime/traffic.bin"))
    for name, (xy, fw, s, radius, times, v, alpha, poses) in samples.items():
        _, gap, wheels = checks(args.data, world, args.ground, np.vstack([np.c_[xy, fw], poses]))
        base = np.abs(np.diff(wheels[:len(xy)], axis=0)).max()
        assert base < .05
        end = min(project(line, xy[-1])[0] for line in traffic)
        assert end > 1.90
        for hz in (30, 60, 120):
            k = np.r_[np.arange(0, len(times)-1, 120//hz), len(times)-1]
            dt = np.diff(times[k])
            assert dt.min() > 0. and dt.max() <= 1./hz+1.e-7
            step = np.linalg.norm(np.diff(poses[k, :2], axis=0), axis=1)
            turn = np.abs(np.diff(alpha[k]))
            assert turn.max() < .73/hz and step.max() <= 50./(3.6*hz)+1.e-6
            dh = np.abs(np.diff(wheels[len(xy)+k], axis=0)).max(axis=0)*1000.
            assert dh.max() < 50., dh
            rows.append([name, hz, len(xy), len(k), 4*len(k), *np.round([
                s[-1], times[-1], v[k].max()*3.6, np.abs(radius).min(), step.max(),
                turn.max(), gap.min(), end, base*1000., *dh], 6)])
    table(out/"bank-yard-road.csv", "part hz nodes frames contacts total_m moving_s max_kph "
          "rear_radius_m max_step_m max_turn_rad building_gap_m end_lane_m node_max_mm fl_mm fr_mm rl_mm rr_mm", rows)


if __name__ == "__main__":
    main()
