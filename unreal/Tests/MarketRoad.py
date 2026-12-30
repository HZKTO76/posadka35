"""№38 «По чеку». От вокзала к сюжетным рядам на Базарной.
  python3 -B Tests/MarketRoad.py Content/PosadkaData Saved/Market --ground Saved/TrafficGround
После RestoreData. UE в метрах и радианах. Кинематическая проверка вне UE.
Узел 192 из Docs/Handoff/Kharovsk/Junctions.csv. Рынок и лавка вымышлены.
Дорожная сеть © Участники OpenStreetMap, ODbL 1.0.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import numpy as np

from CafeRoute import drive, project, right, unit
from CheckoutRoad import motion
from DawnRoad import HEADER, checks
from DebtRoute import chain
from DitchRoute import distance, lanes
from GateRoute import BAY, table
from RiverRoute import clear, height, site
from StationRoad import HUBS, project as nearest


def verify(out, end):
    source = r"""
#include "PosadkaMarketRoad.h"
#include <cstdio>
int main()
{
    using namespace PosadkaMarket::Road;
    constexpr auto start=PosadkaWarm::Road::Bay;
    std::printf("%.9f %.9f %.9f %.9f %.9f\n",start.X,start.Y,Bay.X,Bay.Y,Radius);
}
"""
    with TemporaryDirectory(dir=out) as folder:
        binary = Path(folder)/"ReadMarket"
        subprocess.run([os.environ.get("CXX", "c++"), "-std=c++20", "-I", HEADER.parent,
                        "-x", "c++", "-", "-o", binary], input=source, text=True, check=True)
        values = np.fromstring(subprocess.check_output([binary], text=True), sep=" ")
    assert values[-1] == 2.2 and np.allclose(values[:-1], np.r_[BAY, end], atol=1.e-6, rtol=0.)
    return values[2:4], values[-1]


def route(roads, poi, osm):
    # Продолжение №37. Сохраняем дробные координаты центра и направление
    # последнего прямого отрезка WarmRoad.route, без привязки к округлённой метке.
    station = roads[46]
    f = unit(station[1]-station[2])
    start = project(poi["привокзал"], *station[1:3])+16*f+6.35*right(f)
    assert np.linalg.norm(start-BAY) < .01

    # От Ленина по Калинина к площади. Узел Октябрьской / Базарной
    # проверяется до скругления. Узел Ленина смещён как в GateRoute.
    main = chain(roads, [12, 13, 63, 61, 93, 88])
    east, south = osm["N"][192]
    assert np.array_equal(main[0], station[0])
    assert np.array_equal(main[-4], roads[60][0])
    assert np.allclose(main[-1], [south, -east], atol=1.e-8, rtol=0.) and np.array_equal(main[-1], roads[14][-1])
    main[-4] += [1.1, 1.4]
    a, b = roads[14][-2:-4:-1]
    g = unit(b-a)
    stop = a+1.1*g+2.3*right(g)
    points = [start+HUBS[2, 0]*f, start+6*f, station[1], *main,
              stop-4.1*g, stop+HUBS[2, 0]*g]
    rear, fw = np.array(list(drive(points))).transpose(1, 0, 2)
    poses = np.c_[rear-HUBS[2, 0]*fw, fw]
    assert np.allclose(poses[[0, -1]], [np.r_[start, f], np.r_[stop, g]], atol=1.e-8, rtol=0.)
    return poses


def arrivals(data, world, traffic, bay, f, radius):
    # Радиус по метке UE. Центр, промежуточное кольцо и край зоны,
    # включая крайние поперечные смещения. Для каждой позы оба выхода.
    terrain, scene = site(data, world, bay)
    parked, rows = [], []
    for r, count in ((0., 1), (.5*radius, 12), (radius, 24)):
        for angle in np.arange(count)*(2*np.pi/count):
            along, side = r*np.cos(angle), r*np.sin(angle)
            q = bay+along*f+side*right(f)
            lane = min(nearest(line, q)[0] for line in traffic)
            assert lane > 4.5
            for yaw in np.radians([0., -6., 6.]):
                axis = f*np.cos(yaw)+right(f)*np.sin(yaw)
                parked.append(np.r_[q, axis])
                for door in (q+.08*axis-1.485*right(axis), q-.65*axis+1.60*right(axis)):
                    clear(scene, door, axis, height(terrain, door)+.04, (.39, .39, .93))
                rows.append(np.round([*q, np.arctan2(*axis[::-1]), along, side, lane], 6))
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
    poses = route(roads, poi, osm)
    xy, fw = poses[:, :2], poses[:, 2:]
    bay, radius = verify(out, xy[-1])
    yaw = np.unwrap(np.arctan2(fw[:, 1], fw[:, 0]))
    s = distance(xy)
    n = len(poses)
    assert np.diff(s).max() < .26 and np.abs(np.diff(yaw)).max() < .06
    gear = np.sign(np.sum(np.diff(xy, axis=0)*fw[:-1], axis=1))
    assert (gear == 1.).all()
    speed, duration = motion(s, yaw, gear, [0, n-1])  # 30/60/120 Гц.
    assert np.array_equal(np.flatnonzero(speed == 0.), [0, n-1])
    inside = np.linalg.norm(xy-bay, axis=1) <= radius
    assert inside[-1] and not inside[0] and np.count_nonzero(inside[1:] != inside[:-1]) == 1

    # У привокзальной парковки асфальт (63), здесь грунтовый проезд (75)
    # и обочина (78). Опору всех четырёх колёс проверяет checks ниже.
    traffic = list(lanes(data/"runtime/traffic.bin"))
    lane = min(nearest(line, bay)[0] for line in traffic)
    parked, stops = arrivals(data, world, traffic, bay, fw[-1], radius)
    z, gap, wheels = checks(data, world, args.ground, np.vstack([poses, parked]))
    step = np.abs(np.diff(wheels[:n], axis=0)).max(axis=0)*1000.
    assert np.all(step < 50.)
    table(out/"market-stops.csv", "x_m y_m yaw_rad along_m right_m lane_m building_gap_m",
          [[*row, round(d, 4)] for row, d in zip(stops, gap[n:])])
    table(out/"market-road.csv", "total_m moving_s building_gap_m lane_m poses contacts parking_poses exits "
          "max_fl_mm max_fr_mm max_rl_mm max_rr_mm", [[*np.round([s[-1], duration, gap[:n].min(), lane], 4),
          n, 4*n, len(stops), 2*len(stops), *np.round(step, 2)]])
    keep = np.unique(np.r_[0:n:20, n-1, np.flatnonzero(abs(np.diff(yaw))>.02)])
    trace = np.c_[s, xy, z[:n, 0], yaw, speed]
    table(out/"market-path.csv", "arc_m x_m y_m z_m yaw_rad speed_kph", np.round(trace[keep], 6))
    print(f"MarketRoad: {s[-1]:.3f} m, {duration:.3f} s, gap {gap[:n].min():.3f} m, "
          f"max step {step.max():.2f} mm, {len(stops)} parked, {2*len(stops)} exits")
    draw(out/"market-road.svg", roads, traffic, xy, parked, s, speed, duration, lane)


def draw(file, roads, traffic, xy, parked, s, speed, duration, lane):
    white, mint, amber, dim = "#f4f7fa", "#64e4c2", "#ffc773", "#aec4d3"
    svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="1080" height="660" viewBox="0 0 1080 660">',
           '<title>По чеку. От вокзала на Базарную</title><rect width="1080" height="660" fill="#091722"/>',
           '<g font-family="DejaVu Sans, sans-serif" stroke-linejoin="round" stroke-linecap="round">']

    def label(x, y, value, size=16, color=white, weight=400, anchor="start"):
        svg.append(f'<text x="{x}" y="{y}" font-size="{size}" fill="{color}" font-weight="{weight}" '
                   f'text-anchor="{anchor}">{value}</text>')

    def line(p, color, width):
        path = " ".join(f"{x:.1f},{y:.1f}" for x, y in p)
        svg.append(f'<polyline points="{path}" stroke="{color}" stroke-width="{width}" fill="none"/>')

    def dot(p, color, r=5):
        x, y = p
        svg.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{r}" fill="{color}"/>')

    def panel(name, x, width, center, origin, scale):
        rect = f'<rect x="{x}" y="89" width="{width}" height="357" rx="10" fill="#142a3b"/>'
        svg.append(f'<defs><clipPath id="{name}">{rect}</clipPath></defs><g clip-path="url(#{name})">{rect}')

        def plot(q):
            return center+(q-origin)[..., ::-1]*(-scale, scale)

        for road in roads:
            p = plot(road)
            if (p.max(0)>[x-6, 83]).all() and (p.min(0)<[x+width+6, 452]).all():
                line(p, "#324b5f", 3 if name=="map" else 14)
        return plot

    label(22, 40, "38    /    По чеку", 27, white, 700)
    label(22, 68, "Харовск    ·    От киоска у вокзала к вымышленным рядам на Базарной", 16, dim)
    label(1058, 40, f"{s[-1]:.1f} м    /    {duration:.1f} с".replace(".", ","), 23, mint, 700, "end")
    label(1058, 68, "Читырка    ·    30, 60 и 120 Гц", 16, dim, 400, "end")

    city = panel("map", 22, 497, [272., 270.], [70., 140.], .47)
    line(city(xy[::6]), mint, 3.6)
    dot(city(xy[0]), white)
    dot(city(xy[-1]), amber)
    label(41, 121, "↑ С", 16, white, 700)
    label(156, 425, "Вокзал", 16, white, 700)
    label(381, 115, "Базарная", 16, amber, 700, "end")
    line([(395, 418), (489, 418)], white, 2.5)
    label(443, 406, "200 м", 14, dim, 400, "middle")
    svg.append("</g>")

    node = roads[88][-1]
    zoom = panel("park", 533, 525, [825., 338.], node, 10.)
    for track in traffic:
        near = np.linalg.norm(track-node, axis=1) < 40.
        if near.any():
            line(zoom(track[near]), "#7d9ab0", 2.)
    line(zoom(xy[s>s[-1]-48]), mint, 4.)
    for p in parked[::3, :2]:
        dot(zoom(p), amber, 2.)
    dot(zoom(xy[-1]), amber)
    dot(zoom(node), white)
    label(552, 123, "Поворот на Базарную", 19, white, 700)
    label(552, 151, "Зона остановки", 16, amber)
    line([(690, 155), (791, 193)], amber, 1.5)
    label(1015, 329, "Узел 192", 16, white, 700, "end")
    label(553, 420, f"До ближайшей оси потока {lane:.2f} м".replace(".", ","), 16)
    svg.append("</g>")

    label(22, 482, "Скорость, км/ч", 18, white, 700)
    label(1058, 482, "Расчёт для свободной дороги", 16, dim, 400, "end")
    for v in [0, 25, 50]:
        y = 587-1.55*v
        label(49, y+4, str(v), 14, dim, 400, "end")
        line([(62, y), (1030, y)], "#324b5f", 1)
    keep = np.unique(np.r_[0:len(s):10, len(s)-1, np.flatnonzero(abs(np.diff(speed, 2))>.25)+1])
    line(np.c_[62+968*s[keep]/s[-1], 587-1.55*speed[keep]], mint, 2.7)
    for arc in (0, 250, 500, 750, 1000):
        label(62+968*arc/s[-1], 611, f"{arc} м", 14, dim, 400, "middle")
    label(22, 643, "Статическая геометрия P35M и TrafficGround. Вне UE, без движущихся машин.", 14, dim)
    label(1058, 643, "© Участники OpenStreetMap, ODbL 1.0", 14, dim, 400, "end")
    svg.append("</g></svg>")
    file.write_text("\n".join(svg)+"\n", encoding="utf-8")


if __name__ == "__main__":
    main()
