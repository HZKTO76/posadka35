"""№10 «Два пальца». Проверка подхода с Октябрьской площади и двора у боксов.
  python -B Tests/BoxRoute.py Content/PosadkaData Saved/Box --ground Saved/TrafficGround
Без --ground стенд соберётся сам (C++20). Нужны Python, NumPy и Pillow.
Только статические P35M, оси UE в метрах, углы в радианах. Трафик не движется.
Профиль двора — основание до установки заплаток из PosadkaBoxRide.h.
© Участники OpenStreetMap, ODbL 1.0.
"""
import argparse
import json
from pathlib import Path
import sys

import numpy as np

from CafeRoute import STOPS, drive, right, route as previous
from DebtRoute import chain
from DitchRoute import clear_box, distance, lanes
from FreightRoute import bypass
from GateRoute import table
from ShrubSearch import heights
from StationRoad import HUBS, OFFSETS, buildings, details, ground, project, triangles, visible
from TrafficEndSurface import paving, support


ENTRY = np.array([63., -1467.5])
GUIDE = np.array([21.8, 3.20])
FACING = np.array([-1., 0.])


def enter(roads, poi):
    # Начало в той же позе, в которой CafeRoute заканчивает поездку №9.
    wheel, f = list(previous(roads, np.array([poi[name] for name in STOPS])))[-1]
    assert np.linalg.norm(wheel-HUBS[2, 0]*f-poi['площадь']) < .01
    line = chain(roads, [90, -277, -80, 17, 18, 283, -19, -20, -21, -22, -23])
    assert np.allclose(roads[88][-1], line[0]) and np.allclose(roads[151][0], line[-1])
    assert np.allclose(roads[24][-1], line[-1])
    middle = bypass([wheel, *line], 'R')
    nodes = []
    for a, b in zip(middle[:-1], middle[1:]):
        nodes.append(a)
        # Тот же объезд стыка покрытия на Энергетиков, что на первом рейсе.
        for y, shift in ((-1350., 0.), (-1371., -1.04), (-1390., -1.04), (-1413., 0.)):
            if b[1] < y < a[1]:
                nodes.append(a+(b-a)*((y-a[1])/(b[1]-a[1]))+np.array([shift, 0.]))
    # Уходим вправо за перекрёстком, пропустив встречных. Выравниваемся
    # до стартовой полосы по левой колее. Точки drive заданы под заднюю ось.
    start = ENTRY+[0., .68]
    nodes.extend([line[-1], [84.3, start[1]], start+HUBS[2, 0]*FACING])
    rear, front = np.array(list(drive(np.array(nodes)))).transpose(1, 0, 2)
    center = rear-front*HUBS[2, 0]
    assert np.allclose(center[0], poi['площадь']) and np.allclose(front[0], f)
    return center, front


