"""№41 «Без авторских». От зала ожидания №40 к знакомой стоянке ДК №36.
  python3 -B Tests/DuetRoad.py Content/PosadkaData Saved/Duet --ground Saved/TrafficGround
Кинематическая оценка вне UE по статическим P35M. Оси UE, метры, радианы.
ДК и стоянка игровые. Дороги © Участники OpenStreetMap, ODbL 1.0.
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
from DitchRoute import distance
from FreightRoute import bypass
from GateRoute import BAY, bay_check, table
from SpotRoad import arrivals, crossover, poses
from StationRoad import HUBS


def route(roads, poi):
    # Начинаем с последней позы №40 без привязки к округлённому центру.
    station = roads[46]
    axis = unit(station[1]-station[2])
    start = project(poi["привокзал"], *station[1:3])+16.*axis+6.35*right(axis)
    main = chain(roads, [12, 13, 15, 16, 17, 18, 283, -19, -20])
    assert np.array_equal(main[0], station[0])
    cross = roads[20][0]
    f = unit(roads[20][1]-cross)
    assert np.array_equal(main[-1], cross)
    dk = project(poi["дк"], cross, roads[20][1])+3.76*right(f)+9.*f
    # На пути через Энергетиков обходим стык у Y=−519 м.
    # У ДК не пересекаем встречную полосу. Продолжаем к развороту №36.
    rear = cross+93.4*f
    nodes = [start+HUBS[2, 0]*axis, start+6.*axis, station[1], *main[:-1], rear]
    lead, front = np.array(list(drive(bypass(nodes, "R")))).transpose(1, 0, 2)
    assert np.allclose(front[-1], -f)
    path = np.vstack([np.c_[lead-HUBS[2, 0]*front, front], poses(crossover(cross, f, rear, dk), dk, f)])
    assert np.allclose(path[[0, -1]], [np.r_[start, axis], np.r_[dk+.20*right(f), f]], rtol=0., atol=1.e-7)
    return path[np.r_[True, np.linalg.norm(np.diff(path[:, :2], axis=0), axis=1)>1.e-5]], dk

def verify(out, dk):
    source = f"""
