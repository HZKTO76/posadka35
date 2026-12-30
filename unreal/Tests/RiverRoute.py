"""№15–17. ДК → автобус → турцентр у Кубены. Оси UE, метры, радианы.
Из unreal/ после RestoreData, Python с NumPy и Pillow, C++20
  python -B Tests/RiverRoute.py Content/PosadkaData Saved/River --ground Saved/TrafficGround
Без --ground стенд соберётся сам. Статическая проба, без динамики и трафика.
Вымышленные объекты поверх дорожной сетки © Участники OpenStreetMap, ODbL 1.0.
"""
import argparse
import json
from pathlib import Path

import numpy as np

from CafeRoute import drive, right, unit
from DebtRoute import chain, inspect
from DitchRoute import clear_box, distance, lanes
from FreightRoute import bypass
from GateRoute import table
from RowRoute import route as previous
from ShrubSearch import heights
from StationRoad import HUBS, buildings, details, project, triangles


def journey(roads, poi):
    # Все узлы drive задаются для задней оси. Начало совпадает с финишем №13.
    rear, facing = list(previous(roads, poi))[-1]
    road = chain(roads, [20, 19, -283, -96, -95, -70, 78, 77])
    a, b, c = roads[76][:3]
    assert np.array_equal(road[-1], a)
    f, e = unit(b-a), unit(c-b)
    r = right(f)
    base = a+52*f
    bus = base+2.05*r
    stop = bus-11.5*f
    end = b+84*e
    # Параллельно автобусу, затем объезд слева до стыка P35M за ним.
    nodes = [rear, rear+6*facing, *road[1:], base-40*f, base-24*f+1.5*r,
             bus-19*f, stop+HUBS[2, 0]*f, stop+.15*f, base-4.6*f-1.55*r,
             base+15*f-1.55*r, base+76*f-1.55*r, base+110*f, b, end+HUBS[2, 0]*e]
    rear, front = np.array(list(drive(bypass(nodes, 'A')))).transpose(1, 0, 2)
    center = rear-front*HUBS[2, 0]
    i = np.linalg.norm(center-stop, axis=1).argmin()
    assert np.allclose(center[[0, i, -1]], [[47.615984, -635.835536], stop, end])
    assert np.allclose(front[[i, -1]], [f, e])
    return center, front, i, bus


def separation(bus, axis, center, front, arc, yaw):
    # Зазор прямоугольников 8,20 × 2,50 и 4,70 × 2,04 по разделяющим осям.
    d = center-bus

    def gap(h):
        def dot(v):
            return abs((h*v).sum(1))
        return dot(d)-4.1*dot(axis)-1.25*dot(right(axis))-2.35*dot(front)-1.02*dot(right(front))

    margin = np.max([gap(h) for h in (np.broadcast_to(axis, d.shape), np.broadcast_to(right(axis), d.shape),
                                      front, right(front))], axis=0)
    # Запас на перемещение центра и поворот крайней точки до следующего замера.
    drift = np.diff(arc)+np.hypot(2.35, 1.02)*abs(np.diff(yaw))
    swept = (margin[:-1]-drift).min()
    assert drift.max() < .4 and swept > .8
    return margin, swept


def site(data, world, point):
    # Проверка с учётом P35M декора и растений в местах выхода.
    tiles = [tile for tile in world['tiles'] if tile['mesh'] and
             np.linalg.norm(np.array(tile['center'][:2])*.01-point) < 350.]
    folder = data/'meshes'
    terrain, walls = triangles(folder, tiles, np.array([point-16., point+16.]))
    blocks = [walls]
    for tile in tiles:
        for part in details(folder, tile):
            use = ((part.max(1)[:, :2] >= point-16.) & (part.min(1)[:, :2] <= point+16.)).all(1)
            if use.any():
                blocks.append(part[use])
    return np.array([tri for _, tri in terrain]), np.concatenate(blocks)


def height(terrain, p):
    z, = heights(terrain, p[None])
    assert np.isfinite(z)
    return z


