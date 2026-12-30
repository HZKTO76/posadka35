"""№31. Проверка путей Читырки в Харовске. Из unreal/ после DawnReview.sh (CLIPS=0 тоже подходит).
  python3 -B Tests/FairRoad.py "$data" "$out/fair" --ground "$out/river/base/TrafficGround"
Можно передать любой собранный Tests/TrafficGround.cpp. Нужны данные, как для DawnRoad.py.
Координаты в локальных метрах UE, углы в радианах. © Участники OpenStreetMap, ODbL 1.0.
"""
import argparse
import json
import os
import subprocess
from tempfile import TemporaryDirectory
from pathlib import Path

import numpy as np

from CafeRoute import drive, right
from DawnRoad import HEADER, arrivals, checks, header_check, sites
from DitchRoute import distance, lanes
from GateRoute import table, turn
from RiverRoute import clear, site
from ShrubSearch import heights
from StationRoad import HUBS, buildings, project
from WestRoute import trace


def journey(roads, poi, stops, cash):
    # Стоянка Читырки в конце №28, место попутки на Пустораменской
    # и стоянка у ЦРБ из №21. Мотель и ярмарка вымышлены. На двух
    # последних точках теперь подъезжаем с противоположной стороны.
    def rear(name):
        p, f = stops[name]
        return p+HUBS[2, 0]*f, f

    motel, m = rear('Motel')
    fair, f = rear('Lift')
    ward, w = rear('Start')
    path = trace(roads, poi)
    assert np.array_equal(path[10], roads[113][0])
    i, = np.flatnonzero(np.all(path==roads[7][0], axis=1))
    assert np.array_equal(path[i-1], roads[7][1])
    # В обоих карманах один манёвр с задним ходом. В игре уступаем движущемуся потоку.
    if cash:
        yield fair, f
        out = yield from turn(fair, f, 6.7)
        nodes = [out, out-9*f, *path[i:-1], motel]
    else:
        yield motel, m
        out = yield from turn(motel, m, -6.7)
        # Через два метра после остановки уходим правее сумки у прилавка.
        nodes = [out, out-9*m, *path[-3:i-1:-1], fair-12*f, fair, fair+2*f, fair+12*f+1.2*right(f),
                 *path[i-1:9:-1], ward-24*w+2*right(w), ward-4*w, ward]
    yield from drive(nodes, radius=5.5)


def route(roads, poi, stops, cash=False):
    poses = np.array(list(journey(roads, poi, stops, cash)))
    fw = poses[:, 1]
    xy = poses[:, 0]-HUBS[2, 0]*fw
    keep = np.r_[True, np.linalg.norm(np.diff(xy, axis=0), axis=1)>.00001]
    return np.c_[xy[keep], fw[keep]]


def profile(name, poses, z, edge, levels):
    xy, fw = poses[:, :2], poses[:, 2:]
    arc = distance(xy)
    yaw = np.arctan2(fw[:, 1], fw[:, 0])
    step = abs(np.diff(levels, axis=0)).max()
    assert step<.08 and np.diff(arc).max()<.26 and abs(np.diff(np.unwrap(yaw))).max()<.065
    reverse = np.sum(np.diff(xy, axis=0)*fw[:-1], axis=1)<0.
    changes = np.flatnonzero(np.diff(reverse))+1
    assert len(changes)==(0 if name=='Ward' else 2)
    assert not reverse[0] and not reverse[-1]
    # Сохраняем оба переключения даже на короткой сдаче назад.
    track = [[name, *np.round([arc[i], *xy[i], z[i, 0], yaw[i]], 6), -1 if reverse[i] else 1]
             for i in sorted({*range(0, len(xy)-1, 4), *changes})]
    track.append([name, *np.round([arc[-1], *xy[-1], z[-1, 0], yaw[-1]], 6), 0])
    row = [name, round(arc[-1], 3), round(np.diff(arc)[reverse].sum(), 3), len(xy), len(xy)*4,
           round(edge.min(), 4), round(step*1000., 2)]
    return arc[-1], row, track