def course():
    # Линия задней оси. На концах каждого перестроения первая и вторая
    # производные равны нулю. Доворот начинается до выхода заднего свеса.
    u = np.linspace(0., 27., 676)+HUBS[2, 0]
    b = np.full_like(u, -.68)
    slope, bend = np.zeros_like(u), np.zeros_like(u)
    for begin, end, move in ((7.96, 13.81, 1.36), (18.6, 23.85, -.68)):
        k = 1./(end-begin)
        d = np.clip((u-begin)*k, 0., 1.)
        b += move*d**3*(10.-15*d+6*d**2)
        slope += move*k*30*d*d*(1.-d)**2
        bend += move*k*k*60*d*(1.-d)*(1.-2*d)
    curvature = bend/(1.+slope**2)**1.5
    steer = np.arctan((HUBS[0, 0]-HUBS[2, 0])*curvature)
    assert abs(steer).max() < .50
    ahead = 1./np.hypot(1., slope)
    front = -np.stack([ahead, slope*ahead], axis=1)
    center = ENTRY-np.stack([u, b], axis=1)-HUBS[2, 0]*front
    s, side = (ENTRY-center).T
    assert np.all(np.diff(s) > 0.) and np.allclose([s[0], s[-1]], [0., 27.])
    assert abs(side).max() < 1.8 and ahead.min() > .74
    assert abs(side[-1]) < 1.e-6 and np.allclose(front[-1], FACING)
    # Контакты проверяем также между строками телеметрии через 1 мм.
    dense = np.linspace(0., 27., 27001)
    yaw = np.interp(dense, s, np.arctan2(-front[:, 1], -front[:, 0]))
    wheels = contacts(ENTRY-np.stack([dense, np.interp(dense, s, side)], axis=1),
                      -np.stack([np.cos(yaw), np.sin(yaw)], axis=1))
    along, lateral = (ENTRY-wheels).transpose(2, 0, 1)
    for crest, lane in ((8., -.68), (17., .68)):
        hit = abs(along-crest) < 1.65
        assert hit.any(0).all()
        # Самая внутренняя часть пологая. Подъём краёв начинается на 0,93 м.
        zone = abs(lateral[hit]-lane)
        print(f'Patch {crest:.0f} m, maximum wheel-centre offset {zone.max():.4f} m')
        assert zone.max() < .93
    print(f'Max steer {np.degrees(abs(steer).max()):.2f}°, rear radius {1./abs(curvature).max():.2f} m')
    return center, front, steer


def contacts(center, front):
    basis = np.stack([front, right(front)], axis=1)
    return center[:, None]+np.einsum('kj,pji->pki', HUBS[:, :2], basis)


def sample(data, world, center, front, binary):
    # TrafficGround проверяет опоры, ход подвески и стены. В stderr добавляет
    # повторы последней позы до полного блока. В CSV только фактические позы.
    routes = []
    yaw = np.arctan2(front[:, 1], front[:, 0])
    for i in range(0, len(center), len(OFFSETS)):
        ii = np.minimum(i+np.arange(len(OFFSETS)), len(center)-1)
        routes.append((0, None, center[ii], yaw[ii], None))
    tiles = [t for t in world['tiles'] if t['mesh'] and
             (np.abs(np.array(t['center'][:2])*.01-center[::100]).max(1)<300.).any()]
    surface = ground(binary, data, world, tiles, routes, sys.stderr).reshape(-1, 3)[:len(center)]
    assert np.isfinite(surface).all()
    # До последнего поворота требуем верхний слой асфальта. На съезде
    # считаем высоты на обоих покрытиях, включая переход асфальт → грунт.
    wheels = contacts(center, front)
    exit_start = np.flatnonzero(center[:, 1] < -1456.)[0]
    chunks = [slice(i, min(i+400, exit_start)) for i in range(0, exit_start, 400)]
    parts = paving({'tiles': tiles}, [(center[c], None) for c in chunks], [data/'meshes'])
    samples = [support(part, wheels[c].reshape(-1, 2)) for part, c in zip(parts, chunks)]
    yard = [t for t in tiles if np.linalg.norm(np.array(t['center'][:2])*.01-ENTRY) < 300.]
    edge = np.array([ENTRY-[30., 4.], ENTRY+[2., 4.]])
    near = np.vstack([center[exit_start:], edge])
    terrain, walls = triangles(data/'meshes', yard, near)
    soil = np.array([tri for material, tri in terrain if material == 78])
    asphalt = np.array([tri for material, tri in terrain if material == 63])
    xy = wheels[exit_start:].reshape(-1, 2)
    upper = np.maximum(heights(soil, xy), heights(asphalt, xy))
    assert np.isfinite(upper).all()
    levels = np.vstack([*samples, upper.reshape(-1, 4)])
    delta = np.r_[0., abs(np.diff(levels, axis=0)).max(1)]
    assert delta.max() < .05
    # Декор и растения в зоне съезда и боксов. Карман и проезд
    # целиком внутри city_21, с запасом от её краёв.
    home, = [t for t in yard if t['mesh'] == 'city_21']
    assert np.abs(np.array(home['center'][:2])*.01-near).max() < 110.
    lo, hi = near.min(0)-3., near.max(0)+3.
    extra = []
    for part in details(data/'meshes', home):
        keep = ((part.max(1)[:, :2] >= lo) & (part.min(1)[:, :2] <= hi)).all(1)
        if keep.any():
            extra.append(part[keep])
    scene = np.concatenate([walls, *extra])
    for i in range(exit_start, len(center)):
        clear_box(scene, center[i], yaw[i], surface[i, 0])
    return surface, delta, scene, soil, asphalt


