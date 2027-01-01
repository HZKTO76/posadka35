"""№78. Выезд Утюга от «Севера» после №77 и разворот на Советской к студии №51.
  python3 -B Tests/SpoolRoad.py Content/PosadkaData Saved/Spool [--ground Saved/TrafficGround]
Кинематика ВАЗ-2114 с проверкой статической геометрии P35M, без живого потока.
Дороги © участники OpenStreetMap, ODbL 1.0. Метры UE, углы в CSV в градусах.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import numpy as np
from BankYardRoad import path, playback
from CafeRoute import drive, project, right, unit
from DawnRoad import HEADER, checks
from DebtRoute import chain
from GateRoute import table, turn
from StationRoad import HUBS


def drive_to_studio(roads, dk):
    # Старт задней оси совпадает с финишем Approach в BankYardRoad.
    # Для разворота нужна ширина перекрёстка. Из кармана отходим к оси
    # дороги заранее, чтобы не задеть декор и не наехать на бордюр.
    f = unit(roads[17][0]-roads[17][-1])
    r = right(f)
    fork = roads[17][0]-48.*f+3.80*r
    shift = -2.35
    at = fork+48.*f+shift*r
    yield from drive([fork, fork+4.*f, fork+17.*f+shift*r, at])
    after = yield from turn(at, f, -8.4)

    # После разворота выходим на середину проезжей части. Дальше
    # сохраняем схему объезда шва у Y = -519 и парковки из StudioRoad.
    main = chain(roads, [17, 18, 283, -19, -20])
    g = unit(main[-1]-main[-2])
    stop = project(dk, *roads[20][:2])-3.76*right(g)-9.*g

    def seam(y, move):
        p, q = main[-3:-1] if y < -509. else main[-4:-2]
        assert q[1] < y < p[1]
        return p+(q-p)*((y-p[1])/(q[1]-p[1]))-[move, 0.]

    yield from drive([after, after-2.*f, after-13.*f+(4.6-shift)*r, *main[1:-3],
                      seam(-493., 0.), main[-3]-[1., 0.], seam(-514., 1.), seam(-530., 1.),
                      seam(-552., 0.), stop-32.*g+3.76*right(g), stop-9.*g, stop+HUBS[2, 0]*g])


def map_line(xy, poses):
    # Округление до 1 мкм и допуск упрощения 40 см совпадают с №51.
    def errors(points, a, b):
        axis = b-a
        t = np.clip((points-a)@axis/(axis@axis), 0., 1.)
        return np.linalg.norm(points-a-t[:, None]*axis, axis=1)

    def split(points):
        if len(points) > 2:
            dist = errors(points[1:-1], points[0], points[-1])
            if dist.max() > .4:
                k = 1+dist.argmax()
                return split(points[:k+1])+split(points[k:])
        return [points[0]]

    rounded = xy.round(6)
    line = np.array(split(rounded)+[rounded[-1]])
    delta = np.minimum.reduce([errors(poses[:, :2], a, b) for a, b in zip(line, line[1:])])
    assert delta.max() <= .4
    return line, delta


def navigation(line, poses):
    # Сверяем все узлы из скомпилированного C++ и направление стрелки
    # по траектории. Боковое смещение проверяется только у навигатора.
    source = r"""
#include "PosadkaLotRun.h"
#include "PosadkaSpoolRoad.h"
#include <cstdio>
int main()
{
    namespace X=PosadkaSpool;
    static_assert(X::Route.front().X==PosadkaLot::Venue.X && X::Route.front().Y==PosadkaLot::Venue.Y);
    static_assert(X::Route.back().X==X::Venue.X && X::Route.back().Y==X::Venue.Y);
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
        cmd = Path(tmp)/"SpoolGuide"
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


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("data", type=Path)
    cli.add_argument("out", type=Path)
    cli.add_argument("--ground", type=Path)
    args = cli.parse_args()
    world = json.loads((args.data/"runtime/world.json").read_bytes())
    assert world["vehicles"][3]["body"] == "torp"
    roads = [np.array(r)*.01 for r in world["roads"]]
    dk = next(np.array(p["position"][:2])*.01 for p in world["poi"] if p["id"] == "дк")
    track = path(drive_to_studio(roads, dk))
    xy, fw, s, _, radius = track[:5]
    times, speed, yaw, poses = playback("Spool", *track)
    line, error = map_line(xy, poses)
    start, angle, near = navigation(line, poses)
    n = len(xy)
    _, gap, wheels = checks(args.data, world, args.ground, np.vstack([np.c_[xy, fw], poses]))
    assert np.abs(np.diff(wheels[:n], axis=0)).max() < .05
    rows = []
    for hz in (30, 60, 120):
        k = np.r_[np.arange(0, len(times)-1, 120//hz), len(times)-1]
        assert np.diff(times[k]).max() <= 1./hz+1.e-7
        assert np.abs(np.diff(yaw[k])).max() <= .73/hz
        assert np.linalg.norm(np.diff(poses[k, :2], axis=0), axis=1).max() <= 50./3.6/hz+1.e-6
        step = np.abs(np.diff(wheels[n+k], axis=0)).max()*1000.
        assert step < 50.
        visible = angle[k, 0][~near[k, 0]]
        rows.append([hz, len(k), n, 4*(n+len(k)), len(line), *np.round([
            s[-1], start, times[-1], speed[k].max()*3.6, np.abs(radius).min(), step,
            min(gap[:n].min(), gap[n+k].min()), error[k].max(), np.abs(visible).max(),
            np.abs(np.diff(visible)).max(), np.abs(angle[k][~near[k]]).max()], 6)])
        print(f"SpoolRoad: {hz} Hz, {len(k)} frames, {s[-1]:.3f} m, wheel step {step:.2f} mm")
    args.out.mkdir(exist_ok=True, parents=True)
    table(args.out/"spool-road.csv", "hz poses nodes contacts map_nodes metres guide_m seconds max_kph "
          "radius_m wheel_mm gap_m deviation_m arrow_deg arrow_step_deg offset_deg", rows)


if __name__ == "__main__":
    main()
