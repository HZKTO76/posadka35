"""№52 «Шумовой порог». От финиша у ДК до гаража БПАН.
  python3 -B Tests/AdvanceRoad.py Content/PosadkaData Saved/Advance [--ground Saved/TrafficGround]
Кинематика торпеды по статическим P35M вне UE, без движущегося потока и подвески.
У боксов проверяется основание и попадание в низкую часть обеих колей №10.
Дороги © участники OpenStreetMap, ODbL 1.0. Метры и радианы UE.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import numpy as np

from BoxRoute import ENTRY, contacts, course
from CafeRoute import drive, right
from CheckoutRoad import motion
from DawnRoad import HEADER, checks
from DebtRoute import chain
from DitchRoute import distance
from FreightRoute import bypass
from GateRoute import table
from StationRoad import HUBS
from StudioRoad import route as arrival
from ShrubSearch import heights
from TrafficEndSurface import paving


def route(roads, dk):
    # Продолжаем путь с той же позы задней оси и тем же курсом, что
    # в последнем кадре №51. Сначала прямо вдоль края, затем на полосу.
    incoming, axes = arrival(roads, dk)
    start, f = incoming[-1], axes[-1]
    main = chain(roads, [-20, -21, -22, -23])
    assert np.array_equal(main[-1], roads[151][0])
    assert np.dot(f, main[2]-main[1])>0.
    points = [start, start+7.*f, start+31.*f+3.76*right(f), *main[2:]]
    # Стыки дороги на Энергетиков. Первый сдвиг тот же, что при
    # грузоперевозке, второй повторяет проезд к боксам в №35.
    path = bypass(points, "R")
    nodes = []
    for a, b in zip(path[:-1], path[1:]):
        nodes.append(a)
        for y, shift in ((-1350., 0.), (-1371., 1.04), (-1390., 1.04), (-1413., 0.)):
            if b[1]<y<a[1]:
                nodes.append(a+(b-a)*((y-a[1])/(b[1]-a[1]))-[shift, 0.])
    yard, facing, _ = course()
    axis = yard+HUBS[2, 0]*facing
    nodes.extend([main[-1], [84.3, yard[0, 1]], axis[0]])
    rear, fw = np.array(list(drive(nodes))).transpose(1, 0, 2)
    assert np.allclose([rear[0], fw[0]], [start, f], atol=1.e-9, rtol=0.)
    assert np.allclose([rear[-1], fw[-1]], [axis[0], facing[0]], atol=1.e-9, rtol=0.)
    rear, fw = np.vstack([rear[:-1], axis]), np.vstack([fw[:-1], facing])
    keep = np.r_[True, np.linalg.norm(np.diff(rear, axis=0), axis=1)>1.e-7]
    return rear[keep], fw[keep]


def sample(rear, fw, s, yaw, radius, gear):
    # Огибающая №33 с дополнительным ограничением 7,2 км/ч перед
    # колеями. Замедление к въезду начинается заранее, без скачка скорости.
    speed, _ = motion(s, yaw, gear, [0, len(s)-1])
    speed = np.minimum(speed/3.6, np.sqrt(4.+3.6*np.maximum(0., s[-1]-s-32.)))
    ds = np.diff(s)
    accel = np.diff(speed**2)/(2.*ds)
    assert accel.min()>=-2.80001 and accel.max()<=1.60001
    at = np.r_[0., np.cumsum(2.*ds/(speed[1:]+speed[:-1]))]
    times = np.r_[np.arange(0., at[-1], 1./120), at[-1]]
    i = np.searchsorted(at, times, side="right").clip(1, len(s)-1)-1
    dt = times-at[i]
    velocity = speed[i]+accel[i]*dt
    u = (speed[i]*dt+.5*accel[i]*dt**2)/ds[i]
    assert u.min()>-1.e-7 and u.max()<1.+1.e-7
    alpha = yaw[i]+u*np.diff(yaw)[i]
    axis = np.c_[np.cos(alpha), np.sin(alpha)]
    back = rear[i]+u[:, None]*np.diff(rear, axis=0)[i]
    # На улице восстанавливаем дуги точно. В боксе курс меняется
    # нелинейно, используем интерполяцию Эрмита с шагом задней оси 4 см
    # по X и заданными касательными для каждой точки проезда BoxRoute.
    yard = rear[i, 0]<=ENTRY[0]-HUBS[2, 0]+1.e-7
    yard &= rear[i, 1]<ENTRY[1]+2.
    turn = np.isfinite(radius[i]) & ~yard
    back[turn] = rear[i[turn]]+radius[i[turn], None]*right(fw[i[turn]]-axis[turn])
    j, t = i[yard], u[yard]
    dx = rear[j+1, 0]-rear[j, 0]
    assert np.allclose(dx, -.04)
    a = dx*fw[j, 1]/fw[j, 0]
    d = dx*fw[j+1, 1]/fw[j+1, 0]
    b = 3.*(rear[j+1, 1]-rear[j, 1])-2.*a-d
    c = (d-a-2.*b)/3.
    back[yard, 1] = rear[j, 1]+t*(a+t*(b+t*c))
    slope = (a+t*(2.*b+3.*c*t))/dx
    alpha[yard] = np.arctan(slope)-np.pi
    axis[yard] = np.c_[np.cos(alpha[yard]), np.sin(alpha[yard])]
    assert velocity[yard].max()<=2.00001
    return times, velocity, alpha, np.c_[back-HUBS[2, 0]*axis, axis]


def yard_check(poses):
    in_yard = (poses[:, 0]<=ENTRY[0]) & (poses[:, 1]<ENTRY[1]+2.)
    points = poses[in_yard]
    along, side = (ENTRY-contacts(points[:, :2], points[:, 2:])).transpose(2, 0, 1)
    for crest, lane in ((8., -.68), (17., .68)):
        hit = np.abs(along-crest)<1.65
        assert hit.any(axis=0).all() and np.max(np.abs(side[hit]-lane))<.93


def surface(data, world, poses, wheels, out):
    # Не подменяем отсутствующее полотно нулём. На каждом шаге ищем
    # верхний слой отдельно среди асфальта, щебня и грунта.
    hubs = contacts(poses[:, :2], poses[:, 2:])
    chunks = [slice(i, i+380) for i in range(0, len(hubs), 380)]
    parts = paving(world, [(poses[k, :2], None) for k in chunks], [data/"meshes"])
    levels = []
    for chunk, layer in zip(chunks, parts):
        points = hubs[chunk].reshape(-1, 2)
        z = []
        for material in (63, 75, 78):
            triangles = [tri for m, tri in layer if m==material]
            z.append(heights(np.array(triangles), points) if triangles else np.full(len(points), -np.inf))
        levels.append(np.stack(z, axis=1))
    z = np.concatenate(levels).reshape(len(hubs), 4, 3)
    assert np.isfinite(z[:, :, 2]).all() and np.allclose(z.max(axis=2), wheels, atol=1.e-7, rtol=0.)
    material = z.argmax(axis=2)
    rows = []
    for i, number in enumerate((63, 75, 78)):
        used = hubs[material==i]
        if number==78:
            assert len(used)>0 and used[:, 1].max()<-1465.
        bounds = [*used.min(0), *used.max(0)] if len(used) else [""]*4
        rows.append([number, len(used), *bounds])
    table(out/"advance-surface.csv", "material contacts min_x min_y max_x max_y", rows)


def markers():
    # Берём координаты и радиусы именно из точек запуска текущих сцен.
    source = r"""
