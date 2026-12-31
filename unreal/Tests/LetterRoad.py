"""№42 «Мам, это я». Из ДК к калитке по Энергетиков или через Южную.
  python3 -B Tests/LetterRoad.py Content/PosadkaData Saved/Letter --ground Saved/TrafficGround
Вымышленный двор. Статические P35M, оси UE в метрах, углы в радианах.
Дороги © участники OpenStreetMap, ODbL 1.0. Кинематическая проверка вне UE.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess

import numpy as np

from CafeRoute import drive, project as snap, right, unit
from CheckoutRoad import motion
from DawnRoad import HEADER, checks
from DebtRoute import chain
from DitchRoute import distance
from DuetRoad import route as previous
from FreightRoute import bypass
from GateRoute import table
from StationRoad import HUBS, project
from WarmRoad import arrivals, depart

RADIUS = 2.2


def verify(dk, yard):
    # Карту и номера ролей проверяем непосредственно в заголовках игры.
    source = f"""
#include "PosadkaLetterRoad.h"
#include "PosadkaDuetRun.h"
constexpr auto Start=PosadkaDuet::Road::DK;
constexpr auto Gate=PosadkaMothersYard::Road::Yard;
constexpr double A=Start.X-({dk[0]:.12f}),B=Start.Y-({dk[1]:.12f});
constexpr double X=Gate.X-({yard[0]:.12f}),Y=Gate.Y-({yard[1]:.12f});
static_assert(A*A+B*B<1.e-12 && PosadkaDuet::Road::Radius==2.2);
static_assert(X*X+Y*Y<1.e-12 && PosadkaMothersYard::Road::Radius=={RADIUS});
static_assert(PosadkaChapters::Cards[41].Role=='B' && PosadkaChapters::Cards[42].Role=='U');
"""
    subprocess.run([os.environ.get("CXX", "c++"), "-std=c++20", "-fsyntax-only",
                    "-I", HEADER.parent, "-x", "c++", "-"], input=source, text=True, check=True)


def approach(roads, start, yard, south):
    # Совпадение с последней позой №41, в том числе вынос на 20 см от метки.
    # Ведём заднюю ось от ДК. У грунтового стыка объезжаем ступень как в №37.
    line = chain(roads, [20, -104, 107] if south else [20, 19, -283])
    a, b = roads[96] if south else roads[96][::-1]
    assert np.array_equal(line[-1], a)
    along, facing = unit(line[2]-line[1]), unit(b-a)
    merge = line[1]+18.*along
    nodes = bypass([merge, *line[2:]], "R")
    rear = yard+HUBS[2, 0]*facing
    if south:
        # Чуть раньше готовим поворот на Пушкина. На Ворошилова, пропустив
        # встречных, плавно пересекаем свободную улицу к той же калитке.
        assert nodes[3][1] == -514.
        nodes[3] = np.array([46.66, -516.])
        nodes.append(rear-48.*facing+1.2*right(facing))
    nodes.extend([rear-16.*facing, rear])
    axle, axis = np.array([*depart(start[:2], start[2:], merge, along),
                           *drive(nodes, radius=5.5)]).transpose(1, 0, 2)
    path = np.c_[axle-HUBS[2, 0]*axis, axis]
    return path[np.r_[True, np.linalg.norm(np.diff(path[:, :2], axis=0), axis=1)>1.e-5]]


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
    last, dk = previous(roads, poi)
    assert [osm["E"][i][-1] for i in (20, 104, 107, 96)] == [
        "ул. Энергетиков", "ул. Пушкина", "Южная ул.", "ул. Ворошилова"]
    # Двор в сюжете вымышленный. Ориентиром служит пятно застройки без адреса.
    house, = [np.array([s, -e]) for e, s, *_ in osm["B"] if (s, e)==(-63.1, 322.6)]
    a, b = roads[96][::-1]
    f = unit(b-a)
    yard = snap(house, a, b)+1.2*right(f)-4.*f
    verify(dk, yard)
    assert min(project(r, yard)[0] for i, r in enumerate(roads) if i!=96)>90.
    assert min(np.linalg.norm(p-yard) for p in poi.values())>250.

    cases, samples = [], []
    for name, south in [("Direct", False), ("South", True)]:
        path = approach(roads, last[-1], yard, south)
        parked, stops = arrivals(data, world, yard, path[-1, 2:], RADIUS)
        assert np.allclose(path[[0, -1]], [last[-1], parked[0]], rtol=0., atol=1.e-7)
        assert min(row[-1] for row in stops)>95.
        cases.append((name, path, stops))
        samples.extend([path, parked[1:]])

    z, gap, levels = checks(data, world, args.ground, np.vstack(samples))
    rows, stops_table, traces, curves = [], [], [], []
    base = 0
    for name, path, stops in cases:
        n = len(path)
        k = slice(base, base+n)
        xy, fw = path[:, :2], path[:, 2:]
        s = distance(xy)
        yaw = np.unwrap(np.arctan2(fw[:, 1], fw[:, 0]))
        theta = np.abs(np.diff(yaw))
        step = np.abs(np.diff(levels[k], axis=0)).max(axis=0)*1000.
        assert step.max()<50. and np.diff(s).max()<.26 and theta.max()<.06
        chord = np.linalg.norm(np.diff(xy+HUBS[2, 0]*fw, axis=0), axis=1)
        radius = (chord/np.maximum(1.e-9, 2*np.sin(.5*theta))).min()
        assert radius>=5.5-1.e-7
        gear = np.sign(np.sum(np.diff(xy, axis=0)*fw[:-1], axis=1))
        assert (gear==1.).all()
        speed, duration = motion(s, yaw, gear, [0, n-1])  # 30, 60 и 120 Гц.
        assert np.array_equal(np.flatnonzero(speed==0.), [0, n-1])
        reach = np.linalg.norm(xy-yard, axis=1)
        inside = reach<=RADIUS
        assert inside[-1] and np.count_nonzero(inside[1:]!=inside[:-1])==1
        keep = np.unique(np.r_[0:n:16, n-1, inside.argmax(), np.flatnonzero(theta>.02)])
        track = np.c_[s, xy, z[k, 0], yaw, speed, reach]
        traces.extend([[name, *row] for row in np.round(track[keep], 6)])
        base += n-1
        clearances = gap[base:base+len(stops)]
        base += len(stops)
        stops_table.extend([[name, *row, round(d, 4)] for row, d in zip(stops, clearances)])
        rows.append([name, *np.round([s[-1], duration, gap[k].min(), radius], 4),
                     n, 4*n, len(stops), 2*len(stops), *np.round(step, 2)])
        curves.append((xy, s, speed))
        print(f"LetterRoad {name}: {s[-1]:.3f} m, {duration:.3f} s, gap {gap[k].min():.3f} m, "
              f"max step {step.max():.2f} mm, {len(stops)} parked, {2*len(stops)} exits")
    assert base==len(z)
    table(out/"letter-stops.csv", "route x_m y_m yaw_rad along_m right_m lane_m building_gap_m", stops_table)
    table(out/"letter-road.csv", "route total_m moving_s building_gap_m rear_radius_m poses contacts "
          "parking_poses exits max_fl_mm max_fr_mm max_rl_mm max_rr_mm", rows)
    table(out/"letter-path.csv", "route arc_m x_m y_m z_m yaw_rad speed_kph to_yard_m", traces)
    draw(out/"letter-road.svg", roads, rows, curves)


def draw(file, roads, rows, curves):
    paper, dim, mint, gold = "#fff4df", "#b6c8d0", "#62e2c2", "#ffbe6b"
    svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="1040" height="546" viewBox="0 0 1040 546">',
           '<title>Мам, это я. Два подъезда к калитке на Ворошилова</title>',
           '<rect width="1040" height="546" fill="#091722"/>',
           '<g font-family="DejaVu Sans,sans-serif" stroke-linejoin="round" stroke-linecap="round">']

    def label(x, y, text, size=15, color=paper, weight=400, anchor="start"):
        svg.append(f'<text x="{x}" y="{y}" font-size="{size}" fill="{color}" font-weight="{weight}" '
                   f'text-anchor="{anchor}">{text}</text>')

    def line(points, color, width):
        path = " ".join(f"{x:.1f},{y:.1f}" for x, y in points)
        svg.append(f'<polyline points="{path}" stroke="{color}" stroke-width="{width}" fill="none"/>')

    def plot(points):
        return [300., 280.]+(points-[-55., -470.])[..., ::-1]*(-1.27, 1.27)

    label(24, 39, "42    /    Мам, это я", 26, paper, 700)
    label(24, 66, "От ДК к калитке на Ворошилова    ·    Харовск", 16, dim)
    label(1016, 39, "ВАЗ-2114    /    30, 60 и 120 Гц", 18, paper, 700, "end")
    label(1016, 66, "Расчётная скорость на свободной дороге", 16, dim, 400, "end")
    panel = '<rect x="24" y="84" width="552" height="397" rx="10" fill="#142a3b"/>'
    svg.append(f'<defs><clipPath id="city">{panel}</clipPath></defs><g clip-path="url(#city)">{panel}')
    for road in roads:
        p = plot(road)
        if (p.max(0)>[20, 80]).all() and (p.min(0)<[580, 485]).all():
            line(p, "#304857", 5)
    for (xy, _, _), color in zip(curves[::-1], [gold, mint]):
        line(plot(xy[::4]), color, 4)
        i = len(xy)-130
        point = plot(xy[i])
        d = unit(point-plot(xy[i-1]))
        line([point-12*d+6*right(d), point, point-12*d-6*right(d)], color, 4)
    for u, v in plot(curves[0][0][[0, -1]]):
        svg.append(f'<circle cx="{u:.2f}" cy="{v:.2f}" r="6" stroke="#091722" stroke-width="2" fill="{paper}"/>')
    label(47, 119, "↑ С", 17, paper, 700)
    label(159, 116, "Южная", 16, gold, 700)
    label(359, 283, "Пушкина", 16, gold, 700)
    label(113, 281, "Двор Мамы", 17, paper, 700)
    label(157, 389, "Энергетиков", 16, mint, 700)
    label(493, 389, "ДК", 17, paper, 700)
    line([(404, 459), (531, 459)], dim, 2)
    label(468, 448, "100 м", 14, dim, 400, "middle")
    svg.append("</g>")
    for i, ((_, s, speed), row, color) in enumerate(zip(curves, rows, [mint, gold])):
        y = 112+205*i
        label(598, y, ["Прямо по Энергетиков", "Через Пушкина и Южную"][i], 21, color, 700)
        label(598, y+29, f"{row[1]:.1f} м    ·    {row[2]:.1f} с".replace(".", ","), 17)
        label(1016, y+29, "км/ч", 14, dim, 400, "end")
        for v in [0, 25, 50]:
            h = y+140-1.8*v
            label(622, h+5, v, 14, dim, 400, "end")
            line([(635, h), (1010, h)], "#304857", 1.5)
        ids = np.r_[0:len(s)-1:5, len(s)-1]
        line(np.c_[635+.6*s[ids], y+140-1.8*speed[ids]], color, 2.5)
        for m in [0, 200, 400, 600]:
            label(635+.6*m, y+161, f"{m} м", 13, dim, 400, "middle")
    label(24, 522, "P35M и TrafficGround    ·    Вне UE, без потока машин", 15, dim)
    label(1016, 522, "© Участники OpenStreetMap, ODbL 1.0", 15, dim, 400, "end")
    svg.append("</g></svg>")
    file.write_text("\n".join(svg)+"\n", encoding="utf-8")


if __name__ == "__main__":
    main()
