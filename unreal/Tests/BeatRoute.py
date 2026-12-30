"""№18. От Кубены до районной больницы. Оси UE, метры, радианы.
  python -B Tests/BeatRoute.py Content/PosadkaData Saved/Beat --ground Saved/TrafficGround
Из unreal/ после RestoreData, с NumPy и Pillow. Без --ground нужен C++20.
Геометрия проекта и © участники OpenStreetMap, ODbL. Без движения встречных.
"""
import argparse
import json
from pathlib import Path

import numpy as np

from CafeRoute import drive, right, unit
from DebtRoute import chain, inspect
from DitchRoute import distance, lanes
from GateRoute import straight, table, turn
from RiverRoute import clear, height, journey, site
from ShrubSearch import heights
from StationRoad import HUBS, buildings, project


def course(roads, poi, start, facing, stops):
    # Заехать вперёд к правой кромке, развернуться в три приёма.
    # Линия задней оси. В точках смены передачи требуется остановка.
    back = start+HUBS[2, 0]*facing
    pivot = back+14*facing+1.89*right(facing)
    yield from drive([back, back+2*facing, pivot-4*facing, pivot])
    out = yield from turn(pivot, facing, -3.78)
    stops.append(out+HUBS[2, 0]*facing)
    # На обратном пути выйти на середину полотна до нависающих ветвей.
    # У автобуса держаться противоположной полосы на том же стыке, что в №15.
    road = chain(roads, [-76, -77, -78, 70, 71, 72, 73, -113])
    a, b = roads[76][:2]
    assert np.array_equal(road[7], b) and np.array_equal(road[8], a)
    axis = unit(b-a)
    side = right(axis)
    base = a+52*axis
    final = unit(roads[113][0]-roads[113][1])
    hospital = poi['црб']+right(final)*2.
    nodes = [out, out-2.5*facing, start+facing, b, base+110*axis, base+76*axis-1.55*side,
             base-14*axis-1.55*side, *road[8:-1], hospital-29*final-right(final)*2.,
             hospital-10*final, hospital+HUBS[2, 0]*final]
    yield from straight(nodes)


def margin(p, f, half, center, front, drift):
    # Нижняя оценка зазора по разделяющим осям с запасом на шаг между позами.
    def gap(h):
        def dot(v):
            return abs((h*v).sum(1))
        return dot(center-p)-half[0]*dot(f)-half[1]*dot(right(f))-2.35*dot(front)-1.02*dot(right(front))

    axes = (np.broadcast_to(f, front.shape), np.broadcast_to(right(f), front.shape), front, right(front))
    return (np.max([gap(h) for h in axes], axis=0)[:-1]-drift).min()


