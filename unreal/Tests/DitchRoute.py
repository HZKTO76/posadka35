"""№5 «Минус один». Две альтернативные позиции в зелёной полосе у ДК.
  python -B Tests/DitchRoute.py Content/PosadkaData Saved/Ditch --ground Saved/TrafficGround
Пути UE в метрах, углы в радианах. При отсутствии --ground нужен компилятор C++20.
Из привокзального проезда через ДК до левой кромки Энергетиков перед Прокатова.
Проверка статической геометрии и осей полос. Съезд только при свободной встречной,
решение о выходе из машины за UE. © Участники OpenStreetMap, ODbL 1.0.
"""
import argparse
import csv
import json
from pathlib import Path
import struct
import sys

import numpy as np

from CafeRoute import right
from DebtRoute import inspect
from FreightRoute import path
from ShrubSearch import heights
from StationRoad import OFFSETS, buildings, details, ground, project, triangles, visible

# На одной и той же стороне улицы, в 55 м друг от друга.
SITES = np.array([[41., -691.], [41., -746.]])
YAW = np.array([-1.87, -2.06])


def approach(roads, poi):
    center, front = path(roads, poi, 'A')
    stops = np.array([np.linalg.norm(center-p, axis=1).argmin() for p in SITES])
    center, front = center[:stops[-1]+1], front[:stops[-1]+1]
    arc = distance(center)
    # После ДК плавно смещаемся к бордюру. За пять метров до первой
    # остановки колёса уже идут параллельно краю дороги.
    axis = right(front[-1])
    t = np.clip((arc-arc[stops[0]]+43.)/38., 0., 1.)
    center -= 3.72*(t*t*(3.-2.*t))[:, None]*axis
    front -= 3.72*(t*(6.-6.*t))[:, None]*axis/38.
    front /= np.linalg.norm(front, axis=1)[:, None]
    assert np.linalg.norm(center[0]-poi['привокзал']) < .01
    assert np.linalg.norm(center-poi['дк'], axis=1).argmin() < stops[0] < stops[1]
    assert np.linalg.norm(center-poi['дк'], axis=1).min() < .15
    assert np.diff(distance(center)).max() < .27
    assert (front[:-1]*front[1:]).sum(1).min() > .998
    return center, front, stops


def distance(center):
    return np.r_[0., np.cumsum(np.linalg.norm(np.diff(center, axis=0), axis=1))]


def lanes(source):
    with source.open('rb') as fp:
        magic, version, count = struct.unpack('<4sII', fp.read(12))
        assert (magic, version, count) == (b'P35T', 1, 10)
        for _ in range(count):
            n, loop = struct.unpack('<II', fp.read(8))
            line = np.array(list(struct.iter_unpack('<fffII', fp.read(n*20))))[:, :2]
            yield np.vstack([line, line[0]]) if loop else line


def in_forest(p, outline):
    a, b = outline, np.roll(outline, 1, axis=0)
    use = (a[:, 1] > p[1]) != (b[:, 1] > p[1])
    a, b = a[use], b[use]
    cuts = a[:, 0]+(p[1]-a[:, 1])*(b[:, 0]-a[:, 0])/(b[:, 1]-a[:, 1])
    return int((cuts > p[0]).sum()) % 2 == 1


def scene_at_sites(data, tiles):
    folder = data/'meshes'
    _, scene = triangles(folder, tiles, np.vstack([SITES, [52., -747.]]))
    # Оба подхода на city_18. Включаем дерево, кусты и мелкий декор
    # независимо от их коллизии. Не учитываем маску травы и ветер.
    tile, = (t for t in tiles if t['mesh'] == 'city_18')
    extra = []
    for part in details(folder, tile):
        hit = ((part.max(1) >= [37., -751., -2.]) & (part.min(1) <= [53., -686., 3.])).all(1)
        if hit.any():
            extra.append(part[hit])
    return scene, np.concatenate([scene, *extra])


def clear_box(scene, center, yaw, z):
    # Консервативная проверка треугольников относительно расширенного кузова.
    c, s = np.cos(yaw), np.sin(yaw)
    local = (scene-[*center, z]) @ np.array([[c, -s, 0], [s, c, 0], [0, 0, 1]])
    hits = (local.max(1) >= [-2.35, -1.02, .15]) & (local.min(1) <= [2.35, 1.02, 1.72])
    # На крупных треугольниках грунта даже при свободном кузове
    # проекции осей пересекаются. Проверяем также плоскость треугольника.
    for a, b, c in local[hits.all(1)]:
        normal = np.cross(b-a, c-a)
        separation = abs((a-[0., 0., .935]) @ normal)
        assert separation > abs(normal) @ [2.35, 1.02, .785], 'decor or wall inside parked body'


