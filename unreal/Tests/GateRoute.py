"""№5–9. Из двух мест ДТП к складу, автобусу, воротам и «Кубене».
Из unreal/ после RestoreData (Python, NumPy, Pillow и C++20)
  python -B Tests/GateRoute.py Content/PosadkaData Saved/Gate --ground Saved/TrafficGround
Без --ground стенд соберётся сам. Оси UE, метры, радианы.
Точки сценария на дорожной сетке, а не адреса реальных учреждений.
Проверка статической геометрии P35M и кинематическая оценка вне UE.
© Участники OpenStreetMap, ODbL 1.0.
"""
import argparse
import csv
import json
from pathlib import Path

import numpy as np

from CafeRoute import STEP, drive, project, right, unit
from DebtRoute import HUBS, RADIUS, buildings, chain, inspect
from DitchRoute import SITES, approach, clear_box, distance, lanes
from FreightRoute import bypass
from StationRoad import details, project as lane_distance, triangles
from TrafficEndSurface import support


STOPS = ('леспром', 'привокзал', 'полиция', 'продукты')
BAY = np.array([385.55, 387.17])  # PosadkaGate::Visit::Ride
LIMIT = 55.


def turn(back, f, shift):
    # Разворот с одной сдачей назад. При ширине в два радиуса
    # проходит одной дугой без смены передачи (привокзальный карман).
    radius = 4.2
    hand = np.sign(shift)
    a = np.arccos(.5 - abs(shift)/(4*radius))
    assert 0. < a <= np.pi*.5
    for u, v, gear in ((0., a, 1), (a, np.pi-a, -1), (np.pi-a, np.pi, 1)):
        if v <= u:
            continue
        for t in np.linspace(u, v, int(np.ceil((v-u)*radius/STEP))+1)[1:]:
            q = back + gear*radius*((np.sin(t)-np.sin(u))*f + hand*(np.cos(u)-np.cos(t))*right(f))
            yield q, np.cos(t)*f + hand*np.sin(t)*right(f)
        back = q
    return back


def straight(nodes):
    trip = drive(nodes)
    next(trip)
    yield from trip


def route(roads, poi, start, facing, parking):
    # Начало в точности на парковке B из DitchRoute. Из A продолжаем
    # движение по той же обочине до B. На развилке пропускаем поток.
    back = start + HUBS[2, 0]*facing
    yield back, facing
    back = yield from turn(back, facing, 4.9)
    approach_axis = chain(roads, [20, 19, -283, -18, -17, -16, -15, 63])
    forest = roads[52]
    assert np.array_equal(forest[-1], approach_axis[-1])
    depot = project(poi['леспром'], *forest[4:6])
    f = unit(forest[4]-forest[5])
    r = right(f)
    pivot = depot-14*f
    front = pivot+3.8*r
    # Не идём по неровному стыку на оси у леспрома.
    crossing = right(unit(forest[5]-forest[6]))*2.35
    outward = [back, back-7*facing, *approach_axis[1:], *forest[-2:6:-1],
               forest[6]+crossing, forest[5]+crossing, front-8*f, front]
    yield from straight(bypass(outward, 'R'))
    parking.append(front-HUBS[2, 0]*f)
    back = yield from turn(front, f, -6.25)
    assert np.allclose(back, pivot-2.45*r)
    # У вокзала заходим в свободный карман, ставим центр машины
    # на метку, выходом ориентируемся в сторону улицы Ленина.
    station = roads[46]
    station_axis = chain(roads, [-63, -13, -12])
    assert np.array_equal(forest[-1], station_axis[0])
    assert np.array_equal(station_axis[-1], station[0])
    nodes = [back, back-8*f, forest[5]-crossing, forest[6]-crossing,
             *forest[7:-1], *station_axis, station[1]]
    stop = project(poi['привокзал'], *station[1:3])
    f = unit(station[2]-station[1])
    r = right(f)
    front = stop-6*f+2.05*r
    yield from straight([*nodes, front-12*f, front])
    back = yield from turn(front, f, -8.4)
    bus = stop-16*f-6.35*r
    road = chain(roads, [12, 13, 63, 61])
    corner = road[-1]+[1.1, 1.4]
    assert np.array_equal(road[-1], roads[60][0])
    nodes = [back, bus-HUBS[2, 0]*f, bus-6*f, station[1], *road[:-1], corner]
    # Разворот за воротами и обратный ход к улице Октябрьской.
    lot = project(poi['полиция'], *roads[60])
    f = unit(roads[60][1]-roads[60][0])
    r = right(f)
    pivot = lot + 12*f
    front = pivot+2.45*r
    yield from straight([*nodes, pivot-50*f-1.3*r, front-10*f, front])
    parking.append(front-HUBS[2, 0]*f)
    back = yield from turn(front, f, -4.9)
    cafe = project(poi['продукты'], *roads[83][1:3])
    finish = cafe+HUBS[2,0]*unit(roads[83][1]-roads[83][2])
    assert np.array_equal(roads[93][-1], roads[83][-1])
    yield from straight([back, back-2*f, pivot-22*f, pivot-50*f-1.3*r, corner, *roads[83][:1:-1], finish])