#include "PosadkaAdvanceRun.h"
#include "PosadkaStudioRun.h"
#include <cstdio>
int main()
{
    constexpr auto a=PosadkaStudio::Venue;
    constexpr auto b=PosadkaAdvance::Venue;
    static_assert(b.X==PosadkaSpot::Road::Garage.X && b.Y==PosadkaSpot::Road::Garage.Y);
    std::printf("%.9f %.9f %.9f %.9f %.9f %.9f",a.X,a.Y,PosadkaStudio::Radius,
                b.X,b.Y,PosadkaAdvance::Radius);
}
"""
    with TemporaryDirectory() as folder:
        binary = Path(folder)/"ReadAdvance"
        subprocess.run([os.environ.get("CXX", "c++"), "-std=c++20", "-pipe", "-I", HEADER.parent,
                        "-x", "c++", "-", "-o", binary], input=source, text=True, check=True)
        return np.fromstring(subprocess.check_output([binary], text=True), sep=" ").reshape(2, 3)


def simplify(xy, frames):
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
    return path, worst.max()


def route_header(xy, frames):
    path, error = simplify(xy, frames)
    print(f"AdvanceRoad: {len(path)} map nodes, max frame deviation {error:.5f} m")
    rows = ["// №52. От ДК до гаража БПАН. Tests/AdvanceRoad.py, метры UE.",
            "// Дороги © участники OpenStreetMap, ODbL 1.0.",
            "#pragma once", "", "namespace PosadkaAdvance::Road", "{",
            "struct Node {double X,Y;};", "inline constexpr Node Route[]={"]
    rows.extend(f"    {{{x:.6f},{y:.6f}}}," for x, y in path)
    return "\n".join(rows+["};", "}", ""])


def navigation(poses, radius, dest):
    """Сверка стрелки из игрового кода на всех положениях автомобиля."""
    source = r"""
