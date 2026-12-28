"""Из unreal/ после RestoreData — python3 -B Tests/RoadGrade.py Saved/RoadGrade

Уклоны дорожных P35M в координатах игрового Харовска. Вектор направления
задан порядком точек roads в runtime/world.json. Одностороннее движение не
предполагается. Измеряется геометрия экспорта без Chaos и полевой съёмки.
Основа графа © OpenStreetMap contributors, ODbL 1.0.
"""
import csv
import json
from pathlib import Path
import sys

import numpy as np
from scipy.spatial import cKDTree

from KharovskPoints import sections
from KharovskReference import DATA

# Индекс дороги, отрезка, метры от его начала, материал и допустимые
# границы продольного уклона на тридцатиметровом контрольном участке.
SITES = (
    (52, 1, 106.5, 63, 2.8, 3.1),
    (122, 1, 27.5, 63, 1.8, 2.2),
    (8, 0, 50.5, 63, -2.9, -2.5),
    (38, 1, 115.5, 75, 2.7, 3.0),
    (281, 1, 49.5, 75, 1.8, 2.2),
    (208, 0, 20.5, 75, -2.9, -2.5),
)
SURFACE = {63: 'road', 75: 'dirt'}


def vertical(world, points, materials):
    """Верхняя из поверхностей указанного набора в каждой точке XY, м."""
    tree = cKDTree(points)
    height = np.full(len(points), -np.inf)
    hit = np.zeros((len(points), 6))
    for tile in world['tiles']:
        if not tile['mesh']:
            continue
        for section, material, vertices, faces in sections(tile):
            if material not in materials or not faces:
                continue
            triangles = np.array(vertices)[np.array(faces)]
            a, b, c = triangles.transpose(1, 0, 2)
            normal = np.cross(b-a, c-a)
            valid = np.flatnonzero(abs(normal[:, 2]) > 1.e-8)
            center = triangles[:, :, :2].mean(1)
            radius = np.linalg.norm(triangles[:, :, :2]-center[:, None, :], axis=2).max(1)
            candidates = tree.query_ball_point(center[valid], radius[valid]+1.e-7)
            i = np.repeat(valid, [len(group) for group in candidates])
            j = np.array([k for group in candidates for k in group], dtype=int)
            if not len(j):
                continue
            x, y = (points[j]-a[i, :2]).T
            dx, dy = (b[i, :2]-a[i, :2]).T
            ux, uy = (c[i, :2]-a[i, :2]).T
            s = (x*uy-y*ux)/normal[i, 2]
            t = (dx*y-dy*x)/normal[i, 2]
            inside = (t >= -1.e-7) & (s >= -1.e-7) & (s+t <= 1.+1.e-7)
            i, j = i[inside], j[inside]
            z = a[i, 2]+(b[i, 2]-a[i, 2])*s[inside]+(c[i, 2]-a[i, 2])*t[inside]
            # В месте наложения нескольких слоёв выбираем верхний явно.
            order = np.argsort(-z, kind='stable')
            best = order[np.unique(j[order], return_index=True)[1]]
            best = best[z[best] > height[j[best]]]
            i, j = i[best], j[best]
            height[j] = z[best]
            hit[j, :2] = -normal[i, :2]/normal[i, 2, None]
            hit[j, 2:5] = [material, int(tile['mesh'].split('_')[1]), section]
            hit[j, 5] = i
    return np.column_stack((points, height, hit))


def stations(world, output):
    records = []
    for road, path in enumerate(world['roads']):
        coords = np.array(path)*.01
        for segment, (a, b) in enumerate(zip(coords, coords[1:])):
            length = np.linalg.norm(b-a)
            if length < 1.:
                continue
            axis = (b-a)/length
            for d in np.arange(.5, length, 1.):
                records.append((road, segment, d, length, *axis, *(a+d*axis)))
    r = np.array(records)
    side = np.column_stack((-r[:, 5], r[:, 4]))
    left, right = np.split(vertical(world, np.vstack((r[:, 6:8]-.73*side, r[:, 6:8]+.73*side)), SURFACE), 2)
    grade = np.array([(hit[:, 3:5]*r[:, 4:6]).sum(1)*100 for hit in (left, right)])
    cross = np.array([(hit[:, 3:5]*side).sum(1)*100 for hit in (left, right)])
    # Исключаем короткие подходы к поворотам и колеи с разными
    # материалами или продольными уклонами (разница 0,35 п. п.).
    valid = np.isfinite(left[:, 2]) & np.isfinite(right[:, 2])
    use = (valid & (r[:, 2] > 3.) & (r[:, 3]-r[:, 2] > 3.) & (left[:, 5] == right[:, 5])
           & (abs(grade[0]-grade[1]) < .35))
    with (output/'Coverage.csv').open('w', newline='') as stream:
        out = csv.writer(stream, lineterminator='\n')
        out.writerow('surface all_stations both_hit selected median_abs p90_abs p95_abs p99_abs max_abs '
                     'cross_median_abs cross_p95_abs'.split())
        for m, name in SURFACE.items():
            chosen = use & (left[:, 5] == m)
            if not chosen.any():
                raise ValueError(f'no {name} stations')
            along = np.percentile(abs(grade[:, chosen].mean(0)), [50, 90, 95, 99, 100])
            transverse = np.percentile(abs(cross[:, chosen]), [50, 95])
            out.writerow([name, len(r), valid.sum(), chosen.sum(), *along, *transverse])


