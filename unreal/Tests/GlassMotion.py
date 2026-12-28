"""python3 unreal/Tests/GlassMotion.py <выгрузка_2114> <выгрузка_1118> <выгрузка_2105> <выгрузка_2107>

Нужны NumPy и SciPy. Передайте один или несколько каталогов Coachwork
с панелями torp_*.p35 (2114), granit_*.p35 (1118) или klassik_*.p35 (2105/2107).
У 2114 движется стекло пятой двери, у седанов оба стекла остаются на кузове.
Проверяем открытие от закрытого положения до 1,23 рад при целых петлях.
"""

import argparse
from pathlib import Path
import struct
import sys

import numpy as np

from ElevenHatch import ANGLES, Surface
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


def check_torp(folder):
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


def check_classic_sedan(folder):
    fixed = panel(folder, 'klassik', 0, (17, 2), ('front', 'rear'))
    # Общая кромка крышки и крыла. При первых 0,04 радиана нижний угол
    # старой штамповки входил в проём около X −196 см.
    sweep(panel(folder, 'klassik', 1, (17,)), fixed, 82., 97.06, -1)
    sweep(panel(folder, 'klassik', 14, (17,)), fixed, -129., 98.3, 1)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folders', type=Path, nargs='+')
    failed = False
    for folder in parser.parse_args().folders:
        try:
            tests = [test for name, test in (('torp', check_torp), ('granit', check_granit),
                                              ('klassik', check_classic_sedan))
                     if (folder / f'{name}_0.p35').is_file()]
            if not tests:
                raise ValueError('expected torp_0.p35, granit_0.p35 or klassik_0.p35')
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
