"""№34. Из ЦРБ к Роме мимо дома или с остановкой у пепелища.
  python3 -B Tests/HomeRoad.py Content/PosadkaData Saved/Home --ground Saved/TrafficGround
Из unreal/ после RestoreData. Координаты в метрах UE, углы в радианах.
Статическая сцена P35M. © Участники OpenStreetMap, ODbL 1.0.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import numpy as np

from CafeRoute import drive, project as closest, right, unit
from CheckoutRoad import motion
from DawnRoad import HEADER, checks, sites
from DebtRoute import chain
from DitchRoute import distance, lanes
from GateRoute import table
from RiverRoute import clear, height, site
from StationRoad import HUBS, project


def targets(roads, poi, osm, out):
    # Из №33 машина у ЦРБ уже стоит носом на север, противоположно №28.
    ward, direction = next(sites(roads, poi))[1:]
    f = unit(roads[247][-3]-roads[247][-2])
    ash = poi["дом"]+9*f+1.5*right(f)

    # Вымышленный двор. Выбираем реальное здание, не закрепляем за ним адрес.
    house, = [np.array([s, -e]) for e, s, *_ in osm["B"] if s == 221.9 and e == -627.3]
    a, b = roads[247][2:0:-1]
    g = unit(b-a)
    roma = closest(house, a, b)-4*g-1.25*right(g)
    stops = {"Start": (ward, -direction), "Ash": (ash, f), "Roma": (roma, g)}
    source = r"""
