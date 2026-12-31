"""№50 «Рубеж». Из бокса Антона на Каменной к окну у Базарной.
  python3 -B Tests/WindowRoad.py Content/PosadkaData Saved/Window [--ground Saved/TrafficGround]
Кинематическая проверка статических P35M вне UE, метры и радианы UE.
Без движущихся машин, физики подвески, предположений о времени игрока.
Дороги © участники OpenStreetMap, ODbL 1.0. Игровые места вымышлены.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import numpy as np

from CafeRoute import drive, right, unit
from CheckoutRoad import motion
from DawnRoad import HEADER, checks
from DebtRoute import chain
from DitchRoute import distance
from GateRoute import table
from SoundcheckRoad import guide
from StationRoad import HUBS


def markers():
    # Берём координаты и радиусы именно из точек запуска текущих сцен.
    source = r"""
#include "PosadkaContractRun.h"
#include "PosadkaWindowRun.h"
#include <cstdio>
int main()
{
    constexpr auto a=PosadkaContract::Venue,b=PosadkaWindow::Venue;
    std::printf("%.9f %.9f %.9f %.9f %.9f %.9f",a.X,a.Y,PosadkaContract::Radius,
                b.X,b.Y,PosadkaWindow::Radius);
}
"""
    with TemporaryDirectory() as folder:
        binary = Path(folder)/"ReadWindow"
        subprocess.run([os.environ.get("CXX", "c++"), "-std=c++20", "-pipe", "-I", HEADER.parent,
                        "-x", "c++", "-", "-o", binary], input=source, text=True, check=True)
        return np.fromstring(subprocess.check_output([binary], text=True), sep=" ").reshape(2, 3)


def route(roads):
    main = chain(roads, [52, 61, 93, 88])
    street = roads[52]
    _, start, _, _ = guide(street)
    f = unit(street[1]-street[0])
    # Съезд через общий узел 192 к тому же карману, что в №38.
    assert np.array_equal(main[-1], roads[14][-1])
    a, b = roads[14][-2:-4:-1]
    g = unit(b-a)
    bay = a+1.1*g+2.3*right(g)
    # Справа от стыка полотна у X=−640 м и у следующего пересечения.
    # Ось ближе к середине дороги даёт перепад под шиной свыше 6 см.
    main[1:5] += 2.12*right(unit(street[4]-street[1]))
    main[5:7] += 2.35*right(unit(street[6]-street[5]))
    main[-4] += [1.1, 1.4]
    nodes = [start+HUBS[2, 0]*f, start+5.*f, *main[1:], bay-4.1*g, bay+HUBS[2, 0]*g]
    rear, fw = np.array(list(drive(nodes))).transpose(1, 0, 2)
    return rear, fw


def sample(rear, fw, s, yaw, radius, gear):
    # Одна и та же траектория с дугами задней оси. Узлы времени 30/60 Гц
    # являются подмножествами 120 Гц. Везде включена точная конечная поза.
    speed, duration = motion(s, yaw, gear, [0, len(s)-1])
    speed /= 3.6
    ds = np.diff(s)
    accel = np.diff(speed**2)/(2.*ds)
    at = np.r_[0., np.cumsum(2.*ds/(speed[1:]+speed[:-1]))]
    assert abs(at[-1]-duration)<1.e-7
    times = np.r_[np.arange(0., duration, 1./120), duration]
    i = np.searchsorted(at, times, side="right").clip(1, len(s)-1)-1
    dt = times-at[i]
    velocity = speed[i]+accel[i]*dt
    frac = (speed[i]*dt+.5*accel[i]*dt**2)/ds[i]
    assert frac.min()>-1.e-7 and frac.max()<1.+1.e-7
    alpha = yaw[i]+frac*np.diff(yaw)[i]
    axis = np.c_[np.cos(alpha), np.sin(alpha)]
    back = rear[i]+frac[:, None]*np.diff(rear, axis=0)[i]
    bend = np.isfinite(radius[i])
    back[bend] = rear[i[bend]]+radius[i[bend], None]*right(fw[i[bend]]-axis[bend])
    return times, velocity, alpha, np.c_[back-HUBS[2, 0]*axis, axis]


def route_header(xy, frames):
    # Дуглас — Пекер по центру Читырки. Порядок обхода и обе точки
    # остановки сохраняются. Расстояние до конечного отрезка, не прямой.
    def errors(points, a, b):
        offset, axis = points-a, b-a
        u = np.clip((offset@axis)/(axis@axis), 0., 1.)
        return np.linalg.norm(offset-u[:, None]*axis, axis=1)

    line = xy.round(6)
    keep = [0]
    pending = [(0, len(line)-1)]
    while pending:
        i, j = pending.pop()
        if j>i+1:
            dist = errors(line[i+1:j], line[i], line[j])
            k = int(dist.argmax())
            if dist[k]>.4:
                pivot = i+1+k
                pending.extend([(pivot, j), (i, pivot)])
                continue
        keep.append(j)
    assert np.all(np.diff(keep)>0)
    path = line[keep]
    # Отдельно проверяем уже округлённый путь на всех моментах 120 Гц.
    worst = np.full(len(frames), np.inf)
    for a, b in zip(path[:-1], path[1:]):
        worst = np.minimum(worst, errors(frames, a, b))
    assert worst.max()<=.4
    print(f"WindowRoad: {len(path)} map nodes, max frame deviation {worst.max():.5f} m")
    rows = ["// №50. Карта от бокса Антона до кафе. Tests/WindowRoad.py, метры UE.",
            "// Дороги © участники OpenStreetMap, ODbL 1.0.",
            "#pragma once", "", "namespace PosadkaWindow::Road", "{",
            "struct Node {double X,Y;};", "inline constexpr Node Route[]={"]
    rows.extend(f"    {{{x:.6f},{y:.6f}}}," for x, y in path)
    return "\n".join(rows+["};", "}", ""])


def navigation(poses, dest):
    """Сверка стрелки из игрового кода на всех положениях автомобиля."""
    source = r"""
