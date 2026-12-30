"""№28. Статическая проверка четырёх путей на Читырке, смещение колёс из StationRoad.
  python3 -B Tests/DawnRoad.py Content/PosadkaData Saved/Dawn --ground Saved/TrafficGround
Из unreal/ после RestoreData. C++20, NumPy, SciPy, Pillow. Метры и радианы UE.
Геометрия P35M и © участники OpenStreetMap, ODbL 1.0. Названия встреч вымышлены.
"""
import argparse
import json
from pathlib import Path
import os
import subprocess
import sys
from tempfile import TemporaryDirectory

import numpy as np

from BoxRoute import contacts
from CafeRoute import drive, project as snap, right, unit
from DebtRoute import chain
from DitchRoute import distance, lanes
from GateRoute import table, turn
from ShrubSearch import heights
from StationRoad import HUBS, OFFSETS, buildings, ground, project
from TrafficEndSurface import paving
from WestRoute import candidates, collision, trace

HEADER = Path(__file__).resolve().parents[1]/'Source/Posadka35/PosadkaDawnRoad.h'
NAMES = ('Window', 'Motel', 'Foundry', 'Lift')
EDGES = dict(Start=113, Window=76, Motel=0, Foundry=52, Lift=7)


def sites(roads, poi):
    # Оси остановок, ориентация совпадает с направлением подъезда.
    f = unit(roads[113][0]-roads[113][1])
    yield 'Start', poi['црб']-6*f+2*right(f), f
    a, b = roads[76][1:3]
    f = unit(b-a)
    yield 'Window', (a+b)*.5+2.35*right(f), f
    f = unit(roads[0][1]-roads[0][0])
    yield 'Motel', roads[0][0]+161*f+4.4*right(f), f
    a, b = roads[52][4:6]
    f = unit(a-b)
    yield 'Foundry', snap(poi['леспром'], a, b)-(14.+HUBS[2, 0])*f+4.35*right(f), f
    a, b = roads[7]
    f = unit(a-b)
    yield 'Lift', (a+b)*.5+4.55*right(f), f


def route(roads, poi, stops, route_id):
    # Опорная линия №22. Начинаем от Читырки у ЦРБ в №21.
    # Ведём заднюю ось. Проверяем привязку к Южной после съезда.
    p, f = stops['Start']
    back = p+HUBS[2, 0]*f
    path = trace(roads, poi)
    assert np.array_equal(path[10], roads[113][0])
    nodes = [back, back+4*f, back+24*f-2*right(f), *path[10:]]
    finish, front = stops['Motel']
    nodes[-1] = finish+HUBS[2, 0]*front
    stop, g = stops[NAMES[route_id-1]]
    rear = stop+HUBS[2, 0]*g
    if route_id==1:
        # Заезд к мосту. Поворот на Ленинградскую на общем узле.
        i = next(i for i, q in enumerate(nodes) if np.array_equal(q, roads[70][0]))
        branch = chain(roads, [78, 77, 76])
        assert np.array_equal(nodes[i], branch[0])
        way = [*nodes[:i], *branch[:5], rear-12*g, rear]
        yield from drive(way, radius=5.5)
        start = yield from turn(rear, g, -4.70)
        nodes = [start, start-12*g, *branch[4::-1], *nodes[i+1:]]
    elif route_id==3:
        # Ступень у поперечного стыка обходим теми же полосами, что в №6.
        forest = roads[52]
        i = next(i for i, q in enumerate(nodes) if np.array_equal(q, forest[-1]))
        crossing = 2.35*right(unit(forest[5]-forest[6]))
        way = [*nodes[:i], *forest[:6:-1], forest[6]+crossing, forest[5]+crossing, rear-10*g, rear]
        yield from drive(way, radius=5.5)
        start = yield from turn(rear, g, -6.80)
        nodes = [start, start-9*g, forest[5]-crossing, forest[6]-crossing,
                 *forest[7:], *nodes[i+1:]]
    elif route_id==4:
        i = next(i for i, q in enumerate(nodes) if np.array_equal(q, roads[7][0]))
        assert np.array_equal(nodes[i-1], roads[7][1])
        nodes[i:i] = [rear-14*g, rear, rear+10*g]
    yield from drive(nodes, radius=5.5)