def sites(data, world, center, front, bus, bus_f, arc, yaw):
    start, facing = center[0], front[0]
    bank = start+6.28*right(facing)
    pier = bank+4*facing
    drift = np.diff(arc)+np.hypot(2.35, 1.02)*abs(np.diff(yaw))
    assert drift.max() < .41
    # Даже если автобус останется после №15. Включаем зеркала. Берём шкаф
    # с открытой дверью и весь продольный габарит трапа при обоих исходах.
    obstacles = [(bus, bus_f, (4.10, 1.53)), (bank, facing, (1.2, .85)),
                 (pier+right(facing), facing, (.8, 1.13))]
    gaps = [margin(*obstacle, center, front, drift) for obstacle in obstacles]
    assert min(gaps) > .5, gaps
    # Полная зона перестроения и разворота, включая мелкие объекты P35M.
    pivot = start+9*facing
    terrain, scene = site(data, world, pivot)
    ids = np.flatnonzero(np.linalg.norm(center-pivot, axis=1) < 14.)
    start_ground = terrain
    z = heights(terrain, center[ids])
    assert np.isfinite(z).all()
    for k, h in zip(ids, z):
        clear(scene, center[k], front[k], h, (2.35, 1.02, .785))
    end, f = center[-1], front[-1]
    terrain, scene = site(data, world, end)
    r = right(f)
    reception = end+2.8*r
    # Вымышленная стойка у существующей метки ЦРБ. Пеший обход багажника
    # со стороны водителя, возможный путь с пассажирской стороны короче.
    path = np.vstack([end-1.6*r-np.linspace(0., 3.2, 33)[:, None]*f,
                      end-3.2*f+np.linspace(-1.5, 1.7, 33)[:, None]*r,
                      end+1.7*r-np.linspace(3.1, 0., 32)[:, None]*f])
    feet = heights(terrain, path)
    assert np.isfinite(feet).all() and abs(np.diff(feet)).max() < .2
    # Для шага оставляем до 22 см у земли (clear уже отступает на 15 см).
    # Высота ступеньки по центру пути проверяется отдельно по опорам.
    for p, h in zip(path, feet):
        clear(scene, p, f, h+.07, (.4, .4, .96))
    clear(scene, reception, f, height(terrain, reception), (1.4, .5, 1.2))
    clear(scene, end, f, height(terrain, end), (2.35, 1.02, .785))
    lines = list(lanes(data/'runtime/traffic.bin'))
    def lane(p):
        return min(project(line, p)[0] for line in lines)
    turn_lane = min(map(lane, center[ids]))
    end_lane = lane(end)
    assert turn_lane > 350. and end_lane > 110.
    return [*gaps, turn_lane, end_lane, len(ids), len(path), abs(np.diff(feet)).max()], reception, start_ground, terrain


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
    poi = {p['id']: np.array(p['position'][:2])*.01 for p in world['poi']}
    prev, old, j, bus = journey(roads, poi)
    stops = []
    rear, front = np.array(list(course(roads, poi, prev[-1], old[-1], stops))).transpose(1, 0, 2)
    center = rear-front*HUBS[2, 0]
    yaw = np.unwrap(np.arctan2(front[:, 1], front[:, 0]))
    arc = distance(center)
    turn_end = np.linalg.norm(center-stops[0], axis=1).argmin()
    gears = np.sign((np.diff(center, axis=0)*front[:-1]).sum(1)).astype(int)
    reverse, forward = np.flatnonzero(np.diff(gears))+1
    assert 0 < reverse < forward < turn_end and gears[reverse] == -1
    assert np.allclose(center[[0, turn_end]], [prev[-1], stops[0]]) and np.allclose(front[0], old[-1])
    assert np.isclose(np.linalg.norm(center[-1]-poi['црб']), 2.)
    assert np.diff(arc).max() < .27 and (front[1:]*front[:-1]).sum(1).min() > .998
    house = buildings(osm['B'], center)
    assert house.min() > 2.4
    h, gravel = inspect(data, world, center, front, args.ground)
    step = np.r_[0., abs(np.diff(h, axis=0)).max(1)*1000]
    assert gravel == 0 and step.max() < 50.
    metrics, reception, first, last = sites(data, world, center, front, bus, old[j], arc, yaw)
    ranges = np.linalg.norm(center-center[-1], axis=1)
    cues = [np.flatnonzero(ranges <= threshold)[0] for threshold in (730., 485., 235.)]
    assert turn_end < cues[0] < cues[1] < cues[2]
    rows = []
    # Координаты стоянок и локальные высоты дорожного покрытия в их центрах.
    names = ['parking', 'reverse', 'forward', 'turned', 'hospital', 'reception']
    for name, k in zip(names, [0, reverse, forward, turn_end, -1, -1]):
        p, f = (reception, -right(front[-1])) if name == 'reception' else (center[k], front[k])
        terrain = last if k == -1 else first
        rows.append([name, *np.round([*p, height(terrain, p), np.arctan2(*f[::-1]), arc[k]], 6)])
    table(out/'beat-lines.csv', 'line x_m y_m to_bay_m arc_m',
          ([i, *np.round([*center[k], ranges[k], arc[k]], 6)] for i, k in enumerate(cues, 1)))
    table(out/'beat-stops.csv', 'id x_m y_m z_m yaw_rad car_arc_m', rows)
    table(out/'beat-path.csv', 'x_m y_m yaw_rad arc_m gear wheel_step_mm house_gap_m',
          (np.round(row, 6) for row in np.c_[center, yaw, arc, np.r_[gears, 0], step, house]))
    table(out/'beat-check.csv', 'poses contacts total_m max_step_mm house_m bus_m locker_m pier_m '
          'turn_lane_m end_lane_m turn_probes walk_probes walk_step_m',
          [[len(center), 4*len(center), *np.round([arc[-1], step.max(), house.min(), *metrics], 6)]])
    print((out/'beat-check.csv').read_text(), (out/'beat-stops.csv').read_text())
    draw(out/'beat-route.svg', roads, center, arc, bus, reverse, forward, turn_end, cues)