def marks(stops):
    # Читаем положения реквизита и камер реальной миссии. Четвёртый маршрут
    # при договорённости с Викой тоже должен завершиться третьим исходом.
    source = r"""
#include "PosadkaFair.h"
#include "PosadkaFairStall.h"
#include <cstdio>
int main()
{
    using namespace PosadkaFair;
    for (Mark p:{Counter,Bag,Wide,Aim,Close,Grip})
        std::printf("%.9f %.9f %.9f\n",p.X,p.Y,p.Z);
    std::printf("%.9f\n",Yaw);
    Trip t;
    for (int i=0;i<=4;++i)
    {
        t.Now=i ? Phase::Run:Phase::Out;
        t.Route=i;
        auto p=t.Target();
        std::printf("%.9f %.9f %d\n",p.X,p.Y,t.Choice());
    }
}
"""
    with TemporaryDirectory() as tmp:
        binary = Path(tmp)/'ReadFair'
        subprocess.run([os.environ.get('CXX', 'c++'), '-std=c++20', '-I', HEADER.parent,
                        '-x', 'c++', '-', '-o', binary], input=source, text=True, check=True)
        values = np.fromstring(subprocess.check_output([binary], text=True), sep=' ')
    for i, (x, y, choice) in enumerate(values[19:].reshape(5, 3)):
        key = 'Lift' if not i else 'Start' if i in (1, 3) else 'Motel'
        assert np.linalg.norm(stops[key][0]-[x, y])<.00001 and choice==min(i, 3)
    return values[:18].reshape(6, 3), values[18]


def car_gap(q, f, dx, dy, poses):
    # Разделяющие оси. На каждом отсчёте проверяем проекции Читырки
    # с запасом до 4,50 × 2,22 м и прямоугольника реквизита.
    xy, fw = poses[:, :2], poses[:, 2:]
    axes = np.stack([fw, right(fw), np.tile(f, (len(xy), 1)), np.tile(right(f), (len(xy), 1))], axis=1)
    car = 2.25*abs((axes*fw[:, None]).sum(2))+1.11*abs((axes*right(fw)[:, None]).sum(2))
    prop = dx*abs(axes@f)+dy*abs(axes@right(f))
    return (abs((axes*(xy-q)[:, None]).sum(2))-car-prop).max(1).min()


