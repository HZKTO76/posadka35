"""№19–20. От ЦРБ к дому, внутрь двора и обратно к переезду.
  python -B Tests/SmokeRoute.py Content/PosadkaData Saved/Smoke --ground Saved/TrafficGround
Из unreal/ после RestoreData. NumPy и Pillow. Без --ground нужен C++20.
Оси UE в метрах, углы в радианах. Статическая проба по данным проекта.
© Участники OpenStreetMap, ODbL 1.0.
"""
import argparse
import json
from pathlib import Path
import sys

import numpy as np

from BeatRoute import margin
from BoxRoute import contacts
from CafeRoute import drive, right, unit
from DebtRoute import chain
from DitchRoute import distance, lanes
from GateRoute import straight, table, turn
from RiverRoute import clear, height, site
from ShrubSearch import heights
from StationRoad import HUBS, OFFSETS, buildings, ground, project
from TrafficEndSurface import paving


def route(roads, poi, f, p):
    # Начало — ровно в позе приёмного покоя №18. Уходим от носилок
    # вперёд и разворачиваемся налево со сменой передачи на двух дугах.
    facing = unit(roads[113][0]-roads[113][1])
    start = poi['црб']+2.*right(facing)
    back = start+HUBS[2, 0]*facing
    pivot = back+10*facing
    yield from drive([back, pivot])
    out = yield from turn(pivot, facing, -3.4)
    line = chain(roads, [-73, -72, -71, -70, -296, -69, -60, -61, -63, -13, -12, -11, -33])
    assert np.array_equal(line[0], roads[113][1]) and np.array_equal(line[-1], roads[247][-1])
    line[np.all(line == roads[60][0], axis=1)] += (1.1, 1.4)
    # Перед открытием калитки проезжаем с её внешней стороны.
    end = p(9., 1.5)+HUBS[2, 0]*f
    yield from straight([out, out-7*facing, poi['црб']-16*facing, *line, p(0., -.7),
                         p(4., .15), p(6.8, 1.5), end])


def wheels(data, world, center, front, yaw, binary):
    tiles = [t for t in world['tiles'] if t['mesh'] and
             (np.abs(np.array(t['center'][:2])*.01-center[::100]).max(1)<300.).any()]
    routes = []
    for i in range(0, len(center), len(OFFSETS)):
        k = np.minimum(np.arange(len(OFFSETS))+i, len(center)-1)
        routes.append((0, None, center[k], yaw[k], None))
    surface = ground(binary, data, world, tiles, routes, sys.stderr).reshape(-1, 3)[:len(center)]
    assert np.isfinite(surface).all()
    # В отличие от поездки к ЦРБ здесь два покрытия, включая гравий у дома.
    chunks = [slice(i, i+400) for i in range(0, len(center), 400)]
    parts = paving({'tiles': tiles}, [(center[k], None) for k in chunks], [data/'meshes'])
    contact = contacts(center, front)
    levels = []
    for chunk, part in zip(chunks, parts):
        xy = contact[chunk].reshape(-1, 2)
        layers = []
        for material in (63, 75, 78):
            faces = [tri for mi, tri in part if mi == material]
            layers.append(heights(np.array(faces), xy) if faces else np.full(len(xy), -np.inf))
        levels.append(layers)
    top = np.concatenate(levels, axis=1)
    z = top.max(0).reshape(-1, 4)
    step = np.r_[0., abs(np.diff(z, axis=0)).max(1)]
    material = np.array([63, 75, 78])[top.argmax(0)]
    assert np.isfinite(top[2]).all() and (material != 78).all() and (material[-4:] == 75).all()
    assert step.max() < .05
    return step, (material == 75).sum()


def decor(terrain, scene, origin, center, front):
    ids = np.flatnonzero(np.linalg.norm(center-origin, axis=1)<13.)
    z = heights(terrain, center[ids])
    assert np.isfinite(z).all()
    for i, h in zip(ids, z):
        clear(scene, center[i], front[i], h, (2.35, 1.02, .8))
    return len(ids)