def header_check(stops):
    # Сравнение с реально скомпилированными Target и Distance. Временный
    # бинарник не нужен для последующего запуска игры.
    source = r"""
#include "PosadkaDawnRoad.h"
#include <cstdio>
int main()
{
    using namespace PosadkaDawn::Road;
    for (int i=0;i<=4;++i)
    {
        Point p=i ? Target(i):Start;
        std::printf("%.9f %.9f %.9f %.9f %.9f\n",p.X,p.Y,Radius,
                    Distance(Start,i),Distance(p,2));
    }
}
"""
    with TemporaryDirectory() as tmp:
        binary = Path(tmp)/'ReadDawnRoad'
        subprocess.run([os.environ.get('CXX', 'c++'), '-std=c++20', '-I', HEADER.parent,
                        '-x', 'c++', '-', '-o', binary], input=source, text=True, check=True)
        output = subprocess.check_output([binary], text=True)
    values = np.fromstring(output, sep=' ').reshape(5, 5)
    for (name, (p, _)), row in zip(stops.items(), values):
        assert np.linalg.norm(row[:2]-p)<.00001, name
        assert abs(row[4]-np.linalg.norm(p-stops['Motel'][0]))<.00001
        if name!='Start':
            assert abs(row[3]-np.linalg.norm(p-stops['Start'][0]))<.00001
    radius = float(values[0, 2])
    assert .1<radius<=25.
    return radius


def arrivals(data, roads, stops, radius):
    # Номинальное положение и допуск вдоль обочины. Оси десяти исходных
    # полос traffic.bin, без движущихся машин. Продление Молодёжной севернее
    # X −1400 не заходит ни в один из проверяемых участков стоянки.
    traffic = list(lanes(data/'runtime/traffic.bin'))
    tests, rows = [], []
    for name, (p, f) in stops.items():
        lane = min(project(line, p)[0] for line in traffic)
        other = min(project(line, p)[0] for i, line in enumerate(roads) if i!=EDGES[name])
        assert p[0]>-1100. and lane>radius and other>25.
        assert min(np.linalg.norm(q-p) for k, (q, _) in stops.items() if k!=name)>2*radius
        # Это выборка возможных парковок, не разрешение стоять на полосе.
        # Центр на метке, затем ±радиус по курсу и две боковые поправки.
        for shift in (0., -radius, radius, -.5*radius, .5*radius):
            for angle in np.radians([0., -6., 6.]):
                facing = np.cos(angle)*f+np.sin(angle)*right(f)
                for side in ([0.] if abs(shift)==radius else [0., -.12, .12]):
                    q = p+shift*f+side*right(f)
                    assert np.linalg.norm(q-p)<=radius+1.e-6
                    tests.append(np.r_[q, facing])
        rows.append([name, EDGES[name], *np.round([*p, np.arctan2(*f[::-1]), lane, other], 6)])
    return np.array(tests), rows


def wheel_test(data, tiles, xy, fw):
    slices = [slice(i, i+380) for i in range(0, len(xy), 380)]
    layers = paving({'tiles':tiles}, [(xy[k], None) for k in slices], [data/'meshes'])
    wheels = contacts(xy, fw)
    floor = []
    for part, k in zip(layers, slices):
        pts = wheels[k].reshape(-1, 2)
        floor.append(heights(np.array([t for _, t in part]), pts))
    return np.concatenate(floor).reshape(-1, 4)


def checks(data, world, binary, unique):
    xy, front = unique[:, :2], unique[:, 2:]
    yaw = np.arctan2(front[:, 1], front[:, 0])
    tiles = [t for t in world['tiles'] if t['mesh'] and
             np.any(np.max(abs(np.array(t['center'][:2])*.01-xy), axis=1)<300.)]
    routes = []
    # Только последний блок TrafficGround дополнен повторами до OFFSETS.
    for j in range(0, len(xy), len(OFFSETS)):
        k = np.minimum(np.arange(len(OFFSETS))+j, len(xy)-1)
        routes.append((0, None, xy[k], yaw[k], None))
    z = ground(binary, data, world, tiles, routes, sys.stderr).reshape(-1, 3)[:len(xy)]
    assert np.isfinite(z).all()
    # После проверки стен корпусом torp отдельно проверяем P35M декора,
    # включая растительность. Габарит с запасом 4,5 × 2,22 м из WestRoute.
    # Отрицательные станции отключают расширение при объездах скорой.
    boxes = collision(candidates(data, tiles, xy, z[:, 0]), np.full(len(xy), -1.), xy, front, z)
    edge = buildings(json.loads((data/'osm.json').read_bytes())['B'], xy)
    assert edge.min()>1.5 and boxes>0
    levels = wheel_test(data, tiles, xy, front)
    assert np.isfinite(levels).all()
    print(f'{len(xy)} unique poses, {len(xy)*4} contacts, {boxes} triangle pairs')
    return z, edge, levels


