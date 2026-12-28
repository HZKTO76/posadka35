"""Спойлеры 2103, 2105, 2106, 2107, 21099, 2110, 1118 и 2170. Нужны NumPy и SciPy.

python3 -B unreal/Tests/RearWing.py <папка c car1-0, car1-1, ..., car21-2>
python3 -B unreal/Tests/RearWing.py --model 14 <штатная> <накладка> <крыло>

Каждый каталог содержит панели Coachwork одной модели при --spoiler=0, 1, 2.
Проверяем крышку в исходном виде, её сохранность после установки, посадку
дополнительных деталей и их движение при открытии обеих целых петель.
"""

import argparse
from dataclasses import dataclass
from pathlib import Path
import struct
import sys

import numpy as np

from ElevenHatch import ANGLES
from FleetGlass import mesh, panes


@dataclass(frozen=True)
class Car:
    name: str
    body: str
    paint: int
    pivot: tuple
    deck: tuple
    lip: tuple
    wing: tuple


# Ось в сантиметрах из PosadkaPanels::Cut.
# Для крышки фиксируем ширину и верх. Для каждой надстройки дополнительно
# контролируем обе крайние точки X и низ крепежа по Z.
CARS = {
    1: Car('2106', 'klassik', 17, (-129., 98.3), (137.11, 98.53),
           (121.5, 99.07, -195.48, -182.68, 93.32), (134.3, 108.97, -200.70, -177.04, 93.53)),
    4: Car('2170', 'partner', 21, (-143.16, 103.2), (117.93, 102.81),
           (108.2, 101.38, -204.62, -187.22, 97.25), (127.2, 111.23, -205.39, -180.78, 97.32)),
    5: Car('1118', 'granit', 22, (-150.85, 108.16), (135.48, 109.54),
           (115.2, 104.71, -198.21, -185.77, 98.63), (127.6, 115.46, -198.19, -177.24, 100.1)),
    10: Car('2105', 'klassik', 17, (-129., 98.3), (137.45, 98.53),
            (123.3, 100.62, -196.29, -183.84, 95.01), (134.3, 108.97, -200.70, -177.04, 95.69)),
    11: Car('2107', 'klassik', 17, (-129., 98.3), (137.45, 98.53),
            (123.3, 100.62, -196.29, -183.84, 95.01), (134.3, 108.97, -200.70, -177.04, 95.69)),
    13: Car('21099', 'partner', 21, (-142.5, 100.3), (130.06, 100.17),
            (117., 96.85, -204.22, -191.77, 90.96), (128., 106.62, -209.28, -188.67, 88.27)),
    14: Car('2110', 'partner', 21, (-143.16, 103.2), (117.96, 102.81),
            (108.2, 100.52, -204.62, -187.22, 96.49), (127.2, 111.23, -205.39, -180.78, 96.56)),
    21: Car('2103', 'klassik', 17, (-129., 98.3), (137.11, 98.53),
            (121.5, 99.07, -187.78, -174.98, 93.61), (134.3, 108.97, -193., -169.34, 94.05)),
}
VERTEX = np.dtype([('xyz', '<f4', 3), ('normal', '<f4', 3), ('uv', '<f4', 2), ('color', 'u1', 4)])