def walk(terrain, scene, f, points):
    # Проверка через 10 см. В начале модель водителя слева от руля, затем
    # обход багажника. Для бордюра допускаем 19 см по габариту ног.
    poses = [points[0]]
    for a, b in zip(points, points[1:]):
        poses.extend(np.linspace(a, b, int(np.ceil(np.linalg.norm(b-a)*10))+1)[1:])
    poses = np.array(poses)
    feet = heights(terrain, poses)
    assert np.isfinite(feet).all() and abs(np.diff(feet)).max()<.19
    for pt, z in zip(poses, feet):
        clear(scene, pt, f, z+.04, (.39, .39, .93))
    return len(poses), abs(np.diff(feet)).max()


def yard(terrain, scene, f, p):
    # Левый выход из PosadkaWalker::FindExit для «Торпеды».
    route = [p(9.08, .015), p(6., .015), p(6., 3.10), p(8.35, 3.10),
             p(6., 3.10), p(1.55, 4.05), p(1.45, 3.60), p(-1.1, 3.60),
             p(-1.1, 3.75), p(-3., 4.4), p(-11., 4.4)]
    steps = walk(terrain, scene, f, route)
    # Обе стойки плюс запас. Петля на Y=−56 см, верхняя оценка радиуса
    # створки 1,2 м. При замахе игрок у ручки на X=1,55 м и Y=0,45 м.
    gate = p(0., 3.6)
    for side in (-1.7, 1.7):
        q = gate+right(f)*side
        clear(scene, q, f, height(terrain, q), (.2, .2, 1.1))
    swing = np.linalg.norm(p(1.55, 4.05)-p(0., 3.04))-1.20-.33
    assert swing > .30
    # Проверяем габарит машины и обе точки высадки на краях диапазона стоянки.
    trials = 0
    for dx in (-1.35, 0., 1.35):
        for dy in (-.65, 0., .65):
            for angle in np.radians([-10., 0., 10.]):
                a = np.cos(angle)*f+np.sin(angle)*right(f)
                at = p(9.+dx, 1.5+dy)
                clear(scene, at, a, height(terrain, at), (2.35, 1.02, .785))
                for door in (at+.08*a-1.485*right(a), at-.65*a+1.60*right(a)):
                    clear(scene, door, a, height(terrain, door)+.04, (.39, .39, .93))
                trials += 1
    # Дым перед плоскостью рамы. Ищем обе стойки окна и верхний край
    # в P35M с учётом поворота здания относительно переулка.
    v = scene.reshape(-1, 3)
    x, y = ((v[:, :2]-p(0., 0.)) @ np.array([f, right(f)]).T).T
    frame = (x > -2.2) & (x < -.8) & (y > 7.18) & (y < 7.35)
    assert ((x < -2.) & frame & (v[:, 2]<1.45)).any()
    assert ((x > -1.1) & frame & (v[:, 2]>2.75)).any()
    return [*steps, trials, swing]


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('data', type=Path)
    cli.add_argument('out', type=Path)
    cli.add_argument('--ground', type=Path)
    args = cli.parse_args()
    data, out = args.data, args.out
    out.mkdir(exist_ok=True, parents=True)
    world = json.loads((data/'runtime/world.json').read_bytes())
    osm = json.loads((data/'osm.json').read_bytes())
    roads = [np.array(line)*.01 for line in world['roads']]
    poi = {q['id']: np.array(q['position'][:2])*.01 for q in world['poi']}
    f = unit(roads[247][-3]-roads[247][-2])

    def p(x, y):
        return poi['дом']+x*f+y*right(f)

    rear, front = np.array(list(route(roads, poi, f, p))).transpose(1, 0, 2)
    center = rear-front*HUBS[2, 0]
    yaw = np.unwrap(np.arctan2(front[:, 1], front[:, 0]))
    arc = distance(center)
    assert np.allclose(center[[0, -1]], [[-260.537985, -772.749312], [217.677365, 558.130513]])
    assert np.diff(arc).max()<.27 and abs(np.diff(yaw)).max()<.06
    house = buildings(osm['B'], center)
    assert house.min()>2.4
    drift = np.diff(arc)+np.hypot(2.35, 1.02)*abs(np.diff(yaw))
    gate = margin(p(0., 3.60), f, (.15, 1.85), center, front, drift)
    assert gate>.90
    step, gravel = wheels(data, world, center, front, yaw, args.ground)
    origin = center[0]+11*front[0]
    a, b = site(data, world, origin)
    checks = decor(a, b, origin, center, front)
    terrain, scene = site(data, world, poi['дом'])
    checks += decor(terrain, scene, poi['дом'], center, front)
    stats = yard(terrain, scene, f, p)
    lines = list(lanes(data/'runtime/traffic.bin'))
    rail = np.array(osm['rail'])[:, ::-1]*(1, -1)
    crossing = np.flatnonzero((center[:, 1] > 220.) & (center[:, 1] < 300.))
    i = min(crossing, key=lambda j: project(rail, center[j])[0])
    stops = [('hospital', center[0], front[0]), ('rail', center[i], front[i]), ('parking', center[-1], f),
             ('door', p(8.35, 3.1), -right(f)), ('gate', p(0., 3.6), f), ('handle', p(1.55, 4.05), -f),
             ('neighbour', p(-1.1, 3.75), f), ('exit', p(-11., 4.4), -f), ('smoke', p(-1.55, 7.05), -right(f))]
    rows = []
    for name, point, axis in stops:
        if name == 'rail':
            z = height(site(data, world, point)[0], point)
        else:
            z = 2.05 if name == 'smoke' else height(a if name == 'hospital' else terrain, point)
        lane = min(project(line, point)[0] for line in lines)
        if name != 'rail':
            assert lane>100.
        rows.append([name, *np.round([*point, z, np.arctan2(*axis[::-1]), lane], 6)])
    table(out/'smoke-stops.csv', 'id x_m y_m z_m yaw_rad lane_axis_m', rows)
    table(out/'smoke-path.csv', 'x_m y_m yaw_rad arc_m wheel_step_mm house_gap_m',
          (np.round(row, 6) for row in np.c_[center, yaw, arc, step*1000., house]))
    table(out/'smoke-check.csv', 'poses contacts total_m rail_arc_m gravel max_step_mm house_m gate_m '
          'decor walk foot_step_m trials swing_m', [[len(center), 4*len(center),
          *np.round([arc[-1], arc[i], gravel, step.max()*1000., house.min(), gate, checks, *stats], 6)]])
    print((out/'smoke-check.csv').read_text(), (out/'smoke-stops.csv').read_text())
    draw(out/'smoke-route.svg', roads, rail, center, arc, i)


