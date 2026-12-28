"""Инвентаризация 16 ячеек исходной карты без редактирования геометрии UE.

После RestoreData из unreal/ — python3 -B Tests/KharovskCoverage.py
Источник k.osm © участники OpenStreetMap, ODbL 1.0.
"""
from collections import Counter
import csv
import json
import math
from statistics import median
import xml.etree.ElementTree as XML

from KharovskPoints import cell, main as extra_points
from KharovskScale import calibration, OUTPUT, OSM, RAW, main as road_check

MAIN = {'residential', 'tertiary', 'secondary', 'unclassified', 'living_street', 'primary'}
MINOR = {'service', 'track'}
GRID = [letter+str(i) for i in range(1, 5) for letter in 'ABCD']


def interior(x, y):
    # Внешние края принадлежат последнему ряду или столбцу.
    return cell(min(1335.-1.e-7, x), max(-1588.4+1.e-7, y))


def portions(a, b):
    """Разрез по границам до распределения длины, включая вход и выход."""
    d = math.dist(a, b)
    if not d:
        return
    cuts = {0., 1.}
    for i, (origin, pitch) in enumerate(((-1577.3, 728.075), (1972.4, -890.2))):
        if a[i] == b[i]:
            continue
        for k in range(5):
            t = (origin+k*pitch-a[i])/(b[i]-a[i])
            if 0. < t < 1.:
                cuts.add(t)
    cuts = sorted(cuts)
    for s, t in zip(cuts, cuts[1:]):
        x, y = (p+.5*(s+t)*(q-p) for p, q in zip(a, b))
        if -1577.3 <= x <= 1335. and -1588.4 <= y <= 1972.4:
            yield interior(x, y), (t-s)*d


def centre(ring):
    # Центр площади замкнутого внешнего контура, без дворов мультиполигона.
    edges = list(zip(ring, ring[1:]))
    cross = [x*v-y*u for (x, y), (u, v) in edges]
    area = sum(cross)
    if abs(area) < 1.e-6:
        return None
    return tuple(sum((p[i]+q[i])*w for (p, q), w in zip(edges, cross))/(3.*area) for i in range(2))


