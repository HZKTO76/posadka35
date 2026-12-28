"""python3 unreal/Tests/GlassMotion.py <выгрузка_2114> <выгрузка_1118> <выгрузка_2104> <выгрузка_2106> <выгрузка_2103>

Нужны NumPy и SciPy. Передайте один или несколько каталогов Coachwork
с панелями klin_*.p35 (Tico), torp_*.p35 (2114 или Lanos), granit_*.p35 (1118),
saray_*.p35 (2104) или klassik_*.p35 (2103/2105/2106/2107).
У 2104, 2114, Tico и Lanos движется стекло пятой двери, у седанов оба стекла остаются на кузове.
Проверяем открытие от закрытого положения до 1,23 рад при целых петлях.
"""

import argparse
import json
from pathlib import Path
import struct
import sys

import numpy as np
from scipy.spatial import cKDTree

from ElevenHatch import ANGLES, Surface, sections
from FleetGlass import mesh, panes


def panel(folder, name, index, materials, windows=()):
    path = folder / f'{name}_{index}.p35'
    groups = {}
    for material, xyz, faces in mesh(path):
        if material == 2:
            found = sorted(side for side, _, _ in panes(xyz, faces))
            if found != sorted(windows):
                raise ValueError(f'{path.name}: expected panes {windows}, got {found}')
        if material not in materials:
            continue
        key = f'{path.stem} MI{material}'
        if key in groups:
            raise ValueError(f'{key}: duplicate section')
        groups[key] = xyz[faces].astype(float)
    if len(groups) != len(materials):
        raise ValueError(f'{path.name}: expected materials {materials}')
    return groups


def sweep(moving, fixed, x, z, direction):
    # Оси PosadkaPanels::Cut и Shapes в сантиметрах UE. Положительный угол
    # поднимает пятую дверь, отрицательный поднимает капот.
    pivot = np.array([x, 0., z])
    body = Surface(fixed)
    for angle in ANGLES:
        s, c = direction * np.sin(angle), np.cos(angle)
        rotation = np.array([[c, 0., -s], [0., 1., 0.], [s, 0., c]])
        door = Surface({name: (tri - pivot) @ rotation + pivot for name, tri in moving.items()})
        door.check(body, angle)


def check_klin(folder):
    metadata = folder / 'lineup.json'
    if not metadata.is_file() or json.loads(metadata.read_text(encoding='utf-8')).get('variant') != 22:
        raise ValueError('expected Tico SX in lineup.json')
    fixed = panel(folder, 'klin', 0, (17, 2), ('front',))
    side_windows(folder, 'klin', fixed, 69., 64., -34.)
    sweep(panel(folder, 'klin', 1, (17,)), fixed, 72., 89., -1)
    # Фонари закреплены на крыльях, оба номера на бамперах. Проверяем
    # ход стекла, рамки, фурнитуры и щётки вместе с пятой дверью.
    for m, tri in sections(folder / 'klin_0.p35', (1, 4, 5)).items():
        fixed[f'klin_0 MI{m}'] = tri[tri[:, :, 0].min(axis=1) < -118.]
    for material, xyz, faces in mesh(folder / 'klin_3.p35'):
        fixed[f'klin_3 MI{material}'] = xyz[faces].astype(float)
    hatch = panel(folder, 'klin', 14, (17, 1, 2), ('rear',))
    sweep(hatch, fixed, -142., 136., 1)


def check_torp(folder):
    metadata = folder / 'lineup.json'
    if metadata.exists() and json.loads(metadata.read_text(encoding='utf-8')).get('variant') == 23:
        fixed = panel(folder, 'torp', 0, (17, 2), ('front',))
        side_windows(folder, 'torp', fixed, 82.55, 66., -39.)
        sweep(panel(folder, 'torp', 1, (17,)), fixed, 75.5, 94., -1)
        hatch = panel(folder, 'torp', 14, (17, 1, 2), ('rear',))
        extra = sections(folder / 'torp_14.p35', (4, 5, 18))
        hatch.update({f'torp_14 MI{m}': tri for m, tri in extra.items()})
        # Номер, спойлер и внутренние секции фонарей уходят с дверью.
        # Наружные половины, проём, водоотвод и задний бампер неподвижны.
        for m, tri in sections(folder / 'torp_0.p35', (1, 4, 5)).items():
            fixed[f'torp_0 MI{m}'] = tri[tri[:, :, 0].min(axis=1) < -122.]
        fixed.update(panel(folder, 'torp', 3, (17, 1)))
        sweep(hatch, fixed, -133., 136.5, 1)
        return
    fixed = panel(folder, 'torp', 0, (20, 2), ('front',))
    glass = panel(folder, 'torp', 14, (2,), ('rear',))
    sweep(glass, fixed, -125., 134., 1)


