"""№61 «Восемь цилиндров». Замкнутый маршрут от «Севера» для ВАЗ-2114.
  python3 -B Tests/CylinderRoad.py Content/PosadkaData Saved/Cylinder [--ground Saved/TrafficGround]
Аналитическая траектория задней оси по дорогам игры, без AI и динамической подвески.
Дороги © участники OpenStreetMap, ODbL 1.0. Дистанции в метрах UE.
"""
import argparse
import json
import os
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

import numpy as np

from BankYardRoad import guide, path
from CafeRoute import drive, right, unit
from CheckoutRoad import motion
from DawnRoad import HEADER, checks
from DebtRoute import chain
from DitchRoute import distance, lanes
from GateRoute import table
from StationRoad import HUBS, project


def trace(roads):
    # Карман на Советской и касательная с финиша №60. В конце та же
    # продольная и поперечная привязка задней оси, что и в начале.
    f = unit(roads[17][0]-roads[17][-1])
    r = right(f)
    fork = roads[17][0]-48.*f+3.80*r
    main = chain(roads, [-16, -84, 127, 128, 97, -101, -17])
    assert np.array_equal(main[0], main[-1]) and np.array_equal(main[0], roads[17][0])
    # После четвёртого правого проходим на 1,2 м южнее шва двух покрытий.
    # На оси графа под правыми колёсами был перепад около 7 см.
    main[-2] += [1.2, 0.]
    points = [fork, fork+5.*f, main[0]-9.*f, *main[:-1], fork-28.*f-3.80*r, fork-5.*f, fork]
    # Контрольный уход на соседнюю улицу №81 перед первой съёмкой.
    street = roads[81][::-1]
    assert np.array_equal(street[0], main[0])
    wrong = points[:4]+[street[0]+24.*unit(street[1]-street[0])]
    return path(drive(points, 5.6)), path(drive(wrong, 5.6))[0]


def playback(xy, fw, s, yaw, radius, rear, gear):
    # Огибающая №33, на прямых водитель держится в пределах 40 км/ч.
    # Интерполируем пройденное расстояние. Кривые остаются дугами на всех частотах.
    ds = np.diff(s)
    assert np.all(gear == 1.) and np.abs(radius).min() >= 5.6-1.e-7
    assert ds.max() < .27 and abs(yaw[-1]-yaw[0]+2.*np.pi) < 1.e-7
    v = np.minimum(motion(s, yaw, gear, [0, len(s)-1])[0], 40.)/3.6
    a = np.diff(v*v)/(2.*ds)
    assert a.min() >= -2.80001 and a.max() <= 1.60001
    at = np.r_[0., np.cumsum(2.*ds/(v[1:]+v[:-1]))]
    times = np.r_[np.arange(0., at[-1], 1./120.), at[-1]]
    i = np.searchsorted(at, times, side="right").clip(1, len(s)-1)-1
    dt = times-at[i]
    kmh = 3.6*(v[i]+a[i]*dt)
    assert abs(kmh[0])+abs(kmh[-1]) < 1.e-7 and kmh[1:-1].min() > 0.
    u = (v[i]*dt+.5*a[i]*dt*dt)/ds[i]
    assert u.min() > -1.e-7 and u.max() < 1.+1.e-7
    alpha = yaw[i]+u*np.diff(yaw)[i]
    axis = np.c_[np.cos(alpha), np.sin(alpha)]
    back = rear[i]+u[:, None]*np.diff(rear, axis=0)[i]
    bend = np.isfinite(radius[i])
    back[bend] = rear[i[bend]]+radius[i[bend], None]*right(fw[i[bend]]-axis[bend])
    poses = np.c_[back-HUBS[2, 0]*axis, axis]
    assert np.allclose(poses[[0, -1]], poses[0], atol=1.e-7, rtol=0.)
    return times, kmh, alpha, poses, s[i]+u*ds[i]