def main():
    # Привязка и дополнительные точки всегда проверяются на тех же данных.
    road_check()
    extra_points()
    reg, coords, _, _, _, city, world = calibration()
    source = {i: (s, -e) for i, ll in coords.items() for e, s in [reg.original(*ll)]}
    stats = {grid: Counter() for grid in GRID}
    dated = {grid: [] for grid in GRID}
    offsets = {grid: [] for grid in GRID}
    trials = {grid: [] for grid in GRID}
    inventory = []

    def length(points, key):
        pieces = Counter()
        for p, q in zip(points, points[1:]):
            for grid, part in portions(p, q):
                pieces[grid] += part
                stats[grid][key] += part
        return pieces

    for line in world['roads']:
        length([(x/100., y/100.) for x, y in line], 'ue_road_m')
    # В старом экспорте за линиями OSM следуют сохранённые проезды
    # real.json. Привязки проверяем по названию и обоим концам линии.
    graph = json.loads(RAW.read_bytes())['LN']
    prior = json.loads(RAW.with_name('real.json').read_bytes())['LANES']
    links = []
    if len(graph) != 33 or len(city['L']) != 39:
        raise ValueError('reconcile access lane set')
    for index, (title, _, width, points) in enumerate(city['L']):
        original = index < len(graph)
        source_set = graph if original else prior
        candidates = [i for i, r in enumerate(source_set) if r[0] == title
                      and max(math.dist(r[3][k], points[k]) for k in (0, -1)) < width/2]
        if len(candidates) != 1 or (original and index != candidates[0]):
            raise ValueError(f'check access lane {index}')
        prev = source_set[candidates[0]][3]
        pieces = length([(s, -e) for e, s in points], 'input_lane_m')
        links.append((index, title, 'roads.json/LN' if original else 'real.json/LANES', candidates[0],
                      width, len(prev), len(points), round(sum(map(math.dist, prev, prev[1:])), 3),
                      round(sum(pieces.values()), 3), ' '.join(sorted(pieces))))
    with (OUTPUT/'Lanes.csv').open('w', encoding='utf-8', newline='') as f:
        out = csv.writer(f, lineterminator='\n')
        out.writerow('lane street_nearby origin index width_m source_nodes input_nodes source_m input_m cells'.split())
        out.writerows(links)
    for key in ('river', 'stream', 'rail'):
        length([(s, -e) for e, s in city[key]], 'input_'+key+'_m')
    skipped = set(city['X'])
    for index, (e, s, *_) in enumerate(city['B']):
        grid = cell(s, -e)
        if grid in stats:
            stats[grid]['input_buildings'] += 1
            stats[grid]['input_x'] += int(index in skipped)

    for way in XML.parse(OSM).getroot().iter('way'):
        tags = {t.get('k'): t.get('v') for t in way.iter('tag')}
        points = [source[int(n.get('ref'))] for n in way.iter('nd')]
        road = tags.get('highway')
        if road in MAIN | MINOR and tags.get('area') != 'yes':
            key = 'osm_road_m' if road in MAIN else 'osm_lane_m'
            for grid, part in length(points, key).items():
                dated[grid].append(way.get('timestamp'))
                inventory.append((grid, way.get('id'), way.get('timestamp'), road, round(part, 3)))
        if (tags.get('building') not in (None, 'no') and len(points) > 3 and points[0] == points[-1]):
            p = centre(points)
            grid = cell(*p) if p else '-'
            if grid in stats:
                stats[grid]['osm_outlines'] += 1
                if tags.get('height') or tags.get('building:levels'):
                    stats[grid]['osm_height_tags'] += 1
                dated[grid].append(way.get('timestamp'))
                inventory.append((grid, way.get('id'), way.get('timestamp'), 'building', ''))

    for file in ('Comparison.csv', 'Points.csv'):
        with (OUTPUT/file).open(encoding='utf-8') as f:
            for row in csv.DictReader(f):
                grid = cell(float(row.get('ue_x_m', row.get('x_m'))), float(row.get('ue_y_m', row.get('y_m'))))
                group = row.get('group', 'extra')
                stats[grid][group] += 1
                if group != 'fit':
                    offsets[grid].append(float(row.get('before_m', row.get('delta_m'))))
                    trials[grid].append(float(row['trial_m']))
    columns = ('fit check extra ue_road_m osm_road_m input_lane_m osm_lane_m input_buildings input_x '
               'osm_outlines osm_height_tags input_rail_m input_river_m input_stream_m').split()
    totals = sum(stats.values(), Counter())
    if (totals['fit'], totals['check'], totals['extra']) != (28, 84, 10) or not all(offsets.values()):
        raise ValueError('review grid coverage')
    # Длина целиком лежащей в рамке осевой сети должна сохраниться при нарезке.
    network = math.fsum(math.dist(p, q)/100 for r in world['roads'] for p, q in zip(r, r[1:]))
    if not math.isclose(totals['ue_road_m'], network, abs_tol=1.e-6):
        raise ValueError('clipping lost road length')
    with (OUTPUT/'Cells.csv').open('w', encoding='utf-8', newline='') as f:
        out = csv.writer(f, lineterminator='\n')
        out.writerow(['cell', *columns, 'median_m', 'max_m', 'trial_median_m', 'trial_max_m',
                      'osm_first_edit_in_sample', 'osm_last_edit_in_sample'])
        for grid in GRID:
            out.writerow([grid, *(round(stats[grid][key], 3) for key in columns),
                          *(round(v, 4) for values in (offsets[grid], trials[grid])
                            for v in (median(values), max(values))), min(dated[grid]), max(dated[grid])])
    with (OUTPUT/'SourceWays.csv').open('w', encoding='utf-8', newline='') as f:
        out = csv.writer(f, lineterminator='\n')
        out.writerow(['cell', 'osm_way', 'edit_utc', 'type', 'clipped_m'])
        out.writerows(sorted(inventory))
    print('inventory', {key: round(totals[key], 3) for key in columns})


if __name__ == '__main__':
    main()