def draw(output, roads, rail, center, arc, i):
    teal, gold, white, pale = '#5ee0c7', '#ffc775', '#f4f8fa', '#b6c8d8'
    parts = ['<svg xmlns="http://www.w3.org/2000/svg" width="1080" height="874" viewBox="0 0 1080 874">',
             '<title>Харовск · Свет в наших окнах</title>',
             '<rect width="1080" height="874" fill="#0f1a26"/>',
             '<g font-family="DejaVu Sans, sans-serif" stroke-linecap="round" stroke-linejoin="round">']

    def text(x, y, s, color=white, size=17, weight=400):
        parts.append(f'<text x="{x}" y="{y}" fill="{color}" font-size="{size}" font-weight="{weight}">{s}</text>')

    def rect(x, y, w, h, color, r=4):
        parts.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{color}"/>')

    def dot(p, color=white):
        x, y = p
        parts.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="6" fill="{color}" stroke="#16202b" stroke-width="2"/>')

    def line(p, color, w=3):
        pts = ' '.join(f'{x:.1f},{y:.1f}' for x, y in p)
        parts.append(f'<polyline points="{pts}" stroke="{color}" fill="none" stroke-width="{w}"/>')

    def xy(p):
        return [530, 386]+p[..., ::-1]*(-.64, .64)

    text(24, 44, '19–20   /   Свет в наших окнах', size=26, weight=700)
    text(567, 44, f'ЦРБ   →   переезд   →   двор       {arc[-1]:.0f} м', teal, 20, 700)
    parts.append('<defs><clipPath id="map"><rect x="24" y="68" width="1032" height="496" '
                 'rx="8"/></clipPath></defs><g clip-path="url(#map)">')
    rect(24, 68, 1032, 496, '#1b2e40')
    for road in roads:
        p = xy(road)
        if (p.max(0) > (24, 68)).all() and (p.min(0) < (1056, 564)).all():
            line(p, '#40566c', 5)
    line(xy(rail), '#0d1824', 7)
    line(xy(rail), pale, 2)
    parts.append('</g>')
    line(xy(center[:i+1:5]), teal, 5)
    line(xy(center[i::4]), gold, 5)
    dot(xy(center[0]))
    dot(xy(center[i]))
    dot(xy(center[-1]))
    text(944, 263, 'ЦРБ', size=18, weight=700)
    text(43, 535, 'Дом', size=17, weight=700)
    text(372, 456, 'Переезд', white, 17, 700)
    rect(466, 243, 372, 91, '#122130')
    text(486, 278, f'До путей   {arc[i]:.0f} м', teal, 18, 700)
    text(486, 310, f'После переезда ещё   {arc[-1]-arc[i]:.0f} м', gold)
    rect(720, 467, 310, 74, '#122130')
    text(742, 514, '↑ С', white, 18, 700)
    line([(807, 510), (935, 510)], white, 3)
    text(949, 516, '200 м', pale)
    rect(24, 582, 594, 244, '#1b2e40')
    # Локальные координаты, нос машины влево. Линия пути вдоль ограды.
    def yard(a, b):
        return 308-21*a, 742-21*b

    line([yard(-13, 0), yard(12, 0)], '#354c5f', 112)
    line([yard(-12.8, 5.8), yard(12.9, 5.8)], '#abb6bb')
    rect(73, 688, 91, 45, '#177669')
    text(80, 716, 'Читырка', size=15, weight=700)
    rect(162, 589, 280, 29, '#9d592f')
    text(187, 609, 'Окно с дымом', size=16, weight=700)
    dot(yard(-1.55, 7.05), gold)
    line([yard(0, 5.30), yard(0, 4.25)], white, 6)
    line([yard(0, 1.90), yard(0, 3.04), yard(1.15, 3.04)], white, 6)
    path = [(9.08, .015), (6., .015), (6., 3.1), (8.35, 3.1),
            (6., 3.1), (1.55, 4.05), (1.45, 3.6), (-1.1, 3.6),
            (-1.1, 3.75), (-3., 4.4), (-11., 4.4)]
    line([yard(*v) for v in path], teal, 3)
    for k in (0, 3, 5, 8, 10):
        dot(yard(*path[k]), gold if k in (5, 8) else white)
    text(57, 660, 'Сумка', size=15)
    text(346, 698, 'Соседка', gold, 16)
    text(498, 686, 'Выход', size=15)
    text(265, 746, 'Калитка', size=15)
    text(45, 814, 'Пешком   /   Обход за багажником', pale)
    text(648, 612, 'Двор у переезда', size=21, weight=700)
    text(648, 656, 'Подъехать слева от калитки.')
    text(648, 689, 'За ней принять вправо, встать на гравии.')
    text(648, 735, 'Забрать сумку у правой задней двери.')
    text(648, 769, 'Открыть створку, помочь соседке,')
    text(648, 802, 'вместе выйти вдоль ограды.')
    text(24, 858, 'По P35M вне UE. Условная схема двора, без живого трафика.', pale, 15)
    text(708, 858, '© Участники OpenStreetMap, ODbL 1.0', pale, 15)
    parts.append('</g></svg>')
    output.write_text('\n'.join(parts)+'\n', encoding='utf-8')


if __name__ == '__main__':
    main()