def clear(scene, p, f, z, bounds):
    # Как DitchRoute.clear_box, но под габариты автобуса, шкафа и человека.
    local = (scene-[*p, z+.15+bounds[2]]) @ np.array([[*f, 0], [*right(f), 0], [0, 0, 1]]).T
    extent = np.array(bounds)
    use = ((local.min(1) <= extent) & (local.max(1) >= -extent)).all(1)
    for a, b, c in local[use]:
        normal = np.cross(b-a, c-a)
        assert abs(normal@a) > abs(normal)@extent, f'geometry inside body at {p}'


def shoulder(data, world, bus, stop, f, end, e):
    ground, scene = site(data, world, bus)
    bus_z, stop_z = height(ground, bus), height(ground, stop)
    clear(scene, bus, f, bus_z, (4.1, 1.25, 1.6))
    clear_box(scene, stop, np.arctan2(*f[::-1]), stop_z)
    ground, scene = site(data, world, end)
    curb = right(e)
    locker = end+6.28*curb
    ramp = locker+4*e
    z, lz, rz = [height(ground, p) for p in (end, locker, ramp)]
    clear_box(scene, end, np.arctan2(*e[::-1]), z)
    clear(scene, locker, -curb, lz, (.45, 1.3, 1.15))
    clear(scene, ramp, -curb, rz, (1., 2.7, 1.15))
    # Условная точка слева, обход перед капотом и выход к обочине.
    # Маршрут пассажира короче. Обе линии сходятся в 1,38 м перед дверцей.
    driver = np.vstack([end-1.6*curb+np.linspace(0., 3.2, 33)[:, None]*e,
                        end+3.2*e+np.linspace(-1.5, 4.9, 65)[:, None]*curb])
    passenger = end+np.linspace(1.6, 4.9, 34)[:, None]*curb
    walk = np.vstack([driver, end+4.9*curb+np.linspace(3.1, .1, 31)[:, None]*e, passenger,
                      end+4.9*curb+np.linspace(.1, 4., 40)[:, None]*e])
    feet = heights(ground, walk)
    assert np.isfinite(feet).all()
    for part in np.split(feet, [len(driver)+31]):
        assert abs(np.diff(part)).max() < .2
    for p, h in zip(walk, feet):
        clear(scene, p, e, h, (.40, .40, .96))
    return (('bus', bus, f, bus_z), ('help', stop, f, stop_z), ('park', end, e, z),
            ('locker', locker, -curb, lz), ('ramp', ramp, -curb, rz))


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
    center, front, i, bus = journey(roads, poi)
    yaw = np.unwrap(np.arctan2(front[:, 1], front[:, 0]))
    arc = distance(center)
    assert np.diff(arc).max() < .27 and (front[1:]*front[:-1]).sum(1).min() > .998
    gap, swept = separation(bus, front[i], center, front, arc, yaw)
    house = buildings(osm['B'], center)
    assert house.min() > 5.
    h, gravel = inspect(data, world, center, front, args.ground)
    step = np.r_[0., abs(np.diff(h, axis=0)).max(1)*1000]
    assert gravel == 0 and step.max() < 50.
    traffic = list(lanes(data/'runtime/traffic.bin'))
    stops = shoulder(data, world, bus, center[i], front[i], center[-1], front[-1])
    rows = []
    for label, p, f, z in stops:
        lane = min(project(line, p)[0] for line in traffic)
        assert lane > 120.
        rows.append([label, *np.round([*p, z, np.arctan2(*f[::-1]), lane], 6)])
    table(out/'river-stops.csv', 'id x_m y_m z_m yaw_rad lane_axis_m', rows)
    table(out/'river-path.csv', 'x_m y_m yaw_rad arc_m wheel_step_mm house_gap_m bus_gap_m',
          (np.round(row, 6) for row in np.c_[center, yaw, arc, step, house, gap]))
    table(out/'river-check.csv', 'poses contacts help_m total_m max_step_mm house_m bus_m bus_swept_m',
          [[len(center), 4*len(center), *np.round([arc[i], arc[-1], step.max(), house.min(), gap.min(), swept], 6)]])
    print((out/'river-check.csv').read_text(), (out/'river-stops.csv').read_text())
    draw(out/'river-route.svg', roads, np.array(osm['river'])[:, ::-1]*(1, -1), center, arc, i, stops)