def draw(path, roads, center, arc, bus, reverse, forward, turn_end, cues):
    teal, gold, white, pale = '#5ee0c7', '#ffc775', '#f4f8fa', '#b6c8d8'
    parts = ['<svg xmlns="http://www.w3.org/2000/svg" width="1080" height="714" viewBox="0 0 1080 714">',
             '<title>Харовск · Не выключай бит</title>',
             '<rect width="1080" height="714" fill="#0f1a26"/>',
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
        return p+[1090, 867]

    text(24, 46, '18   /   Не выключай бит', size=28, weight=700)
    text(553, 45, f'Кубена   →   районная больница       {arc[-1]:.0f} м', teal, 19, 700)
    parts.append('<defs><clipPath id="map"><rect x="24" y="68" width="1032" height="604" '
                 'rx="8"/></clipPath></defs><g clip-path="url(#map)">')
    rect(24, 68, 1032, 604, '#1b2e40')
    for road in roads:
        p = xy(road)
        if (p.max(0) > (24, 68)).all() and (p.min(0) < (1056, 672)).all():
            line(p, '#40566c', 5)
    parts.append('</g>')
    line(xy(center[::6]), teal, 6)
    rect(47, 86, 502, 322, '#122130')
    text(69, 124, 'Разворот у воды', white, 20, 700)
    text(69, 159, 'От парковки прижаться вправо и повернуть влево.', pale)
    text(69, 187, 'На золотой дуге сдать назад, затем вперёд.', pale)
    # Локальная врезка, исходный нос направо.
    f = unit(center[1]-center[0])
    local = (center[:turn_end+30]-center[0])@np.array([f, right(f)]).T
    local = local*21+[94, 294]
    rect(68, 208, 454, 169, '#273a4d')
    line(local, teal, 5)
    line(local[reverse:forward+1], gold, 6)
    for j in (0, reverse, forward, turn_end):
        dot(local[j])
    text(83, 276, 'Старт', white, 15)
    text(180, 239, '←  в город', teal, 15, 700)
    text(802, 146, 'Больница', size=19, weight=700)
    dot(xy(center[-1]))
    dot(xy(center[0]))
    text(60, 466, 'Кубена', size=18, weight=700)
    dot(xy(bus))
    text(332, 534, 'Автобус', pale, 16)
    for k, (dx, dy), label in zip(cues, [(-75, 37), (20, -18), (20, 7)], ['1   /   730 м', '2   /   485 м', '3   /   235 м']):
        p = xy(center[k])
        dot(p, gold)
        rect(p[0]+dx-8, p[1]+dy-21, 131, 31, '#122130')
        text(p[0]+dx, p[1]+dy, label, gold, 17, 700)
    rect(42, 604, 409, 27, '#122130')
    text(49, 624, 'Строки припева  ·  по прямой до больницы', gold)
    line([(56, 647), (256, 647)], white, 2)
    text(274, 652, '200 м', pale, 15)
    text(359, 652, '← С', pale, 15, 700)
    text(24, 698, 'Вне UE  /  Статическая проба по P35M, без живого потока.', pale, 15)
    text(715, 698, '© Участники OpenStreetMap, ODbL 1.0', pale, 15)
    parts.append('</g></svg>')
    path.write_text('\n'.join(parts)+'\n', encoding='utf-8')


if __name__ == '__main__':
    main()