def walk(terrain, scene, parked, facing, site, z):
    # Первый выход на стороне водителя из PosadkaWalk::FindExit.
    # Для torp в PosadkaCabin.h X = (20 - 50 + 38) см и Y = -(85 + 66) см.
    door = parked+.08*facing-1.51*right(facing)
    along = (site-door)/np.linalg.norm(site-door)
    target = site-2.2*along
    trace = np.linspace(door, target, int(np.ceil(np.linalg.norm(door-target)/.08))+1)
    feet = heights(terrain, trace)
    step = np.abs(np.diff(feet)).max()
    assert np.isfinite(feet).all() and step < .24
    for p, h in zip(trace, feet):
        # Полоса шире диаметра капсулы 66 см. Проверяем пространство над ступенью.
        block = ((scene.max(1) >= [*(p-.36), h+.26]) &
                 (scene.min(1) <= [*(p+.36), h+1.83])).all(1)
        assert not block.any(), f'obstruction near {p}'
    eye = [*parked, heights(terrain, parked[None])[0]+1.15]
    assert visible(scene, np.array(eye), np.array([*site, z+.95]))
    return np.linalg.norm(door-target), step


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
    center, front, stops = approach(roads, poi)
    gap = buildings(osm['B'], center)
    assert gap.min() > .27
    levels, gravel = inspect(data, world, center, front, args.ground)
    steps = abs(np.diff(levels, axis=0)).max(axis=1)
    assert steps.max() < .05
    print(f'Approach: {levels.size} wheels, {gravel} on crossing, {steps.max()*1000:.2f} mm max')
    tiles = [t for t in world['tiles'] if t['mesh'] and
             np.linalg.norm(np.array(t['center'][:2])*.01-SITES.mean(axis=0)) < 300.]
    # Стенд StationRoad принимает полный блок, первые две позы — места аварии.
    ids = np.minimum(np.arange(len(OFFSETS)), 1)
    poses = [(0, None, SITES[ids], YAW[ids], None)]
    ground_pose = ground(args.ground, data, world, tiles, poses, sys.stderr).reshape(-1, 3)[:2]
    assert np.isfinite(ground_pose).all() and abs(ground_pose[:, 1:]).max() < .04
    terrain, scene = scene_at_sites(data, tiles)
    forest = np.array(osm['forest'][6])[:, ::-1]*(1, -1)
    traffic = list(lanes(data/'runtime/traffic.bin'))
    angle = np.arctan2(front[:, 1], front[:, 0])
    length = distance(center)
    rows = []
    for i, (site, yaw, stop) in enumerate(zip(SITES, YAW, stops)):
        z, pitch, roll = ground_pose[i]
        assert in_forest(site, forest)
        clear_box(scene, site, yaw, z)
        axis = min(project(road, site)[0] for road in roads if len(road)>1)
        lane = min(project(line, site)[0] for line in traffic)
        house = buildings(osm['B'], site[None])[0]
        assert axis > 11 and lane > 9 and house > 24
        park = center[stop]
        radius = np.linalg.norm(park-site)
        assert 7.5 < radius < 9.5
        feet, step = walk(terrain, scene, park, front[stop], site, z)
        row = [*site, z, yaw, pitch, roll, axis, lane, house, np.linalg.norm(poi['дк']-site),
               *park, angle[stop], radius, length[stop], gap[:stop+1].min(), feet, step*1000]
        rows.append(['AB'[i], *np.round(row, 6)])
    out.mkdir(exist_ok=True, parents=True)
    with (out/'ditch-stops.csv').open('w', newline='', encoding='utf8') as fp:
        table = csv.writer(fp, lineterminator='\n')
        table.writerow('site x_m y_m z_m yaw_rad pitch_rad roll_rad axis_m traffic_lane_m house_gap_m '
                       'dk_m park_x_m park_y_m park_yaw_rad to_site_m drive_m min_route_gap_m '
                       'walk_m walk_max_step_mm'.split())
        table.writerows(rows)
    with (out/'approach.csv').open('w', newline='', encoding='utf8') as fp:
        table = csv.writer(fp, lineterminator='\n')
        table.writerow(['x_m', 'y_m', 'yaw_rad', 'route_m', 'stop'])
        for i, p in enumerate(np.c_[center, angle, length]):
            table.writerow([*p.round(6), 'A' if i==stops[0] else 'B' if i==stops[1] else ''])
    print((out/'ditch-stops.csv').read_text(encoding='utf8'), end='')


if __name__ == '__main__':
    main()