#include "PosadkaProofRun.h"
#include "PosadkaDuetRun.h"
#include "PosadkaLineup.h"
#include <cstdio>
constexpr auto A=PosadkaProof::Road::Bay;
constexpr auto B=PosadkaDuet::Road::DK;
constexpr auto X=B.X-({dk[0]:.12f}),Y=B.Y-({dk[1]:.12f});
static_assert(X*X+Y*Y<1.e-12 && PosadkaDuet::Road::Radius==2.2);
static_assert(A.X=={BAY[0]} && A.Y=={BAY[1]} && PosadkaProof::Road::Radius==2.2);
static_assert(PosadkaChapters::Cards[40].Role=='U' && PosadkaChapters::Cards[41].Role=='B');
int main()
{{
    constexpr auto car=PosadkaLineup::Layout(PosadkaLineup::Torp);
    std::printf("%.9f %.9f",double(car.TrafficLength),double(car.TrafficWidth));
}}
"""
    with TemporaryDirectory(dir=out) as folder:
        binary = Path(folder)/"ReadDuet"
        subprocess.run([os.environ.get("CXX", "c++"), "-std=c++20", "-pipe", "-I", HEADER.parent,
                        "-x", "c++", "-", "-o", binary], input=source, text=True, check=True)
        return np.fromstring(subprocess.check_output([binary], text=True), sep=" ")


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("data", type=Path)
    cli.add_argument("out", type=Path)
    cli.add_argument("--ground", type=Path, required=True)
    args = cli.parse_args()
    data, out = args.data, args.out
    out.mkdir(exist_ok=True, parents=True)
    world = json.loads((data/"runtime/world.json").read_bytes())
    car = world["vehicles"][3]
    assert car["body"] == "torp" and "localOverride" not in car
    roads = [np.array(r)*.01 for r in world["roads"]]
    poi = {p["id"]: np.array(p["position"][:2])*.01 for p in world["poi"]}
    path, dk = route(roads, poi)
    sizes = verify(out, dk)
    xy, fw = path[:, :2], path[:, 2:]
    n = len(path)
    s = distance(xy)
    yaw = np.unwrap(np.arctan2(fw[:, 1], fw[:, 0]))
    theta = np.abs(np.diff(yaw))
    assert np.diff(s).max()<.26 and theta.max()<.06
    chord = np.linalg.norm(np.diff(xy+HUBS[2, 0]*fw, axis=0), axis=1)
    radius = (chord/np.maximum(1.e-9, 2*np.sin(.5*theta))).min()
    assert radius>=4.2-1.e-7
    gear = np.sign(np.sum(np.diff(xy, axis=0)*fw[:-1], axis=1))
    assert (gear==1.).all()
    speed, duration = motion(s, yaw, gear, [0, n-1])  # 30/60/120 Гц.
    assert np.array_equal(np.flatnonzero(speed==0.), [0, n-1])

    # До разворота машина проходит ДК по другой стороне. Ни одна из
    # соседних поз не заводит её в зону старта через встречную полосу.
    apex = xy[:, 1].argmin()
    reach = np.linalg.norm(xy-dk, axis=1)
    inside = reach<=2.2
    first = reach[:apex].argmin()
    assert reach[first]-np.diff(s).max()>2.2 and inside[-1] and np.count_nonzero(inside[1:]!=inside[:-1])==1
    assert np.linalg.norm(xy[0]-BAY)<.01 and np.linalg.norm(xy[-1]-poi["дк"])<10.
    lane = bay_check(data, world, xy[0], yaw[0])
    parked, stops = arrivals(data, world, dk, fw[-1], 2.2, *sizes)
    assert np.allclose(parked[0], path[-1])
    z, gap, wheels = checks(data, world, args.ground, np.vstack([path, parked[1:]]))
    step = np.abs(np.diff(wheels[:n], axis=0)).max(axis=0)*1000.
    assert np.all(step<50.)
    parallel = min(row[-1] for row in stops)
    table(out/"duet-stops.csv", "x_m y_m yaw_rad along_m right_m lane_m parallel_gap_m building_gap_m",
          [[*row, round(d, 4)] for row, d in zip(stops, gap[n-1:])])
    table(out/"duet-road.csv", "total_m moving_s building_gap_m poses contacts parking_poses exits "
          "station_lane_m first_pass_m rear_radius_m parallel_gap_m min_parallel_gap_m "
          "max_fl_mm max_fr_mm max_rl_mm max_rr_mm",
          [[*np.round([s[-1], duration, gap[:n].min()], 4), n, 4*n, len(stops), 2*len(stops),
            *np.round([lane, reach[first], radius, stops[0][-1], parallel], 5), *np.round(step, 2)]])
    keep = np.unique(np.r_[0:n:20, n-1, first, apex, np.flatnonzero(theta>.02)])
    trace = np.c_[s, xy, z[:n, 0], yaw, speed, reach]
    table(out/"duet-path.csv", "arc_m x_m y_m z_m yaw_rad speed_kph to_dk_m", np.round(trace[keep], 6))
    draw(out/"duet-road.svg", roads, xy, s, speed, duration, first, apex, dk, stops[0][-1])
    print(f"DuetRoad: {s[-1]:.3f} m, {duration:.3f} s, first pass {reach[first]:.3f} m, "
          f"gap {gap[:n].min():.3f} m, max step {step.max():.2f} mm, {len(stops)} parked, {2*len(stops)} exits")


def draw(file, roads, xy, s, speed, duration, first, apex, dk, clearance):
    white, mint, amber, dim = "#f4f7fa", "#64e4c2", "#ffc773", "#aec4d3"
    svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="1080" height="666" viewBox="0 0 1080 666">',
           '<title>Без авторских. От вокзала к ДК на Энергетиков</title>',
           '<rect width="1080" height="666" fill="#091722"/>',
           '<g font-family="DejaVu Sans,sans-serif" stroke-linejoin="round" stroke-linecap="round">']

    def label(x, y, value, size=16, color=white, weight=400, anchor="start"):
        svg.append(f'<text x="{x}" y="{y}" font-size="{size}" fill="{color}" font-weight="{weight}" '
                   f'text-anchor="{anchor}">{value}</text>')

    def line(points, color, width):
        path = " ".join(f"{x:.1f},{y:.1f}" for x, y in points)
        svg.append(f'<polyline points="{path}" stroke="{color}" stroke-width="{width}" fill="none"/>')

    def dot(p, color, r=5):
        svg.append(f'<circle cx="{p[0]:.1f}" cy="{p[1]:.1f}" r="{r}" fill="{color}"/>')

    def panel(name, left, width, center, origin, scale):
        rect = f'<rect x="{left}" y="90" width="{width}" height="346" rx="11" fill="#142a3b"/>'
        svg.append(f'<defs><clipPath id="{name}">{rect}</clipPath></defs><g clip-path="url(#{name})">{rect}')

        def plot(q):
            return center+(q-origin)[..., ::-1]*(-scale, scale)

        for road in roads:
            p = plot(road)
            if (p.max(0)>[left-8, 82]).all() and (p.min(0)<[left+width+8, 444]).all():
                line(p, "#324b5f", 3 if name=="map" else 12)
        return plot

    label(22, 40, "41    /    Без авторских", 27, white, 700)
    label(22, 68, "Харовск    ·    От вокзала к игровому ДК на Энергетиков", 16, dim)
    label(1058, 40, f"{s[-1]:.1f} м    /    {duration:.1f} с".replace(".", ","), 23, mint, 700, "end")
    label(1058, 68, "Время в движении    ·    30, 60 и 120 Гц", 16, dim, 400, "end")

    city = panel("map", 22, 638, [340., 265.], [180., -180.], .48)
    line(city(xy[:apex:5]), mint, 4.)
    line(city(xy[apex:]), amber, 3.)
    dot(city(xy[0]), white)
    dot(city(xy[-1]), amber)
    label(43, 122, "↑ С", 16, white, 700)
    label(43, 395, "Вокзал", 17, white, 700)
    label(559, 176, "ДК", 17, amber, 700, "middle")
    label(620, 231, "Разворот", 16, mint, 700, "end")
    line([(530, 406), (626, 406)], white, 2.)
    label(578, 391, "200 м", 14, dim, 400, "middle")
    svg.append("</g>")

    close = panel("finish", 674, 384, [866., 199.], dk, 17.)
    dot(close(dk), "#476156", 2.2*17.)
    line(close(xy[first-60:first+61]), mint, 4)
    line(close(xy[-190:]), amber, 4)
    for i, color in [(first+22, mint), (len(xy)-40, amber)]:
        tip = close(xy[i])
        d = unit(tip-close(xy[i-2]))
        tail = tip-10.*d
        line([tail-6.*right(d), tip, tail+6.*right(d)], color, 3)
    dot(close(xy[-1]), amber)
    label(694, 126, "Стоянка у ДК", 20, white, 700)
    label(694, 179, "После разворота", 16, amber, 700)
    label(694, 298, f"Первый проезд    ·    {np.linalg.norm(xy[first]-dk):.2f} м".replace(".", ","), 16, mint, 700)
    label(694, 344, "Радиус цели    ·    2,2 м", 16, white)
    label(694, 379, "Запас до параллельной машины", 16, dim)
    label(694, 411, f"{100*clearance:.2f} см".replace(".", ","), 22, amber, 700)
    svg.append("</g>")

    label(22, 473, "Скорость, км/ч", 18, white, 700)
    label(1058, 473, "Расчёт при свободной дороге", 16, dim, 400, "end")
    for v in [0, 25, 50]:
        y = 582-1.55*v
        label(49, y+4, str(v), 14, dim, 400, "end")
        line([(62, y), (1030, y)], "#324b5f", 1)
    for a, b, color in [(0, apex, mint), (apex, len(s)-1, amber)]:
        keep = np.r_[a:b:7, b]
        line(np.c_[62+968*s[keep]/s[-1], 582-1.55*speed[keep]], color, 2.4)
    for arc in range(0, int(s[-1])+1, 300):
        label(62+968*arc/s[-1], 608, f"{arc} м", 14, dim, 400, "middle")
    label(22, 645, "Статическая геометрия P35M и TrafficGround. Вне UE, без движущихся машин.", 14, dim)
    label(1058, 645, "© Участники OpenStreetMap, ODbL 1.0", 14, dim, 400, "end")
    svg.append("</g></svg>")
    file.write_text("\n".join(svg)+"\n", encoding="utf-8")


if __name__ == "__main__":
    main()