def stall(data, out, world, stops, radius, samples):
    coords, yaw = marks(stops)
    counter, bag, wide, aim, close, grip = coords
    point, fw = stops['Lift']
    f = np.array([np.cos(np.radians(yaw)), np.sin(np.radians(yaw))])
    assert np.linalg.norm(f+right(fw))<.00001
    assert np.linalg.norm(counter[:2]-point-2.86*f-7.20*fw)<.00001
    assert np.linalg.norm(bag[:2]-counter[:2]+1.50*f)<.00001
    terrain, scene = site(data, world, point)
    # Проверяем основание от нижнего края, без автомобильного просвета в 15 см.
    # Пол входит и в scene, поэтому его треугольники проверяем отдельно по высоте.
    floor = {tri.tobytes() for tri in terrain}
    decor = np.array([tri for tri in scene if tri.tobytes() not in floor])
    traffic = list(lanes(data/'runtime/traffic.bin'))
    houses = json.loads((data/'osm.json').read_bytes())['B']

    def lane(p):
        return min(project(line, p)[0] for line in traffic)

    rows = []
    for name, mark, dx, dy in [('Counter', counter, 1.05, 1.60), ('Bag', bag, .15, .22)]:
        p, z = mark[:2], mark[2]
        u, v = np.meshgrid(np.linspace(-dx, dx, 45), np.linspace(-dy, dy, 65))
        grid = p+u.reshape(-1, 1)*f+v.reshape(-1, 1)*right(f)
        level = heights(terrain, grid)
        assert np.isfinite(level).all()
        if name=='Counter':
            assert z<=level.min() and level.max()-z<.025
        else:
            assert abs(level-z).max()<.002
        clear(decor, p, f, z-.15, (dx+.10, dy+.10, 1.75))
        reach = np.hypot(dx, dy)
        wall = buildings(houses, p[None])[0]+np.hypot(2.16, .85)-reach
        axis = lane(p)-reach
        park = np.linalg.norm(p-point)-radius-np.hypot(2.25, 1.11)-reach
        gap = car_gap(p, f, dx, dy, samples)
        assert wall>5. and axis>3.5 and park>1. and gap>.80
        rows.append([name, *np.round([*mark, yaw, level.min(), level.max(), wall, axis, park, gap], 6)])
        print(name, 'car gap', round(gap, 3), 'm')
    table(out/'fair-stall.csv', 'prop x_m y_m z_m yaw_deg low_m high_m building_m axis_m parked_m car_m', rows)

    # Коридор объективов и центральных лучей в обоих планах и на переходе.
    # До полос меряем от камеры, до игрока учитываем любой угол стоянки.
    shots = []
    for t in np.linspace(0., 1., 11):
        eye, target = (1-t)*wide+t*close, (1-t)*aim+t*grip
        axis = lane(eye[:2])
        park = np.linalg.norm(eye[:2]-point)-radius-np.hypot(2.25, 1.11)
        assert axis>1.80 and park>.8
        for q in np.linspace(eye, target, 65):
            clear(scene, q[:2], f, q[2]-.21, (.06, .06, .06))
        shots.append(np.round([t, *eye, *target, axis, park], 6))
    table(out/'fair-cameras.csv', 'blend x_m y_m z_m to_x_m to_y_m to_z_m axis_m parked_m', shots)


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('data', type=Path)
    cli.add_argument('out', type=Path)
    cli.add_argument('--ground', type=Path, required=True)
    args = cli.parse_args()
    data, out = args.data, args.out
    out.mkdir(parents=True, exist_ok=True)
    world = json.loads((data/'runtime/world.json').read_bytes())
    car = world['vehicles'][3]
    assert car['body']=='torp' and 'localOverride' not in car
    roads = [np.array(a)*.01 for a in world['roads']]
    poi = {q['id']:np.array(q['position'][:2])*.01 for q in world['poi']}
    dawn = {name:(p, f) for name, p, f in sites(roads, poi)}
    radius = header_check(dawn)
    stops = {key:(dawn[key][0], sign*dawn[key][1]) for key, sign in [('Motel', 1), ('Lift', -1), ('Start', -1)]}
    parked, names = arrivals(data, roads, stops, radius)
    through = route(roads, poi, stops)
    money = route(roads, poi, stops, cash=True)
    split = np.argmin(np.linalg.norm(through[:, :2]-stops['Lift'][0], axis=1))
    # Общие положение и курс. Разветвление не переносит машину и не разворачивает её на месте.
    for key, pose in [('Motel', through[0]), ('Lift', through[split]), ('Start', through[-1]),
                      ('Lift', money[0]), ('Motel', money[-1])]:
        assert np.linalg.norm(pose-np.concatenate(stops[key]))<.00001
    # Центральную позу каждой парковки и обе точки стыка считаем ровно один раз.
    slots = parked.reshape(len(names), -1, 4)
    centers = [0, split, len(through)-1]
    assert np.allclose(through[centers], slots[:, 0], atol=1.e-6, rtol=0.)
    samples = np.vstack([through, money[1:-1], slots[:, 1:].reshape(-1, 4)])
    stall(data, out, world, stops, radius, samples)
    z, edge, wheels = checks(data, world, args.ground, samples)
    end = len(through)+len(money)-2
    for row, center, ids in zip(names, centers, np.split(np.arange(end, len(samples)), len(names))):
        row.extend([round(z[center, 0], 6), 1+len(ids), round(edge[np.r_[center, ids]].min(), 4)])
    table(out/'fair-stops.csv', 'stop road x_m y_m yaw_rad axis_m other_road_m z_m parked_poses building_gap_m', names)
    legs = {'Fair':np.arange(split+1), 'Ward':np.arange(split, len(through)),
            'Cash':np.r_[split, len(through):end, 0]}
    lengths, routes, path = {}, [], []
    for name, ids in legs.items():
        lengths[name], row, track = profile(name, samples[ids], z[ids], edge[ids], wheels[ids])
        print(*row)
        routes.append(row)
        path.extend(track)
    table(out/'fair-check.csv', 'leg length_m reverse_m poses contacts building_gap_m max_wheel_step_mm', routes)
    table(out/'fair-path.csv', 'leg arc_m x_m y_m z_m yaw_rad gear', path)
    # Три исхода, последний допускает обе договорённости. Проверяем только машину игрока.
    outcomes = []
    for result, role, leg in [(1, 'none', 'Ward'), (2, 'none', 'Cash'),
                              (3, 'cash', 'Ward'), (3, 'patient', 'Cash')]:
        a, b = lengths['Fair'], lengths[leg]
        outcomes.append([result, role, leg, *np.round([a, b, a+b], 3)])
    table(out/'fair-routes.csv', 'outcome vika player_leg approach_m after_fair_m total_m', outcomes)
    draw(out/'fair-road.svg', roads, stops, {key:samples[ids, :2] for key, ids in legs.items()}, lengths)


