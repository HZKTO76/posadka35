"""№9. Достижимость четырёх зон на дорожной сетке Харовска, оси UE, метры.
Из unreal/ после RestoreData (Python, NumPy и Pillow):
  python -B Tests/CafeRoute.py Content/PosadkaData Saved/Cafe
Геометрическая проба, без UE, движения других машин и декора.
© Участники OpenStreetMap, ODbL 1.0.
"""
import argparse
import csv
import json
from pathlib import Path

import numpy as np

from StationRoad import HUBS, buildings
from TrafficEndSurface import paving, support


STOPS = {'продукты': 45., 'запчасти': 35., 'полиция': 35., 'площадь': 35.}
STEP = .25


def unit(v):
    return v / np.linalg.norm(v)


def right(v):
    return v[..., ::-1] * (-1, 1)


def project(p, a, b):
    return a + (b-a)*np.clip((p-a)@(b-a)/((b-a)@(b-a)), 0., 1.)


def drive(points, radius=4.5):
    """Путь задней оси. Касательная дуга вместо мгновенного поворота в вершине."""
    a = points[0]
    for i, b in enumerate(points[1:], 1):
        f = unit(b - a)
        turn = 0.
        if i+1 < len(points):
            g = unit(points[i+1] - b)
            turn = np.arctan2(g@right(f), g@f)
        corner = b - f*radius*np.tan(abs(turn)*.5)
        assert (corner-a)@f > 0.
        for p in np.linspace(a, corner, int(np.ceil(np.linalg.norm(corner-a)/STEP)), endpoint=False):
            yield p, f
        if turn:
            r = np.sign(turn)*radius
            for angle in np.linspace(0., turn, int(np.ceil(r*turn/STEP)), endpoint=False):
                heading = f*np.cos(angle)+right(f)*np.sin(angle)
                yield corner + r*right(f-heading), heading
            a = corner + r*right(f-g)
    yield b, f


def route(roads, poi):
    # world.roads нумеруются с нуля. Общие концы проверяем до скругления.
    octo, kalinin, lenin, square = (roads[i] for i in (83, 93, 60, 88))
    assert np.array_equal(octo[-1], kalinin[-1]) and np.array_equal(kalinin[-1], square[0])
    assert np.array_equal(lenin[0], kalinin[0])
    start = project(poi[0], *octo[1:3])
    lot = project(poi[2], *lenin)
    finish = project(poi[3], *square[1:])
    # В начале и конце совмещаем с проекцией POI центр машины.
    start += HUBS[2, 0]*unit(octo[2]-octo[1])
    finish += HUBS[2, 0]*unit(square[2]-square[1])
    f = unit(lenin[1]-lenin[0])
    r = right(f)
    # У стоянки сдаём назад один раз. Три дуги с противоположным
    # поворотом руля при смене передачи. До и после них машина остановлена.
    radius, offset = 4.2, 2.45
    a = np.arccos(.5 - offset/(2*radius))
    # На углу Калинина объезжаем край грунтовки. Для разворота
    # проезжаем 12 м после отметки, минуя неровность у края асфальта.
    turn = lenin[0] + np.array([1.1, 1.4])
    lot = lot + 12*f
    rear = lot + r*offset
    yield from drive([start, *octo[2:], turn, lot-50*f-1.3*r, rear-10*f, rear])
    for t0, t1, gear in ((0., a, 1), (a, np.pi-a, -1), (np.pi-a, np.pi, 1)):
        for t in np.linspace(t0, t1, int(np.ceil((t1-t0)*radius/STEP))+1)[1:]:
            p = rear + gear*radius*((np.sin(t)-np.sin(t0))*f + (np.cos(t)-np.cos(t0))*r)
            yield p, np.cos(t)*f-np.sin(t)*r
        rear = p
    assert np.allclose(rear, lot-r*offset)
    back = drive([rear, rear-2*f, lot-22*f, lot-50*f-1.3*r, turn, *square[:2], finish])
    next(back)  # Общая точка с последней дугой.
    yield from back