def bay_check(data, world, bus, yaw):
    # Контроль кузова на номинальной остановке, включая мелкий декор.
    # Въезд и выезд требуют свободной полосы и свободной встречной.
    gap = min(lane_distance(line, bus)[0] for line in lanes(data/'runtime/traffic.bin'))
    assert gap > 4.5
    tiles = [t for t in world['tiles'] if t['mesh'] and
             np.linalg.norm(np.array(t['center'][:2])*.01-bus) < 335.]
    folder = data/'meshes'
    terrain, scene = triangles(folder, tiles, bus[None])
    blocks = [scene]
    for tile in tiles:
        for part in details(folder, tile):
            hit = ((part.max(1)[:, :2] >= bus-3.) & (part.min(1)[:, :2] <= bus+3.)).all(1)
            if hit.any():
                blocks.append(part[hit])
    level = support(terrain, np.tile(bus, (4, 1)))[0, 0]
    clear_box(np.concatenate(blocks), bus, yaw, level)
    print(f'Bay {bus.round(4)} yaw {yaw:.5f}, closest traffic lane axis {gap:.3f} m')
    return gap


def table(file, keys, rows):
    with file.open('w', encoding='utf-8', newline='') as fp:
        output = csv.writer(fp, lineterminator='\n')
        output.writerow(keys.split())
        output.writerows(rows)


def speeds(center, heading, kph):
    # Ограничения для кинематической пробы. Продольный разгон 1,6,
    # торможение 2,8 и поперечное ускорение до 2,1 м/с².
    ds = np.linalg.norm(np.diff(center, axis=0), axis=1)
    turn_rate = abs(np.diff(np.unwrap(heading)))/ds
    cap2 = np.minimum((kph/3.6)**2, 2.1/np.maximum(turn_rate, 1.e-9))
    v2 = np.minimum(np.r_[cap2[0], cap2], np.r_[cap2, 0.])
    for i in range(len(ds)-1, -1, -1):
        v2[i] = min(v2[i], v2[i+1]+2.*2.8*ds[i])
    for i, step in enumerate(ds):
        v2[i+1] = min(v2[i+1], v2[i]+2.*1.6*step)
    assert (np.maximum(v2[1:], v2[:-1])*turn_rate).max() <= 2.10001
    acceleration = np.diff(v2)/(2.*ds)
    assert acceleration.min() >= -2.80001 and acceleration.max() <= 1.60001
    speed = np.sqrt(v2)
    return speed, acceleration, np.r_[0., np.cumsum(2.*ds/(speed[:-1]+speed[1:]))]