def draw(path, roads, river, center, arc, i, stops):
    teal, gold, white, pale = '#5ee0c7', '#ffc775', '#f4f8fa', '#b6c8d8'
    parts = ['<svg xmlns="http://www.w3.org/2000/svg" width="1080" height="714" viewBox="0 0 1080 714">',
             '<title>Харовск · До отбоя → Обычная сумка</title>',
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
        return p*.719+[972, 585]

    text(24, 46, '15–17   /   До отбоя', size=28, weight=700)
    text(488, 45, f'Дом культуры   →   автобус   →   турцентр       {arc[-1]:.0f} м', teal, 19, 700)
    parts.append('<defs><clipPath id="map"><rect x="24" y="78" width="1032" height="360" '
                 'rx="8"/></clipPath></defs><g clip-path="url(#map)">')
    rect(24, 78, 1032, 360, '#1b2e40')
    for road in roads:
        p = xy(road)
        if (p.max(0) > (24, 78)).all() and (p.min(0) < (1056, 419)).all():
            line(p, '#40566c', 5)
    coords = ' '.join(f'{x:.1f},{y:.1f}' for x, y in xy(river))
    parts.append(f'<polygon points="{coords}" fill="#225778"/>')
    parts.append('</g>')
    text(50, 118, '← С', pale, 19, 700)
    line([(137, 112), (281, 112)], pale)
    text(299, 118, '200 м', pale, 16)
    line(xy(center[:i+1:8]), teal, 6)
    line(xy(center[i::4]), gold, 6)
    for p in xy(center[[0, i, -1]]):
        dot(p)
    text(944, 111, 'ДК', size=18, weight=700)
    rect(462, 86, 268, 62, '#152638')
    text(474, 107, f'До автобуса   {arc[i]:.0f} м', teal, 18, 700)
    text(474, 137, f'До турцентра ещё   {arc[-1]-arc[i]:.0f} м', gold)
    text(52, 287, 'Кубена', '#9bd8ff', 17)
    text(195, 292, 'Турцентр', white, 18, 700)
    text(394, 326, 'Автобус', white, 18, 700)
    text(24, 470, 'Объезд слева', size=20, weight=700)
    text(564, 470, 'Пешком по обочине', size=20, weight=700)
    rect(24, 481, 492, 168, '#1b2e40')
    rect(564, 481, 492, 168, '#1b2e40')

    # Врезки в собственной системе координат дороги, нос машины направо.
    bus = stops[0][1]
    f = stops[0][2]
    local = (center-bus)@np.array([f, right(f)]).T
    rect(36, 490, 468, 100, '#344c62')
    line(local[(local[:, 0] >= -16.) & (local[:, 0] <= 11.)]*17+[313, 563], teal, 4)
    rect(243, 542, 140, 42, '#88562d')
    text(267, 569, 'Автобус', gold, 17, 700)
    rect(78, 546, 79, 35, '#147268')
    text(84, 568, 'Читырка', white, 12, 700)
    line([(118, 605), (313, 605)], pale, 2)
    text(180, 630, '11,5 м', pale)
    text(743, 640, 'Камера', gold, 15)
    text(883, 625, 'Трап', gold, 15)
    rect(751, 601, 53, 16, '#88562d')
    rect(856, 597, 20, 24, '#88562d')
    line([(777, 487), (848, 487), (848, 578), (777, 578)], teal, 3)
    line([(777, 550), (777, 578), (865, 578)], teal, 4)
    dot((777, 578))
    dot((865, 578))
    rect(726, 491, 103, 45, '#147268')
    text(737, 520, 'Читырка', size=16, weight=700)
    text(585, 584, '6,28 м до шкафа', pale, 15)
    text(897, 584, '4 м вправо', pale, 15)
    text(24, 689, 'Статическая проверка P35M вне UE. Врезки ориентированы по ходу машины.', pale, 14)
    text(713, 689, '© Участники OpenStreetMap, ODbL 1.0', pale, 15)
    parts.append('</g></svg>')
    path.write_text('\n'.join(parts)+'\n', encoding='utf-8')


if __name__ == '__main__':
    main()
