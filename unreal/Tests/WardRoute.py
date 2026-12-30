"""№21. От калитки до приёмного покоя ЦРБ. Оси UE, метры, радианы.
  python -B Tests/WardRoute.py Content/PosadkaData Saved/Ward --ground Saved/TrafficGround
Из unreal/ после RestoreData с NumPy и Pillow. Без --ground нужен C++20.
Статическая проба P35M, © участники OpenStreetMap, ODbL 1.0.
"""
import argparse
import json
from pathlib import Path

import numpy as np

from BeatRoute import margin
from CafeRoute import drive, right, unit
from DebtRoute import chain
from DitchRoute import distance, lanes
from GateRoute import straight, table
from RiverRoute import clear, height, site
from ShrubSearch import heights
from SmokeRoute import decor, wheels
from StationRoad import HUBS, buildings, project


def narrow_turn(back, g):
    # Переулок узкий. Дважды сдаём назад с противоположным рулём.
    radius = 4.2
    a = .975
    b = np.arccos(np.cos(a)-.5+2.1/(4*radius))
    stops = [0., a, b, np.pi-b, np.pi-a, np.pi]
    for i, (x, y) in enumerate(zip(stops, stops[1:])):
        sign = 1 if i%2 == 0 else -1
        for t in np.linspace(x, y, 1+int(np.ceil((y-x)*radius/.2)))[1:]:
            q = back+sign*radius*((np.sin(t)-np.sin(x))*g+(np.cos(t)-np.cos(x))*right(g))
            yield q, np.cos(t)*g-np.sin(t)*right(g)
        back = q
    return back


def course(roads, start, g, parking, f):
    back = start+HUBS[2, 0]*g
    pivot = back+4.*g
    yield from drive([back, pivot])
    turned = yield from narrow_turn(pivot, g)
    link = chain(roads, [33, 11, 12, 13, 63, 61, 60, 69, 296, 70, 71, 72, 73, -113])
    assert np.array_equal(link[0], roads[247][-1]) and np.array_equal(link[-1], roads[113][0])
    link[np.all(link == roads[60][0], axis=1)] += (1.1, 1.4)
    # Восточнее поперечного стыка на въезде за переезд.
    assert np.allclose(link[5], (58., 380.8))
    link[5, 0] += .42
    nodes = [turned, turned-5*g, start-12.*g-2.3*right(g), *link[:-1],
             parking-27.*f-right(f)*2., parking-8.*f, parking+HUBS[2, 0]*f]
    yield from straight(nodes)


