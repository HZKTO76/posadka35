"""№79. От студии в ДК через переезд к седьмой будке.
  python3 -B Tests/HaltRoad.py Content/PosadkaData Saved/Halt [--ground Saved/TrafficGround]
Кинематика Читырки по статическим P35M, без потока и поездов. Метры UE.
Дороги © участники OpenStreetMap, ODbL 1.0. Будка вымышленная.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import numpy as np
from BankYardRoad import path, playback
from BoxRoute import contacts
from CafeRoute import drive, right, unit
from DawnRoad import HEADER, checks
from DebtRoute import chain
from FreightRoute import bypass
from GateRoute import table, turn
from ShrubSearch import heights
from SpoolRoad import drive_to_studio, map_line
from StationRoad import HUBS
from StationSash import read
from WarmRoad import arrivals


def drive_to_halt(roads, dk):
    # Начинаем с последнего положения задней оси из №78. На Энергетиков
    # разворот между бордюрами не проходит. Доезжаем до Прокатова и
    # заходим по широкой дуге, обходя дорожный знак на выходе.
    rear, f = list(drive_to_studio(roads, dk))[-1]
    r = right(f)
    main = chain(roads, [20, 19, -283, -18, -17, -16, -15, -13])
    entry = main[0]+3.25*r
    yield from drive([rear, rear+3.*f, rear+27.*f+5.*r, main[0]-46.*f+1.24*r, entry-18.*f, entry])
    out = yield from turn(entry, f, -8.4)

    # Возвращаемся к ДК, объезжаем шов у Y = −519 м, пересекаем оба
    # пути. На Пустораменской уходим вправо на грунт перед Архангельской.
    merge = main[1]+18.*unit(main[2]-main[1])
    g = unit(main[-2]-main[-3])
    stop = main[-2]+8.*right(g)
    line = [out, out-1.5*f, main[0]-11.*f-1.65*r, merge, *main[2:-2],
            main[-3]+5.*g, stop-5.*g, stop+HUBS[2, 0]*g]
    yield from drive(bypass(line, "R"), radius=5.5)


def navigation(line, poses):
    # Сверяем скомпилированные узлы, указатель и расстояние на обеих
    # ветках у ДК. Боковое смещение на метр относится только к стрелке.
    source = r"""
