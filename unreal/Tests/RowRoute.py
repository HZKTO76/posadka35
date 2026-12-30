"""№10–14. От конца боксов БПАН через гараж к ДК, по сетке дорог и P35M.
  python -B Tests/RowRoute.py Content/PosadkaData Saved/Row --ground Saved/TrafficGround
Python, NumPy, Pillow, при отсутствии --ground потребуется C++20.
Сантиметры UE переведены в метры. Статический тест, без встречного потока.
© Участники OpenStreetMap, ODbL 1.0.
"""
import argparse
import json
from pathlib import Path

import numpy as np

from BoxRoute import ENTRY, course, sample
from CafeRoute import drive, project, right, unit
from DebtRoute import RADIUS, chain
from DitchRoute import clear_box, distance, lanes
from FreightRoute import bypass
from GateRoute import table, turn
from StationRoad import HUBS, buildings, details, project as closest


def route(roads, poi):
    # №11 и №12 доступны ещё до выезда из боксов. Движение начинается
    # с фактической последней позы №10, координаты drive заданы по задней оси.
    xy, dirs, _ = course()
    axis = dirs[-1]
    start = xy[-1]+HUBS[2, 0]*axis
    rear = np.array([30.5, start[1]])
    yield from drive(np.stack([start, rear]))
    # Разворот налево одной дугой R=4,2 м у края площадки.
    back = yield from turn(rear, axis, -8.4)
    main = chain(roads, [23, 22, 21, 20])
    assert np.array_equal(roads[151][0], main[0])

    def shift(y):
        return main[0]+(main[1]-main[0])*(y-main[0, 1])/(main[1, 1]-main[0, 1])

    # Обход стыков асфальта на Энергетиков как в BoxRoute и FreightRoute.
    nodes = [back, back+[6., 0.], main[0], shift(-1413.), shift(-1390.)-[1.04, 0.],
             shift(-1371.)-[1.04, 0.], shift(-1350.), *main[1:3]]
    # Останавливаемся у правой кромки, не перепрыгивая бордюр на тротуар.
    f = unit(roads[20][1]-roads[20][0])
    finish = project(poi['дк'], *roads[20][:2])+3.76*right(f)+9.*f
    nodes.extend([finish-28*f-3.76*right(f), finish-14*f-2.9*right(f),
                  finish-6*f-.45*right(f), finish-3*f, finish+HUBS[2, 0]*f])
    trip = drive(bypass(nodes, 'R'))
    next(trip)
    yield from trip


def obstacle_gap(center, front, s, b, depth, half):
    # Расстояние до ориентированной прямоугольной границы автомобиля.
    # Препятствие в системе боксов заключено в описанную окружность.
    rel = ENTRY - [s, b] - center
    x = np.maximum(abs((front*rel).sum(1))-2.35, 0.)
    y = np.maximum(abs((right(front)*rel).sum(1))-1.02, 0.)
    return np.hypot(x, y)-np.hypot(depth, half)


def departure(center, front, arc, yaw):
    # PosadkaBoxYard::Fill, Markers. Обе насыпи и четыре основания
    # остаются на месте после №10. Проверяем также запас между замерами.
    patches = [obstacle_gap(center, front, s, 0., 1.65, 2.85) for s in (8., 17.)]
    cones = [obstacle_gap(center, front, s, b, .165, .165)
             for s in (0., 24.6) for b in (-2.46, 2.46)]
    drift = np.diff(arc)+np.hypot(2.35, 1.02)*abs(np.diff(yaw))
    margin = np.array([patches[0].min(), patches[1].min(), np.min(cones)])
    assert (margin > [6., 4., 1.]).all() and drift.max() < .42
    print('Patch and cone gaps (m)', margin.round(4), 'max pose interval', drift.max())
    return margin