def draw(file, roads, stops, legs, lengths):
    # Север наверху. +Y смотрит на запад, +X на юг.
    def plot(p):
        return np.array([84+.35*(1804-p[1]), 189+.35*(515+p[0])])

    def text(x, y, words, size, color='#edf4fa', bold=False):
        weight = 700 if bold else 400
        svg.append(f'<text x="{x}" y="{y}" font-size="{size}" fill="{color}" font-weight="{weight}">{words}</text>')

    def line(points, color, width, dash=''):
        path = ' '.join('%.1f,%.1f'%tuple(plot(p)) for p in points)
        dotted = f' stroke-dasharray="{dash}"' if dash else ''
        svg.append(f'<polyline points="{path}" fill="none" stroke="{color}" stroke-width="{width}"{dotted}/>')

    def arrow(key, ratio, color):
        path = legs[key]
        i = int(len(path)*ratio)
        x, y = plot(path[i])
        a, b = plot(path[i+1])-plot(path[i-1])
        turn = np.degrees(np.arctan2(b, a))
        svg.append(f'<path d="M-6-6L5 0-6 6" transform="translate({x:.1f} {y:.1f}) rotate({turn:.1f})" '
                   f'stroke="{color}" stroke-width="3" fill="none"/>')

    def km(value):
        return f'{value/1000:.2f}'.replace('.', ',')

    base, pale, white = '#0b1721', '#b6c9d8', '#edf4fa'
    green, gold, purple = '#67ecd3', '#ffbf62', '#beafff'
    svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="1120" height="660" viewBox="0 0 1120 660">',
           '<title>Касса на колёсах. Путь Читырки от мотеля к ярмарке и два выезда</title>',
           '<defs><clipPath id="map"><rect y="90" width="1120" height="348"/></clipPath></defs>',
           f'<rect width="1120" height="660" fill="{base}"/>',
           '<g font-family="DejaVu Sans, sans-serif" stroke-linejoin="round" stroke-linecap="round">']
    text(32, 44, '31    Касса на колёсах', 29, bold=True)
    text(32, 72, 'Харовск    /    Читырка    /    За рулём Царёв или Утюг', 16, pale)
    text(758, 50, f'Общий путь до ярмарки   {lengths["Fair"]:.0f} м', 18, bold=True)
    svg.append('<g clip-path="url(#map)"><rect y="90" width="1120" height="348" fill="#162937"/>')
    for road in roads:
        line(road, '#324958', 2)
    for key, color in [('Ward', green), ('Fair', white), ('Cash', gold)]:
        sampled = np.vstack([legs[key][:-1:16], legs[key][-1]])
        line(sampled, color, 4 if key!='Cash' else 5, '9 15' if key=='Cash' else '')
    for key, ratio, color in [('Fair', .25, white), ('Cash', .28, gold), ('Ward', .16, green),
                              ('Ward', .42, green), ('Ward', .66, green), ('Ward', .91, green)]:
        arrow(key, ratio, color)
    for name, color, label, x, y, width in [('Motel', gold, 'Мотель «Старлет»', 45, 121, 198),
                                            ('Lift', white, 'Ярмарка у трассы', 335, 192, 197),
                                            ('Start', green, 'ЦРБ', 886, 261, 80)]:
        u, v = plot(stops[name][0])
        link = f'H{x+40}' if name=='Start' else f'V{y+18}'
        svg.append(f'<path d="M{u:.1f} {v:.1f}{link}" stroke="{color}" stroke-width="1.4"/>')
        svg.append(f'<circle cx="{u:.1f}" cy="{v:.1f}" r="8" fill="{color}" stroke="{base}" stroke-width="3"/>')
        svg.append(f'<rect x="{x}" y="{y}" width="{width}" height="36" rx="6" fill="{base}"/>')
        text(x+15, y+24, label, 16, color, True)
    svg.append('</g>')
    text(39, 406, '↑ С', 19, bold=True)
    svg.append(f'<path d="M113 396v7h175v-7" stroke="{white}" fill="none" stroke-width="2"/>')
    text(176, 392, '500 м', 15, pale)
    long = km(lengths['Fair']+lengths['Ward'])
    short = km(lengths['Fair']+lengths['Cash'])
    for i, (title, color, total, info, extra) in enumerate([
        ('Помочь кассиру', green, long, 'Отвезти раненого в ЦРБ.', 'Выручка пропадёт.'),
        ('Забрать деньги', gold, short, 'Развернуться у ярмарки.', 'Вернуться в мотель с выручкой.'),
        ('Разделиться с Викой', purple, f'{short} или {long}', 'Если Вика везёт кассира,', 'забери деньги. Или наоборот.')]):
        x = 32+369*i
        text(x, 476, f'{i+1}   {title}', 18, color, True)
        text(x, 512, total+' км', 25, bold=True)
        text(x, 542, info, 16, pale)
        text(x, 565, extra, 16, pale)
    text(32, 606, 'Пробег Читырки от мотеля. Схема вне UE по world.json и P35M. Движение других машин не моделировалось.', 15, pale)
    text(32, 632, 'Мотель и ярмарка вымышлены. Данные © участники OpenStreetMap, ODbL 1.0.', 14, pale)
    svg.append('</g></svg>')
    file.write_text('\n'.join(svg)+'\n', encoding='utf-8')


if __name__=='__main__':
    main()
