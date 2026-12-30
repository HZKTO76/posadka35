"""Три участка рейса №3. Запуск из unreal/ после RestoreData (Python, NumPy, Pillow, C++20)
  python -B Tests/FreightRoute.py Content/PosadkaData Saved/Freight
С --ground можно указать собранный TrafficGround. Координаты UE в метрах.
trace.csv — центры машины через ~25 см, A или B до АЗС, R обратно.
У АЗС последняя точка выезда совпадает с первой точкой возврата.
TrafficGround в stderr также считает повторы последней позы до полного блока.
Геометрический тест world.json и P35M вне UE, без потока, динамики и декора.
© Участники OpenStreetMap, ODbL 1.0.
"""
import argparse
import csv
import json
from pathlib import Path

import numpy as np

from CafeRoute import drive, project, unit
from DebtRoute import HUBS, RADIUS, buildings, chain, inspect


MAIN = [15, 16, 17, 18, 283, -19, -20, -21]
NORTH = [63, 61, 60, 69, 296, 70, 71, 72, 73, 74, 120]
STOPS = {'A': ('привокзал', 'дк', 'азс'), 'B': ('привокзал', 'стадион', 'азс'),
         'R': ('азс', 'привокзал')}


def bypass(nodes, route):
    # Аккуратно смещаемся в пределах полотна. На Энергетиков
    # у Y = −519 м грунт выходит поверх асфальта на оси дороги.
    adjusted = [nodes[0]]
    for start, end in zip(nodes, nodes[1:]):
        shifts = []
        if route != 'B' and start[0] > 0 and end[0] > 0:
            for y, x in ((-493,0.),(-514,-1.),(-530,-1.),(-552,0.),
                         (-878,0.),(-900,-1.65),(-913,-1.65),(-940,0.)):
                if min(start[1], end[1]) < y < max(start[1], end[1]):
                    shifts.append(((y-start[1])/(end[1]-start[1]), (x, 0.)))
        if route == 'A' and start[0] > 0 and end[0] < -150:
            for x, y in ((10,0.),(-15,-1.3),(-32,-1.3),(-52,0.)):
                shifts.append(((x-start[0])/(end[0]-start[0]), (0., y)))
        for u, delta in sorted(shifts):
            adjusted.append(start+u*(end-start)+delta)
        adjusted.append(end)
    return adjusted


def path(roads, poi, route):
    # Обе ветви проходят по Майскому переулку в одном направлении.
    # У АЗС дорога продолжается без смены курса, поворота камеры и телепорта.
    arch, fuel = roads[46], roads[111]
    station = project(poi['привокзал'], *arch[1:3])
    pump = project(poi['азс'], *fuel[6:8])
    if route == 'R':
        line = chain(roads, [22] + [-i for i in reversed(MAIN)] + [-13, -12])
        assert np.array_equal(fuel[-1], line[0]) and np.array_equal(line[-1], arch[0])
        nodes = [pump, fuel[7], *line, arch[1], station]
    else:
        ids = [*MAIN, -121] if route == 'A' else NORTH
        line = chain(roads, [12, 13, *ids, -109])
        assert np.array_equal(arch[0], line[0]) and np.array_equal(line[-1], fuel[0])
        if route == 'B':
            # Уводим наружные колёса от грунтовой кромки на углу Калинина.
            line[np.all(line == roads[60][0], axis=1)] += (1.1, 1.4)
        nodes = [station, arch[1], *line, *fuel[1:7], pump]

    # Как в DebtRoute, учитываем разницу между центром машины и задней осью.
    nodes[0] = nodes[0]+HUBS[2, 0]*unit(nodes[1]-nodes[0])
    nodes[-1] = nodes[-1]+HUBS[2, 0]*unit(nodes[-1]-nodes[-2])
    rear, facing = np.array(list(drive(bypass(nodes, route)))).transpose(1, 0, 2)
    return rear-facing*HUBS[2, 0], facing