def ward(terrain, scene, cot, f, car):
    # Координаты локальны для Cot. По X направо от тротуара на дорогу,
    # +Y от головы к ногам раненого. Четыре ролика Gurney::Caster.
    def local(x, y):
        return cot+x*right(-f)+y*f

    caster = np.array([local(x, y) for y in (-.795, .795) for x in (-.30, .30)])
    travel = np.linspace(0., 2.25, 46)
    tracks = caster[None]+travel[:, None, None]*f
    z = heights(terrain, tracks.reshape(-1, 2)).reshape(-1, 2, 2)
    assert np.isfinite(z).all()
    roll = (z[:, :, 1]-z[:, :, 0]).mean(1)/.60
    slope = (z[:, 1]-z[:, 0]).mean(1)/1.59
    twist = abs(z[:, 1, 1]+z[:, 0, 0]-z[:, 0, 1]-z[:, 1, 0])
    assert abs(roll).max()<.013 and abs(slope).max()<.002 and twist.max()<.0001
    assert abs(np.diff(z, axis=0)).max()<.0002
    # Ролики проверены по поверхности. Рама с запасом от 2 см над высшей опорой.
    clear(scene, local(0., 1.125), f, z.max()-.13, (2.25, .49, .80))
    # Камеры Ward::Frame. Проверяем непрерывную область за весь ход с
    # запасом 10 см, также весь луч до головы. Сценические актёры вне теста.
    for x1, x2, y1, y2, z1, z2 in [(-1.4, -.95, -1.20, .75, 1.30, 1.60),
                                  (-.55, -.48, -.92, -.66, 1.18, 1.45),
                                  (-1.4, 0., -1.20, .75, 1.05, 1.60)]:
        p = local((x1+x2)/2, (y1+y2+2.25)/2)
        clear(scene, p, f, z.min()+z1-.25, ((y2-y1+2.25)/2+.1, (x2-x1)/2+.1, (z2-z1)/2+.11))
    # Любое из крайних положений стоянки должно оставить свободными обе
    # двери, плечо для обхода капота и проход перед камерой.
    trials = 0
    for delta in np.radians([-8., 0., 8.]):
        d = f*np.cos(delta)+right(f)*np.sin(delta)
        for x in (-1.1, 0., 1.1):
            for y in (-.45, 0., .45):
                p = car+x*f+y*right(f)
                clear(scene, p, d, height(terrain, p), (2.35, 1.02, .785))
                for door in (p+.08*d-1.485*right(d), p+.08*d+1.485*right(d)):
                    clear(scene, door, d, height(terrain, door)+.07, (.39, .39, .93))
                assert (cot-p)@f-2.35*np.cos(delta)-1.02*abs(np.sin(delta)) > 2.25
                trials += 1
    approach = [local(4.285, -5.92), local(4.285, -2.30), local(0., -2.30), local(0., -1.65)]
    # По методу BeatRoute.sites. Коробка над бордюром в 22 см от земли,
    # высота шага самой опоры ограничена отдельно.
    steps = [approach[0]]
    for a, b in zip(approach, approach[1:]):
        steps.extend(np.linspace(a, b, int(np.ceil(np.linalg.norm(b-a)*10))+1)[1:])
    feet = heights(terrain, np.array(steps))
    probes, step = len(steps), abs(np.diff(feet)).max()
    assert np.isfinite(feet).all() and step<.2
    for p, z0 in zip(steps, feet):
        clear(scene, p, f, z0+.07, (.39, .39, .93))
    clear(scene, local(0., -1.71), f, height(terrain, approach[-1])+.04, (.58, .69, .93))
    for y in travel:
        p = local(0., y-1.65)
        clear(scene, p, f, height(terrain, p)+.04, (.39, .39, .93))
    stats = [trials, probes, step, z.size, abs(roll).max(), abs(slope).max(), twist.max()*1000]
    return stats, np.c_[travel, z.reshape(-1, 4), roll, slope], np.array(approach)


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
    f = unit(roads[113][0]-roads[113][1])
    bay = poi['црб']+2.*right(f)
    cot, parking = bay+2.8*right(f), bay-6.*f
    g = unit(roads[247][-3]-roads[247][-2])
    gate = poi['дом']+3.6*right(g)
    start = poi['дом']+9.*g+1.5*right(g)
    rear, front = np.array(list(course(roads, start, g, parking, f))).transpose(1, 0, 2)
    center = rear-front*HUBS[2, 0]
    yaw = np.unwrap(np.arctan2(front[:, 1], front[:, 0]))
    arc = distance(center)
    assert np.allclose(center[[0, -1]], [[217.677365, 558.130513], [-266.537481, -772.827038]])
    assert np.allclose(cot, [-260.574257, -769.949547])
    assert np.allclose(front[[0, -1]], [g, f])
    assert np.diff(arc).max()<.27 and abs(np.diff(yaw)).max()<.06
    gears = np.sign((np.diff(center, axis=0)*front[:-1]).sum(1)).astype(int)
    switches = np.flatnonzero(np.diff(gears))+1
    assert list(gears[switches]) == [-1, 1, -1, 1]
    house = buildings(osm['B'], center)
    assert house.min()>2.4
    drift = np.diff(arc)+np.hypot(2.35, 1.02)*abs(np.diff(yaw))
    gate_gap = margin(gate, g, (.2, 1.8), center, front, drift)
    cot_gap = margin(cot, f, (1.12, .47), center, front, drift)
    assert gate_gap>1. and cot_gap>2.4
    # Статические пробы №19 ожидают гравий у дома в конце списка.
    # Порядок проб разворачиваем, направления кузова сохраняем.
    back, gravel = wheels(data, world, center[::-1], front[::-1], yaw[::-1], args.ground)
    step = np.r_[0., back[:0:-1]]
    first, mesh = site(data, world, start)
    checks = decor(first, mesh, start, center, front)
    last, mesh = site(data, world, parking)
    checks += decor(last, mesh, parking, center, front)
    stats, rollers, path = ward(last, mesh, cot, f, parking)
    lines = list(lanes(data/'runtime/traffic.bin'))
    rail = np.array(osm['rail'])[:, ::-1]*(1, -1)
    crossing = np.flatnonzero((center[:, 1]>220.) & (center[:, 1]<300.))
    i = min(crossing, key=lambda j: project(rail, center[j])[0])
    stops = [('home', start, g), ('gate', gate, g)]
    stops.extend((f'shift{n}', center[k], front[k]) for n, k in enumerate(switches, 1))
    stops.extend([('parking', parking, f), ('door', path[0], f), ('grip', path[-1], f),
                  ('cot', cot, -right(f)), ('end', cot+2.25*f, -right(f))])
    rows = []
    for name, p, axis in stops:
        z = height(first if np.linalg.norm(p-start)<14. else last, p)
        lane = min(project(line, p)[0] for line in lines)
        assert lane>100.
        rows.append([name, *np.round([*p, z, np.arctan2(*axis[::-1]), lane], 6)])
    table(out/'ward-stops.csv', 'id x_m y_m z_m yaw_rad lane_axis_m', rows)
    table(out/'ward-cot.csv', 'travel_m head_minus_x head_plus_x foot_minus_x foot_plus_x cross_grade grade',
          np.round(rollers, 8))
    table(out/'ward-path.csv', 'x_m y_m yaw_rad arc_m gear wheel_step_mm house_gap_m',
          (np.round(row, 6) for row in np.c_[center, yaw, arc, np.r_[gears, 0], step*1000., house]))
    table(out/'ward-check.csv', 'poses contacts total_m rail_arc_m gravel max_step_mm house_m gate_m cot_m '
          'decor trials walk foot_step_m caster_contacts bank slope twist_mm',
          [[len(center), 4*len(center), *np.round([arc[-1], arc[i], gravel, step.max()*1000.,
           house.min(), gate_gap, cot_gap, checks, *stats], 8)]])
    print((out/'ward-check.csv').read_text(), (out/'ward-stops.csv').read_text())
    draw(out/'ward-route.svg', roads, rail, center, arc, i, path, cot, f)


