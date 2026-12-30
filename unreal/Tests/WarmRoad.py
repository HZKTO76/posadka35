"""№37 «Пока тёплая». От показа у ДК к Касперу у вокзала.
  python3 -B Tests/WarmRoad.py Content/PosadkaData Saved/Warm --ground Saved/TrafficGround
Из unreal/ после RestoreData. Оси UE в метрах, углы в радианах. Скорость расчётная.
Статические P35M, без потока машин. © Участники OpenStreetMap, ODbL 1.0.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import numpy as np

from CafeRoute import project as snap, right, unit
from CheckoutRoad import motion
from DawnRoad import HEADER, checks
from DebtRoute import chain
from DitchRoute import distance, lanes
from FreightRoute import bypass
from GateRoute import BAY, bay_check, straight, table, turn
from RiverRoute import clear, height, site
from SpotRoad import routes as show
from StationRoad import HUBS, project


def verify(out, dk):
    source = r"""
#include "PosadkaWarmRoad.h"
#include <cstdio>
int main()
{
    using namespace PosadkaWarm::Road;
    constexpr auto start=PosadkaSpot::Road::DK;
    static_assert(Bay.X==PosadkaGate::Visit::BayX && Bay.Y==PosadkaGate::Visit::BayY);
    std::printf("%.9f %.9f %.9f %.9f %.9f\n",start.X,start.Y,Bay.X,Bay.Y,Radius);
}
"""
    with TemporaryDirectory(dir=out) as folder:
        binary = Path(folder)/"ReadWarm"
        subprocess.run([os.environ.get("CXX", "c++"), "-std=c++20", "-I", HEADER.parent,
                        "-x", "c++", "-", "-o", binary], input=source, text=True, check=True)
        values = np.fromstring(subprocess.check_output([binary], text=True), sep=" ")
    assert values[-1] == 2.2 and np.allclose(values[:-1], np.r_[dk, BAY], atol=1.e-6, rtol=0.)
    return values[-1]


def depart(start, f, end, g):
    # До ДК колёса уже выровнены. Встраиваемся в полосу плавной дугой
    # от места стоянки №36. Опорную линию ведём под задней осью.
    a, d = start+HUBS[2, 0]*f, end
    b, c = a+10.*f, d-11.*g
    t = np.linspace(0., 1., 221)[:, None]
    u = 1.-t
    rear = u**3*a+3.*u**2*t*b+3.*u*t**2*c+t**3*d
    v = u**2*(b-a)+2.*u*t*(c-b)+t**2*(d-c)
    yield from zip(rear, v/np.linalg.norm(v, axis=1)[:, None])


def route(roads, poi, start, f):
    main = chain(roads, [20, 19, -283, -18, -17, -16, -15, -13, -12])
    g = unit(main[2]-main[1])
    merge = main[1]+18.*g
    yield from depart(start, f, merge, g)

    # Путь возвращения №3. На Энергетиков уходим от поперечного стыка.
    station = roads[46]
    assert np.array_equal(main[-1], station[0])
    stop = snap(poi["привокзал"], *station[1:3])
    assert np.linalg.norm(stop-poi["привокзал"]) < .01
    facing = unit(station[2]-station[1])
    edge = right(facing)
    before = stop-6.*facing+2.05*edge
    yield from straight(bypass([merge, *main[2:], station[1], before-12.*facing, before], "R"))
    # Как в GateRoute №7, пропускаем встречных и заходим со стороны вокзала.
    after = yield from turn(before, facing, -8.4)
    bay = stop-16.*facing-6.35*edge
    yield from straight([after, bay-HUBS[2, 0]*facing])


def arrivals(data, world, bay, f, radius):
    terrain, scene = site(data, world, bay)
    traffic = list(lanes(data/"runtime/traffic.bin"))
    parked, rows = [], []
    for shift in (0., -radius, radius, -.5*radius, .5*radius):
        for side in ([0.] if abs(shift) == radius else [0., -.12, .12]):
            q = bay+shift*f+side*right(f)
            assert np.linalg.norm(q-bay) <= radius+1.e-6
            lane = min(project(line, q)[0] for line in traffic)
            assert lane > 4.5
            for angle in np.radians([0., -6., 6.]):
                axis = f*np.cos(angle)+right(f)*np.sin(angle)
                parked.append(np.r_[q, axis])
                for door in (q+.08*axis-1.485*right(axis), q-.65*axis+1.60*right(axis)):
                    clear(scene, door, axis, height(terrain, door)+.04, (.39, .39, .93))
                rows.append(np.round([*q, np.arctan2(*axis[::-1]), shift, side, lane], 6))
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

    # Обе ветки №36 заканчиваются на одной обочине с одинаковым курсом.
    garage, shop, dk = show(roads, poi, osm)
    radius = verify(out, dk)
    start, f = garage[-1, :2], garage[-1, 2:]
    rear, fw = np.array(list(route(roads, poi, start, f))).transpose(1, 0, 2)
    poses = np.c_[rear-HUBS[2, 0]*fw, fw]
    poses = poses[np.r_[True, np.linalg.norm(np.diff(poses[:, :2], axis=0), axis=1)>1.e-5]]
    xy, fw = poses[:, :2], poses[:, 2:]
    n = len(poses)
    assert np.allclose(poses[0], garage[-1]) and np.allclose(poses[0], shop[-1])
    assert np.linalg.norm(xy[-1]-BAY) < .01 and np.linalg.norm(xy[-1]-poi["привокзал"]) < 45.
    turn_at = xy[:, 0].argmax()
    assert np.linalg.norm(xy[:turn_at]-BAY, axis=1).min() > radius
    yaw = np.unwrap(np.arctan2(fw[:, 1], fw[:, 0]))
    s = distance(xy)
    assert np.diff(s).max() < .26 and np.abs(np.diff(yaw)).max() < .06
    gear = np.sign(np.sum(np.diff(xy, axis=0)*fw[:-1], axis=1))
    assert (gear == 1.).all()
    speed, duration = motion(s, yaw, gear, [0, n-1])  # 30/60/120 Гц.
    assert np.array_equal(np.flatnonzero(speed == 0.), [0, n-1])

    lane = bay_check(data, world, xy[-1], yaw[-1])
    parked, stops = arrivals(data, world, BAY, fw[-1], radius)
    z, gap, wheels = checks(data, world, args.ground, np.vstack([poses, parked]))
    step = np.abs(np.diff(wheels[:n], axis=0)).max(axis=0)*1000.
    assert np.all(step < 50.)
    table(out/"warm-stops.csv", "x_m y_m yaw_rad along_m right_m lane_m building_gap_m",
          [[*row, round(d, 4)] for row, d in zip(stops, gap[n:])])
    table(out/"warm-road.csv", "total_m moving_s building_gap_m lane_m poses contacts parking_poses exits "
          "max_fl_mm max_fr_mm max_rl_mm max_rr_mm", [[*np.round([s[-1], duration, gap[:n].min(), lane], 4),
          n, 4*n, len(stops), 2*len(stops), *np.round(step, 2)]])
    keep = np.unique(np.r_[0:n:20, n-1, turn_at, np.flatnonzero(abs(np.diff(yaw))>.02)])
    trace = np.c_[s, xy, z[:n, 0], yaw, speed]
    table(out/"warm-path.csv", "arc_m x_m y_m z_m yaw_rad speed_kph", np.round(trace[keep], 6))
    print(f"WarmRoad: {s[-1]:.3f} m, {duration:.3f} s, gap {gap[:n].min():.3f} m, "
          f"max step {step.max():.2f} mm, {len(stops)} parked, {2*len(stops)} exits")
    draw(out/"warm-road.svg", roads, xy, poi["привокзал"], s, speed, duration, lane)


def draw(file, roads, xy, station, s, speed, duration, lane):
    white, dim, mint, gold = "#f2f4ee", "#b1c7d4", "#6de5c3", "#ffbe6b"
    svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="1120" height="655" viewBox="0 0 1120 655">',
           '<title>Пока тёплая. От ДК к Касперу у вокзала</title>',
           '<rect width="1120" height="655" fill="#0a1520"/>',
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

    def panel(name, box, origin, scale):
        x, y, w, h = box
        rect = f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="8" fill="#182b3b"/>'
        svg.append(f'<defs><clipPath id="{name}">{rect}</clipPath></defs><g clip-path="url(#{name})">{rect}')

        def xy(points):
            return origin+points[..., ::-1]*(-scale, scale)

        for road in roads:
            p = xy(road)
            if (p.max(0)>[x-4, y-4]).all() and (p.min(0)<[x+w+4, y+h+4]).all():
                line(p, "#344d60", 3)
        return xy

    def route(p, color, step):
        pts = p[np.r_[0:len(p):step, len(p)-1]]
        line(pts, "#0a1520", 8)
        line(pts, color, 4)

    text(22, 44, "37    /    Пока тёплая", 27, white, 700)
    text(22, 74, "Харовск    ·    От показа у ДК к Касперу у вокзала", 18, dim)
    text(1098, 45, f"{s[-1]:.1f} м    /    {duration:.1f} с".replace(".", ","), 24, mint, 700, "end")
    text(1098, 73, "Читырка    ·    30, 60 и 120 Гц", 16, dim, 400, "end")
    city = panel("city", (22, 94, 669, 305), [306., 129.], .51)
    route(city(xy), mint, 7)
    dot(city(xy[0]), white)
    dot(city(xy[-1]), gold)
    text(638, 134, "ДК", 18, white, 700, "middle")
    text(124, 342, "Вокзал", 18, gold, 700)
    text(44, 129, "↑ С", 17, white, 700)
    line([(544, 370), (646, 370)], white, 3)
    text(595, 359, "200 м", 14, white, 400, "middle")
    svg.append("</g>")

    # Справа разворот в кармане и разница между POI и местом остановки.
    zoom = panel("bay", (705, 94, 393, 305), [977., 173.]-BAY[::-1]*(-11., 11.), 11.)
    route(zoom(xy[s>s[-1]-53.]), mint, 1)
    dot(zoom(station), dim)
    dot(zoom(xy[-1]), gold)
    text(1077, 151, "Стоянка", 17, gold, 700, "end")
    line([(1010, 157), zoom(BAY)+[9, -3]], gold, 1.5)
    text(1046, 302, "Метка №2", 15, dim, 700, "end")
    line([(944, 305), zoom(station)+[9, -2]], dim, 1.5)
    text(726, 374, f"От машины до оси потока {lane:.2f} м".replace(".", ","), 16, white)
    svg.append("</g>")

    text(22, 440, "Скорость на маршруте, км/ч", 19, white, 700)
    text(1098, 440, "Расчёт для свободной дороги", 16, dim, 400, "end")
    for value in (0, 25, 50):
        y = 572-1.96*value
        text(58, y+5, str(value), 14, dim, anchor="end")
        line([(70, y), (1075, y)], "#354e61", 1)
    coords = np.c_[70+1005*s/s[-1], 572-1.96*speed]
    keep = np.unique(np.r_[0:len(s):12, len(s)-1, np.flatnonzero(abs(np.diff(speed, 2))>.25)+1])
    line(coords[keep], mint, 2.7)
    dot(coords[0], white)
    dot(coords[-1], gold)
    text(70, 602, "ДК", 15, white)
    for arc in (250, 500, 750, 1000, 1250):
        text(70+1005*arc/s[-1], 602, f"{arc} м", 14, dim, 400, "middle")
    text(1075, 602, "Вокзал", 15, gold, 400, "end")
    text(22, 638, "Статическая геометрия P35M и TrafficGround. Вне UE, без движущихся машин.", 14, dim)
    text(1098, 638, "© Участники OpenStreetMap, ODbL 1.0", 14, dim, anchor="end")
    svg.append("</g></svg>")
    file.write_text("\n".join(svg)+"\n", encoding="utf-8")


if __name__ == "__main__":
    main()