#include "PosadkaHomeRun.h"
#include <cassert>
#include "PosadkaSmoke.h"
#include <cstdio>
int main()
{
    using namespace PosadkaHome::Road;
    constexpr auto Start=PosadkaDawn::Road::Start;
    static_assert(Ash.X==PosadkaSmoke::PullIn.X && Ash.Y==PosadkaSmoke::PullIn.Y);
    for (int call:{1,2,3}) for (int fired:{0,1,2})
    {
        PosadkaHome::Reading book;
        book.Page=34;
        book.Choice[19]=call;
        PosadkaHome::Drive trip;
        trip.Fired=fired;
        const auto p=trip.Target(book);
        const auto stop=call==1 || fired ? Roma:Ash;
        assert(stop.X==p.X && stop.Y==p.Y && trip.Distance(book,p.X,p.Y)==0.);
        for (double sign:{-1.,1.})
        {
            assert(trip.Distance(book,p.X+sign*(Radius-.01),p.Y)<Radius);
            assert(trip.Distance(book,p.X,p.Y+sign*(Radius+.01))>Radius);
        }
    }
    std::printf("%.9f %.9f %.9f %.9f %.9f %.9f %.9f\n",
                Start.X,Start.Y,Ash.X,Ash.Y,Roma.X,Roma.Y,Radius);
}
"""
    with TemporaryDirectory(dir=out) as folder:
        binary = Path(folder)/"ReadHome"
        subprocess.run([os.environ.get("CXX", "c++"), "-std=c++20", "-I", HEADER.parent,
                        "-x", "c++", "-", "-o", binary], input=source, text=True, check=True)
        values = np.fromstring(subprocess.check_output([binary], text=True), sep=" ")
    assert values[-1] == 2.20
    assert np.allclose(values[:-1].reshape(3, 2), [p for p, _ in stops.values()], rtol=0., atol=1.e-6)
    return stops, values[-1]


def route(roads, poi, stops):
    # Съезд от стоянки №33 на путь №19. После калитки продолжаем по
    # гравию, переходим на левую обочину у двора. Ведём заднюю ось.
    start, axis = stops["Start"]
    ash, f = stops["Ash"]
    roma, g = stops["Roma"]
    main = chain(roads, [-73, -72, -71, -70, -296, -69, -60, -61, -63, -13, -12, -11, -33])
    assert np.array_equal(main[0], roads[113][1]) and np.array_equal(main[-1], roads[247][-1])
    main[np.all(main == roads[60][0], axis=1)] += (1.1, 1.4)

    def gate(x, y):
        return poi["дом"]+x*f+y*right(f)

    first = start+HUBS[2, 0]*axis
    last = roma+HUBS[2, 0]*g
    nodes = [first, first+5*axis, poi["црб"]+16*axis, *main, gate(0., -.7), gate(4., .15),
             gate(6.8, 1.5), ash+HUBS[2, 0]*f, gate(13., 1.5), *roads[247][3:1:-1], last-9*g, last]
    rear, front = np.array(list(drive(nodes))).transpose(1, 0, 2)
    poses = np.c_[rear-HUBS[2, 0]*front, front]
    # На одной прямой скругление между соседними узлами даёт дубль.
    return poses[np.r_[True, np.linalg.norm(np.diff(poses[:, :2], axis=0), axis=1)>1.e-5]]


def arrivals(data, world, roads, stops, radius):
    traffic = list(lanes(data/"runtime/traffic.bin"))
    parked, rows = [], []
    for name, (p, f) in stops.items():
        edge = 113 if name == "Start" else 247
        lane = min(project(line, p)[0] for line in traffic)
        other = min(project(line, p)[0] for i, line in enumerate(roads) if i != edge)
        assert lane > 100. and other > 25.
        assert min(np.linalg.norm(q-p) for k, (q, _) in stops.items() if k != name) > 2*radius
        terrain, scene = site(data, world, p)
        trial = []
        for shift in (0., -radius, radius, -.5*radius, .5*radius):
            for angle in np.radians([0., -6., 6.]):
                facing = np.cos(angle)*f+np.sin(angle)*right(f)
                for side in ([0.] if abs(shift) == radius else [0., -.12, .12]):
                    q = p+shift*f+side*right(f)
                    assert np.linalg.norm(q-p) <= radius+1.e-6
                    trial.append(np.r_[q, facing])
                    # Точки выхода «Торпеды» как в SmokeRoute.yard.
                    for door in (q+.08*facing-1.485*right(facing), q-.65*facing+1.60*right(facing)):
                        clear(scene, door, facing, height(terrain, door)+.04, (.39, .39, .93))
        parked.append(trial)
        rows.append([name, edge, *np.round([*p, np.arctan2(*f[::-1]), lane, other], 6), len(trial), 2*len(trial)])
    return np.array(parked), rows


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("data", type=Path)
    cli.add_argument("out", type=Path)
    cli.add_argument("--ground", type=Path, required=True)
    args = cli.parse_args()
    data, out = args.data, args.out
    out.mkdir(exist_ok=True, parents=True)
    world = json.loads((data/"runtime/world.json").read_bytes())
    osm = json.loads((data/"osm.json").read_bytes())
    car = world["vehicles"][3]
    assert car["body"] == "torp" and "localOverride" not in car
    roads = [np.array(r)*.01 for r in world["roads"]]
    poi = {p["id"]: np.array(p["position"][:2])*.01 for p in world["poi"]}
    stops, radius = targets(roads, poi, osm, out)
    parked, names = arrivals(data, world, roads, stops, radius)
    poses = route(roads, poi, stops)
    n = len(poses)
    xy, fw = poses[:, :2], poses[:, 2:]
    ash = np.linalg.norm(xy-stops["Ash"][0], axis=1).argmin()
    assert np.allclose(poses[[0, ash, -1]], parked[:, 0], atol=1.e-6, rtol=0.)
    samples = np.vstack([poses, parked[:, 1:].reshape(-1, 4)])
    z, gap, wheels = checks(data, world, args.ground, samples)
    for row, center, ids in zip(names, (0, ash, n-1), np.split(np.arange(n, len(samples)), 3)):
        row.append(round(gap[np.r_[center, ids]].min(), 4))
    table(out/"home-stops.csv", "stop road x_m y_m yaw_rad lane_m other_road_m parked_poses exits building_gap_m", names)
    s = distance(xy)
    yaw = np.unwrap(np.arctan2(fw[:, 1], fw[:, 0]))
    assert np.diff(s).max() < .26 and np.abs(np.diff(yaw)).max() < .06
    gear = np.sign(np.sum(np.diff(xy, axis=0)*fw[:-1], axis=1))
    assert (gear == 1.).all()
    step = np.abs(np.diff(wheels[:n], axis=0)).max(axis=0)*1000.
    assert np.all(step < 50.)

    # Один переулок, но зависящие от звонка №19 условия торможения.
    # motion из №33 повторно проверяет каждый участок на 30/60/120 Гц.
    speeds, rows = [], []
    for via in (False, True):
        halts = [0, ash, n-1] if via else [0, n-1]
        v, duration = motion(s, yaw, gear, halts)
        assert np.array_equal(np.flatnonzero(v == 0.), halts)
        speeds.append(v)
        rows.append(["via_ash" if via else "direct", int(via), *np.round([s[ash], s[-1]-s[ash], s[-1]], 3),
                     round(v[ash], 2), round(duration, 3), n, 4*n, round(gap[:n].min(), 4), *np.round(step, 2)])
    table(out/"home-road.csv", "plan stop_at_ash to_ash_m to_roma_m total_m ash_kph moving_s poses contacts "
          "building_gap_m max_fl_mm max_fr_mm max_rl_mm max_rr_mm", rows)
    keep = np.unique(np.r_[0:ash:24, ash-90:n:3, ash, n-1, np.flatnonzero(abs(np.diff(yaw))>.02)])
    trace = [[*np.round([s[i], *xy[i], z[i, 0], yaw[i]], 6), round(speeds[0][i], 2), round(speeds[1][i], 2)]
             for i in keep]
    table(out/"home-path.csv", "arc_m x_m y_m z_m yaw_rad direct_kph via_ash_kph", trace)
    print(f"HomeRoad: {s[-1]:.3f} m, gate {s[ash]:.3f} m, min building gap {gap[:n].min():.3f} m, "
          f"wheel steps mm {np.round(step, 2)}, {2*parked.shape[0]*parked.shape[1]} door checks")
    draw(out/"home-road.svg", roads, osm, xy, s, ash, speeds)


def draw(file, roads, osm, xy, s, ash, speeds):
    white, dim, mint, gold = "#f2f4ee", "#b1c7d4", "#6de5c3", "#ffbe6b"
    svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="1120" height="730" viewBox="0 0 1120 730">',
           '<title>Не глуши. Два плана возвращения Читырки в Харовске</title>',
           '<rect width="1120" height="730" fill="#0a1520"/>',
           '<g font-family="DejaVu Sans, sans-serif" fill="#f2f4ee" stroke-linejoin="round" stroke-linecap="round">']

    def text(x, y, value, size=16, color=white, weight=400, anchor="start"):
        svg.append(f'<text x="{x}" y="{y}" font-size="{size}" fill="{color}" font-weight="{weight}" '
                   f'text-anchor="{anchor}">{value}</text>')

    def line(points, color, width, dash=""):
        path = " ".join(f"{x:.1f},{y:.1f}" for x, y in points)
        dashed = f' stroke-dasharray="{dash}"' if dash else ""
        svg.append(f'<polyline points="{path}" stroke="{color}" stroke-width="{width}"{dashed} fill="none"/>')

    def dot(p, color):
        x, y = p
        svg.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="6" fill="{color}" stroke="#0a1520" stroke-width="2"/>')

    def panel(name, box, offset, scale, zoom=False):
        x, y, w, h = box
        rect = f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="8" fill="#182b3b"/>'
        svg.append(f'<defs><clipPath id="{name}">{rect}</clipPath></defs><g clip-path="url(#{name})">{rect}')

        def project_xy(points):
            return offset+points[..., ::-1]*(-scale, scale)

        x0, y0 = offset
        if zoom:
            for e, south, a, b, angle in osm["B"]:
                if abs(x0+e*scale-x-w/2) > w or abs(y0+south*scale-y-h/2) > h:
                    continue
                u, v = np.sin(angle), np.cos(angle)
                corners = np.array([[-1, -1], [-1, 1], [1, 1], [1, -1]])*[a/2, b/2]
                pts = project_xy([south, -e]+corners@np.array([[-u, -v], [v, -u]]))
                path = " ".join(f"{px:.1f},{py:.1f}" for px, py in pts)
                svg.append(f'<polygon points="{path}" fill="#304a5a" stroke="#5d7386"/>')
        for road in roads:
            points = project_xy(road)
            if (points.max(0) > [x-10, y-10]).all() and (points.min(0) < [x+w+10, y+h+10]).all():
                line(points, "#40596c", 16 if zoom else 3)
        keep = np.unique(np.r_[max(ash-146, 0):len(xy):3, ash, len(xy)-1])
        if not zoom:
            keep = np.r_[np.arange(0, ash-146, 7), keep]
        path = project_xy(xy[keep])
        line(path, "#0a1520", 8)
        line(path, mint, 4)
        p0, p1, p2 = project_xy(xy[[0, ash, -1]])
        for point, color in ((p0, white), (p1, gold), (p2, mint)):
            dot(point, color)
        return p0, p1, p2

    text(22, 44, "34    /    Не глуши", 27, white, 700)
    text(22, 74, "Возвращение Читырки    ·    от ЦРБ к дому Ромы", 18, dim)
    text(1098, 48, f"{s[-1]:.1f} м".replace(".", ","), 26, mint, 700, "end")
    text(1098, 74, "один переулок, две версии поездки", 16, dim, 400, "end")
    # На обеих картах север вверху. Локальные оси +X на юг, +Y на запад.
    panel("city", (22, 94, 754, 392), np.array([364, 345]), .49)
    text(734, 247, "ЦРБ", 18, white, 700, "end")
    text(132, 422, "Переулок", 17, white, 700)
    text(43, 130, "↑ С", 18, white, 700)
    line([(611, 458), (709, 458)], white, 3)
    text(660, 445, "200 м", anchor="middle")
    svg.append("</g>")
    _, gate, home = panel("lane", (790, 94, 308, 392), np.array([944+589*3.45, 296-212*3.45]), 3.45, True)
    svg.append("</g>")
    text(806, 126, "Переулок", 20, white, 700)
    text(959, 125, f"{s[-1]-s[ash]:.2f} м".replace(".", ","), 18, dim, 700)
    line([home-[0, 9], (home[0], 237)], mint, 2)
    text(806, 226, "Двор Ромы", 16, mint, 700)
    line([gate+[0, 9], (gate[0], 353)], gold, 2)
    text(1038, 356, "Пепелище", 16, gold, 700, "end")
    text(806, 447, "Если звонили Роме в №19,", color=dim)
    text(806, 469, "езжайте прямо во двор.", color=dim)

    # Увеличенная часть графика, последние 80 м до двора.
    text(22, 526, "Скорость за 80 м до финиша", 20, white, 700)
    for x, color, words, dash in [(433, mint, "Мимо дома", ""), (654, gold, "С остановкой у калитки", "5 5")]:
        line([(x, 520), (x+40, 520)], color, 3, dash)
        text(x+50, 526, words, color=color)
    left = s[-1]-80
    x = 78+(s-left)*12.5
    ids = np.flatnonzero(s>=left)
    line([(x[ash], 586), (x[ash], 663)], dim, 1, "3 5")
    for k in [0, 20, 40]:
        y = 660-2.6*k
        line([(78, y), (1078, y)], "#354e61", 1)
        text(64, y+5, str(k), 14, dim, anchor="end")
    text(24, 546, "км/ч", 13, dim)
    for values, color, dash in zip(speeds, (mint, gold), ("", "5 6")):
        pos = np.c_[x, 660-values*2.6]
        line(pos[ids], color, 3, dash)
        dot(pos[ash], color)
    text(x[ash], 577, f"{speeds[0][ash]:.2f} / 0".replace(".", ","), 15, white, 700, "middle")
    text(78, 684, "−80 м", 14, dim)
    text(x[ash], 684, "Калитка", 14, gold, 700, "middle")
    text(1078, 684, "Двор Ромы", 14, mint, 700, "end")
    text(22, 714, "Статическая проверка по P35M, без UE и потока машин. Скорость расчётная.", 14, dim)
    text(1098, 714, "© Участники OpenStreetMap, ODbL 1.0", 14, dim, anchor="end")
    svg.append("</g></svg>")
    file.write_text("\n".join(svg)+"\n", encoding="utf-8")


if __name__ == "__main__":
    main()