def court(data, osm, scene, soil, asphalt, center, front, out):
    coords = np.mgrid[-2.:30.01:.5, -4.:4.01:.5].reshape(2, -1).T
    grid = ENTRY-coords
    z = heights(soil, grid)
    assert np.isfinite(z).all() and not np.isfinite(heights(asphalt, grid)).any()
    rows = [[f'{s:.1f}', f'{b:.1f}', f'{h:.7f}'] for (s, b), h in zip(coords, z)]
    table(out/'box-height.csv', 's_m b_m z_m', rows)
    along, across = np.gradient(z.reshape(65, 17), .5)
    assert abs(along).max() < .012 and abs(across).max() < .004
    # Проверяем и края коридора. Положение стоящего гида фиксировано относительно оси.
    # Перекрывающиеся проверки объёма над всем прямоугольником
    # s от −2 до +30 м и b от −3,5 до +3,5 м на высоте 15–172 см.
    cover = np.stack(np.meshgrid(np.linspace(.35, 27.65, 10), np.linspace(-2.48, 2.48, 5)), axis=2)
    boxes = ENTRY-cover.reshape(-1, 2)
    for xy, h in zip(boxes, heights(soil, boxes)):
        clear_box(scene, xy, np.pi, h)
    guide = ENTRY-GUIDE
    feet, = heights(soil, guide[None])
    assert np.isfinite(feet)
    collision = ((scene.max(1) >= [*(guide-.42), feet+.12]) &
                 (scene.min(1) <= [*(guide+.42), feet+2.02])).all(1)
    assert not collision.any()
    side = right(front)
    rel = guide-center
    # До прямоугольника 4,70 × 2,04 м с учётом радиуса человека 42 см.
    dx = np.maximum(abs((rel*front).sum(1))-2.35, 0.)
    dy = np.maximum(abs((rel*side).sum(1))-1.02, 0.)
    clearance = np.hypot(dx, dy)-.42
    assert clearance.min() > .75
    head = np.r_[guide, feet+1.65]
    for s in range(20):
        i = abs(ENTRY[0]-center[:, 0]-s).argmin()
        eye = center[i]-.36*side[i]
        h, = heights(soil, eye[None])
        assert visible(scene, np.r_[eye, h+1.16], head)
    edge = grid[abs(coords[:, 1]) <= 3.5]
    traffic = list(lanes(data/'runtime/traffic.bin'))
    lane = min(project(line, p)[0] for p in edge for line in traffic)
    house = buildings(osm['B'], edge).min()
    print(f'Height {z.min():.4f}–{z.max():.4f} m, slope {100*abs(along).max():.2f}% / '
          f'{100*abs(across).max():.2f}%, lane ≥ {lane:.2f} m, house gap ≥ {house:.2f} m')
    assert lane > 3.5 and house > 2.
    print(f'Guide {guide}, z {feet:.4f}, swept clearance ≥ {clearance.min():.3f} m')
    return clearance, feet, lane, house