def check_corridors(world, profiles):
    """Грубая проверка пересечения коробок препятствий с шестью коридорами.

    Для маршрутов учитываем только основной city_* с коллизией. Детали,
    инстансы растительности, трафик и загруженность плитки проверяются в UE.
    """
    count = np.zeros(len(profiles), dtype=int)
    for tile in world['tiles']:
        if not tile['mesh']:
            continue
        for _, m, vertices, faces in sections(tile):
            if m in (63, 69, 75, 78) or not faces:
                continue
            xyz = np.array(vertices)
            low, high = xyz[:, :2].min(0), xyz[:, :2].max(0)
            for i, (origin, axis, side, rays) in enumerate(profiles):
                if (origin+17. < low).any() or (origin-17. > high).any():
                    continue
                t, lateral = ((xyz[:, :2]-origin)@u for u in (axis, side))
                above = xyz[:, 2]-np.interp(t, np.linspace(-15, 15, 301), rays[:, 2, 2])
                tri = np.column_stack((t, lateral, above))[np.array(faces)]
                overlap = ((tri.min(1) < (15., 1.1, 2.4)) & (tri.max(1) > (-15., -1.1, .025))).all(1)
                count[i] += np.count_nonzero(overlap)
    return count


def sites(world, city, output):
    profiles = []
    offsets = np.array([-1., -.73, 0., .73, 1.])
    for road, segment, d, *_ in SITES:
        a, b = np.array(world['roads'][road][segment:segment+2])*.01
        axis = (b-a)/np.linalg.norm(b-a)
        origin = a+axis*d
        side = np.array([-axis[1], axis[0]])
        samples = (origin+np.linspace(-15., 15., 301)[:, None, None]*axis+offsets[None, :, None]*side)
        profiles.append((origin, axis, side, samples))
    query = np.vstack([p[3].reshape(-1, 2) for p in profiles])
    hits = vertical(world, query, (63, 69, 75, 78))
    samples = np.split(hits, len(SITES))
    profiles = [(*p[:3], points.reshape(301, 5, -1)) for p, points in zip(profiles, samples)]
    blocks = check_corridors(world, profiles)
    with (output/'Sites.csv').open('w', encoding='utf-8', newline='') as stream:
        out = csv.writer(stream, lineterminator='\n')
        out.writerow('road segment s_m street surface x_cm y_cm ground_z_cm yaw_deg samples '
                     'min_pct max_pct left_pct right_pct right_cross_pct right_mesh right_section '
                     'right_face box_candidates'.split())
        for spec, profile, blocked in zip(SITES, profiles, blocks):
            road, segment, d, m, lo, hi = spec
            origin, axis, side, hit = profile
            middle, right = hit[150, 2], hit[150, 3]
            slopes = hit[:, [1, 3], 3:5]@axis*100.
            yaw = np.degrees(np.arctan2(axis[1], axis[0]))
            out.writerow([road, segment, d, city['E'][road][4], SURFACE[m], *(origin*100),
                          middle[2]*100, yaw, hit.shape[0]*hit.shape[1], slopes.min(), slopes.max(),
                          *slopes[150], 100.*right[3:5]@side, f'city_{int(right[6])}',
                          int(right[7]), int(right[8]), blocked])
            if (blocked or np.any(hit[:, :, 5] != m) or slopes.min() < lo or slopes.max() > hi
                    or np.max(abs(np.diff(hit[:, :, 2], axis=0))) > .005):
                raise ValueError(f'road or clearance changed at {road}/{segment}')


def main():
    output = Path(sys.argv[1])
    output.mkdir(parents=True, exist_ok=True)
    world = json.loads((DATA/'runtime/world.json').read_bytes())
    city = json.loads((DATA/'osm.json').read_bytes())
    materials = json.loads((DATA/'materials.json').read_bytes())
    if any(materials[m].get('roadSurface') != name for m, name in SURFACE.items()):
        raise ValueError('road material layout changed')
    stations(world, output)
    sites(world, city, output)


if __name__ == '__main__':
    main()