def draw(path, roads, rail, poi, legs, lengths):
    def xy(p):
        return 310-.58*p[1], 390+.58*p[0]

    def line(points, color, width, dash='none'):
        pairs = ' '.join('%.1f,%.1f' % xy(p) for p in points)
        svg.append(f'<polyline fill="none" points="{pairs}" stroke="{color}" '
                   f'stroke-width="{width}" stroke-dasharray="{dash}"/>')

    svg = ["""<svg xmlns="http://www.w3.org/2000/svg" width="1180" height="735" viewBox="0 0 1180 735">
<title>Харовск. Рейс от вокзала и обратно</title>
<defs><clipPath id="map"><rect x="16" y="94" width="1148" height="570"/></clipPath></defs>
<rect width="1180" height="735" fill="#101b25"/>
<g font-family="DejaVu Sans, sans-serif" fill="#eef5fa">
<text x="34" y="43" font-size="27" font-weight="bold">03   Харовск   /   Рейс от вокзала</text>
<text x="874" y="43" font-size="17">Радиус остановки — 45 м</text>"""]
    for i, (label, color, width, dash) in enumerate([
        ('A   Через ДК', '#50d9ca', 9, 'none'),
        ('B   Через стадион', '#ffae50', 6, '12 5'),
        ('R   Назад к вокзалу', '#f8faff', 3, '4 5')]):
        x, key = 34+i*383, label[0]
        line_key = f'<path d="M{x} 71 h60" stroke="{color}" stroke-width="{width}" stroke-dasharray="{dash}"/>'
        svg.append(line_key)
        svg.append(f'<text x="{x+78}" y="77" font-size="17">{label} · {lengths[key]:.0f} м</text>')
    svg.append('<g clip-path="url(#map)"><rect x="16" y="94" width="1148" height="570" fill="#1a2936"/>')
    for road in roads:
        if np.all(road.max(0) >= (-520, -1500)) and np.all(road.min(0) <= (500, 520)):
            line(road, '#374c60', 4)
    line(rail, '#9cb3c4', 3, '2 4')
    line(legs['A'][0][::5], '#50d9ca', 9)
    line(legs['B'][0][::5], '#ffae50', 6, '12 5')
    line(legs['R'][0][::5], '#f8faff', 3, '4 5')
    for key, label, dx, dy in [('привокзал', 'Вокзал', 42, 7), ('дк', 'ДК', -32, 55),
                               ('стадион', 'Стадион', 30, 14), ('азс', 'АЗС', -139, -3)]:
        x, y = xy(poi[key])
        svg.append(f"""<circle cx="{x}" cy="{y}" r="{RADIUS*.58}" fill="#ddeeff" fill-opacity=".18" stroke="#95afc5"/>
<circle cx="{x}" cy="{y}" r="5" fill="white" stroke="#101b25" stroke-width="2"/>
<rect x="{x+dx-8}" y="{y+dy-23}" width="102" height="33" rx="4" fill="#101b25"/>
<text x="{x+dx}" y="{y+dy}" font-size="18">{label}</text>""")
    svg.append("""<path d="M930 620 h174" stroke="#eef5fa" stroke-width="3"/>
<text x="992" y="606" font-size="16">300 м</text></g>
<text x="34" y="703" font-size="16" fill="#afc5d7">Проверка геометрии по world.json и P35M вне UE. Север вверху. © Участники OpenStreetMap, ODbL 1.0.</text>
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
    poi = {p['id']: np.array(p['position'][:2])*.01 for p in world['poi']}
    osm = json.loads((data/'osm.json').read_bytes())
    out.mkdir(exist_ok=True, parents=True)
    legs = {key: path(roads, poi, key) for key in STOPS}
    for key in 'AB':
        for outbound, back in zip(legs[key], legs['R']):
            assert np.allclose(outbound[-1], back[0])
    rows, lengths = [], {}
    for key, (center, facing) in legs.items():
        distance = np.r_[0., np.cumsum(np.linalg.norm(np.diff(center, axis=0), axis=1))]
        assert np.diff(distance).max() < .27
        assert (facing[:-1]*facing[1:]).sum(1).min() > .998
        gap = buildings(osm['B'], center)
        assert gap.min() > .27
        heights, gravel = inspect(data, world, center, facing, args.ground)
        step = abs(np.diff(heights, axis=0)).max()
        assert step < .05
        lengths[key] = distance[-1]
        print(f'{key} · {distance[-1]:.2f} m, gap ≥ {gap.min():.2f} m, {heights.size} probes, '
              f'{gravel} gravel, max step {step*1000:.1f} mm')
        last = -1
        for name in STOPS[key]:
            offsets = np.linalg.norm(center-poi[name], axis=1)
            i = offsets.argmin()
            assert i > last and offsets[i] <= RADIUS
            rows.append([key, name, RADIUS, *np.round([*center[i], offsets[i], distance[i]], 3),
                         len(center), heights.size, gravel, round(gap.min(), 3), round(1000*step, 2)])
            last = i
        if key in 'AB':
            other = 'стадион' if key == 'A' else 'дк'
            assert np.linalg.norm(center-poi[other], axis=1).min() > RADIUS
    with (out/'freight-stops.csv').open('w', encoding='utf-8', newline='') as fp:
        table = csv.writer(fp, lineterminator='\n')
        table.writerow(['route', 'poi', 'radius_m', 'x_m', 'y_m', 'to_poi_m', 'route_m', 'poses',
                        'wheel_probes', 'gravel_probes', 'min_building_gap_m', 'max_wheel_step_mm'])
        table.writerows(rows)
    with (out/'trace.csv').open('w', encoding='utf-8', newline='') as fp:
        table = csv.writer(fp, lineterminator='\n')
        table.writerow(['route','x','y'])
        for key, (center, _) in legs.items():
            for x, y in center:
                table.writerow([key, f'{x:.5f}', f'{y:.5f}'])
    rail = np.array(osm['rail'])[:, ::-1] * (1, -1)
    draw(out/'freight-route.svg', roads, rail, poi, legs, lengths)


if __name__ == '__main__':
    main()