def draw(path, roads, poi, road, yard, wheels, length):
    teal, amber, paper, muted = '#58e3cf', '#ffbd6b', '#ecf5fb', '#aac0cf'
    svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="1152" height="770" viewBox="0 0 1152 770">',
           '<title>Харовск. Два пальца, подъезд к боксам и коридор</title>',
           '<defs><clipPath id="map"><rect x="24" y="88" width="1104" height="278" rx="8"/></clipPath></defs>',
           '<rect width="1152" height="770" fill="#101b25"/>',
           '<g font-family="DejaVu Sans, sans-serif" stroke-linecap="round" stroke-linejoin="round">']

    def text(x, y, words, size=17, color=paper, weight=400, anchor='start'):
        svg.append(f'<text x="{x:.1f}" y="{y:.1f}" font-size="{size}" fill="{color}" '
                   f'font-weight="{weight}" text-anchor="{anchor}">{words}</text>')

    def line(points, color, width, dash='none'):
        coords = ' '.join(f'{x:.1f},{y:.1f}' for x, y in points)
        svg.append(f'<polyline points="{coords}" stroke="{color}" stroke-width="{width}" '
                   f'stroke-dasharray="{dash}" fill="none"/>')

    def spot(x, y, radius, color):
        svg.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{radius}" fill="{color}"/>')

    def area(x, y, w, h, color, rounded=3):
        svg.append(f'<rect x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}" '
                   f'rx="{rounded}" fill="{color}"/>')

    def xy(points):
        return [126., 267.]+points[..., ::-1]*(-.61, .61)

    text(24, 48, '10   /   Два пальца', 28, weight=700)
    text(1126, 47, f'От Октябрьской площади до въезда    {length:.0f} м', 20, teal, 700, 'end')
    svg.append('<g clip-path="url(#map)">')
    area(24, 88, 1104, 278, '#1c2b3a')
    for axis in roads:
        painted = xy(axis)
        if np.all(painted.max(0) >= (24., 88.)) and np.all(painted.min(0) <= (1128., 366.)):
            line(painted, '#3c5368', 5)
    line(xy(road[::6]), teal, 7)
    line(xy(yard), amber, 6)
    for name, label, dx, dy in [('площадь', '09   Площадь', 26, -8),
                                ('дк', 'ДК', -23, -34), ('азс', 'АЗС', -24, -29),
                                ('гараж', '10   Боксы', -44, -51)]:
        x, y = xy(poi[name])
        line([(x, y), (x+dx, y+dy-4)], paper, 1.2)
        area(x+dx-6, y+dy-20, 12+11*len(label), 27, '#101b25')
        text(x+dx, y+dy, label, 17, weight=700)
        spot(x, y, 5, paper)
    line([(665, 178), (848, 178)], muted, 3)
    text(756, 165, '300 м', 15, muted, anchor='middle')
    text(54, 132, '↑ С', 17, muted, 700)
    svg.append('</g>')
    text(24, 407, 'Смена колеи во дворе', 21, weight=700)
    text(1126, 406, 'Вид по ходу машины   →   правая сторона внизу', 17, muted, anchor='end')

    # Один масштаб продольной и поперечной осей. Номинал 27 м.
    k, zero, axis_y = 29., 152., 563.
    area(zero-2*k, axis_y-3.5*k, 32*k, 7*k, '#213749')
    area(zero-2*k, axis_y-1.6*k, 4*k, 3.2*k, '#2b5661')
    area(zero+23*k, axis_y-1.7*k, 7*k, 3.4*k, '#2b5661')
    for mark in (0, 8, 17, 23, 30):
        u = zero+k*mark
        line([(u, axis_y-3.5*k), (u, axis_y+3.5*k)], '#59778d', 1, '3 6')
        text(u, 452, f'{mark} м', 15, muted, anchor='middle')
    for crest, gap in ((8., -.68), (17., .68)):
        u = zero+k*crest
        area(u-1.65*k, axis_y-2.85*k, 3.3*k, 5.7*k, '#ad684b')
        area(u-1.65*k, axis_y+(gap-.93)*k, 3.3*k, 1.86*k, '#375c57')
        text(u, axis_y-np.sign(gap)*1.83*k+5,
             'Влево' if gap < 0 else 'Вправо', 15, weight=700, anchor='middle')
    line([(zero-2*k, axis_y), (zero+30*k, axis_y)], muted, 1, '6 6')
    for tire in wheels.transpose(1, 0, 2):
        line([zero, axis_y]+k*(ENTRY-tire)[::5], '#a6ddd8', 1.3, '4 5')
    line([zero, axis_y]+k*(ENTRY-yard)[::3], teal, 5)
    spot(zero, axis_y-.68*k, 5, paper)
    spot(zero+27*k, axis_y, 5, paper)
    text(zero, 591, 'Старт', 17, weight=700, anchor='middle')
    text(zero+26.5*k, 605, 'Остановка', 17, weight=700, anchor='middle')
    x, y = [zero, axis_y]+k*GUIDE
    spot(x, y, 8, amber)
    text(x-16, y+5, 'Напарник', 16, amber, 700, 'end')
    text(24, 705, 'Пунктир — следы колёс. Коридор 7 м. Разметка заплаток условная.', 17, muted)
    text(24, 740, 'Проверка геометрии world.json и P35M вне UE. Без трафика.', 15, muted)
    text(1126, 740, '© Участники OpenStreetMap, ODbL 1.0', 15, muted, anchor='end')
    svg.append('</g></svg>')
    path.write_text('\n'.join(svg), encoding='utf-8')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data', type=Path)
    parser.add_argument('out', type=Path)
    parser.add_argument('--ground', type=Path)
    args = parser.parse_args()
    data, out = args.data, args.out
    out.mkdir(exist_ok=True, parents=True)
    world = json.loads((data/'runtime/world.json').read_bytes())
    osm = json.loads((data/'osm.json').read_bytes())
    roads = [np.array(line)*.01 for line in world['roads']]
    poi = {p['id']: np.array(p['position'][:2])*.01 for p in world['poi']}
    road, heading = enter(roads, poi)
    yard, axis, steer = course()
    assert np.allclose(road[-1], yard[0]) and np.allclose(heading[-1], axis[0])
    assert np.linalg.norm(poi['гараж']-yard[0]) < 3.
    center = np.vstack([road[:-1], yard])
    front = np.vstack([heading[:-1], axis])
    arc = distance(center)
    yaw = np.unwrap(np.arctan2(front[:, 1], front[:, 0]))
    start = len(road)-1
    assert np.diff(arc).max() < .27 and (front[1:]*front[:-1]).sum(1).min() > .998
    gap = buildings(osm['B'], center)
    assert gap.min() > 3.
    surface, delta, scene, soil, asphalt = sample(data, world, center, front, args.ground)
    clearance, feet, lane, house = court(data, osm, scene, soil, asphalt, yard, axis, out)
    local = ENTRY-yard
    angle = np.arctan2(-axis[:, 1], -axis[:, 0])
    base = heights(soil, yard)
    assert np.isfinite(base).all()
    table(out/'box-drive.csv', 's_m b_m yaw_rad z_m',
          ([f'{v:.8f}' for v in row] for row in np.c_[local, angle, base]))
    table(out/'box-path.csv', 'x_m y_m ue_yaw_rad arc_m z_m pitch_rad roll_rad step_mm house_gap_m',
          (np.round(row, 6) for row in np.c_[center, yaw, arc, surface, delta*1000., gap]))
    table(out/'box-yard.csv', 's_m b_m steer_rad guide_gap_m z_m z_wheels_m',
          (np.round(row, 6) for row in np.c_[local, steer, clearance, base, surface[start:, 0]]))
    table(out/'box-stops.csv', 'approach_m drive_m poses contacts max_step_mm guide_x_m guide_y_m '
          'guide_z_m guide_gap_m lane_m house_gap_m', [np.round([arc[start], arc[-1]-arc[start],
          len(center), 4*len(center), delta.max()*1000., *(ENTRY-GUIDE), feet,
          clearance.min(), lane, house], 6)])
    print(f'Square → boxes {arc[start]:.2f} m, yard {arc[-1]-arc[start]:.2f} m, '
          f'{len(center)} poses ({4*len(center)} wheel probes), house gap {gap.min():.3f} m, '
          f'max step {delta.max()*1000.:.2f} mm')
    draw(out/'box-route.svg', roads, poi, road, yard, contacts(yard, axis), arc[start])


if __name__ == '__main__':
    main()
