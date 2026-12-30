"""Два первых дела Царёва. Из unreal/ после RestoreData (Python, NumPy, Pillow):
  python -B Tests/DebtRoute.py Content/PosadkaData Saved/Debt
Нужны Python, NumPy, Pillow и c++ с поддержкой C++20. Можно передать
--ground путь_к_собранному_TrafficGround. Позиции в тесте C++ дополнены
последней до целого числа блоков. В отчёте Python только пройденный путь.
Геометрическая проба world.json и P35M вне UE, без трафика и декора.
Оси UE, метры. © Участники OpenStreetMap, ODbL 1.0.
"""
import argparse
import csv
import json
import sys
from pathlib import Path

import numpy as np

from CafeRoute import STEP, drive, project, right, unit
from StationRoad import HUBS, OFFSETS, buildings, ground
from TrafficEndSurface import paving, support


STOPS = ('продукты', 'гараж', 'привокзал')
RADIUS = 45.


def chain(roads, ids):
    """Склеиваем только общие узлы. Минус означает обратное направление."""
    path = []
    for i in ids:
        road = roads[abs(i)][::1 if i > 0 else -1]
        if path:
            assert np.array_equal(path[-1], road[0]), i
            path.extend(road[1:])
        else:
            path.extend(road)
    return np.array(path)


def route(roads, poi):
    octo = roads[83]
    main = chain(roads, [16, 17, 18, 283, -19, -20, -21, -22, -23])
    station = chain(roads, [-15, -13, -12])
    assert np.array_equal(station[-1], roads[46][0])
    assert np.array_equal(octo[0], main[0]) and np.array_equal(station[0], main[0])
    start = project(poi[0], *octo[1:3]) + HUBS[2, 0]*unit(octo[1]-octo[2])
    finish = project(poi[2], *roads[46][1:3]) + HUBS[2, 0]*unit(roads[46][2]-roads[46][1])

    # Разворот в три приёма у гаража с остановками перед сменой передачи.
    f = unit(main[-1]-main[-2])
    r = right(f)
    radius, offset = 4.2, 2.45
    a = np.arccos(.5-offset/(2*radius))
    pivot = main[-1]+4*f
    # Поперечное смещение на Энергетиков. Уходим от неровностей
    # в центре полотна, в том числе от выхода грунта на Y = −519 м.
    adjusted = []
    for a0, b0 in zip(main, main[1:]):
        adjusted.append(a0)
        for y, shift in ((-493,0.),(-514,1.),(-530,1.),(-552,0.),(-878,0.),(-900,1.65),
                        (-913,1.65),(-940,0.),(-1350,0.),(-1371,1.04),(-1390,1.04)):
            if b0[1]<y<a0[1]:
                adjusted.append(a0+(b0-a0)*((y-a0[1])/(b0[1]-a0[1]))-np.array([shift,0.]))
    main = np.array([*adjusted, main[-1]])
    apex = pivot-21*f
    rear = pivot+offset*r
    yield from drive([start, octo[1], *main[:-1], apex, rear-4*f, rear])
    for t0, t1, gear in ((0., a, 1), (a, np.pi-a, -1), (np.pi-a, np.pi, 1)):
        for t in np.linspace(t0, t1, int(np.ceil((t1-t0)*radius/STEP))+1)[1:]:
            p = rear + gear*radius*((np.sin(t)-np.sin(t0))*f + (np.cos(t)-np.cos(t0))*r)
            yield p, np.cos(t)*f-np.sin(t)*r
        rear = p
    assert np.allclose(rear, pivot-r*offset)
    back = drive([rear, rear-12*f, *main[-2:0:-1], *station, roads[46][1], finish])
    next(back)
    yield from back


