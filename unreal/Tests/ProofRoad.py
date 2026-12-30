"""№40 «Эксперт на час». Утюг ведёт Читырку от лавки №39 к вокзалу.
  python3 -B Tests/ProofRoad.py Content/PosadkaData Saved/Proof --ground Saved/TrafficGround
Данные UE в метрах, радианы. Расчёт свободного проезда вне UE.
Положение лавки сюжетное. Дороги © Участники OpenStreetMap, ODbL 1.0.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess

import numpy as np

from CafeRoute import project, right, unit
from CheckoutRoad import motion
from DawnRoad import HEADER, checks
from DebtRoute import chain
from DitchRoute import distance, lanes
from GateRoute import BAY, bay_check, straight, table, turn
from MarketRoad import route as outward
from StationRoad import HUBS, project as lane_distance
from WarmRoad import arrivals


def verify(start):
    # Сверяем точки конкретных сцен, включая главного героя в каждой.
    source = f"""
#include "PosadkaAppraisalRun.h"
#include "PosadkaProofRun.h"
constexpr auto A=PosadkaAppraisal::Road::Bay;
constexpr auto B=PosadkaProof::Road::Bay;
constexpr auto X=A.X-({start[0]:.12f}),Y=A.Y-({start[1]:.12f});
static_assert(X*X+Y*Y<1.e-12);
static_assert(B.X=={BAY[0]} && B.Y=={BAY[1]} && PosadkaProof::Road::Radius==2.2);
static_assert(PosadkaChapters::Cards[39].Role=='T' && PosadkaChapters::Cards[40].Role=='U');
"""
    subprocess.run([os.environ.get("CXX", "c++"), "-std=c++20", "-pipe", "-I", HEADER.parent,
                    "-x", "c++", "-fsyntax-only", "-"], input=source, text=True, check=True)


def route(roads, poi, start):
    # Передача руля на остановке. Не продолжаем вдоль всего проезда 14:
    # дальше у Колхозной его ось входит в прямоугольник здания osm.B.
    f = start[2:]
    rear = start[:2]+HUBS[2, 0]*f
    yield rear, f
    rear = yield from turn(rear, f, -4.6)
    # Возвращаемся через Октябрьскую площадь. Смещение у угла Калинина
    # такое же, как в №38. Для привокзального кармана повторяем подъезд №37.
    main = chain(roads, [-88, -93, -61, -63, -13, -12])
    assert np.array_equal(main[0], roads[14][-1]) and np.array_equal(main[3], roads[60][0])
    main[3] += [1.1, 1.4]
    station = roads[46]
    assert np.array_equal(main[-1], station[0])
    g = unit(station[2]-station[1])
    stop = project(poi["привокзал"], *station[1:3])
    before = stop-6.*g+2.05*right(g)
    yield from straight([rear, rear-3.*f, *main, station[1], before-12.*g, before])
    after = yield from turn(before, g, -8.4)
    bay = stop-16.*g-6.35*right(g)
    yield from straight([after, bay-HUBS[2, 0]*g])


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
    old = outward(roads, poi, osm)
    verify(old[-1])
    rear, fw = np.array(list(route(roads, poi, old[-1]))).transpose(1, 0, 2)
    poses = np.c_[rear-HUBS[2, 0]*fw, fw]
    poses = poses[np.r_[True, np.linalg.norm(np.diff(poses[:, :2], axis=0), axis=1)>1.e-5]]
    xy, fw = poses[:, :2], poses[:, 2:]
    n = len(xy)
    assert np.allclose(poses[[0, -1]], old[[-1, 0]], rtol=0., atol=1.e-7)
    s = distance(xy)
    yaw = np.unwrap(np.arctan2(fw[:, 1], fw[:, 0]))
    theta = np.abs(np.diff(yaw))
    assert np.diff(s).max()<.26 and theta.max()<.06
    chord = np.linalg.norm(np.diff(xy+HUBS[2, 0]*fw, axis=0), axis=1)
    radius = (chord/np.maximum(1.e-9, 2*np.sin(.5*theta))).min()
    assert radius>=4.2-1.e-7

    gear = np.sign(np.sum(np.diff(xy, axis=0)*fw[:-1], axis=1))
    halted = np.r_[0, np.flatnonzero(np.diff(gear))+1, n-1]
    assert np.array_equal(gear[halted[:-1]], [1., -1., 1.])
    a, b = halted[1:3]
    reverse = s[b]-s[a]
    speed, duration = motion(s, yaw, gear, halted)  # 30, 60, 120 Гц.
    assert np.array_equal(np.flatnonzero(speed==0.), halted)
    assert 0.<reverse<3. and speed[a:b].max()<=6.+1.e-6
    traffic = list(lanes(data/"runtime/traffic.bin"))
    clearance = min(lane_distance(line, p)[0] for line in traffic for p in xy[:b+1])
    assert clearance>4.5

    # При проходе мимо вокзала не разрешаем преждевременное завершение.
    apex = xy[:, 0].argmax()
    inside = np.linalg.norm(xy-BAY, axis=1)<=2.2
    assert not inside[:apex].any() and inside[-1] and np.count_nonzero(inside[1:]!=inside[:-1])==1
    lane = bay_check(data, world, xy[-1], yaw[-1])
    parked, stops = arrivals(data, world, BAY, fw[-1], 2.2)
    z, gap, wheels = checks(data, world, args.ground, np.vstack([poses, parked]))
    step = np.abs(np.diff(wheels[:n], axis=0)).max(axis=0)*1000.
    assert np.all(step<50.)
    table(out/"proof-stops.csv", "x_m y_m yaw_rad along_m right_m lane_m building_gap_m",
          [[*row, round(d, 4)] for row, d in zip(stops, gap[n:])])
    table(out/"proof-road.csv", "total_m moving_s building_gap_m lane_m poses contacts parking_poses exits "
          "reverse_m reverse_lane_m rear_radius_m shifts max_fl_mm max_fr_mm max_rl_mm max_rr_mm",
          [[*np.round([s[-1], duration, gap[:n].min(), lane], 4), n, 4*n, len(stops), 2*len(stops),
            *np.round([reverse, clearance, radius], 4), len(halted)-2, *np.round(step, 2)]])
    keep = np.unique(np.r_[0:n:20, halted, apex, np.flatnonzero(theta>.02)])
    direction = np.r_[gear, 0.]
    direction[halted] = 0.
    trace = np.c_[s, xy, z[:n, 0], yaw, speed, direction]
    table(out/"proof-path.csv", "arc_m x_m y_m z_m yaw_rad speed_kph gear", np.round(trace[keep], 6))
    draw(out/"proof-road.svg", roads, xy, s, speed, duration, a, b, lane)
    print(f"ProofRoad: {s[-1]:.3f} m, {duration:.3f} s, reverse {reverse:.3f} m, gap {gap[:n].min():.3f} m, "
          f"max step {step.max():.2f} mm, {len(stops)} parked, {2*len(stops)} exits")


def draw(file, roads, xy, s, speed, duration, a, b, lane):
    white, mint, amber, dim = "#f4f7fa", "#64e4c2", "#ffc773", "#aec4d3"
    svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="1080" height="660" viewBox="0 0 1080 660">',
           '<title>Эксперт на час. С Базарной к вокзалу</title><rect width="1080" height="660" fill="#091722"/>',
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

    def panel(name, x, y, width, h, center, origin, scale):
        rect = f'<rect x="{x}" y="{y}" width="{width}" height="{h}" rx="10" fill="#142a3b"/>'
        svg.append(f'<defs><clipPath id="{name}">{rect}</clipPath></defs><g clip-path="url(#{name})">{rect}')

        def plot(q):
            return center+(q-origin)[..., ::-1]*(-scale, scale)

        for road in roads:
            p = plot(road)
            if (p.max(0)>[x-8, y-8]).all() and (p.min(0)<[x+width+8, y+h+8]).all():
                line(p, "#324b5f", 3 if name=="map" else 14)
        return plot

    label(22, 40, "40    /    Эксперт на час", 27, white, 700)
    label(22, 68, "Харовск    ·    Утюг ведёт Читырку от лавки к вокзалу", 16, dim)
    label(1058, 40, f"{s[-1]:.1f} м    /    {duration:.1f} с".replace(".", ","), 23, mint, 700, "end")
    label(1058, 68, "Время в движении    ·    30, 60 и 120 Гц", 16, dim, 400, "end")

    city = panel("map", 22, 89, 497, 357, [272., 270.], [70., 140.], .47)
    line(city(xy[::6]), mint, 3.6)
    dot(city(xy[0]), white)
    dot(city(xy[-1]), amber)
    label(41, 121, "↑ С", 16, white, 700)
    label(174, 425, "Вокзал", 16, amber, 700)
    label(381, 115, "Базарная", 16, white, 700, "end")
    line([(395, 418), (489, 418)], white, 2.5)
    label(443, 406, "200 м", 14, dim, 400, "middle")
    svg.append("</g>")

    shop = panel("shop", 533, 89, 525, 173, [912., 178.], [-241., -104.], 21.)
    line(shop(xy[s<15.]), mint, 4.)
    line(shop(xy[a:b+1]), amber, 4.)
    for i in (0, a, b):
        dot(shop(xy[i]), white)
    label(552, 123, "Разворот у лавки", 19, white, 700)
    label(552, 157, "Вперёд до остановки", 16, mint)
    label(552, 191, f"Назад на {s[b]-s[a]:.2f} м".replace(".", ","), 16, amber, 700)
    label(552, 225, "Остановка и выезд", 16, mint)
    svg.append("</g>")

    station = panel("bay", 533, 273, 525, 173, [930., 359.], [392., 392.], 10.)
    line(station(xy[s>s[-1]-35.]), mint, 4.)
    dot(station(xy[-1]), amber)
    label(552, 310, "Карман у вокзала", 19, white, 700)
    label(552, 348, "До оси потока", 16, dim)
    label(552, 383, f"{lane:.2f} м".replace(".", ","), 24, amber, 700)
    label(552, 418, "Проверены оба выхода", 16, white)
    svg.append("</g>")

    label(22, 482, "Скорость, км/ч", 18, white, 700)
    label(1058, 482, "Расчёт для свободной дороги", 16, dim, 400, "end")
    for v in [0, 25, 50]:
        y = 587-1.55*v
        label(49, y+4, str(v), 14, dim, 400, "end")
        line([(62, y), (1030, y)], "#324b5f", 1)
    keep = np.unique(np.r_[0:len(s):10, a, b, len(s)-1, np.flatnonzero(abs(np.diff(speed, 2))>.25)+1])
    line(np.c_[62+968*s[keep]/s[-1], 587-1.55*speed[keep]], mint, 2.7)
    for arc in (0, 250, 500, 750, 1000):
        label(62+968*arc/s[-1], 611, f"{arc} м", 14, dim, 400, "middle")
    label(22, 643, "Статическая геометрия P35M и TrafficGround. Вне UE, без движущихся машин.", 14, dim)
    label(1058, 643, "© Участники OpenStreetMap, ODbL 1.0", 14, dim, 400, "end")
    svg.append("</g></svg>")
    file.write_text("\n".join(svg)+"\n", encoding="utf-8")


if __name__ == "__main__":
    main()