def check_granit(folder):
    fixed = panel(folder, 'granit', 0, (22, 2), ('front', 'rear'))
    front = fixed.copy()
    for k in (2, 8, 9):
        front.update(panel(folder, 'granit', k, (22,)))
    sweep(panel(folder, 'granit', 1, (22,)), front, 99.4, 96.95, -1)
    fixed.update(panel(folder, 'granit', 3, (22,)))
    sweep(panel(folder, 'granit', 14, (22,)), fixed, -150.85, 108.16, 1)


def side_windows(folder, name, fixed, side, front=86., middle=-24.):
    # HitClosure ставит петли на 42 мм внутрь от борта и на 23 мм
    # за передним торцом двери. В координатах UE поворот идёт вокруг Z.
    body = Surface(fixed)
    for index in (10, 11, 12, 13):
        sign = 1 if index % 2 else -1
        glass = panel(folder, name, index, (2,))
        pivot = np.array([(front if index < 12 else middle) - 2.3, sign * (side - 4.2), 61.])
        for angle in ANGLES:
            s, c = sign * np.sin(angle), np.cos(angle)
            rotation = np.array([[c, -s, 0.], [s, c, 0.], [0., 0., 1.]])
            window = Surface({k: (tri - pivot) @ rotation + pivot for k, tri in glass.items()})
            window.check(body, angle)


def check_estate(folder):
    fixed = panel(folder, 'saray', 0, (0, 2), ('front',))
    side_windows(folder, 'saray', fixed, 83.)
    sweep(panel(folder, 'saray', 1, (0,)), fixed, 82., 97., -1)
    hatch = panel(folder, 'saray', 14, (0, 1, 2), ('rear',))
    # В MI1 есть петли и замок. Отбираем отделку не дальше 28 мм от узлов
    # стекла, включая уплотнитель, нити нагрева и парковочную щётку.
    tree = cKDTree(hatch['saray_14 MI2'].reshape(-1, 3))
    trim = hatch['saray_14 MI1']
    distances, _ = tree.query(trim.reshape(-1, 3))
    gasket = trim[(distances.reshape(-1, 3) < 2.8).all(axis=1)]
    if not len(gasket):
        raise ValueError('2104: missing rear glass trim')
    hatch['saray_14 MI1'] = gasket
    sweep(hatch, fixed, -180., 141.5, 1)


def check_classic_sedan(folder):
    fixed = panel(folder, 'klassik', 0, (17, 2), ('front', 'rear'))
    # Общая кромка крышки и крыла. При первых 0,04 радиана нижний угол
    # старой штамповки входил в проём около X −196 см.
    metadata = folder / 'lineup.json'
    # Источник сетки у четырёх седанов один. Для старых выгрузок
    # проверяем оба варианта посадки капота.
    model = json.loads(metadata.read_text(encoding='utf-8')).get('variant') if metadata.exists() else 1
    if model not in (None, 1, 10, 11, 21):
        raise ValueError('unrecognised klassik variant')
    if model in (1, 21):
        side_windows(folder, 'klassik', fixed, 81.)
    # У 2103 проверяем также подвижный уплотнитель, планки, эмблему и
    # арматуру на крышках. На первых градусах хода резина задевала крыло.
    materials = (17, 1) if model == 21 else (17,)
    hood = panel(folder, 'klassik', 1, materials)
    if model in (None, 1, 21):
        sweep(hood, fixed, 82.033, 98.03, -1)
    if model in (None, 10, 11):
        sweep(hood, fixed, 82., 97.06, -1)
    sweep(panel(folder, 'klassik', 14, materials), fixed, -129., 98.3, 1)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folders', type=Path, nargs='+')
    failed = False
    for folder in parser.parse_args().folders:
        try:
            tests = [test for name, test in (('klin', check_klin), ('torp', check_torp), ('granit', check_granit),
                                              ('saray', check_estate), ('klassik', check_classic_sedan))
                     if (folder / f'{name}_0.p35').is_file()]
            if not tests:
                raise ValueError('expected klin_0.p35, torp_0.p35, granit_0.p35, saray_0.p35 or klassik_0.p35')
            for test in tests:
                test(folder)
        except (OSError, ValueError, struct.error) as exc:
            print(f'{folder}: {exc}', file=sys.stderr)
            failed = True
        else:
            print(f'{folder}: clear at {len(ANGLES)} angles (0 to 1.23 rad)')
    return int(failed)


if __name__ == '__main__':
    sys.exit(main())