def crossing_support(part, xy):
    # У железной дороги верхнее покрытие включает гравий. Выбираем
    # верхний слой, сохраняя фактический номер материала 63 или 75.
    z = {m: np.full(len(xy), -np.inf) for m in (63, 75, 78)}
    for material, (a, b, c) in part:
        u, v = b-a, c-a
        det = u[0]*v[1]-u[1]*v[0]
        if det >= -1.e-8:
            continue
        x, y = (xy-a[:2]).T
        d, e = (x*v[1]-y*v[0])/det, (y*u[0]-x*u[1])/det
        h = a[2]+d*u[2]+e*v[2]
        hit = (d >= -1.e-5) & (e >= -1.e-5) & (d+e <= 1.00001)
        z[material][hit] = np.maximum(z[material][hit], h[hit])
    road = np.maximum(z[63], z[75])
    assert np.isfinite(z[78]).all() and (road >= z[78]).all()
    gravel = z[75] > z[63]
    assert ((xy[gravel, 1] >= 256) & (xy[gravel, 1] <= 277)).all()
    return road.reshape(-1, 4), gravel.sum()


def inspect(data, world, center, facing, binary):
    wheels = center[:, None] + np.einsum('kj,pji->pki', HUBS[:, :2], np.stack((facing, right(facing)), axis=1))
    # Разбиваем выборку по 100 м, включая треугольники соседних плиток.
    chunks = [slice(i, i+400) for i in range(0, len(center), 400)]
    locations = [(center[chunk], None) for chunk in chunks]
    xy = center[::100]
    tiles = [t for t in world['tiles'] if t['mesh'] and
             (np.abs(np.array(t['center'][:2])*.01-xy).max(1)<300.).any()]
    layers = paving({'tiles':tiles}, locations, [data/'meshes'])
    # Стены плиток и полная опора из TrafficGround. Его адаптер ожидает
    # блоки фиксированной длины, последний дополняем позой у вокзала.
    yaw = np.arctan2(facing[:, 1], facing[:, 0])
    routes = []
    for i in range(0, len(center), len(OFFSETS)):
        indices = np.minimum(i+np.arange(len(OFFSETS)), len(center)-1)
        routes.append((0, None, center[indices], yaw[indices], None))
    surface = ground(binary, data, world, tiles, routes, sys.stderr).reshape(-1, 3)[:len(center)]
    assert np.isfinite(surface).all()
    print('Pitch/roll maxima (deg)', np.degrees(abs(surface[:, 1:]).max(0)))
    result = []
    gravel = 0
    for part, chunk in zip(layers, chunks):
        xy = wheels[chunk].reshape(-1, 2)
        if ((xy[:, 1] >= 256) & (xy[:, 1] <= 277)).any():
            level, count = crossing_support(part, xy)
            gravel += count
            result.append(level)
        else:
            result.append(support(part, xy))
    return np.vstack(result), gravel


