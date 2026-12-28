"""Обратная привязка существующей сети UE, без изменения уровня.

Из unreal/ — python3 -B Tests/KharovskScale.py
© OpenStreetMap contributors, ODbL 1.0. Проверка цепочки координат,
для подтверждения на местности нужны независимые измерения.
"""
import csv
from itertools import combinations
import json
import math
from pathlib import Path
from statistics import median

from KharovskReference import DATA, OSM, ROOT, axes, match, project, source

RAW = OSM.with_name('roads.json')
OUTPUT = ROOT/'Saved/Kharovsk/Scale'
LAT = math.radians(59.95)
LON = math.radians(40.2)
K = 6378137.*math.cos(LAT)
ORIGIN = math.asinh(math.tan(LAT))


def mercator(lat, lon):
    """Локальная сферическая проекция из tools/osm/osm_fit.py. Восток, юг."""
    return (K*(math.radians(lon)-LON), K*(ORIGIN-math.asinh(math.tan(math.radians(lat)))))


def fit(points, target):
    """Аффинное преобразование из исходной проекции в координаты roads.json."""
    def center(values):
        mean = math.fsum(values)/len(values)
        return mean, [v-mean for v in values]

    def dot(p, q):
        return math.fsum(a*b for a, b in zip(p, q))

    (x0, x), (y0, y) = (center(axis) for axis in zip(*points))
    xx, xy, yy = dot(x, x), dot(x, y), dot(y, y)
    determinant = xx*yy-xy*xy
    if determinant <= 1.e-9*xx*yy:
        raise ValueError('degenerate calibration')
    rows = []
    for values in zip(*target):
        z0, z = center(values)
        xz, yz = dot(x, z), dot(y, z)
        u = (yy*xz-xy*yz)/determinant
        v = (xx*yz-xy*xz)/determinant
        rows.append((u, v, z0-x0*u-y0*v))
    return rows


class Registration:
    def __init__(self, coordinates, exported, pairs, raw):
        # Ровно те же 28 узлов, что и в KharovskReference. Другие узлы
        # не участвуют ни в подборе матрицы, ни в выборе начала координат.
        sample = pairs[::4]
        self.rows = fit([mercator(*coordinates[j]) for j, i, _ in sample],
                        [raw[i] for j, i, _ in sample])
        shift = [tuple(a-b for a, b in zip(exported[i], project(*coordinates[j])))
                 for j, i, _ in sample]
        self.shift = tuple(map(median, zip(*shift)))

    def original(self, lat, lon):
        east, south = mercator(lat, lon)
        return tuple(a*east+b*south+c for a, b, c in self.rows)

    def geographic(self, x, y):
        """Из метров UE в оценку широты и долготы до привязки."""
        (a, b, tx), (c, d, ty) = self.rows
        det = a*d-b*c
        east, south = -y-tx, x-ty
        lon = LON+(d*east-b*south)/(K*det)
        lat = math.atan(math.sinh(ORIGIN-(a*south-c*east)/(K*det)))
        return math.degrees(lat), math.degrees(lon)

    def metric(self, lat, lon):
        return tuple(a+b for a, b in zip(project(lat, lon), self.shift))

    def estimate(self, xy):
        return self.metric(*self.geographic(*xy))


def save(path, fields, rows):
    with path.open('w', encoding='utf-8', newline='') as stream:
        writer = csv.writer(stream, lineterminator='\n')
        writer.writerow(fields.split())
        writer.writerows(rows)


def calibration():
    coords, street, _ = source(OSM)
    city = json.loads((DATA/'osm.json').read_bytes())
    world = json.loads((DATA/'runtime/world.json').read_bytes())
    ue, names = axes(city, world)
    pairs = match(names, street)
    raw = json.loads(RAW.read_bytes())['N']
    with (ROOT/'Docs/Handoff/Kharovsk/Junctions.csv').open(encoding='utf-8') as f:
        recorded = [(int(r['osm_node']), int(r['ue_node']), r['group']) for r in csv.DictReader(f)]
    actual = [(j, i, 'check' if k % 4 else 'fit') for k, (j, i, _) in enumerate(pairs)]
    if actual != recorded or len(pairs) != 112 or len(raw) != len(city['N']):
        raise ValueError('revalidate junctions before changing the calibration')
    return Registration(coords, ue, pairs, raw), coords, ue, pairs, raw, city, world