def shoulder(data, world, center, yaw, surface):
    # Стены по всему пути учитывает TrafficGround. Дополнительно смотрим
    # декор, растения на последних 40 м и ось встречного/попутного потока.
    tile, = (t for t in world['tiles'] if t['mesh'] == 'city_18')
    ids = np.flatnonzero(center[:, 1] > -676.)
    lo, hi = center[ids].min(0)-3., center[ids].max(0)+3.
    blocks = []
    for part in details(data/'meshes', tile):
        hit = ((part.max(1)[:, :2] >= lo) & (part.min(1)[:, :2] <= hi)).all(1)
        if hit.any():
            blocks.append(part[hit])
    scene = np.concatenate(blocks)
    for i in ids:
        clear_box(scene, center[i], yaw[i], surface[i, 0])
    traffic = list(lanes(data/'runtime/traffic.bin'))
    lane = min(closest(line, center[-1])[0] for line in traffic)
    assert lane > 1.90
    return lane


def draw(path, roads, center, length):
    teal, gold, muted = '#56dbc7', '#ffc073', '#aac0cf'
    svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="1090" height="576" viewBox="0 0 1090 576">',
           '<title>Харовск. От боксов БПАН до ДК</title>',
           '<defs><clipPath id="map"><rect x="22" y="81" width="1046" height="180" rx="8"/></clipPath>',
           '<clipPath id="yard"><rect x="22" y="337" width="620" height="171" rx="8"/></clipPath></defs>',
           '<rect width="1090" height="576" fill="#101b25"/>',
           '<g font-family="DejaVu Sans, sans-serif" stroke-linecap="round" stroke-linejoin="round">']

    def label(x, y, words, size=17, color='#eef5fa', weight=400):
        svg.append(f'<text x="{x}" y="{y}" font-size="{size}" fill="{color}" '
                   f'font-weight="{weight}">{words}</text>')

    def line(points, color, width, dash='none'):
        coords = ' '.join(f'{x:.1f},{y:.1f}' for x, y in points)
        svg.append(f'<polyline points="{coords}" fill="none" stroke="{color}" '
                   f'stroke-width="{width}" stroke-dasharray="{dash}"/>')

    def point(x, y, r, color):
        svg.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{r}" fill="{color}"/>')

    def xy(array):
        return [-517., 135.]+array[..., ::-1]*(-1.02, 1.02)

    label(22, 48, '13   /   Первый ряд', 27, weight=700)
    label(653, 48, f'Гараж БПАН → Дом культуры    {length:.0f} м', 20, teal, 700)
    svg.append('<g clip-path="url(#map)"><rect x="22" y="81" width="1046" height="180" fill="#1c2b3a"/>')
    for road in roads:
        viewed = xy(road)
        if np.all(viewed.max(0) > (22, 81)) and np.all(viewed.min(0) < (1068, 261)):
            line(viewed, '#3c5368', 7)
    line(xy(center[::4]), teal, 6)
    for xy0 in xy(center[[0, -1]]):
        point(*xy0, 6, 'white')
    label(72, 154, '13–14   ДК', 17, weight=700)
    label(818, 142, '10–12   Боксы', 17, weight=700)
    label(398, 170, 'ул. Энергетиков', 16, muted)
    line([(258, 121), (462, 121)], muted, 3)
    label(488, 127, '200 м', 15, muted)
    label(49, 116, '↑ С', 16, muted)
    svg.append('</g>')
    label(22, 308, 'Выезд со двора', 20, weight=700)
    label(284, 308, 'От финиша №10   →   разворот налево', 16, gold)
    svg.append('<g clip-path="url(#yard)"><rect x="22" y="337" width="620" height="171" fill="#1c2b3a"/>')
    k, x0, y0 = 12., 109., 462.
    line([(22, 357), (643, 357)], '#324a60', 52)
    for s in (8., 17.):
        svg.append(f'<rect x="{x0+k*(s-1.65)}" y="{y0-k*2.85}" width="{3.3*k}" '
                   f'height="{5.7*k}" rx="4" fill="#a56546"/>')
    for s in (0., 24.6):
        for b in (-2.46, 2.46):
            point(x0+k*s, y0+k*b, 4, gold)
    line([x0, y0]+(ENTRY-center[:330])*k, teal, 5)
    point(x0+k*27., y0, 6, 'white')
    label(48, 366, '← к перекрёстку', 15, '#eef5fa', 700)
    label(149, 416, 'Насыпи', 16, gold, 700)
    label(438, 492, 'Финиш №10', 15)
    svg.append('</g>')
    label(676, 308, 'Как проехать', 20, weight=700)
    label(676, 355, 'У боксов пропустите поток.')
    label(676, 385, 'С перекрёстка по Энергетиков к ДК.')
    label(676, 434, 'На последних метрах примите вправо.')
    label(676, 464, 'Остановитесь перед бордюром.')
    label(676, 501, 'До маркера ДК меньше 10 м', 17, teal, 700)
    label(22, 554, 'По world.json и P35M вне UE. Без живого трафика.', 15, muted)
    label(719, 554, '© Участники OpenStreetMap, ODbL 1.0', 15, muted)
    svg.append('</g></svg>')
    path.write_text('\n'.join(svg), encoding='utf-8')


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('data', type=Path)
    cli.add_argument('out', type=Path)
    cli.add_argument('--ground', type=Path)
    args = cli.parse_args()
    data, out = args.data, args.out
    world = json.loads((data/'runtime/world.json').read_bytes())
    osm = json.loads((data/'osm.json').read_bytes())
    roads = [np.array(line)*.01 for line in world['roads']]
    poi = {p['id']: np.array(p['position'][:2])*.01 for p in world['poi']}
    rear, front = np.array(list(route(roads, poi))).transpose(1, 0, 2)
    center = rear-front*HUBS[2, 0]
    yaw = np.unwrap(np.arctan2(front[:, 1], front[:, 0]))
    arc = distance(center)
    assert np.diff(arc).max() < .27 and (front[1:]*front[:-1]).sum(1).min() > .998
    assert np.allclose(center[0], [36., -1467.5])
    margin = departure(center, front, arc, yaw)
    # BoxRoute.sample ищет грунтовый участок в конце массива. Передаём
    # позы в обратном порядке без изменения направления автомобиля.
    poses, changes, *_ = sample(data, world, center[::-1], front[::-1], args.ground)
    surface = poses[::-1]
    step = np.r_[0., changes[:0:-1]]
    lane = shoulder(data, world, center, yaw, surface)
    gap = buildings(osm['B'], center)
    assert gap.min() > 7.
    out.mkdir(exist_ok=True, parents=True)
    rows = []
    for i, name, jobs in ((0, 'гараж', '11-12'), (-1, 'дк', '13-14')):
        offset = np.linalg.norm(center[i]-poi[name])
        assert offset < RADIUS
        row = [jobs, name, *np.round([*center[i], yaw[i], offset, RADIUS, arc[i]], 6)]
        rows.append(row)
        print(*row)
    table(out/'row-stops.csv', 'missions id x_m y_m yaw_rad marker_m radius_m arc_m', rows)
    table(out/'row-path.csv', 'x_m y_m yaw_rad arc_m z_m pitch_rad roll_rad wheel_step_mm house_gap_m',
          (np.round(row, 6) for row in np.c_[center, yaw, arc, surface, step*1000., gap]))
    table(out/'row-check.csv', 'poses contacts max_step_mm house_m lane_m first_patch_m second_patch_m cones_m',
          [[len(center), 4*len(center), *np.round([step.max()*1000., gap.min(), lane, *margin], 6)]])
    print(f'{len(center)} positions, {4*len(center)} wheel probes, largest step {step.max()*1000.:.2f} mm, '
          f'house gap {gap.min():.3f} m, lane to stopped car centre {lane:.3f} m')
    draw(out/'row-route.svg', roads, center, arc[-1])


if __name__ == '__main__':
    main()