def lid(path):
    """Проверить также UV, нормали и порядок обхода, не теряя исходных индексов."""
    data = path.read_bytes()
    if len(data) < 12 or data[:8] != b'P35M\x01\0\0\0':
        raise ValueError(f'{path}: expected P35M version 1')
    count, = struct.unpack_from('<I', data, 8)
    result, offset = {}, 12
    for _ in range(count):
        material, n, k = struct.unpack_from('<III', data, offset)
        offset += 12
        label = f'{path} MI{material}'
        if material in result or not n or not k or k % 3:
            raise ValueError(f'{label}: repeated or malformed section')
        vertices = np.frombuffer(data, VERTEX, n, offset)
        offset += n * VERTEX.itemsize
        faces = np.frombuffer(data, '<u4', k, offset).reshape(-1, 3)
        offset += k * 4
        if faces.max() >= n or len(np.unique(faces)) != n:
            raise ValueError(f'{label}: invalid index or unreferenced vertex')
        if any(not np.isfinite(vertices[field]).all() for field in ('xyz', 'normal', 'uv')):
            raise ValueError(f'{label}: invalid vertex')
        normals = vertices['normal'].astype(float)
        if np.max(abs(np.linalg.norm(normals, axis=1)-1.)) > 1.e-5:
            raise ValueError(f'{label}: non-unit normal')
        a, b, c = vertices['xyz'][faces].astype(float).transpose(1, 0, 2)
        cross = np.cross(c-a, b-a)  # обход UE
        alignment = np.einsum('ij,ikj->ik', cross, normals[faces])
        bad = np.flatnonzero((np.linalg.norm(cross, axis=1) < 1.e-9) | (alignment.min(axis=1) <= 0.))
        if len(bad):
            raise ValueError(f'{label}: degenerate or inverted triangle {bad[0]} ({len(bad)} total)')
        result[material] = vertices, faces
    if offset != len(data):
        raise ValueError(f'{path}: unexpected trailing data')
    return result


def rear_window(path):
    windows = [p[t].astype(float) for m, xyz, faces in mesh(path) if m == 2
               for side, p, t in panes(xyz, faces) if side == 'rear']
    if len(windows) != 1:
        raise ValueError(f'{path}: expected one fixed rear window')
    return windows[0]


def dimensions(xyz, expected):
    low, high = xyz.min(axis=0), xyz.max(axis=0)
    actual = (high[1]-low[1], high[2], low[0], high[0], low[2])[:len(expected)]
    if abs(high[1]+low[1]) > .02 or np.max(abs(np.subtract(actual, expected))) > .1:
        raise ValueError(f'expected {expected} cm, got bounds {low} .. {high}')
    return f'{actual[0]:.2f} cm wide, top {actual[1]:.2f} cm'


def additions(car, stock, modified):
    if modified.keys() != stock.keys():
        raise ValueError('lid material set changed')
    points = {}
    for m, (v0, f0) in stock.items():
        v, f = modified[m]
        if not np.array_equal(v[:len(v0)], v0) or not np.array_equal(f[:len(f0)], f0):
            raise ValueError(f'MI{m}: original lid geometry changed')
        if m not in (1, car.paint):
            if len(v) != len(v0) or len(f) != len(f0):
                raise ValueError(f'MI{m}: unexpected additional geometry')
            continue
        extra = f[len(f0):]
        if not len(extra) or extra.min() < len(v0):
            raise ValueError(f'MI{m}: missing wing or triangles connected to stock indices')
        points[m] = v['xyz'][len(v0):].astype(float)
    return points