def simplify(xy, fw, poses):
    # Упрощаем две открытые дуги. Дополнительные точки удерживают курс
    # на шве петли после округления границ до микрометра.
    i, j = xy[:, 1].argmin(), poses[:, 1].argmin()
    line = np.vstack([guide(xy[:i+1], poses[:j+1])[:-1], guide(xy[i:], poses[j:])])
    loop = np.vstack([line[0], xy[0]+2.6*fw[0], line[1:-1], xy[-1]-2.6*fw[-1], line[-1]]).round(6)
    assert np.array_equal(loop[0], loop[-1]) and 20 <= len(loop) <= 60
    assert np.min(np.diff(distance(loop))) > 1.
    for v in (loop[1]-loop[0], loop[-1]-loop[-2]):
        assert np.linalg.norm(unit(v)-fw[0]) < 1.e-6
    return loop


def project_loop(loop, points):
    # Независимая проекция на всю ломаную для проверки локального поиска C++.
    p = points[:, :2]
    gap = np.full(len(p), np.inf)
    place = np.zeros(len(p))
    for a, b, start in zip(loop, loop[1:], distance(loop)):
        v = b-a
        t = np.clip((p-a)@v/(v@v), 0., 1.)
        d = np.linalg.norm(p-a-t[:, None]*v, axis=1)
        better = d < gap
        gap[better] = d[better]
        place[better] = start+np.linalg.norm(v)*t[better]
    place[0], place[-1] = 0., distance(loop)[-1]
    assert gap.max() < .24 and np.diff(place).min() > 0.
    return place, gap.max()


def compile_driver(cmd):
    # Со скоростью и координатами проверки опор обходим кольцо дважды.
    # В первом дубле пропускаем метки, чтобы измерить полную ширину окон.
    # Во втором нажимаем на первом кадре после центра каждого окна.
    src = r"""
#include "PosadkaCylinderRun.h"
#include "PosadkaBankYardRoad.h"
#include <cassert>
#include <cstdio>
int main()
{
    namespace X=PosadkaCylinder;
    constexpr auto Fork=PosadkaBankYard::Road::Fork;
    static_assert(Fork.X==X::Home.X && Fork.Y==X::Home.Y);
    for (auto P:X::Road::Loop) std::printf("%.6f %.6f\n",P.X,P.Y);
    int Frames;
    while (std::scanf("%d",&Frames)==1)
    {
        X::Run Wait,Driver;
        X::Order Result;
        X::Point P;
        Wait.Start(1,X::Home);Driver.Start(1,X::Home);
        if (Frames<0)
        {
            for (int I=0;I<-Frames;++I)
            {
                assert(std::scanf("%lf %lf",&P.X,&P.Y)==2);
                Driver.Observe(1./30.,P,27.,false);
            }
            assert(!Driver.Running() && Driver.LastCue==X::Cue::Lost && !Driver.Park(P,Result));
            assert(!Result.Active());
            continue;
        }
        for (int I=0;I<Frames;++I)
        {
            double Dt,Kmh;
            int Press;
            assert(std::scanf("%lf %lf %lf %lf %d",&Dt,&P.X,&P.Y,&Kmh,&Press)==5);
            Wait.Observe(Dt,P,Kmh,false);
            Driver.Observe(Dt,P,Kmh,Press!=0);
            assert(Wait.Running() && Driver.Running() && Wait.S==Driver.S);
            const bool Open=Wait.Framed() && Kmh>=X::Slow && Kmh<=X::Fast;
            if (Press) assert(Open && Driver.LastCue==X::Cue::Kept);
            std::printf("%.9f %d %.9f %d\n",Wait.S,Open ? Wait.Next()+1:0,Wait.Until(),Wait.Next());
        }
        assert(Wait.Seen==7 && Wait.Good==0 && Driver.Good==7);
        assert(Wait.Park(P,Result) && Result.Own==0);
        assert(Driver.Park(P,Result) && Result.Own==7);
    }
}
"""
    subprocess.run([os.environ.get("CXX", "c++"), "-std=c++20", "-O1", "-pipe", "-UNDEBUG",
                    "-Wall", "-Wextra", "-Werror", "-Wshadow", "-pedantic",
                    "-I", HEADER.parent, "-x", "c++", "-", "-o", cmd], input=src, text=True, check=True)


