"""№63. От «Севера» до ДК, геометрия P35M вне UE, метры и радианы.
  python3 -B Tests/SoloRoad.py Content/PosadkaData Saved/Solo [--ground Saved/TrafficGround]
Проверяем выезд уже в сторону ДК. Разворот в кармане, подвеска и трафик не моделируются.
Дороги © участники OpenStreetMap, ODbL 1.0.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import numpy as np

from BankYardRoad import path
from CafeRoute import drive
from DawnRoad import HEADER, checks
from GateRoute import table
from StationRoad import HUBS
from StudioRoad import route
from WindowRoad import sample


def guide(binary):
    source = r"""
#include "PosadkaSuiteRun.h"
#include "PosadkaSoloRun.h"
#include <cstdio>
int main()
{
    using namespace PosadkaSolo;
    constexpr auto Start=PosadkaSuite::Venue;
    static_assert(Route.front().X==Start.X && Route.front().Y==Start.Y);
    static_assert(Route.back().X==Venue.X && Route.back().Y==Venue.Y);
    std::printf("%.8f %.8f\n",PosadkaSuite::Radius,Radius);
    for (const auto& P:Route) std::printf("%.8f %.8f\n",P.X,P.Y);
    double X,Y;
    while (std::scanf("%lf %lf",&X,&Y)==2)
    {
        const auto H=Guide(X,Y);
        std::printf("%.8f %.8f %.8f %d %d\n",H.Ahead.X,H.Ahead.Y,H.Metres,
                    int(H.OnRoute),int(Distance(X,Y)<=Radius));
    }
}
"""
    subprocess.run([os.environ.get("CXX", "c++"), "-std=c++20", "-pipe", "-I", HEADER.parent,
                    "-x", "c++", "-", "-o", binary], input=source, text=True, check=True)
    points = np.fromstring(subprocess.check_output([binary], input="", text=True), sep=" ").reshape(-1, 2)
    return points[0], points[1:]


def departure(world, start):
    # Стыкуем заднюю ось с прямым отрезком №51 перед первым поворотом.
    roads = [np.array(line)*.01 for line in world["roads"]]
    dk = next(np.array(p["position"][:2])*.01 for p in world["poi"] if p["id"]=="дк")
    rear, fw = route(roads, dk)
    i = np.argmin(np.linalg.norm(rear-start, axis=1))
    f = fw[i]
    j = np.argmin(np.linalg.norm(rear-(rear[i]+59.*f), axis=1))
    assert np.allclose(fw[i:j+1], f)
    yield from drive([start+HUBS[2, 0]*f, start+3.*f, rear[j]-f, rear[j]])
    yield from zip(rear[j+1:], fw[j+1:])


def directions(binary, poses, line, radius):
    feed = "".join(f"{x:.8f} {y:.8f}\n" for x,y in poses[:, :2])
    rows = subprocess.check_output([binary], input=feed, text=True).splitlines()
    hints = np.array([row.split() for row in rows[len(line)+1:]], dtype=float)
    assert hints.shape==(len(poses), 5) and np.isfinite(hints).all()
    xy, fw = poses[:, :2], poses[:, 2:]
    error = np.full(len(xy), np.inf)
    for a, b in zip(line[:-1], line[1:]):
        axis = b-a
        t = np.clip((xy-a)@axis/(axis@axis), 0., 1.)
        error = np.minimum(error, np.linalg.norm(xy-a-t[:,None]*axis, axis=1))
    assert error.max()<.4, (error.max(), xy[error.argmax()])
    direct = np.linalg.norm(xy-line[-1], axis=1)
    assert abs(hints[0, 2]-np.linalg.norm(np.diff(line, axis=0), axis=1).sum())<1.e-6
    assert np.all(hints[:, 3]==(direct>12.))
    visible = direct>radius
    assert np.all(hints[:, 4]==~visible)
    assert np.all(hints[visible, 2]>0.) and np.max(abs(hints[~visible, 2]-direct[~visible]))<1.e-6
    delta = hints[:, :2]-xy
    ahead = (delta*fw).sum(axis=1)
    assert ahead[visible].min()>0.
    angle = np.degrees(np.arctan2(delta[:, 1]*fw[:, 0]-delta[:, 0]*fw[:, 1], ahead))
    return error, visible, angle


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("data", type=Path)
    parser.add_argument("out", type=Path)
    parser.add_argument("--ground", type=Path)
    args = parser.parse_args()
    world = json.loads((args.data/"runtime/world.json").read_bytes())
    car = world["vehicles"][3]
    assert car["body"]=="torp" and "localOverride" not in car
    with TemporaryDirectory() as tmp:
        binary = Path(tmp)/"SoloGuide"
        markers, line = guide(binary)
        xy, fw, s, yaw, radius, rear, gear = path(departure(world, line[0]))
        assert np.all(gear==1.) and np.abs(radius).min()>=4.5-1.e-7
        assert np.diff(s).max()<.26 and np.abs(np.diff(yaw)).max()<.06
        times, speed, alpha, poses = sample(rear, fw, s, yaw, radius, gear)
        assert np.allclose(poses[[0,-1], :2], line[[0,-1]], atol=1.e-6, rtol=0.)
        assert abs(speed[0])+abs(speed[-1])<1.e-7 and speed[1:-1].min()>0.
        error, visible, angle = directions(binary, poses, line, markers[1])

    n = len(xy)
    _, gap, wheels = checks(args.data, world, args.ground, np.vstack([np.c_[xy, fw], poses]))
    base = np.abs(np.diff(wheels[:n], axis=0)).max(axis=1)
    assert base.max()<.05, (base.max(), xy[base.argmax()])
    results = []
    for hz in (30, 60, 120):
        k = np.r_[np.arange(0, len(times)-1, 120//hz), len(times)-1]
        step = np.linalg.norm(np.diff(poses[k, :2], axis=0), axis=1)
        turn = np.abs(np.diff(alpha[k]))
        assert np.diff(times[k]).max()<1./hz+1.e-7 and 0.<step.min()<=step.max()<50./(3.6*hz)+1.e-6
        assert turn.max()<.70/hz
        left = np.linalg.norm(poses[k, :2]-line[0], axis=1)>markers[0]
        assert np.count_nonzero(np.diff(left))==np.count_nonzero(np.diff(visible[k]))==1
        height = np.abs(np.diff(wheels[n+k], axis=0)).max()*1000.
        assert height<50., (hz, height)
        arrow = angle[k[visible[k]]]
        assert np.max(np.abs(np.diff(np.radians(arrow))))<1./hz
        results.append([hz, n, len(k), 4*len(k), *np.round([s[-1], times[-1], speed[k].max()*3.6,
            step.max(), turn.max(), gap[:n].min(), gap[n+k].min(), 1000.*base.max(), height,
            error[k].max(), abs(arrow).max(), abs(np.diff(arrow)).max()], 6)])
    args.out.mkdir(parents=True, exist_ok=True)
    table(args.out/"solo-road.csv", "hz path_nodes frames contacts total_m moving_s max_kph max_step_m "
          "max_turn_rad node_gap_m frame_gap_m node_mm wheel_mm map_error_m arrow_deg arrow_step_deg", results)


if __name__=="__main__":
    main()