def draw(output, roads, rail, center, arc, i, path, cot, f):
    teal, gold, white, pale = '#5ee0c7', '#ffc775', '#f4f8fa', '#b6c8d8'
    parts = ['<svg xmlns="http://www.w3.org/2000/svg" width="1080" height="874" viewBox="0 0 1080 874">',
             '<title>Харовск · Палата с видом</title>',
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

    text(24, 44, '21   /   Палата с видом', size=26, weight=700)
    text(567, 44, f'Двор   →   переезд   →   ЦРБ       {arc[-1]:.0f} м', teal, 20, 700)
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
    # Врезка по данным приёмного покоя. Локальная ось Y каталки вправо.
    def close(p):
        x, y = (p-cot)@np.array([f, right(f)]).T
        return 416+x*39, 760+y*39

    rect(34, 594, 573, 128, '#354c5f')
    rect(91, 616, 182, 73, '#177669')
    text(130, 658, 'Читырка', size=17, weight=700)
    rect(39, 732, 561, 62, '#354c5f')
    rect(372, 742, 88, 36, '#805228')
    rect(461, 742, 87, 36, '#805228')
    line([close(p) for p in path], teal, 4)
    for p in path[::3]:
        dot(close(p))
    line([close(cot), close(cot+2.25*f)], gold, 3)
    for p in (cot, cot+2.25*f):
        dot(close(p), gold)
    text(68, 788, 'Утюг за изголовьем', size=15)
    text(375, 712, 'Каталка    2,25 м →', gold, 17, 700)
    text(48, 814, 'Вид сверху   /   движение вдоль дороги', pale, 15)
    text(648, 612, 'У приёмного покоя', size=21, weight=700)
    text(648, 656, 'За 6 м до старой стоянки остановись')
    text(648, 685, 'справа по ходу, затем обойди капот.')
    text(648, 734, 'Перейди бордюр и встань у ручек.')
    text(648, 769, 'Ответь на двойной стук Царёва,')
    text(648, 798, 'затем удержи раму.')
    text(24, 858, 'P35M вне UE. Схема по данным проекта, без живого трафика.', pale, 15)
    text(708, 858, '© Участники OpenStreetMap, ODbL 1.0', pale, 15)
    parts.append('</g></svg>')
    output.write_text('\n'.join(parts)+'\n', encoding='utf-8')


if __name__ == '__main__':
    main()