def draw(path, roads, poi, stops, center, split, length):
    # Север вверху. В UE X на юг, Y на запад.
    def xy(p):
        return 420-1.8*p[1], 710+1.8*p[0]

    def line(points, color, width, extra=''):
        pairs = ' '.join('%.1f,%.1f' % xy(p) for p in points)
        svg.append(f'<polyline fill="none" points="{pairs}" stroke="{color}" stroke-width="{width}" {extra}/>')

    svg = [f"""<svg xmlns="http://www.w3.org/2000/svg" width="840" height="950" viewBox="0 0 840 950">
<title>Харовск. Маршрут миссии 9 по world.json</title>
<defs><clipPath id="map"><rect x="20" y="100" width="800" height="760"/></clipPath></defs>
<rect width="840" height="950" fill="#111b25"/>
<g font-family="DejaVu Sans, sans-serif" fill="#ecf3fa">
<text x="40" y="46" font-size="28" font-weight="bold">09   У кофейни пусто   /   {length:.0f} м</text>
<text x="40" y="78" font-size="18" fill="#59dbd2">До выдачи машины</text>
<text x="300" y="78" font-size="18" fill="#ffb458">После разворота на Ленина · пунктир</text>
<g clip-path="url(#map)">
<rect x="20" y="100" width="800" height="760" fill="#1a2936"/>"""]
    for road in roads:
        if np.all(road.max(0) >= (-350, -230)) and np.all(road.min(0) <= (90, 230)):
            line(road, '#3e5366', 8)
    for p, radius in zip(poi, STOPS.values()):
        x, y = xy(p)
        svg.append(f'<circle cx="{x}" cy="{y}" r="{1.8*radius}" stroke="#8ba2b7" fill="#8ba2b7" fill-opacity=".14"/>')
    line(center[:split+1:2], '#59dbd2', 6)
    line(center[split::2], '#ffb458', 4, 'stroke-dasharray="10 6"')
    labels = ['Кубена · 45 м', 'Аванс · 35 м', 'Стоянка · 35 м', 'Площадь · 35 м']
    for i, (p, stop, label) in enumerate(zip(poi, stops, labels)):
        x, y = xy(p)
        dx, dy = [(-223, 5), (-245, 73), (30, -9), (25, -15)][i]
        u, v = xy(stop)
        svg.append(f"""<circle cx="{x}" cy="{y}" r="4" fill="#8ba2b7"/>
<circle cx="{u}" cy="{v}" r="5" fill="white" stroke="#111b25" stroke-width="2"/>
<rect x="{x+dx-8}" y="{y+dy-23}" width="193" height="34" rx="4" fill="#111b25"/>
<text x="{x+dx}" y="{y+dy}" font-size="18">{i+1}   {label}</text>""")
    svg.append("""<path d="M690 817 h90" stroke="#ecf3fa" stroke-width="3"/>
<text x="710" y="805" font-size="15">50 м</text></g>
<text x="40" y="894" font-size="17">Белые точки — остановки. С квитанцией проезжаем мимо магазина.</text>
<text x="40" y="924" font-size="14" fill="#afc5d7">Проба по world.json и P35M вне UE. © Участники OpenStreetMap, ODbL 1.0.</text>
</g></svg>""")
    path.write_text('\n'.join(svg), encoding='utf-8')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data', type=Path)
    parser.add_argument('out', type=Path)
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
    # Опора всех четырёх колёс на открытом асфальте P35M выше рельефа.
    wheels = center[:, None] + np.einsum('kj,pji->pki', HUBS[:, :2], np.stack((facing, right(facing)), axis=1))
    tiles = [t for t in world['tiles'] if t['mesh'] and
             np.all(np.abs(np.array(t['center'][:2])*.01-center.mean(0)) < np.ptp(center, axis=0)+260)]
    layers, = paving({'tiles':tiles}, [(center, None)], [data/'meshes'])
    heights = support(layers, wheels.reshape(-1, 2))
    step = abs(np.diff(heights, axis=0)).max()
    assert step < .025
    print(f'{heights.size} wheel probes, max step {1000*step:.1f} mm')
    out.mkdir(exist_ok=True, parents=True)
    # Первый подход. Иначе при обратном проезде алгоритм мог бы выбрать
    # остановку у магазина уже после выдачи машины.
    split = np.argmin(center[:, 0])
    stops = []
    with (out/'stops.csv').open('w', encoding='utf-8', newline='') as fp:
        table = csv.writer(fp, lineterminator='\n')
        table.writerow(['id','radius_m','poi_x_m','poi_y_m','stop_x_m','stop_y_m','gap_m','route_m','leg_m'])
        last = 0
        for (key, radius), p in zip(STOPS.items(), poi):
            d = np.linalg.norm(center-p, axis=1)
            i = d[:split].argmin() if key != 'площадь' else split+d[split:].argmin()
            stops.append(center[i])
            assert i >= last and d[i] < radius
            values = [radius, *p, *center[i], d[i], distance[i], distance[i]-distance[last]]
            row = [key, *np.round(values, 2)]
            table.writerow(row)
            print(*row)
            last = i
    draw(out/'route.svg', roads, poi, stops, center, split, distance[-1])


if __name__ == '__main__':
    main()
