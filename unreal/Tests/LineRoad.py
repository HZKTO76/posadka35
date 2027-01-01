"""№81. От ДК за гаражи по Энергетиков, кварталом дворов или через бокс.
  python3 -B Tests/LineRoad.py Content/PosadkaData Saved/Line [--ground Saved/TrafficGround]
Проверка P35M штатной Читыркой. Кинематика в метрах UE без динамического
потока. Непрерывные проезды track*.csv служат входом для отдельной проверки
ДПС с собственными остановками. Дороги © участники OpenStreetMap, ODbL 1.0.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import numpy as np
from BankYardRoad import path, playback
from CafeRoute import drive, right, unit
from DawnRoad import HEADER, checks
from DebtRoute import chain
from DitchRoute import lanes
from FreightRoute import bypass
from GateRoute import table
from ReelRoad import drive_to_hall
from RiverRoute import clear, height
from SpoolRoad import map_line
from StationRoad import HUBS, project, triangles
from WestRoute import around


def course(roads, dk, pick):
    start, f = list(drive_to_hall(roads, dk))[-1]
    # Выезд со стоянки №80, без перестановки оси или смены курса.
    ids = ([-20, -21, -22, -23], [-20, -115, 131, -122, -22, -23],
           [-20, -21, -121, -109, 111, -23])[pick-1]
    main = chain(roads, ids)
    line = bypass([start, start+7*f, start+31*f+3.96*right(f), *main[2:]], ("R", "B", "A")[pick-1])
    nodes = []
    for a, b in zip(line, line[1:]):
        nodes.append(a)
        # Оставляем швы P35M между колёсами. На первой ветке тот же
        # шов у Y = -1380 объезжаем через карман для смены водителя.
        if pick != 1:
            for y, move in ((-1350., 0.), (-1371., 1.04), (-1390., 1.04), (-1413., 0.)):
                if b[1] < y < a[1]:
                    nodes.append(a+(b-a)*((y-a[1])/(b[1]-a[1]))-[move, 0.])
        if pick == 2 and np.array_equal(a, roads[131][0]):
            for y, move in [(-772., 0.), (-797., -1.5), (-811., -1.5), (-839., 0.)]:
                nodes.append(a+(b-a)*((y-a[1])/(b[1]-a[1]))+[move, 0.])
        if pick == 2 and np.array_equal(b, roads[122][0]):
            for x, move in [(166., 0.), (141., 1.5), (127., 1.5), (106., 0.)]:
                nodes.append(a+(b-a)*((x-a[0])/(b[0]-a[0]))+[0., move])
        if (pick == 1 and np.array_equal(a, roads[23][1])) or (pick == 2 and np.array_equal(a, roads[131][0])):
            d = unit(b-a)
            p = a+(82. if pick == 1 else 156.)*d
            gate = p+(4.15 if pick == 1 else 3.92)*right(d)
            nodes.extend([p-36*d, gate-10*d, gate, gate+10*d, p+36*d])
    assert np.array_equal(line[-1], roads[151][0])
    nodes.append(line[-1])
    if pick == 3:
        # Начало левой колеи боксов №10. Уходим до столба у X=32.
        gate = np.array([54., -1466.82])
        nodes.extend([[84.3, gate[1]], [50., gate[1]], [34., -1460.9]])
    nodes.append(roads[151][1])
    d = unit(roads[151][2]-roads[151][1])
    stop = roads[151][1]+59.*d+4.1*right(d)
    nodes.extend([stop-25*d-4.1*right(d), stop-4*d, stop+HUBS[2, 0]*d])
    track = path(drive(np.array(nodes)))
    assert np.allclose(track[0][-1], stop, atol=1.e-7, rtol=0.)
    return track, gate


def compile_guide(cmd):
    source = r"""