#include "PosadkaSpoolRoad.h"
#include "PosadkaHaltRoad.h"
#include <cstdio>
int main()
{
    namespace X=PosadkaHalt;
    static_assert(X::Route.front().X==PosadkaSpool::Venue.X && X::Route.front().Y==PosadkaSpool::Venue.Y);
    static_assert(X::Route.back().X==X::Venue.X && X::Route.back().Y==X::Venue.Y && X::Radius==2.2);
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
        cmd = Path(tmp)/"HaltGuide"
        subprocess.run([os.environ.get("CXX", "c++"), "-std=c++20", "-O1", "-pipe", "-I", HEADER.parent,
                        "-x", "c++", "-", "-o", cmd], input=source, text=True, check=True)
        feed = "".join(f"{x:.9f} {y:.9f} {fx:.9f} {fy:.9f}\n" for x, y, fx, fy in poses)
        found = np.fromstring(subprocess.check_output([cmd], input=feed, text=True), sep=" ")
    assert np.allclose(found[:line.size].reshape(line.shape), line, atol=1.e-7, rtol=0.)
    result = found[line.size:].reshape(len(poses), 3, 4)
    assert np.isfinite(result).all()
    near = result[:, :, 3].astype(bool)
    assert not near[0].any() and near[-1].all() and (np.diff(near, axis=0).sum(axis=0) == 1).all()
    assert result[:, :, 2][~near].all()
    assert (np.diff(result[~near[:, 0], 0, 0]) <= .001).all()
    angle = np.degrees(result[:, :, 1])
    assert np.abs(angle[~near]).max() < 90.
    return result[0, 0, 0], angle, near


def crossing(data, world, poses, base, floor, cross):
    # Помимо дорожных покрытий из DawnRoad измеряем верх настила и
    # рельсов из плитки переезда. Перепад точечной пробы на головке
    # рельса отличается от хода подвески, который проверяет TrafficGround.
    tile, = [t for t in world["tiles"] if t["mesh"] == "city_10"]
    i = np.flatnonzero(np.abs(poses[:, 1]-cross[1]) < 12.)
    assert np.all(np.diff(i) == 1) and poses[-1, 1]-cross[1] > 20.
    pts = contacts(poses[i, :2], poses[i, 2:]).reshape(-1, 2)
    layers = [base[i].ravel()]
    materials = [0]
    for mi, v, ix in read(data/"meshes/city_10.p35"):
        if mi in (1, 70, 71):
            vertices = (np.frombuffer(v, "<f4").reshape(-1, 9)[:, :3]+tile["center"])*.01
            layers.append(heights(vertices[np.frombuffer(ix, "<u4").reshape(-1, 3)], pts))
            materials.append(mi)
    top = np.maximum.reduce(layers).reshape(-1, 4)
    material = np.array(materials)[np.argmax(layers, axis=0)].reshape(-1, 4)
    assert all((material == mi).any() for mi in (1, 70, 71))
    for wheel in (material == 71).T:
        assert np.count_nonzero(wheel[1:] & ~wheel[:-1]) == 4
    z, pitch, roll = floor[i].T
    flat = z[:, None]+np.sin(pitch[:, None])*HUBS[:, 0]-(np.sin(roll)*np.cos(pitch))[:, None]*HUBS[:, 1]
    stroke = (top-flat)/(np.cos(pitch)*np.cos(roll))[:, None]
    assert stroke.min() > -.08 and stroke.max() < .04
    return i, top, stroke


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("data", type=Path)
    cli.add_argument("out", type=Path)
    cli.add_argument("--ground", type=Path)
    args = cli.parse_args()
    world = json.loads((args.data/"runtime/world.json").read_bytes())
    car = world["vehicles"][3]
    assert car["body"] == "torp" and "localOverride" not in car
    roads = [np.array(r)*.01 for r in world["roads"]]
    dk = next(np.array(p["position"][:2])*.01 for p in world["poi"] if p["id"] == "дк")
    track = path(drive_to_halt(roads, dk))
    xy, fw, s, _, radius = track[:5]
    times, speed, yaw, poses = playback("Halt", *track)
    line, error = map_line(xy, poses)
    start, angle, near = navigation(line, poses)
    parked, _ = arrivals(args.data, world, xy[-1], fw[-1], 2.2)
    samples = np.vstack([np.c_[xy, fw], poses, parked])
    floor, gap, wheels = checks(args.data, world, args.ground, samples)
    n = len(xy)
    assert np.abs(np.diff(wheels[:n], axis=0)).max() < .05
    i, top, stroke = crossing(args.data, world, poses, wheels[n:], floor[n:], roads[13][2])
    rows = []
    for hz in (30, 60, 120):
        k = np.r_[np.arange(0, len(times)-1, 120//hz), len(times)-1]
        assert np.diff(times[k]).max() <= 1./hz+1.e-7
        assert np.abs(np.diff(yaw[k])).max() <= .73/hz
        assert np.linalg.norm(np.diff(poses[k, :2], axis=0), axis=1).max() <= 50./3.6/hz+1.e-6
        step = np.abs(np.diff(wheels[n+k], axis=0)).max()*1000.
        assert step < 50.
        rail = np.isin(i, k)
        lip = np.abs(np.diff(top[rail], axis=0)).max()*1000.
        travel = np.abs(stroke[rail]).max()*1000.
        visible = angle[k, 0][~near[k, 0]]
        rows.append([hz, len(k), n, len(parked), 4*(n+len(k)+len(parked)), len(line), *np.round([
            s[-1], start, times[-1], speed[k].max()*3.6, np.abs(radius).min(), step, lip, travel,
            gap.min(), error[k].max(), np.abs(visible).max(), np.abs(np.diff(visible)).max(),
            np.abs(angle[k][~near[k]]).max()], 6)])
        print(f"HaltRoad: {hz} Hz, {len(k)} frames, {s[-1]:.3f} m, "
              f"road {step:.2f} mm, crossing {lip:.2f} mm, suspension {travel:.2f} mm")
    args.out.mkdir(exist_ok=True, parents=True)
    table(args.out/"halt-road.csv", "hz poses nodes parked contacts map_nodes metres guide_m seconds max_kph "
          "radius_m road_mm crossing_mm suspension_mm gap_m deviation_m arrow_deg arrow_step_deg offset_deg", rows)


if __name__ == "__main__":
    main()