#include "PosadkaWindowGuide.h"
#include <cstdio>
int main()
{
    using PosadkaWindow::Road::Guide;
    double x,y;
    while (std::scanf("%lf %lf",&x,&y)==2)
    {
        const auto a=Guide(x,y);
        std::printf("%d %.8f %.8f %.8f\n",int(a.OnRoute),a.Ahead.X,a.Ahead.Y,a.Metres);
    }
}
"""
    feed = "".join(f"{x:.8f} {y:.8f}\n" for x,y in poses[:,:2])
    with TemporaryDirectory() as folder:
        binary = Path(folder)/"WindowArrow"
        subprocess.run([os.environ.get("CXX", "c++"), "-std=c++20", "-pipe", "-I", HEADER.parent,
                        "-x", "c++", "-", "-o", binary], input=source, text=True, check=True)
        cmd = subprocess.check_output([binary], input=feed, text=True)
    guide = np.fromstring(cmd, sep=" ").reshape(len(poses), 4)
    delta = guide[:,1:3]-poses[:,:2]
    direct = np.linalg.norm(poses[:,:2]-poses[-1,:2], axis=1)
    assert (guide[:,0] == (direct > 12.)).all()
    view = direct > 3.5
    assert np.isfinite(guide).all() and np.all(guide[view,3]>0.)
    assert np.max(np.abs(guide[~view,3]-direct[~view])) < 1.e-6
    ahead = (delta*poses[:,2:]).sum(axis=1)
    lean = delta[:,1]*poses[:,2]-delta[:,0]*poses[:,3]
    drift = np.rad2deg(np.arctan2(lean,ahead))
    assert np.min(ahead[view])>0., (ahead[view].min(), np.abs(drift[view]).max())
    results = []
    for hz in (30, 60, 120):
        k = np.flatnonzero(view)[::120//hz]
        results.append([hz, len(k), int(guide[k,0].sum()), *np.round([guide[0,3], ahead[k].min(),
                        np.abs(drift[k]).max(), np.abs(np.diff(drift[k])).max()], 5)])
    table(dest, "hz visible on_route start_m min_forward_m max_bearing_deg max_step_deg", results)


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("data", type=Path)
    cli.add_argument("out", type=Path)
    cli.add_argument("--ground", type=Path)
    args = cli.parse_args()
    world = json.loads((args.data/"runtime/world.json").read_bytes())
    car = world["vehicles"][3]
    assert car["body"]=="torp" and "localOverride" not in car
    start, end = markers()
    rear, fw = route([np.array(r)*.01 for r in world["roads"]])
    xy = rear-HUBS[2, 0]*fw
    assert np.allclose(xy[[0,-1]], [start[:2], end[:2]], atol=1.e-6, rtol=0.)
    s = distance(xy)
    yaw = np.unwrap(np.arctan2(fw[:, 1], fw[:, 0]))
    theta = np.diff(yaw)
    assert np.diff(s).max()<.26 and np.abs(theta).max()<.06
    chord = np.linalg.norm(np.diff(rear, axis=0), axis=1)
    radius = np.divide(chord, 2.*np.sin(theta*.5), out=np.full_like(chord, np.inf),
                       where=np.abs(theta)>1.e-7)
    tight = np.abs(radius).min()
    assert tight>=4.5-1.e-7 and theta.min()<0.<theta.max()
    gear = np.sign(np.sum(np.diff(xy, axis=0)*fw[:-1], axis=1))
    assert (gear==1.).all()
    times, v, alpha, poses = sample(rear, fw, s, yaw, radius, gear)
    assert np.allclose(poses[[0,-1], :2], xy[[0,-1]], atol=1.e-7, rtol=0.)
    assert abs(v[0])+abs(v[-1])<1.e-7 and v[1:-1].min()>0.
    # Первая часть проверяет и прямые с постоянным шагом, вторая — все
    # моменты кинематической пробы, в том числе внутри скруглений.
    n = len(xy)
    _, gap, wheels = checks(args.data, world, args.ground, np.vstack([np.c_[xy, fw], poses]))
    base_step = np.abs(np.diff(wheels[:n], axis=0)).max()
    assert base_step<.05
    results = []
    for hz in (30, 60, 120):
        k = np.r_[np.arange(0, len(times)-1, 120//hz), len(times)-1]
        t, points, angle = times[k], poses[k, :2], alpha[k]
        step = np.linalg.norm(np.diff(points, axis=0), axis=1)
        turn = np.abs(np.diff(angle))
        assert np.diff(t).max()<1./hz+1.e-7 and step.max()<50./(3.6*hz)+1.e-6
        assert turn.max()<.70/hz and (step>0.).all()
        for marker in (start, end):
            inside = np.linalg.norm(points-marker[:2], axis=1)<=marker[2]
            assert np.count_nonzero(inside[1:]!=inside[:-1])==1
        height = np.abs(np.diff(wheels[n+k], axis=0)).max(axis=0)*1000.
        assert np.all(height<50.), (hz, height)
        results.append([hz, n, len(k), 4*len(k), *np.round([s[-1], t[-1], v[k].max()*3.6, tight,
                        step.max(), turn.max(), gap[:n].min(), gap[n+k].min(), base_step*1000.], 6),
                        *np.round(height, 3)])
        print(f"WindowRoad: {hz} Hz, {len(k)} poses, {s[-1]:.3f} m, {t[-1]:.3f} s, "
              f"max wheel step {height.max():.2f} mm")
    args.out.mkdir(exist_ok=True, parents=True)
    navigation(poses, args.out/"window-arrow.csv")
    (args.out/"PosadkaWindowRoad.h").write_bytes(route_header(xy, poses[:, :2]).encode("utf-8"))
    table(args.out/"window-road.csv", "hz path_nodes frames contacts total_m moving_s max_kph rear_radius_m "
          "max_step_m max_turn_rad node_gap_m frame_gap_m node_max_mm fl_mm fr_mm rl_mm rr_mm", results)


if __name__ == "__main__":
    main()