#include "PosadkaLineup.h"
#include "PosadkaLineRun.h"
#include <cassert>
#include <cstdio>
int main()
{
    namespace X=PosadkaLine;
    static_assert(X::Route(0).empty() && X::Route(4).empty() && X::Radius==2.2);
    constexpr auto car=PosadkaLineup::Layout(PosadkaLineup::Torp);
    std::printf("%.9f %.9f\n",car.TrafficLength,car.TrafficWidth);
    int pick;
    if (std::scanf("%d",&pick)!=1) return 2;
    std::printf("%zu\n",X::Route(pick).size());
    for (auto p:{X::Start,X::Turn(pick),X::Gate(pick),X::Venue})
        std::printf("%.9f %.9f\n",p.X,p.Y);
    for (auto p:X::Route(pick)) std::printf("%.9f %.9f\n",p.X,p.Y);
    // Дублируем смену цели при попадании в каждую зону. Между
    // касаниями расстояние в HUD должно убывать, стрелка смотреть
    // на дорогу впереди. Погоня и контроль действий проверяются отдельно.
    X::Order order;
    order.Pick=pick;
    X::Run run;
    run.Live=true;
    double x,y,fx,fy;
    double remaining=1.e6;
    while (std::scanf("%lf %lf %lf %lf",&x,&y,&fx,&fy)==4)
    {
        const X::Node here{x,y};
        if (!run.Turned && X::Gap(here,X::Turn(pick))<=X::ForkRange)
        {
            run.Turned=order.Started=true;
            remaining=1.e6;
        }
        if (run.Turned && !order.Past() && X::Gap(here,X::Gate(pick))<=(pick==3 ? X::Radius:X::StopRange))
        {
            order.Result=pick==1 ? X::Pass::Early:pick==2 ? X::Pass::Clean:X::Pass::Box;
            remaining=1.e6;
        }
        const auto aim=X::Directions(run,order,here);
        assert(aim.Metres<=remaining+.001);
        if (aim.Metres>X::Radius)
            assert((aim.Ahead.X-x)*fx+(aim.Ahead.Y-y)*fy>0.);
        remaining=aim.Metres;
        for (double side:{0.,-1.,1.})
        {
            const double a=x-side*fy,b=y+side*fx;
            const auto h=X::Guide(pick,a,b,fx,fy);
            std::printf("%.9f %.9f %d %d\n",h.Metres,h.Angle,h.OnRoute,X::Distance(a,b)<=X::Radius);
        }
    }
    assert(order.Through() && remaining<.001);
}
"""
    subprocess.run([os.environ.get("CXX", "c++"), "-std=c++20", "-O1", "-pipe", "-I", HEADER.parent,
                    "-x", "c++", "-", "-o", cmd], input=source, text=True, check=True)


def navigation(cmd, pick, poses, xy, gate):
    feed = f"{pick}\n"+"".join(f"{x:.9f} {y:.9f} {fx:.9f} {fy:.9f}\n" for x, y, fx, fy in poses)
    found = np.fromstring(subprocess.check_output([cmd], input=feed, text=True), sep=" ")
    assert np.isfinite(found).all()
    size, count, keys = found[:2], int(found[2]), found[3:11].reshape(4, 2)
    line = found[11:11+2*count].reshape(-1, 2)
    assert np.allclose(keys[[0, 2, 3]], [xy[0], gate, xy[-1]], atol=1.e-6, rtol=0.)
    # Сверяем упрощённую кривую и обе дополнительные отметки на ней.
    base, _ = map_line(xy, poses)
    assert 0 <= count-len(base) <= 2
    for ref in (keys, base):
        pos = [np.flatnonzero((line == p).all(1)).item() for p in ref]
        assert pos[0] == 0 and pos[-1] == count-1 and np.min(np.diff(pos)) > 0
    assert np.linalg.norm(keys[1]-keys[0]) > 60.
    result = found[11+2*count:].reshape(len(poses), 3, 4)
    near = result[:, :, 3].astype(bool)
    assert not near[0].any() and near[-1].all() and (np.diff(near, axis=0).sum(axis=0) == 1).all()
    assert result[:, :, 2][~near].all()
    assert (np.diff(result[~near[:, 0], 0, 0]) <= .001).all()
    angle = np.degrees(result[:, :, 1])
    assert np.abs(angle[~near]).max() < 90.
    error = np.full(len(poses), np.inf)
    for a, b in zip(line, line[1:]):
        d = b-a
        along = np.clip(((poses[:, :2]-a)@d)/(d@d), 0., 1.)
        error = np.minimum(error, np.linalg.norm(poses[:, :2]-a-along[:, None]*d, axis=1))
    assert error.max() <= .4
    return size, keys, count, angle, near, error


def park(data, world, p, f, length, width):
    # На окраине попадаются плитки без поля декора. Собираем геометрию
    # из доступных слоёв всех соседних плиток, включая деревья.
    tiles = [t for t in world["tiles"] if t["mesh"] and np.linalg.norm(np.array(t["center"][:2])*.01-p) < 350.]
    bounds = np.array([p-9., p+9.])
    surfaces, _ = triangles(data/"meshes", tiles, bounds)
    terrain = np.array([tri for _, tri in surfaces])
    blocks = []
    for tri, _ in around(data, tiles, p[None]):
        keep = ((tri.max(1)[:, :2] >= bounds[0]) & (tri.min(1)[:, :2] <= bounds[1])).all(1)
        if keep.any():
            blocks.append(tri[keep])
    scene = np.concatenate(blocks)
    traffic = list(lanes(data/"runtime/traffic.bin"))
    parked, gaps = [], []
    for shift in (0., -2.18, 2.18, -1., 1.):
        for side in (0., -.03, .03):
            q = p+shift*f+side*right(f)
            assert np.linalg.norm(q-p) < 2.2
            for angle in np.radians([0., -1.5, 1.5]):
                axis = f*np.cos(angle)+right(f)*np.sin(angle)
                corners = [q+i*length*axis+j*width*right(axis) for i in [-1, 1] for j in [-1, 1]]
                gap = min(project(line, corner)[0] for line in traffic for corner in corners)-.95
                assert gap > .20, (p, gap)
                for door in (q+.08*axis-1.485*right(axis), q-.65*axis+1.60*right(axis)):
                    clear(scene, door, axis, height(terrain, door)+.04, (.39, .39, .93))
                gaps.append(gap)
                parked.append(np.r_[q, axis])
    return np.array(parked), min(gaps)


def verify(args, cmd, world, roads, dk, pick):
    track, gate = course(roads, dk, pick)
    xy, fw, s, _, radius = track[:5]
    times, speed, yaw, poses = playback("Line", *track)
    size, keys, count, angle, near, error = navigation(cmd, pick, poses, xy, gate)
    delta = np.linalg.norm(poses[:, None, :2]-keys[None], axis=2)
    turn, hit = delta.argmin(0)[1:3]
    assert delta[turn, 1] < .45 and delta[hit, 2] < .1
    mid, mid_gap = park(args.data, world, gate, poses[hit, 2:], *size)
    end, end_gap = park(args.data, world, xy[-1], fw[-1], *size)
    samples = np.vstack([np.c_[xy, fw], poses, mid, end])
    _, gap, levels = checks(args.data, world, args.ground, samples)
    n = len(xy)
    assert np.abs(np.diff(levels[:n], axis=0)).max() < .05
    rows = []
    for hz in (30, 60, 120):
        k = np.r_[np.arange(0, len(times)-1, 120//hz), len(times)-1]
        assert np.diff(times[k]).max() <= 1./hz+1.e-7
        assert np.abs(np.diff(yaw[k])).max() <= .73/hz
        assert np.linalg.norm(np.diff(poses[k, :2], axis=0), axis=1).max() <= 50./3.6/hz+1.e-6
        step = np.abs(np.diff(levels[n+k], axis=0)).max()*1000.
        assert step < 50., step
        entered = []
        for i, r in enumerate((2.2, 12., 9. if pick != 3 else 2.2, 2.2)):
            inside = np.flatnonzero(delta[k, i] <= r)
            assert len(inside) and (len(inside) == 1 or np.diff(inside).max() == 1)
            if entered:
                assert inside[0] > entered[-1][-1]
            entered.append(inside)
        elapsed = times[k[entered[2][0]]]-times[k[entered[1][0]]]
        if pick == 1:
            assert elapsed < 60.
        visible = angle[k, 0][~near[k, 0]]
        rows.append([pick, hz, len(k), n, len(mid)+len(end), 4*(n+len(k)+len(mid)+len(end)), count, *np.round([
            s[-1], times[-1], elapsed, speed[k].max()*3.6, np.abs(radius).min(), step,
            gap.min(), mid_gap, end_gap, error[k].max(), np.abs(visible).max(),
            np.abs(np.diff(visible)).max(), np.abs(angle[k][~near[k]]).max()], 6)])
        print(f"LineRoad: {pick}, {hz} Hz, {len(k)} frames, {s[-1]:.3f} m, step {step:.2f} mm")
    np.savetxt(args.out/f"track{pick}.csv", np.c_[times, poses[:, :2], speed, yaw],
               fmt="%.8f", delimiter=",", header="t,x,y,speed,heading", comments="")
    return rows


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("data", type=Path)
    cli.add_argument("out", type=Path)
    cli.add_argument("--ground", type=Path)
    args = cli.parse_args()
    args.out.mkdir(exist_ok=True, parents=True)
    world = json.loads((args.data/"runtime/world.json").read_bytes())
    assert world["vehicles"][3]["body"] == "torp" and "localOverride" not in world["vehicles"][3]
    roads = [np.array(r)*.01 for r in world["roads"]]
    dk = next(np.array(p["position"][:2])*.01 for p in world["poi"] if p["id"] == "дк")
    rows = []
    with TemporaryDirectory() as tmp:
        cmd = Path(tmp)/"LineGuide"
        compile_guide(cmd)
        for pick in (1, 2, 3):
            rows.extend(verify(args, cmd, world, roads, dk, pick))
    table(args.out/"line-road.csv", "pick hz poses nodes parked contacts map_nodes metres seconds turn_gate_s max_kph "
          "radius_m road_mm gap_m gate_gap_m parking_gap_m deviation_m arrow_deg arrow_step_deg offset_deg", rows)


if __name__ == "__main__":
    main()