def clearances(deck, mounting):
    """Ищем верхнюю грань крышки под точками крепежа с обеих сторон."""
    v, faces = deck
    xyz = v['xyz'][faces].astype(float)
    lo, hi = mounting.min(axis=0), mounting.max(axis=0)
    keep = (xyz[:, :, 2].max(axis=1) > lo[2]-1.)
    keep &= (xyz[:, :, 0].max(axis=1) >= lo[0]) & (xyz[:, :, 0].min(axis=1) <= hi[0])
    if not keep.any():
        raise ValueError('mounts outside lid')
    a, b, c = xyz[keep].transpose(1, 0, 2)
    b, c = b-a, c-a
    det = b[:, 0]*c[:, 1] - c[:, 0]*b[:, 1]
    det[abs(det) < 1.e-10] = np.nan
    gaps = []
    for chunk in np.array_split(mounting, len(mounting)//128+1):
        x, y = chunk[:, :2].T
        dx, dy = x[:, None]-a[:, 0], y[:, None]-a[:, 1]
        u = (dx*c[:, 1]-dy*c[:, 0])/det
        w = (dy*b[:, 0]-dx*b[:, 1])/det
        inside = (u >= -1.e-6) & (w >= -1.e-6) & (u+w <= 1.000001)
        z = np.where(inside, a[:, 2]+u*b[:, 2]+w*c[:, 2], -np.inf)
        gaps.extend(chunk[:, 2]-z.max(axis=1))
    return np.asarray(gaps)


def seat(deck, mounting):
    gaps = clearances(deck, mounting)
    if gaps.min() < -.25:
        raise ValueError(f'mount penetrates lid by {-10*gaps.min():.2f} mm')
    for sign in (1, -1):
        if np.count_nonzero((sign*mounting[:, 1] > 25.) & (gaps <= .02)) < 8:
            raise ValueError(f'no gasket contact on side {sign:+d}')
    return gaps


def mounts(car, style, gaps, deck, modified, extra):
    # Накладка прижата к штамповке шестью полосами по 93 либо 97 точек.
    # У высокого крыла каждый из двух фланцев имеет 48 разных точек опоры.
    classic = car.body == 'klassik'
    if style == 1:
        count, depth = (6*93, .063) if classic else (6*97, .065)
    else:
        count, depth = 2*48, .071 if classic else .074
    contact = gaps[gaps < 0.]
    if len(contact) != count or np.max(abs(contact+depth)) > .002:
        raise ValueError(f'unexpected gasket fit at {len(contact)} points')
    skin = extra[car.paint]
    # На классике в окрашенной секции только перо. Перевернув его по Z,
    # находим точки контакта верхних фланцев стоек с нижней стороной пера.
    if classic and style == 2:
        if skin[:, 2].min() < deck[0]['xyz'][:, 2].max()+3.:
            raise ValueError('blade too close to lid')
        vertices, triangles = modified[car.paint]
        foil = vertices[len(deck[0]):].copy()
        foil['xyz'][:, 2] *= -1.
        faces = triangles[len(deck[1]):]-len(deck[0])
        posts = np.unique(extra[1][extra[1][:, 2] > 101.], axis=0)
        if not len(posts):
            raise ValueError('missing wing brackets')
        posts[:, 2] *= -1.
        fit = clearances((foil, faces), posts)
        for sign in (1, -1):
            seat_depth = -fit[(sign*posts[:, 1] > 0.) & (fit < 0.)]
            if len(seat_depth) != 48 or np.max(abs(seat_depth-.08)) > .012:
                raise ValueError(f'blade not seated on bracket {sign:+d}')
        return
    clearance = clearances(deck, skin).min()
    if not .10 <= clearance <= .30:
        raise ValueError(f'painted wing to lid gap {10*clearance:.3f} mm')


def sweep(pivot, glass, xyz):
    """Нижняя оценка зазора на всём ходе, включая промежутки между отсчётами."""
    # Петли вращают детали вокруг Y. Разделение проекций на любую ось
    # в плоскости XZ гарантирует отсутствие пересечений целых треугольников.
    directions = np.linspace(0., np.pi*.5, 19)
    axes = np.array([-np.cos(directions), np.sin(directions)])
    fixed = (glass[:, [0, 2]] @ axes).max(axis=0)
    delta = xyz[:, [0, 2]]-pivot
    radius = np.linalg.norm(delta, axis=1).max()
    gap = np.inf
    for left, right in zip(ANGLES, ANGLES[1:]):
        angle = .5*(left+right)
        c, s = np.cos(angle), np.sin(angle)
        rotated = delta @ np.array([[c, -s], [s, c]]) + pivot
        distance = ((rotated @ axes).min(axis=0)-fixed).max()
        # Длина хорды от середины интервала до любого из двух концов.
        bound = distance - 2.*radius*np.sin((right-left)*.25)
        if bound <= 0.:
            raise ValueError(f'glass clearance not guaranteed at {left:g}..{right:g} rad')
        gap = min(gap, bound)
    return np.floor(gap*100.)/100.


def check_fold(pivot, glass, section):
    """Проверить непрерывный ход подгибки около стекла по всей ширине крышки."""
    # Вращение вокруг Y сохраняет поперечный интервал каждого треугольника.
    # Более далёкие пары уже разделены по Y как минимум на 1 см.
    vertices, faces = section
    pos = vertices['xyz'].astype(float)
    ys = pos[faces, 1]
    boxes, groups = np.unique(np.column_stack((np.floor(ys.min(1)-1), np.ceil(ys.max(1)+1))),
                              axis=0, return_inverse=True)
    slope = np.array([-4., -1.4, -.75, -.35, -.15, 0., .15, .3, .45, .6, .75, .95, 1.1, 1.3])
    axes = np.array([np.ones_like(slope), -slope])/np.hypot(1., slope)
    edges = (glass[:, :, [0, 2]] @ axes).min(1)
    lo, hi = glass[:, :, 1].min(1), glass[:, :, 1].max(1)
    near = np.array([edges[(hi >= a) & (lo <= b)].min(0, initial=np.inf) for a, b in boxes])
    fixed = near[groups.ravel()]
    delta = pos[:, [0, 2]]-pivot
    times = np.linspace(0., ANGLES[-1], 72)
    # Максимальное перемещение вершины до ближайшего проверенного угла.
    travel = np.linalg.norm(delta, axis=1)[faces].max(1)*(times[1]*.5)
    gap = 1.
    for angle in times:
        c, s = np.cos(angle), np.sin(angle)
        rotated = delta @ np.array([[c, -s], [s, c]]) + pivot
        high = (rotated @ axes)[faces].max(axis=1)
        gap = min(gap, ((fixed-high).max(axis=1)-travel).min())
    if not gap >= .5:
        raise ValueError(f'less than 5 mm clearance at lid fold ({gap*10:.3f} mm)')
    return np.floor(gap*1000.)/100.


def check(car, folders):
    deck = f'{car.body}_14.p35'
    body = f'{car.body}_0.p35'
    stock = lid(folders[0]/deck)
    if 1 not in stock or car.paint not in stock or 2 in stock:
        raise ValueError(f'{folders[0]}: expected painted sedan lid without glass')
    glass = rear_window(folders[0]/body)
    print(f'{car.name} stock: {dimensions(stock[car.paint][0]["xyz"], car.deck)}')
    if car.body == 'klassik' or car.name in ('21099', '2110', '2170'):
        gap = min(check_fold(car.pivot, glass, part) for part in stock.values())
        print(f'{car.name} lid to glass >= {gap:.2f} mm')
    glass_points = np.unique(glass.reshape(-1, 3), axis=0)
    for style, folder in enumerate(folders[1:], 1):
        path = folder/body
        if path.exists() and not np.array_equal(glass, rear_window(path)):
            raise ValueError(f'{folder}: rear window changed')
        modified = lid(folder/deck)
        extra = additions(car, stock, modified)
        xyz = np.vstack(list(extra.values()))
        size = dimensions(xyz, car.lip if style == 1 else car.wing)
        gaps = seat(stock[car.paint], np.unique(extra[1], axis=0))
        if car.name == '2170' or car.body == 'klassik':
            mounts(car, style, gaps, stock[car.paint], modified, extra)
        gap = sweep(car.pivot, glass_points, xyz)
        print(f'{car.name} option {style}: {len(xyz)} vertices, {size}, glass gap >= {gap:.2f} cm')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--model', type=int, choices=CARS)
    parser.add_argument('folders', nargs='+', type=Path)
    args = parser.parse_args()
    if len(args.folders) == 1:
        cases = {i: [args.folders[0]/f'car{i}-{s}' for s in range(3)]
                 for i in CARS if args.model in (None, i)}
    elif len(args.folders) == 3 and args.model:
        cases = {args.model: args.folders}
    else:
        parser.error('pass one root directory or --model ID and three export directories')
    failed = False
    for i, group in cases.items():
        try:
            check(CARS[i], group)
        except (OSError, ValueError, struct.error) as exc:
            print(f'{CARS[i].name}: {exc}', file=sys.stderr)
            failed = True
    return int(failed)


if __name__ == '__main__':
    sys.exit(main())