def main():
    OUTPUT.mkdir(exist_ok=True, parents=True)
    reg, coords, ue, pairs, raw, city, world = calibration()
    print('forward', reg.rows, 'metric origin', reg.shift)
    anomalies, results, held, errors = [], [], [], []
    for k, (j, i, (s1, s2)) in enumerate(pairs):
        ll = coords[j]
        projected = reg.original(*ll)
        target = reg.metric(*ll)
        current = ue[i]
        test = reg.estimate(current)
        before = math.dist(target, current)
        after = math.dist(target, test)
        residual = math.dist(projected, raw[i])
        if residual > 1.e-5:
            anomalies.append(i)
        if k % 4:
            held.append((i, target, mercator(*ll), projected, raw[i], current, test))
            errors.append((before, after))
        results.append((i, j, 'check' if k % 4 else 'fit', s1, s2,
                        *(round(v, 5) for v in (*current, *target, *test, before, after, residual))))
    if anomalies != [96]:
        raise ValueError(f'check source registration at {anomalies}')
    # При построении старого графа два соседних узла слиты в один.
    joint = [reg.original(*coords[j]) for j in (6541911987, 3662316441)]
    if math.dist(raw[96], tuple((x+y)/2 for x, y in zip(*joint))) > 1.e-5:
        raise ValueError('junction 96 is no longer the midpoint')
    print('merged at 96', math.dist(*joint), 'm')
    save(OUTPUT/'Comparison.csv', 'ue_node osm_node group street_a street_b x_m y_m map_x_m map_y_m '
         'trial_x_m trial_y_m before_m trial_m raw_residual_m', results)
    for label, data in zip(('before', 'trial'), zip(*errors)):
        print(label, len(data), 'median, P95, max (m)', median(data),
              sorted(data)[math.ceil(.95*len(data))-1], max(data))
    series = []
    for dim, axis in enumerate(('NS', 'EW')):
        rows = []
        for a, b in combinations(held, 2):
            # Исходная выборка отрезков фиксирована по миллиметровой таблице.
            span, cross = (abs(round(a[1][i], 3)-round(b[1][i], 3)) for i in (dim, 1-dim))
            if span < 500. or cross > .1*span:
                continue
            ref = math.dist(a[1], b[1])
            diff = [1000.*(math.dist(p, q)/ref-1.) for p, q in zip(a[2:], b[2:])]
            rows.append((axis, a[0], b[0], round(ref, 5), *[round(v, 6) for v in diff]))
        if len(rows) != (110, 175)[dim]:
            raise ValueError('changed baseline sample')
        series.extend(rows)
        print(axis, len(rows), 'm/km', *[round(median(v), 6) for v in list(zip(*rows))[4:]])
    save(OUTPUT/'Spans.csv', 'axis node_a node_b reference_m mercator_m_km fit_m_km '
         'graph_m_km ue_m_km trial_m_km', series)
    features, offsets = [], []
    for index, (road, (a, b, _, category, title, *_)) in enumerate(zip(world['roads'], city['E'])):
        src = [(x/100., y/100.) for x, y in road]
        trial = [reg.estimate(p) for p in src]
        positions = []
        for old, test in zip(src, trial):
            lat, lon = reg.geographic(*old)
            east, south = reg.original(lat, lon)
            if math.dist(old, (south, -east)) > 1.e-5:
                raise ValueError('inverse drift')
            positions.append([round(lon, 9), round(lat, 9)])
            offsets.append(math.dist(old, test))
        for node, point in ((a, trial[0]), (b, trial[-1])):
            if reg.estimate(ue[node]) != point:
                raise ValueError('graph endpoint changed')
        features.append({'type': 'Feature', 'geometry': {'type': 'LineString', 'coordinates': positions},
                         'properties': {'ue_road': index, 'ue_from': a, 'ue_to': b, 'title': title,
                                        'category': category, 'ue_m': round(sum(map(math.dist, src, src[1:])), 4),
                                        'trial_m': round(sum(map(math.dist, trial, trial[1:])), 4)}})
    if len(features) != 299 or len(offsets) != 1138:
        raise ValueError('road coverage changed')
    print('trial shifts', len(offsets), 'max', max(offsets), 'm')
    geojson = {'type': 'FeatureCollection', 'name': 'UE road axes inferred from the legacy projection',
               'attribution': '© OpenStreetMap contributors, ODbL 1.0, https://www.openstreetmap.org/copyright',
               'features': features}
    (OUTPUT/'Roads.geojson').write_text(json.dumps(geojson, ensure_ascii=False)+'\n', encoding='utf-8')


if __name__ == '__main__':
    main()