def draw(file, roads, stops, trips, rows):
    # Север наверху. В локальных координатах карты ось +Y смотрит на запад.
    parts = ['<svg xmlns="http://www.w3.org/2000/svg" width="1160" height="728" viewBox="0 0 1160 728">',
             '<title>До первых петухов. Проверенные пути Читырки в миссии 28</title>',
             '<defs><clipPath id="map"><rect y="88" width="1160" height="453"/></clipPath></defs>',
             '<rect width="1160" height="728" fill="#0a1620"/>',
             '<g font-family="DejaVu Sans, sans-serif" fill="#edf5fa">']

    def text(x, y, words, size, color='#edf5fa', bold=False):
        weight = 700 if bold else 400
        parts.append(f'<text x="{x}" y="{y}" font-size="{size}" fill="{color}" font-weight="{weight}">{words}</text>')

    def plot(p):
        return (98+.354*(1804-p[1]), 142+.354*(955+p[0]))

    def road(points, color, size):
        line = ' '.join('%.1f,%.1f'%plot(p) for p in points)
        parts.append(f'<polyline points="{line}" fill="none" stroke="{color}" stroke-width="{size}" '
                     'stroke-linecap="round" stroke-linejoin="round"/>')

    def label(x, y, width, title, note, color):
        parts.append(f'<rect x="{x}" y="{y}" width="{width}" height="52" rx="6" fill="#0a1620"/>')
        text(x+10, y+21, title, 16, color, True)
        text(x+10, y+41, note, 14, pale)

    green, gold, pink, blue = '#76eed3', '#ffc761', '#ff9892', '#abbfff'
    pale = '#b0c4d4'
    text(32, 42, '28     До первых петухов', 30, bold=True)
    text(34, 70, 'Путь от ЦРБ к «Старлету» на ВАЗ-2114', 17, pale)
    text(803, 49, 'Игровая карта   /   UE 5.6   /   C++', 16, pale)
    parts.append('<g clip-path="url(#map)"><rect y="88" width="1160" height="453" fill="#142635"/>')
    for line in roads:
        road(line, '#304555', 2)
    for i, color in [(0, gold), (2, pink), (1, green)]:
        road(trips[i][::10], color, 4)
    lift, axis = stops['Lift']
    road([lift-65*axis, lift+65*axis], blue, 6)
    for name, color in zip(('Start', *NAMES), ('#ffffff', gold, green, pink, blue)):
        x, y = plot(stops[name][0])
        parts.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="8" fill="{color}" stroke="#09131b" stroke-width="3"/>')
    parts.append('</g>')
    label(874, 108, 230, '1   Дежурное окно', 'Ленинградская, у моста', gold)
    label(45, 223, 217, '2   Мотель «Старлет»', 'Пустораменская', green)
    label(448, 229, 187, '3   Проходная', 'Каменная, у поворота', pink)
    label(225, 410, 201, '4   Попутка БПАН', 'Пустораменская', blue)
    parts.append('<path d="M1010 304v70" stroke="#edf5fa" stroke-width="1.4"/>')
    label(927, 255, 175, 'ЦРБ', 'Старт у больницы', '#ffffff')
    text(42, 132, '↑ С', 21, bold=True)
    parts.append('<path d="M110 119v8h177v-8" stroke="#edf5fa" fill="none" stroke-width="2"/>')
    text(165, 117, '500 м', 14, pale)
    for i, (row, color) in enumerate(zip(rows, (gold, green, pink, blue))):
        x = 32+i*284
        name = ['Окно', 'Напрямую', 'Проходная', 'Попутка'][i]
        text(x, 577, f'{i+1}   {name}', 18, color, True)
        text(x, 612, f'{row[4]/1000:.2f} км'.replace('.', ','), 26, bold=True)
        details = f'{row[2]:.0f} м + {row[3]:.0f} м' if i!=1 else 'Доставка Данка'
        text(x, 639, details, 16, pale)
    text(32, 682, 'Схема по данным P35M и world.json вне движка. Места встреч вымышлены. Динамический трафик не моделировался.', 15, pale)
    text(32, 709, '© Участники OpenStreetMap, ODbL 1.0', 14, pale)
    parts.append('</g></svg>')
    file.write_text('\n'.join(parts)+'\n', encoding='utf-8')


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('data', type=Path)
    cli.add_argument('out', type=Path)
    cli.add_argument('--ground', type=Path, required=True)
    args = cli.parse_args()
    data, out = args.data, args.out
    out.mkdir(parents=True, exist_ok=True)
    world = json.loads((data/'runtime/world.json').read_bytes())
    roads = [np.array(a)*.01 for a in world['roads']]
    poi = {q['id']: np.array(q['position'][:2])*.01 for q in world['poi']}
    stops = {name:(p, f) for name, p, f in sites(roads, poi)}
    radius = header_check(stops)
    parked, names = arrivals(data, roads, stops, radius)
    trips = []
    for i in range(1, 5):
        poses = np.array(list(route(roads, poi, stops, i)))
        fw = poses[:, 1]
        xy = poses[:, 0]-HUBS[2, 0]*fw
        keep = np.r_[True, np.linalg.norm(np.diff(xy, axis=0), axis=1)>.00001]
        trips.append(np.c_[xy[keep], fw[keep]])
    # Только в общих участках траектории позы совпадают полностью.
    # Сохраняем порядок первого прохода для пространственной разбивки.
    unique, first, inv = np.unique(np.concatenate([*trips, parked]), axis=0, return_index=True, return_inverse=True)
    order = np.argsort(first)
    index = np.argsort(order)[inv.ravel()]
    z, gap, heights4 = checks(data, world, args.ground, unique[order])
    runs = np.split(index, np.cumsum([len(t) for t in trips]))
    for row, ids in zip(names, np.split(runs[-1], len(names))):
        row.extend([round(z[ids[0], 0], 6), len(ids), round(gap[ids].min(), 4)])
    table(out/'dawn-stops.csv', 'stop road x_m y_m yaw_rad axis_m other_road_m z_m parked_poses building_gap_m', names)
    rows, tracks = [], []
    for i, (name, ids, trip) in enumerate(zip(NAMES, runs, trips), 1):
        xy, fw = trip[:, :2], trip[:, 2:]
        arc = distance(xy)
        stop = np.argmin(np.linalg.norm(xy-stops[name][0], axis=1))
        assert np.linalg.norm(xy[0]-stops['Start'][0])<.00001
        assert np.linalg.norm(xy[-1]-stops['Motel'][0])<.00001
        assert np.linalg.norm(xy[stop]-stops[name][0])<.00001
        assert np.linalg.norm(fw[stop]-stops[name][1])<.00001
        yaw = np.arctan2(fw[:, 1], fw[:, 0])
        step = abs(np.diff(heights4[ids], axis=0)).max()
        assert step<.08 and np.diff(arc).max()<.26 and abs(np.diff(np.unwrap(yaw))).max()<.065
        rows.append([i, name, *np.round([arc[stop], arc[-1]-arc[stop], arc[-1]], 3),
                     len(ids), 4*len(ids), round(gap[ids].min(), 4), round(step*1000., 2)])
        print(*rows[-1])
        for k in sorted({*range(0, len(xy), 4), stop, len(xy)-1}):
            tracks.append([i, *np.round([arc[k], *xy[k], z[ids[k], 0], yaw[k]], 6)])
    table(out/'dawn-routes.csv', 'route stop first_m return_m total_m poses contacts building_gap_m max_wheel_step_mm', rows)
    table(out/'dawn-path.csv', 'route arc_m x_m y_m z_m yaw_rad', tracks)
    draw(out/'dawn-road.svg', roads, stops, trips, rows)


if __name__=='__main__':
    main()