def timings(out, center, yaw, marker):
    # Таймер запускается при первом входе в 300 м, E после полной остановки.
    # Одна и та же траектория, шаг считывания меняется с частотой кадров.
    dist = distance(center)
    assert (np.linalg.norm(center[0]-marker) > 300. and
            np.linalg.norm(center[-1]-BAY) < .01)
    rows, summary = [], []
    for kph in (16, 26, 40):
        speed, accel, time = speeds(center, yaw, kph)
        elapsed = []
        for hz in (30, 60, 120):
            times = np.arange(int(np.ceil(time[-1]*hz))+1)/hz
            i = np.searchsorted(time, times, side='right').clip(1, len(time)-1)-1
            dt = np.minimum(times, time[-1])-time[i]
            v = speed[i]+accel[i]*dt
            pos = dist[i]+(v+speed[i])*.5*dt
            xy = np.stack([np.interp(pos, dist, axis) for axis in center.T], axis=1)
            gap = np.linalg.norm(xy-marker, axis=1)
            bay = np.linalg.norm(xy-BAY, axis=1)
            start, zone = (np.flatnonzero(gap <= radius)[0] for radius in (300., RADIUS))
            assert 0 < start < zone < len(xy)-1
            assert abs(v[-1]) < .0001 and bay[-1] < 6.
            wait = times[-1]-times[start]
            elapsed.append(wait)
            assert (wait < LIMIT) == (kph != 16)
            summary.append([kph, hz, *np.round([pos[-1]-pos[start], times[zone]-times[start],
                                               wait, LIMIT-wait], 4), int(wait < LIMIT)])
            for j, (x, y) in enumerate(xy):
                rows.append([kph, hz, j, f'{x:.5f}', f'{y:.5f}', f'{gap[j]:.5f}',
                             f'{abs(v[j]):.5f}', int(j == len(xy)-1)])
        assert np.ptp(elapsed) <= 2./30.
        print(f'{kph} km/h, 30/60/120 Hz, stationary at {np.round(elapsed, 4)} s')
    table(out/'gate-ride.csv', 'profile hz frame x_m y_m distance_m speed_m_s press', rows)
    table(out/'gate-time.csv', 'profile hz travel_m zone_s stop_s margin_s on_time', summary)


