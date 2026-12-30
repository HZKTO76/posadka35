"""№35 «До первой получки». Доставка стоек из двора Ромы в Харовске.
  python3 -B Tests/DeliveryRoad.py Content/PosadkaData Saved/Delivery --ground Saved/TrafficGround
Из unreal/ после RestoreData. Статические P35M и оси полос, метры и радианы UE.
Скорость расчётная. © Участники OpenStreetMap, ODbL 1.0.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import numpy as np

from BoxRoute import course, ENTRY, FACING
from CafeRoute import drive, project as closest, right, unit
from CheckoutRoad import motion
from DawnRoad import HEADER, checks
from DebtRoute import chain
from DitchRoute import distance, lanes
from FreightRoute import bypass
from GateRoute import table
from RiverRoute import clear, height
from StationRoad import HUBS, project, triangles
from WestRoute import around


def verify(stops, out):
    source = r"""
#include "PosadkaDeliveryRoad.h"
#include <cstdio>
int main()
{
    using namespace PosadkaDelivery::Road;
    std::printf("%.9f %.9f %.9f %.9f %.9f %.9f %.9f\n",
                Start.X,Start.Y,Shop.X,Shop.Y,Garage.X,Garage.Y,Radius);
}
"""
    with TemporaryDirectory(dir=out) as folder:
        binary = Path(folder)/"ReadDelivery"
        subprocess.run([os.environ.get("CXX", "c++"), "-std=c++20", "-I", HEADER.parent,
                        "-x", "c++", "-", "-o", binary], input=source, text=True, check=True)
        values = np.fromstring(subprocess.check_output([binary], text=True), sep=" ")
    assert values[-1] == 2.20
    assert np.allclose(values[:-1].reshape(3, 2), [p for p, _ in stops.values()], rtol=0., atol=1.e-6)
    return values[-1]


def points(roads, poi, osm, yard):
    # Та же калитка и тот же курс, что на финише HomeRoad.
    house, = [np.array([s, -e]) for e, s, *_ in osm["B"] if s == 221.9 and e == -627.3]
    a, b = roads[247][2:0:-1]
    f = unit(b-a)
    start = closest(house, a, b)-4*f-1.25*right(f)
    a, b = roads[93]
    g = unit(b-a)
    shop = closest(poi["запчасти"], a, b)+1.55*right(g)
    xy, front, _ = yard
    assert np.linalg.norm(shop-poi["запчасти"]) < 35.
    return {"Start": (start, f), "Shop": (shop, g), "Garage": (xy[-1], front[-1])}


def route(roads, poi, stops, yard, via):
    # Задняя ось. Сворачиваем с 247-й на западный перекрёсток, возвращаемся на главную.
    start, f = stops["Start"]
    shop, g = stops["Shop"]
    first = start+HUBS[2, 0]*f
    main = chain(roads, [-192, 10, 11, 12, 13])
    assert np.array_equal(main[0], roads[247][0])
    # Обходим приподнятый стык на оси улицы сразу за поворотом.
    main[np.all(main == roads[11][4], axis=1), 0] += .95
    nodes = [first, first+5*f, roads[247][1], *main]
    if via:
        # Через магазин до Октябрьской, затем к югу до дороги 16.
        side = chain(roads, [63, 61, 93])
        assert np.array_equal(main[-1], side[0])
        rear = shop+HUBS[2, 0]*g
        nodes.extend([*side[1:-2], side[-2]+[1.1, 1.4], rear-10*g, rear, rear+10*g, *roads[83][::-1]])
        assert np.array_equal(side[-1], roads[83][-1])
    else:
        assert np.array_equal(main[-1], roads[15][0])
        nodes.extend(roads[15][1:])
    # Две ветви сходятся перед общим подъездом к боксам №10.
    line = chain(roads, [16, 17, 18, 283, -19, -20, -21, -22, -23])
    assert np.array_equal(line[0], nodes[-1])
    assert np.array_equal(line[-1], roads[151][0])
    nodes.extend(line[1:])
    # Как в BoxRoute, объезжаем неровные стыки покрытия на Энергетиков.
    smooth = bypass(nodes, "R")
    nodes = []
    for a, b in zip(smooth[:-1], smooth[1:]):
        nodes.append(a)
        for y, shift in ((-1350., 0.), (-1371., -1.04), (-1390., -1.04), (-1413., 0.)):
            if b[1] < y < a[1]:
                nodes.append(a+(b-a)*((y-a[1])/(b[1]-a[1]))+np.array([shift, 0.]))
    entry = ENTRY+[0., .68]
    nodes.extend([line[-1], [84.3, entry[1]], entry+HUBS[2, 0]*FACING])
    rear, fw = np.array(list(drive(nodes))).transpose(1, 0, 2)
    box, facing, _ = yard
    assert np.allclose(fw[-1], facing[0]) and np.allclose(box[0], entry)
    poses = np.vstack([np.c_[rear-HUBS[2, 0]*fw, fw], np.c_[box, facing]])
    return poses[np.r_[True, np.linalg.norm(np.diff(poses[:, :2], axis=0), axis=1)>1.e-5]]


def arrivals(data, world, roads, stops, radius):
    traffic = list(lanes(data/"runtime/traffic.bin"))
    parked, rows = [], []
    for name, (p, f) in stops.items():
        edge = {"Start": 247, "Shop": 93, "Garage": 151}[name]
        lane = min(project(line, p)[0] for line in traffic)
        other = min(project(line, p)[0] for i, line in enumerate(roads) if i != edge)
        assert lane > 7.5 and other > 25.
        assert min(np.linalg.norm(q-p) for k, (q, _) in stops.items() if k != name) > 2*radius
        trial, exits = [], []
        for shift in (0., -radius, radius, -.5*radius, .5*radius):
            for angle in np.radians([0., -6., 6.]):
                facing = np.cos(angle)*f+np.sin(angle)*right(f)
                for side in ([0.] if abs(shift) == radius else [0., -.12, .12]):
                    q = p+shift*f+side*right(f)
                    assert np.linalg.norm(q-p) <= radius+1.e-6
                    trial.append(np.r_[q, facing])
                    for door in (q+.08*facing-1.485*right(facing), q-.65*facing+1.60*right(facing)):
                        exits.append((door, facing))
        # У боксов есть плитка с растительностью без отдельного декора.
        # around обрабатывает обе группы независимо.
        tiles = [t for t in world["tiles"] if t["mesh"] and np.linalg.norm(np.array(t["center"][:2])*.01-p)<350.]
        floor, _ = triangles(data/"meshes", tiles, np.array([p-6., p+6.]))
        terrain = np.array([tri for _, tri in floor])
        scene = np.concatenate([part[((part.max(1)[:, :2]>=p-6.) & (part.min(1)[:, :2]<=p+6.)).all(1)]
                                for part, _ in around(data, tiles, np.array([q for q, _ in exits]))])
        for door, facing in exits:
            clear(scene, door, facing, height(terrain, door)+.04, (.39, .39, .93))
        parked.append(trial)
        rows.append([name, edge, *np.round([*p, np.arctan2(*f[::-1]), lane, other], 6), len(trial), 2*len(trial)])
    return np.array(parked), rows


def playback(program, s, yaw, speed, halts, hz):
    """Повтор расчётного заезда через тот же Cargo::Shake, что в TickDelivery."""
    v = speed/3.6
    time = np.r_[0., np.cumsum(2.*np.diff(s)/(v[:-1]+v[1:]))]
    readings, peak = 0, 0.
    for start, stop in zip(halts, halts[1:]):
        t = np.r_[np.arange(time[start], time[stop], 1./hz), time[stop]]
        i = np.searchsorted(time, t, side="right").clip(start+1, stop)-1
        dt = t-time[i]
        instant = v[i] + dt*(v[i+1]-v[i])/(time[i+1]-time[i])
        pos = s[i]+.5*(v[i]+instant)*dt
        heading = np.interp(pos, s, yaw)
        vectors = np.c_[np.r_[1./hz, np.diff(t)], instant*np.cos(heading), instant*np.sin(heading)]
        # Последний отрезок может оказаться короче точности представления времени.
        vectors = vectors[vectors[:, 0] > 1.e-8]
        result = subprocess.check_output([program, "--road"], input=vectors.astype("=f8").tobytes())
        frames, high = result.split()
        assert len(vectors) == int(frames)
        peak = max(peak, float(high))
        readings += int(frames)
    return readings, round(peak, 5)


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("data", type=Path)
    cli.add_argument("out", type=Path)
    cli.add_argument("--ground", type=Path, required=True)
    cli.add_argument("--cargo", type=Path, help="DeliveryCargo из Tests/DeliveryReview.sh")
    args = cli.parse_args()
    data, out = args.data, args.out
    out.mkdir(exist_ok=True, parents=True)
    world = json.loads((data/"runtime/world.json").read_bytes())
    osm = json.loads((data/"osm.json").read_bytes())
    car = world["vehicles"][3]
    assert car["body"] == "torp" and "localOverride" not in car
    roads = [np.array(r)*.01 for r in world["roads"]]
    poi = {p["id"]: np.array(p["position"][:2])*.01 for p in world["poi"]}
    yard = course()
    stops = points(roads, poi, osm, yard)
    radius = verify(stops, out)
    parked, names = arrivals(data, world, roads, stops, radius)
    direct, via = [route(roads, poi, stops, yard, visit) for visit in (False, True)]
    at_shop = np.linalg.norm(via[:, :2]-stops["Shop"][0], axis=1).argmin()
    assert np.allclose(via[[0, at_shop, -1]], parked[:, 0], atol=1.e-6, rtol=0.)
    assert np.allclose(direct[[0, -1]], via[[0, -1]], atol=1.e-6, rtol=0.)
    assert np.linalg.norm(direct[:, :2]-stops["Shop"][0], axis=1).min() > radius

    # Общие отрезки и остановки достаточно проверить один раз.
    samples = np.vstack([direct, via, parked.reshape(-1, 4)])
    _, first, back = np.unique(samples, axis=0, return_index=True, return_inverse=True)
    order = first.argsort()
    z, gap, wheels = checks(data, world, args.ground, samples[first[order]])
    a, b, rest = np.split(order.argsort()[back.ravel()], [len(direct), len(direct)+len(via)])
    for row, ids in zip(names, rest.reshape(3, -1)):
        row.append(round(gap[ids].min(), 4))
    table(out/"delivery-stops.csv", "stop road x_m y_m yaw_rad lane_m other_road_m parked_poses exits building_gap_m", names)

    rows, traces, paths, loads = [], [], [], []
    for plan, (poses, ids) in enumerate([(direct, a), (via[:at_shop+1], b[:at_shop+1]), (via, b)], 1):
        n = len(poses)
        xy, fw = poses[:, :2], poses[:, 2:]
        s = distance(xy)
        yaw = np.unwrap(np.arctan2(fw[:, 1], fw[:, 0]))
        assert np.diff(s).max() < .26 and np.abs(np.diff(yaw)).max() < .06
        gear = np.sign(np.sum(np.diff(xy, axis=0)*fw[:-1], axis=1))
        assert (gear == 1.).all()
        step = np.abs(np.diff(wheels[ids], axis=0)).max(axis=0)*1000.
        assert np.all(step < 50.)
        halts = [0, at_shop, n-1] if plan == 3 else [0, n-1]
        # Каждый отрезок до остановки проверяется на 30, 60 и 120 Гц.
        speed, duration = motion(s, yaw, gear, halts)
        assert np.array_equal(np.flatnonzero(speed == 0.), halts)
        # Верхняя оценка горизонтального ускорения при плавной езде.
        v2 = (speed/3.6)**2
        peak = np.hypot(np.diff(v2)*.5, np.maximum(v2[1:], v2[:-1])*np.diff(yaw))/np.diff(s)
        assert peak.max() <= 3.50001
        if args.cargo:
            for hz in (30, 60, 120):
                loads.append([plan, hz, *playback(args.cargo, s, yaw, speed, halts, hz)])
        stats = [*np.round([s[halts[1]], s[-1]-s[halts[1]], s[-1], duration, peak.max()], 3),
                 n, 4*n, round(gap[ids].min(), 4), *np.round(step, 2)]
        rows.append([plan, "shop" if plan != 1 else "garage", "garage" if plan == 3 else "", *stats])
        keep = np.unique(np.r_[0:n:24, halts, np.flatnonzero(abs(np.diff(yaw))>.02)])
        traces.extend([[plan, *np.round([s[i], *xy[i], z[ids[i], 0], yaw[i]], 6), round(speed[i], 2)] for i in keep])
        paths.append((xy, s, speed))
        print(f"DeliveryRoad {plan}: {s[-1]:.3f} m, {duration:.3f} s, gap {gap[ids].min():.3f} m, "
              f"max step {step.max():.2f} mm, peak {peak.max():.2f} m/s²")
    table(out/"delivery-road.csv", "plan first second first_m second_m total_m moving_s peak_bound_mps2 poses "
          "contacts building_gap_m max_fl_mm max_fr_mm max_rl_mm max_rr_mm", rows)
    table(out/"delivery-path.csv", "plan arc_m x_m y_m z_m yaw_rad speed_kph", traces)
    if args.cargo:
        table(out/"delivery-playback.csv", "plan hz frames peak_filtered_mps2", loads)
    draw(out/"delivery-road.svg", roads, paths)


def draw(file, roads, paths):
    white, dim, mint, gold = "#f2f4ee", "#b1c7d4", "#6de5c3", "#ffbe6b"
    svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="1120" height="730" viewBox="0 0 1120 730">',
           '<title>До первой получки. Три маршрута доставки по Харовску</title>',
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

    def project_xy(points):
        return [363, 276]+points[..., ::-1]*(-.454, .454)

    def path(xy, color, dash=""):
        keep = np.r_[0:len(xy):12, len(xy)-1]
        line(project_xy(xy[keep]), "#0a1520", 9)
        line(project_xy(xy[keep]), color, 4, dash)

    x1, x2, x3 = (item[0] for item in paths)
    violet = "#d2b2ff"
    text(22, 44, "35    /    До первой получки", 27, white, 700)
    text(22, 74, "Харовск    ·    Кому отдать последний комплект стоек?", 18, dim)
    text(1098, 45, "Читырка    /    30, 60, 120 Гц", 18, white, 700, "end")
    text(1098, 73, "Кинематическая проверка пути", 16, dim, 400, "end")
    rect = '<rect x="22" y="94" width="1076" height="336" rx="8" fill="#182b3b"/>'
    svg.append(f'<defs><clipPath id="city">{rect}</clipPath></defs><g clip-path="url(#city)">{rect}')
    for road in roads:
        p = project_xy(road)
        if (p.max(0) > [20, 92]).all() and (p.min(0) < [1100, 432]).all():
            line(p, "#344d60", 3)
    # Общие участки обозначены белым, две разные ветви показаны в одном масштабе.
    pre = (x1[:len(x2)] != x2).any(1).argmax()
    post = (x1[::-1] != x3[-len(x1):][::-1]).any(1).argmax()
    assert pre > 100 and post > 100
    path(x1[:pre], white)
    path(x1[-post:], white)
    path(x1[pre-1:-post+1], mint)
    path(x2[pre-1:], gold)
    path(x3[len(x2)-1:-post+1], violet, "9 6")
    start, shop, garage = project_xy(np.array([x1[0], x2[-1], x1[-1]]))
    for point, color in [(start, white), (shop, gold), (garage, mint)]:
        dot(point, color)
    text(43, 130, "↑ С", 18, white, 700)
    text(43, 409, "Двор Ромы", 17, white, 700)
    text(330, 166, "Магазин запчастей", 17, gold, 700, "middle")
    line([(330, 176), shop-[0, 9]], gold, 1.6)
    text(1053, 265, "Гараж БПАН", 17, mint, 700, "end")
    line([(1030, 272), garage-[0, 9]], mint, 1.6)
    line([(960, 407), (1050.8, 407)], white, 3)
    text(1005, 393, "200 м", 14, white, 400, "middle")
    line([(518, 124), (552, 124)], white, 3)
    text(563, 129, "Общий путь", 15, white)
    line([(739, 124), (778, 124)], violet, 3, "9 6")
    text(789, 129, "Из магазина за стойками Данка", 15, violet)
    svg.append("</g>")

    text(22, 466, "Скорость по пути, км/ч", 18, white, 700)
    text(1098, 466, "Без учёта времени погрузки и разговоров", 15, dim, 400, "end")
    for i, ((_, s, v), color, caption) in enumerate(zip(paths, (mint, gold, violet),
            ("В гараж к Бпанчику", "В магазин", "В магазин, затем в гараж"))):
        x = 22+364*i
        text(x, 504, f"{i+1}   /   {caption}", 18, color, 700)
        text(x, 529, f"{s[-1]/1000:.3f} км".replace(".", ","), 16, white)
        for value in (0, 25, 50):
            y = 650-1.8*value
            text(x+23, y+5, str(value), 13, dim, anchor="end")
            line([(x+34, y), (x+330, y)], "#354e61", 1)
        pos = np.c_[x+34+s/s[-1]*296, 650-v*1.8]
        keep = np.unique(np.r_[0:len(s):14, np.flatnonzero(v == 0.), np.flatnonzero(np.abs(np.diff(v, 2))>.4)+1])
        line(pos[keep], color, 2.3)
        for p in pos[v == 0.]:
            dot(p, color)
        if i == 2:
            text(pos[len(x2)-1, 0], 678, "Магазин", 14, gold, anchor="middle")
        text(x+34, 678, "Двор", 14, dim)
        text(x+330, 678, "Магазин" if i == 1 else "Гараж", 14, color, anchor="end")
    text(22, 714, "Статическая геометрия P35M и TrafficGround. Без UE и движущегося транспорта.", 14, dim)
    text(1098, 714, "© Участники OpenStreetMap, ODbL 1.0", 14, dim, anchor="end")
    svg.append("</g></svg>")
    file.write_text("\n".join(svg)+"\n", encoding="utf-8")


if __name__ == "__main__":
    main()