def draw(path, roads, rail, poi, stops, center, split, length):
    def xy(p):
        return 310-.53*p[1], 205+.53*p[0]

    def line(points, color, width, extra=''):
        pairs = ' '.join('%.1f,%.1f' % xy(p) for p in points)
        svg.append(f'<polyline fill="none" points="{pairs}" stroke="{color}" stroke-width="{width}" {extra}/>')

    svg = [f"""<svg xmlns="http://www.w3.org/2000/svg" width="1180" height="525" viewBox="0 0 1180 525">
<title>Харовск. Два первых дела Царёва</title>
<defs><clipPath id="map"><rect x="16" y="94" width="1148" height="365"/></clipPath></defs>
<rect width="1180" height="525" fill="#101b25"/>
<g font-family="DejaVu Sans, sans-serif" fill="#eef5fa">
<text x="34" y="43" font-size="27" font-weight="bold">Харовск   /   Два первых дела Царёва</text>
<text x="34" y="76" font-size="18" fill="#59dbd2">К гаражу · {length[0]:.0f} м</text>
<text x="285" y="76" font-size="18" fill="#ffb458">На вокзал · {length[1]:.0f} м · пунктир</text>
<text x="873" y="76" font-size="17">Радиус остановки — 45 м</text>
<g clip-path="url(#map)"><rect x="16" y="94" width="1148" height="365" fill="#1a2936"/>"""]
    for road in roads:
        if np.all(road.max(0) >= (-210, -1650)) and np.all(road.min(0) <= (500, 560)):
            line(road, '#374c60', 4)
    line(rail, '#9cb3c4', 3, 'stroke-dasharray="2 4"')
    for p in poi:
        x, y = xy(p)
        svg.append(f'<circle cx="{x}" cy="{y}" r="{RADIUS*.53}" fill="#ddeeff" fill-opacity=".16" stroke="#95afc5"/>')
    line(center[:split+1:5], '#59dbd2', 7)
    line(center[split::5], '#ffb458', 4, 'stroke-dasharray="10 6"')
    for p, label, (dx, dy) in zip(stops, ['1  Кубена', '2  Гараж', '3  Вокзал'], [(-48,-47), (-78,-48), (32,7)]):
        x, y = xy(p)
        svg.append(f"""<circle cx="{x}" cy="{y}" r="5" fill="white" stroke="#101b25" stroke-width="2"/>
<rect x="{x+dx-8}" y="{y+dy-23}" width="122" height="33" rx="5" fill="#101b25"/>
<text x="{x+dx}" y="{y+dy}" font-size="18">{label}</text>""")
    svg.append("""<path d="M920 411 h159" stroke="#eef5fa" stroke-width="3"/>
<text x="975" y="403" font-size="16">300 м</text></g>
<text x="34" y="496" font-size="16" fill="#afc5d7">Проверка геометрии по world.json и P35M вне UE. Север вверху. © Участники OpenStreetMap, ODbL 1.0.</text>
</g></svg>""")
    path.write_text('\n'.join(svg), encoding='utf-8')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data', type=Path)
    parser.add_argument('out', type=Path)
    parser.add_argument('--ground', type=Path)
    args = parser.parse_args()
    data, out = args.data, args.out
    world = json.loads((data/'runtime/world.json').read_bytes())
    roads = [np.array(line)*.01 for line in world['roads']]
    points = {p['id']: np.array(p['position'][:2])*.01 for p in world['poi']}
    poi = np.stack([points[key] for key in STOPS])
    rear, facing = np.array(list(route(roads, poi))).transpose(1, 0, 2)
    center = rear - facing*HUBS[2, 0]
    distance = np.r_[0., np.cumsum(np.linalg.norm(np.diff(center, axis=0), axis=1))]
    assert np.diff(distance).max() < .27
    assert (facing[:-1]*facing[1:]).sum(1).min() > .998
    osm = json.loads((data/'osm.json').read_bytes())
    gap = buildings(osm['B'], center)
    assert gap.min() > .27
    print(f'{len(center)} poses, {distance[-1]:.2f} m, building gap >= {gap.min():.2f} m')
    heights, gravel = inspect(data, world, center, facing, args.ground)
    step = abs(np.diff(heights, axis=0)).max()
    assert step < .05
    print(f'{heights.size} wheel probes, gravel {gravel}, max step {1000*step:.1f} mm')
    out.mkdir(exist_ok=True, parents=True)
    split = np.argmin(center[:, 1])
    stops, lengths = [], []
    with (out/'debt-stops.csv').open('w', encoding='utf-8', newline='') as fp:
        table = csv.writer(fp, lineterminator='\n')
        table.writerow(['id','radius_m','poi_x_m','poi_y_m','stop_x_m','stop_y_m','gap_m','route_m','leg_m'])
        last = 0
        for key, p in zip(STOPS, poi):
            d = np.linalg.norm(center-p, axis=1)
            i = d[:split].argmin() if key != 'привокзал' else split+d[split:].argmin()
            assert i >= last and d[i] < RADIUS
            values = [RADIUS, *p, *center[i], d[i], distance[i], distance[i]-distance[last]]
            row = [key, *np.round(values, 2)]
            table.writerow(row)
            print(*row)
            stops.append(center[i])
            lengths.append(distance[i]-distance[last])
            last = i
    rail = np.array(osm['rail'])[:, ::-1] * (1, -1)
    draw(out/'debt-route.svg', roads, rail, poi, stops, center, split, lengths[1:])


if __name__ == '__main__':
    main()