def draw(file, roads, rail, poi, center, stops, arc):
    # Север вверху. На врезке видно, почему отметка на оси проезда
    # не подходит для остановки у автобуса.
    _, _, depot, bus, gate, _ = stops
    teal, gold, blue, rose = '#51dbbf', '#ffc069', '#78bbff', '#ff8c9e'
    svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="1140" height="732" viewBox="0 0 1140 732">',
           '<title>Харовск. От развилки за ДК до Кубены</title>',
           '<defs><clipPath id="town"><rect x="24" y="100" width="684" height="558" rx="10"/></clipPath>',
           '<clipPath id="bus"><rect x="735" y="158" width="380" height="258" rx="7"/></clipPath></defs>',
           '<rect width="1140" height="732" fill="#101b25"/>',
           '<g fill="#eef5fa" font-family="DejaVu Sans, sans-serif" stroke-linecap="round" stroke-linejoin="round">']

    def label(x, y, title, size=17, color='#eef5fa', weight=400):
        svg.append(f'<text x="{x:.1f}" y="{y:.1f}" font-size="{size}" fill="{color}" '
                   f'font-weight="{weight}">{title}</text>')

    def line(points, color, width, dash='none'):
        path = ' '.join(f'{x:.1f},{y:.1f}' for x, y in points)
        svg.append(f'<polyline points="{path}" stroke="{color}" stroke-width="{width}" '
                   f'stroke-dasharray="{dash}" fill="none"/>')

    def circle(x, y, radius, color, opacity=1.):
        svg.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{radius:.1f}" '
                   f'stroke="{color}" fill="{color}" fill-opacity="{opacity}"/>')

    def streets(name, scale, base, bounds):
        def xy(points):
            return base+points[..., ::-1]*(-scale, scale)
        x, y, w, h = bounds
        svg.append(f'<g clip-path="url(#{name})"><rect x="{x}" y="{y}" '
                   f'width="{w}" height="{h}" fill="#1a2a39"/>')
        for road in roads:
            featured = xy(road)
            if np.all(featured.max(0) >= (x, y)) and np.all(featured.min(0) <= (x+w, y+h)):
                line(featured, '#3b5164', 4 if name == 'town' else 31)
        return xy

    label(24, 44, '05–09    Харовск   /   От развилки до «Кубены»', 27, weight=700)
    label(24, 77, 'Расчёт по дорожной сетке проекта. Отметки показывают места остановок.', 17, '#aec7d9')
    xy = streets('town', .51, np.array([264., 407.]), (24, 100, 684, 558))
    line(xy(rail), '#9bb2c2', 2, '2 4')
    links = [(0, depot, teal, 9, 'none'), (depot, bus, gold, 6, '13 7'),
             (bus, gate, blue, 4, 'none'), (gate, len(center)-1, rose, 4, '6 5')]
    for a, b, color, width, dash in links:
        line(xy(center[a:b+1:7]), color, width, dash)
    for i, text, dx, dy in [(0, '5 А', -18, -45), (1, '5 Б', 10, 45), (2, '6  Склад', 38, 6),
                            (3, '7  Автобус', 40, 18), (4, '8  Ворота', 42, -8), (5, '9  Кубена', 25, -32)]:
        x, y = xy(center[stops[i]])
        if i >= 2:
            circle(*xy(poi[STOPS[i-2]]), .51*RADIUS, '#a5c9e1', .15)
        line([(x, y), (x+dx, y+dy-6)], '#d4e3ee', 1.3)
        circle(x, y, 5, '#ffffff')
        svg.append(f'<rect x="{x+dx-6:.1f}" y="{y+dy-21:.1f}" width="{12+11*len(text)}" '
                   f'height="29" fill="#101b25" rx="4"/>')
        label(x+dx, y+dy, text, 17, weight=700)
    line([(516, 610), (669, 610)], '#eef5fa', 3)
    label(564, 596, '300 м')
    svg.append('</g>')
    label(735, 131, '07   /   Посадка за 55 секунд', 20, weight=700)
    detail = streets('bus', 4., np.array([928.+4.*392., 282.-4.*391.]), (735, 158, 380, 258))
    circle(*detail(poi['привокзал']), 4*RADIUS, '#9fc3d6', .07)
    line(detail(center[bus-250:bus+1:2]), gold, 4)
    line(detail(center[bus:bus+120:2]), blue, 3, '5 4')
    x, y = detail(BAY)
    circle(x, y, 24, teal, .2)
    circle(x, y, 4, teal)
    label(x+32, y+4, 'Карман 6 м', 15, teal, 700)
    x, y = detail(poi['привокзал'])
    circle(x, y, 5, '#ffffff')
    label(x-154, y+7, 'Метка вокзала', 15)
    label(752, 182, '↑ С', 16, '#c5dfea')
    svg.append('</g>')
    label(735, 446, 'Карман    X 385,55    Y 387,17 м', 17, teal)
    label(735, 474, 'Длина пути по участкам', 17, weight=700)
    for i, (name, color) in enumerate([('5 А / Б → Склад', teal), ('6 → Автобус', gold),
                                       ('7 → Ворота', blue), ('8 → Кубена', rose)]):
        y = 509+i*37
        line([(737, y-6), (769, y-6)], color, 5, links[i][-1])
        label(784, y, name)
        leg = arc[stops[i+2]]-arc[stops[i+1]]
        label(966, y, (f'{arc[depot]:.0f} / ' if not i else '')+f'{leg:.0f} м', 17, color, 700)
    label(735, 650, 'Зона действия у меток — 45 м', 16, '#aec7d9')
    label(24, 694, 'Проверка world.json и P35M вне UE. Без трафика. Север вверху.', 16, '#aec7d9')
    label(748, 694, '© Участники OpenStreetMap, ODbL 1.0', 16, '#aec7d9')
    svg.append('</g></svg>')
    file.write_text('\n'.join(svg), encoding='utf-8')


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
    base, face, (a, b) = approach(roads, poi)
    parking = []
    rear, look = np.array(list(route(roads, poi, base[b], face[b], parking))).transpose(1, 0, 2)
    center = np.vstack([base[a:b], rear-HUBS[2, 0]*look])
    front = np.vstack([face[a:b], look])
    # Общую точку коллинеарных отрезков учитываем один раз.
    keep = np.r_[True, np.diff(distance(center)) > 1.e-6]
    center, front = center[keep], front[keep]
    yaw = np.arctan2(front[:, 1], front[:, 0])
    arc = distance(center)
    assert np.diff(arc).max() < .27 and np.diff(arc).min() > 1.e-6
    assert (front[:-1]*front[1:]).sum(1).min() > .998
    assert np.allclose(center[[0, b-a]], base[[a, b]])
    assert np.linalg.norm(center[:, None]-SITES, axis=2).min() > 7.5
    gear = np.sign((np.diff(center, axis=0)*front[:-1]).sum(1)).astype(int)
    changes = np.flatnonzero(np.diff(gear))+1
    # Перед леспромом и воротами выбираем остановку до заднего хода.
    assert len(changes) == 6
    bus = np.linalg.norm(center-BAY, axis=1).argmin()
    depot, gate = [np.linalg.norm(center-p, axis=1).argmin() for p in parking]
    assert depot < changes[2] and gate < changes[4]
    stops = [0, b-a, depot, bus, gate, len(center)-1]
    assert np.all(np.diff(stops) > 0) and (changes[3] < bus < changes[4])
    assert 10. < np.linalg.norm(center[bus]-poi['привокзал']) < 22.
    assert np.linalg.norm(center[bus]-BAY) < .01
    # Сцена №7 захватывает последние 310 м по прямой до вокзала.
    start = np.flatnonzero(np.linalg.norm(center-poi['привокзал'], axis=1)[:bus] > 310.)[-1]
    timings(out, center[start:bus+1], yaw[start:bus+1], poi['привокзал'])
    lane = bay_check(data, world, center[bus], yaw[bus])
    gap = buildings(osm['B'], center)
    assert gap.min() > .27
    levels, gravel = inspect(data, world, center, front, args.ground)
    step = np.r_[0., abs(np.diff(levels, axis=0)).max(axis=1)]
    assert step.max() < .05
    print(f'{len(center)} poses, {levels.size} wheel probes, {gravel} on crossing, '
          f'gap ≥ {gap.min():.3f} m, max step {1000*step.max():.2f} mm')
    rows = []
    for n, name in enumerate(STOPS):
        i = stops[n+2]
        error = np.linalg.norm(center[i]-poi[name])
        assert error < RADIUS
        for origin in ([0, 1] if n == 0 else [n+1]):
            j = stops[origin]
            tag = ['5A', '5B', '6', '7', '8'][origin]
            sl = slice(j, i+1)
            row = [tag, n+6, name, *np.round([*poi[name], *center[i], yaw[i], error,
                   arc[i]-arc[j], gap[sl].min(), step[sl].max()*1000.], 5),
                   i-j+1, round(lane, 3) if i == bus else '']
            rows.append(row)
            print(*row)
    table(out/'gate-stops.csv', 'from to id poi_x_m poi_y_m x_m y_m yaw_rad offset_m '
          'leg_m gap_m max_step_mm poses bay_lane_m', rows)
    tags = dict(zip(stops, ('5A', '5B', '6', '7', '8', '9')))
    table(out/'gate-path.csv', 'x_m y_m yaw_rad arc_m gear wheel_step_mm stop',
          ([*np.round([*xy, yaw[i], arc[i]], 5), gear[i] if i < len(gear) else 0,
            round(step[i]*1000., 4), tags.get(i, '')]
           for i, xy in enumerate(center)))
    rail = np.array(osm['rail'])[:, ::-1]*(1, -1)
    draw(out/'gate-route.svg', roads, rail, poi, center, stops, arc)


if __name__ == '__main__':
    main()