def qte(cmd, line, wrong, poses, times, kmh, place, travel):
    total = distance(line)[-1]
    wanted = total*np.array([.25, .50, .75])
    press = np.searchsorted(place, wanted)
    dt = np.diff(times, prepend=-times[1])
    tap = np.zeros(len(times), int)
    tap[press] = 1
    feed = f"{-len(wrong)}\n"+"".join(f"{x:.10f} {y:.10f}\n" for x, y in wrong)
    feed += f"{len(times)}\n"+"".join(
        f"{h:.10f} {x:.10f} {y:.10f} {speed:.9f} {key}\n"
        for h, (x, y), speed, key in zip(dt, poses[:, :2], kmh, tap))
    found = np.fromstring(subprocess.check_output([cmd], input=feed, text=True), sep=" ")
    assert np.array_equal(found[:line.size].reshape(line.shape), line)
    s, opened, until, current = found[line.size:].reshape(len(times), 4).T
    assert np.isfinite(found).all() and np.abs(place-s).max() < 1.e-6
    assert np.diff(s).min() > 0. and abs(s[-1]-total) < 1.e-6
    frames = [np.count_nonzero(opened == j) for j in (1, 2, 3)]
    assert np.all(opened[press] == [1., 2., 3.]) and min(frames) > 0
    # Сравниваем отсчёт до метки с долей пройденного пути по гладким дугам.
    active = opened > 0.
    ideal = travel[-1]*(current[active]+1.)*.25-travel[active]
    error = np.abs(ideal-until[active]).max()
    late = np.max(np.abs(until[press]))
    assert error < .24 and late < 12.*dt.max()
    return [*frames, round(error, 6), round(late, 6)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("data", type=Path)
    parser.add_argument("out", type=Path)
    parser.add_argument("--ground", type=Path)
    a = parser.parse_args()
    a.out.mkdir(exist_ok=True, parents=True)
    world = json.loads((a.data/"runtime/world.json").read_bytes())
    assert world["vehicles"][3]["body"] == "torp"
    track, wrong = trace([np.array(r)*.01 for r in world["roads"]])
    xy, fw, s = track[:3]
    times, kmh, yaw, poses, travel = playback(*track)
    loop = simplify(xy, fw, poses)
    place, error = project_loop(loop, poses)
    error = max(error, project_loop(loop, xy)[1])
    lane = min(project(line, xy[-1])[0] for line in lanes(a.data/"runtime/traffic.bin"))
    _, gap, wheels = checks(a.data, world, a.ground, np.vstack([np.c_[xy, fw], poses]))
    assert lane > 1.9 and np.abs(np.diff(wheels[:len(xy)], axis=0)).max() < .05
    rows = []
    with TemporaryDirectory() as temp:
        cmd = Path(temp)/"CylinderObserve"
        compile_driver(cmd)
        for hz in (30, 60, 120):
            k = np.r_[np.arange(0, len(times)-1, 120//hz), len(times)-1]
            assert np.diff(times[k]).max() <= 1./hz+1.e-7
            assert np.abs(np.diff(yaw[k])).max() < .73/hz
            assert np.linalg.norm(np.diff(poses[k, :2], axis=0), axis=1).max() <= 40./3.6/hz+1.e-6
            dh = 1000.*np.abs(np.diff(wheels[len(xy)+k], axis=0)).max()
            assert dh < 50.
            windows = qte(cmd, loop, wrong, poses[k], times[k], kmh[k], place[k], travel[k])
            rows.append([hz, len(k), len(xy), 4*(len(k)+len(xy)), *np.round(
                [s[-1], distance(loop)[-1], times[-1], kmh[k].max(), dh, gap.min(), lane, error], 6), *windows])
    table(a.out/"cylinder-road.csv", "hz poses nodes contacts metres guide_m seconds max_kph wheel_mm "
          "gap_m lane_m guide_error_m qte1_frames qte2_frames qte3_frames qte_error_m press_error_m", rows)


if __name__ == "__main__":
    main()
