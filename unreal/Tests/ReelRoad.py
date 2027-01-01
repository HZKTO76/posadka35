"""№80. От седьмой будки через переезд к залу ДК.
  python3 -B Tests/ReelRoad.py Content/PosadkaData Saved/Reel [--ground Saved/TrafficGround]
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
from CafeRoute import drive, project, right, unit
from DawnRoad import HEADER, checks
from DebtRoute import chain
from DitchRoute import lanes
from GateRoute import table, turn
from HaltRoad import crossing, drive_to_halt
from RiverRoute import clear, height, site
from SpoolRoad import map_line
from StationRoad import HUBS, project as lane_distance


def drive_to_hall(roads, dk):
    # Берём положение задней оси Читырки после №79. На обочине
    # у Архангельской разворачиваемся одной дугой без задней передачи.
    rear, f = list(drive_to_halt(roads, dk))[-1]
    entry = rear+14.*f
    yield from drive([rear, entry])
    out = yield from turn(entry, f, -8.4)

    # Через переезд на Советскую. Подъезд к ДК и объезд шва на
    # Энергетиков сохраняют форму проверенной траектории из №51 и №78.
    # Конечная стоянка сдвинута на 20 см от потока как в №36.
    main = chain(roads, [13, 15, 16, 17, 18, 283, -19, -20])
    g = unit(main[-1]-main[-2])
    stop = project(dk, *roads[20][:2])-3.96*right(g)-9.*g

    def seam(y, move):
        p, q = main[-3:-1] if y < -509. else main[-4:-2]
        assert q[1] < y < p[1]
        return p+(q-p)*((y-p[1])/(q[1]-p[1]))-[move, 0.]

    yield from drive([out, out-3.*f, *main[1:-3],
                      seam(-493., 0.), main[-3]-[1., 0.], seam(-514., 1.), seam(-530., 1.),
                      seam(-552., 0.), stop-32.*g+3.96*right(g), stop-14.*g+.48*right(g),
                      stop-6.*g, stop+HUBS[2, 0]*g])


def navigation(line, poses):
    # Сверяем скомпилированные узлы, указатель и расстояние на дуге
    # и у ДК. Боковое смещение на метр относится только к стрелке.
    source = r"""
#include "PosadkaLineup.h"
#include "PosadkaReelRoad.h"
#include <cstdio>
int main()
{
    namespace X=PosadkaReel;
    static_assert(X::Route.front().X==PosadkaHalt::Venue.X && X::Route.front().Y==PosadkaHalt::Venue.Y);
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
        cmd = Path(tmp)/"ReelGuide"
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


def park(data, world, p, f, length, width):
    # Заезд в тот же карман ДК, что в №36. Читырка стоит в обратную
    # сторону, поэтому повторяем проверку дверей, а не только углов кузова.
    terrain, scene = site(data, world, p)
    traffic = list(lanes(data/"runtime/traffic.bin"))
    parked, gaps = [], []
    for shift in (0., -2.18, 2.18, -1., 1.):
        for side in (0., -.03, .03):
            q = p+shift*f+side*right(f)
            assert np.linalg.norm(q-p) < 2.2
            for angle in np.radians([0., -1.5, 1.5]):
                axis = f*np.cos(angle)+right(f)*np.sin(angle)
                corners = [q+i*length*axis+j*width*right(axis) for i in [-1, 1] for j in [-1, 1]]
                gap = min(lane_distance(line, corner)[0] for line in traffic for corner in corners)-.95
                assert gap > .12
                for door in (q+.08*axis-1.485*right(axis), q-.65*axis+1.60*right(axis)):
                    clear(scene, door, axis, height(terrain, door)+.04, (.39, .39, .93))
                gaps.append(gap)
                parked.append(np.r_[q, axis])
    return np.array(parked), min(gaps)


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
    track = path(drive_to_hall(roads, dk))
    xy, fw, s, _, radius = track[:5]
    times, speed, yaw, poses = playback("Reel", *track)
    line, error = map_line(xy, poses)
    start, angle, near, size = navigation(line, poses)
    parked, clearance = park(args.data, world, xy[-1], fw[-1], *size)
    samples = np.vstack([np.c_[xy, fw], poses, parked])
    floor, gap, wheels = checks(args.data, world, args.ground, samples)
    n = len(xy)
    assert np.abs(np.diff(wheels[:n], axis=0)).max() < .05
    # В №79 переезд проверяется в сторону будки. Передаём
    # пробы в том же порядке, оставляя оси и высоты машины №80.
    span = slice(n, n+len(poses))
    i, top, stroke = crossing(args.data, world, poses[::-1], wheels[span][::-1], floor[span][::-1], roads[13][2])
    i = len(poses)-1-i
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
            gap.min(), clearance, error[k].max(), np.abs(visible).max(), np.abs(np.diff(visible)).max(),
            np.abs(angle[k][~near[k]]).max()], 6)])
        print(f"ReelRoad: {hz} Hz, {len(k)} frames, {s[-1]:.3f} m, "
              f"road {step:.2f} mm, crossing {lip:.2f} mm, suspension {travel:.2f} mm")
    args.out.mkdir(exist_ok=True, parents=True)
    table(args.out/"reel-road.csv", "hz poses nodes parked contacts map_nodes metres guide_m seconds max_kph "
          "radius_m road_mm crossing_mm suspension_mm gap_m parking_gap_m deviation_m arrow_deg arrow_step_deg offset_deg", rows)


if __name__ == "__main__":
    main()
