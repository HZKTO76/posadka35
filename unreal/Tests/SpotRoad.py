"""№36 «Сантиметр славы». Два подъезда к ДК от остановок №35.
  python3 -B Tests/SpotRoad.py Content/PosadkaData Saved/Spot --ground Saved/TrafficGround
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

from BoxRoute import course
from CafeRoute import project as snap, right, unit
from CheckoutRoad import motion
from DawnRoad import HEADER, checks
from DeliveryRoad import points, route as delivery
from DitchRoute import distance, lanes
from GateRoute import straight, table, turn
from RiverRoute import clear, height, site
from RowRoute import route as from_row, departure
from StationRoad import HUBS, project


def verify(out, row, shop, dk):
    # Читаем именно игровые константы, включая габариты торпеды для потока.
    source = r"""
#include "PosadkaSpotRoad.h"
#include "PosadkaLineup.h"
#include <cstdio>
int main()
{
    using namespace PosadkaSpot::Road;
    constexpr auto car=PosadkaLineup::Layout(PosadkaLineup::Torp);
    std::printf("%.9f %.9f %.9f %.9f %.9f %.9f %.9f %.9f %.9f\n",
                Garage.X,Garage.Y,Shop.X,Shop.Y,DK.X,DK.Y,Radius,car.TrafficLength,car.TrafficWidth);
}
"""
    with TemporaryDirectory(dir=out) as folder:
        binary = Path(folder)/"ReadSpot"
        subprocess.run([os.environ.get("CXX", "c++"), "-std=c++20", "-I", HEADER.parent,
                        "-x", "c++", "-", "-o", binary], input=source, text=True, check=True)
        values = np.fromstring(subprocess.check_output([binary], text=True), sep=" ")
    assert values[6] == 2.2 and np.allclose(values[:6], np.r_[row[0, :2], shop[0, :2], dk], atol=1.e-6, rtol=0.)
    return values[6:]


def poses(routes, finish, f):
    rear, front = np.array(list(routes)).transpose(1, 0, 2)
    # Выравниваем Читырку до бордюра. Дуга Безье по задней оси
    # с касательной из RowRoute и касательной к краю проезжей части.
    k = np.flatnonzero((finish-rear)@f>34.)[-1]
    a, d = rear[k], finish+.20*right(f)+HUBS[2, 0]*f
    b, c = a+11.*front[k], d-10.*f
    t = np.linspace(0., 1., 231)[:, None]
    u = 1.-t
    tail = u**3*a+3.*u**2*t*b+3.*u*t**2*c+t**3*d
    v = u**2*(b-a)+2.*u*t*(c-b)+t**2*(d-c)
    rear = np.vstack([rear[:k], tail])
    front = np.vstack([front[:k], v/np.linalg.norm(v, axis=1)[:, None]])
    steps = np.c_[rear-HUBS[2, 0]*front, front]
    return steps[np.r_[True, np.linalg.norm(np.diff(steps[:, :2], axis=0), axis=1)>1.e-5]]


def crossover(cross, f, rear, finish):
    def pt(x, y):
        return cross+x*f+y*right(f)

    # Разворот на перекрёстке одной дугой R=4,2 м после пропуска встречных.
    anchor = pt(.5, -4.2)
    yield from straight([rear, rear-5*f, pt(52., -1.3), pt(8., -1.3), anchor+f, anchor])
    back = yield from turn(anchor, -f, -8.4)
    yield from straight([back, back+f, pt(8., 1.3), pt(50., 1.3), finish-28*f-3.76*right(f)])


def routes(roads, poi, osm):
    yard = course()
    stops = points(roads, poi, osm, yard)
    f = unit(roads[20][1]-roads[20][0])
    dk = snap(poi["дк"], *roads[20][:2])+3.76*right(f)+9.*f
    row = poses(from_row(roads, poi), dk, f)
    # Из магазина до перекрёстка выезжаем в том же направлении, что в плане 3 №35.
    loaded = delivery(roads, poi, stops, yard, True)
    first = np.linalg.norm(loaded[:, :2]-stops["Shop"][0], axis=1).argmin()
    end = np.linalg.norm(loaded[:, :2]-(roads[20][0]+93.4*f), axis=1).argmin()
    rear = loaded[end, :2]-HUBS[2, 0]*f
    assert np.allclose(loaded[end, 2:], -f)
    bend = poses(crossover(roads[20][0], f, rear, dk), dk, f)
    shop = np.vstack([loaded[first:end+1], bend])
    assert np.allclose(row[0], np.concatenate(stops["Garage"]))
    assert np.allclose(shop[0], np.concatenate(stops["Shop"]))
    assert np.allclose(row[-1], shop[-1]) and np.allclose(row[-1], np.r_[dk+.20*right(f), f])
    return row, shop, dk


def arrivals(data, world, dk, f, radius, length, width):
    terrain, scene = site(data, world, dk)
    traffic = list(lanes(data/"runtime/traffic.bin"))
    parked, rows = [], []
    for shift in [0., -radius+.02, radius-.02, -1., 1.]:
        for side in [.20, .17, .23]:
            q = dk+shift*f+side*right(f)
            assert np.linalg.norm(q-dk) < radius
            for angle in np.radians([0., -1.5, 1.5]):
                axis = f*np.cos(angle)+right(f)*np.sin(angle)
                parked.append(np.r_[q, axis])
                lane = min(project(line, q)[0] for line in traffic)
                # До оси ближайшей прямой полосы от четырёх углов Читырки.
                # Резерв 0,95 м под полуширину проезжающей машины (PosadkaTraffic).
                corners = [q+i*length*axis+j*width*right(axis) for i in [-1, 1] for j in [-1, 1]]
                gap = min(project(line, p)[0] for p in corners for line in traffic)-.95
                assert lane > 2.07 and gap > .12
                for door in (q+.08*axis-1.485*right(axis), q-.65*axis+1.60*right(axis)):
                    clear(scene, door, axis, height(terrain, door)+.04, (.39, .39, .93))
                rows.append(np.round([*q, np.arctan2(*axis[::-1]), shift, side, lane, gap], 6))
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
    row, shop, dk = routes(roads, poi, osm)
    sizes = verify(out, row, shop, dk)
    parked, stops = arrivals(data, world, dk, row[-1, 2:], *sizes)
    assert np.allclose(row[-1], parked[0]) and np.linalg.norm(row[-1, :2]-poi["дк"]) < 10.
    # Финиш общий. Не дублируем номинальную парковку в пробах TrafficGround.
    samples = np.vstack([row, shop[:-1], parked[1:]])
    z, gap, wheels = checks(data, world, args.ground, samples)
    table(out/"spot-stops.csv", "x_m y_m yaw_rad along_m right_m lane_m parallel_gap_m", stops)
    rows, traces = [], []
    for name, p, ids in [("Garage", row, np.arange(len(row))),
                         ("Shop", shop, np.r_[len(row):len(row)+len(shop)-1, len(row)-1])]:
        xy, fw = p[:, :2], p[:, 2:]
        s = distance(xy)
        yaw = np.unwrap(np.arctan2(fw[:, 1], fw[:, 0]))
        assert np.diff(s).max() < .26 and np.abs(np.diff(yaw)).max() < .06
        gear = np.sign(np.sum(np.diff(xy, axis=0)*fw[:-1], axis=1))
        assert (gear == 1.).all()
        if name == "Garage":
            departure(xy, fw, s, yaw)
        else:
            # Проход мимо ДК до разворота не должен засчитывать прибытие.
            pivot = xy[:, 1].argmin()
            assert np.linalg.norm(xy[:pivot]-dk, axis=1).min() > sizes[0]
        step = np.abs(np.diff(wheels[ids], axis=0)).max(axis=0)*1000.
        assert np.all(step < 50.)
        halts = [0, len(s)-1]
        speed, duration = motion(s, yaw, gear, halts)  # 30/60/120 Гц.
        assert np.array_equal(np.flatnonzero(speed == 0.), halts)
        rows.append([name, *np.round([s[-1], duration, gap[ids].min()], 4), len(p), 4*len(p), *np.round(step, 2)])
        keep = np.unique(np.r_[0:len(s):20, halts, np.flatnonzero(abs(np.diff(yaw))>.02)])
        traces.extend([[name, *np.round([s[i], *xy[i], z[ids[i], 0], yaw[i], speed[i]], 6)] for i in keep])
        print(f"SpotRoad {name}: {s[-1]:.3f} m, {duration:.3f} s, gap {gap[ids].min():.3f} m, "
              f"max step {step.max():.2f} mm")
    table(out/"spot-road.csv", "start total_m moving_s building_gap_m poses contacts max_fl_mm max_fr_mm "
          "max_rl_mm max_rr_mm", rows)
    table(out/"spot-path.csv", "start arc_m x_m y_m z_m yaw_rad speed_kph", traces)
    draw(out/"spot-road.svg", roads, row[:, :2], shop[:, :2], rows)


def draw(file, roads, row, shop, rows):
    white, dim, mint, gold = "#f2f4ee", "#b1c7d4", "#6de5c3", "#ffbe6b"
    svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="1120" height="655" viewBox="0 0 1120 655">',
           '<title>Сантиметр славы. Два старта и одна стоянка у ДК</title>',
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

    text(22, 44, "36    /    Сантиметр славы", 27, white, 700)
    text(22, 74, "Харовск    ·    От последней доставки к показу у ДК", 18, dim)
    text(1098, 45, "Читырка    /    30, 60, 120 Гц", 18, white, 700, "end")
    text(1098, 73, "Кинематическая проверка пути", 16, dim, 400, "end")
    city = panel("city", (22, 94, 1076, 270), [102., 242.], .62)
    route(city(row), mint, 7)
    route(city(shop[:shop[:, 1].argmin()]), gold, 7)
    line(city(shop[shop[:, 1].argmin()::6]), mint, 2, "5 3")
    for p, color in ((row[0], mint), (shop[0], gold), (row[-1], white)):
        dot(city(p), color)
    text(65, 123, "Магазин", 17, gold, 700)
    text(1047, 225, "Гараж БПАН", 17, mint, 700, "end")
    text(496, 244, "ДК", 18, white, 700, "middle")
    line([(496, 252), city(row[-1])-[0, 9]], white, 1.5)
    text(573, 329, "Разворот", 15, gold, 700, "middle")
    line([(573, 306), city(roads[20][0])+[0, 11]], gold, 1.5)
    text(1040, 129, "↑ С", 17, white, 700)
    line([(903, 339), (1027, 339)], white, 3)
    text(965, 327, "200 м", 14, white, 400, "middle")
    svg.append("</g>")

    # Увеличиваем последний разворот у перекрёстка. Север по-прежнему вверху.
    cross = roads[20][0]
    zoom = panel("turn", (22, 381, 478, 225), [382., 511.]-cross[::-1]*(-13., 13.), 13.)
    use = np.linalg.norm(shop-cross, axis=1)<31.
    route(zoom(shop[use]), gold, 1)
    for x, y, sign in [(184, 490, -1), (184, 524, 1)]:
        line([(x-8*sign, y-7), (x, y), (x-8*sign, y+7)], gold, 4)
    text(42, 413, "Из магазина через перекрёсток", 17, white, 700)
    text(43, 458, "К стоянке", 15, gold)
    text(43, 585, "Радиус по задней оси 4,2 м", 15, dim)
    svg.append("</g>")

    for i, (title, note, color) in enumerate([("Из гаража", "После передачи стоек Бпанчику или займа Данка.", mint),
                                              ("Из магазина", "После расчёта с магазином без звонка Данку.", gold)]):
        y = 409+83*i
        text(534, y, title, 19, color, 700)
        text(1098, y, f"{rows[i][1]:.1f} м    /    {rows[i][2]:.1f} с".replace(".", ","), 18, white, 700, "end")
        text(534, y+27, note, 16, dim)
    text(534, 575, "Стоянка у правого края", 17, white, 700)
    text(534, 600, "Оба маршрута сходятся в одной точке с одинаковым курсом.", 16, dim)
    text(22, 638, "Статические P35M и TrafficGround. Время расчётное, без UE и движущихся машин.", 14, dim)
    text(1098, 638, "© Участники OpenStreetMap, ODbL 1.0", 14, dim, anchor="end")
    svg.append("</g></svg>")
    file.write_text("\n".join(svg)+"\n", encoding="utf-8")


if __name__ == "__main__":
    main()