#include "PosadkaAdvanceGuide.h"
#include <cstdio>
int main()
{
    using PosadkaAdvance::Road::Guide;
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
        binary = Path(folder)/"AdvanceArrow"
        subprocess.run([os.environ.get("CXX", "c++"), "-std=c++20", "-pipe", "-I", HEADER.parent,
                        "-x", "c++", "-", "-o", binary], input=source, text=True, check=True)
        cmd = subprocess.check_output([binary], input=feed, text=True)
    guide = np.fromstring(cmd, sep=" ").reshape(len(poses), 4)
    delta = guide[:,1:3]-poses[:,:2]
    direct = np.linalg.norm(poses[:,:2]-poses[-1,:2], axis=1)
    assert (guide[:,0] == (direct > 12.)).all()
    view = direct > radius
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
    dk = next(np.array(p["position"][:2])*.01 for p in world["poi"] if p["id"]=="дк")
    rear, fw = route([np.array(r)*.01 for r in world["roads"]], dk)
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
    yard_check(poses)
    n = len(xy)
    _, gap, wheels = checks(args.data, world, args.ground, np.vstack([np.c_[xy, fw], poses]))
    base_step = np.abs(np.diff(wheels[:n], axis=0)).max()
    assert base_step<.05, (base_step, xy[1:][np.abs(np.diff(wheels[:n], axis=0)).max(axis=1)>.049])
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
        print(f"AdvanceRoad: {hz} Hz, {len(k)} poses, {s[-1]:.3f} m, {t[-1]:.3f} s, "
              f"max wheel step {height.max():.2f} mm")
    args.out.mkdir(exist_ok=True, parents=True)
    surface(args.data, world, np.vstack([np.c_[xy, fw], poses]), wheels, args.out)
    header = route_header(xy, poses[:, :2])
    (args.out/"PosadkaAdvanceRoad.h").write_bytes(header.encode("utf-8"))
    assert (HEADER.parent/"PosadkaAdvanceRoad.h").read_text(encoding="utf-8")==header
    navigation(poses, end[2], args.out/"advance-arrow.csv")
    table(args.out/"advance-road.csv", "hz path_nodes frames contacts total_m moving_s max_kph rear_radius_m "
          "max_step_m max_turn_rad node_gap_m frame_gap_m node_max_mm fl_mm fr_mm rl_mm rr_mm", results)


if __name__ == "__main__":
    main()
