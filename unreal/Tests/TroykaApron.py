"""python3 -B unreal/Tests/TroykaApron.py <штатная> <Линия> <Спринт>

Три каталога Coachwork ВАЗ-2103. Проверяет юбки относительно штатной
геометрии, включая подвесной фонарь заднего хода. Нужны NumPy и SciPy.
"""
import argparse
from pathlib import Path
import sys

import numpy as np

from ElevenHatch import Surface, sections
from RearWing import lid


def fixtures(folder):
    rear = sections(folder / 'klassik_0.p35', (1, 17))
    stock = lid(folder / 'klassik_3.p35')
    v, f = stock[1]
    bar = v['xyz'][f].astype(float)
    # Крепёжная полка заходит в нижнюю кромку бруса. Всё, что выступает
    # ниже, должно оставаться целиком за пределами новой юбки.
    hanging = bar[bar[:, :, 2].min(1) < 41.1]
    y = hanging[:, :, 1].mean(1)
    parts = {'reverse lamp': hanging[(y > -37.5) & (y < -23.5)],
             'left guard': hanging[y < -37.5], 'right guard': hanging[y > 37.5]}
    if any(not len(t) for t in parts.values()) or len(hanging) != sum(map(len, parts.values())):
        raise ValueError('expected 2103 bumper with both guards and a reverse lamp')
    for m, t in rear.items():
        parts[f'body MI{m}'] = t[(t[:, :, 0].min(1) < -155.) & (t[:, :, 2].min(1) < 43.)]
    pipe = parts['body MI1']
    if not ((pipe[:, :, 0] < -199.) & (abs(pipe[:, :, 1]-45.) < 3.2) & (pipe[:, :, 2] < 28.)).any():
        raise ValueError('missing stock exhaust')
    return stock[1], Surface(parts)


def check(folder, stock, parked, bounds):
    mod = lid(folder / 'klassik_3.p35')
    v, f = mod[1]
    nv, nf = map(len, stock)
    if not np.array_equal(v[:nv], stock[0]) or not np.array_equal(f[:nf], stock[1]):
        raise ValueError('stock bumper changed')
    paint, panels = mod[17]
    if not len(f[nf:]) or np.any(f[nf:] < nv):
        raise ValueError('missing or welded trim')
    skirt = Surface({'paint': paint['xyz'][panels].astype(float), 'trim': v['xyz'][f[nf:]].astype(float)})
    low, high = skirt.lo.min(0), skirt.hi.max(0)
    if not np.allclose([low[0], high[0], high[1], low[2], high[2]], bounds, atol=.1):
        raise ValueError(f'unexpected skirt dimensions {low} .. {high}')
    skirt.check(parked, 0.)
    # Контур ниши образуют три стенки и паз. Ищем незамкнутые швы
    # между окантовкой и лицевой поверхностью, исключая задний срез.
    t = skirt.triangles
    t = t[(t[:, :, 1].min(1) < -20.) & (t[:, :, 1].max(1) > -42.)]
    edges = t[:, [[0, 1], [1, 2], [2, 0]]].reshape(-1, 2, 3)
    points, idx = np.unique(edges.reshape(-1, 3).round(4), axis=0, return_inverse=True)
    pairs, count = np.unique(np.sort(idx.reshape(-1, 2), axis=1), axis=0, return_counts=True)
    box = (points[:, 0] < -195.17) & (abs(points[:, 1]+30.5) < 8.6) & (abs(points[:, 2]-34.8) < 6.)
    if not box.any() or np.any((count != 2) & box[pairs].all(1)):
        raise ValueError('gap or duplicate seam around the reverse lamp')
    print(f'{folder}: stock bumper preserved, reverse lamp, guards, exhaust and body clear')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('stock', type=Path)
    parser.add_argument('line', type=Path)
    parser.add_argument('sprint', type=Path)
    args = parser.parse_args()
    try:
        stock, parked = fixtures(args.stock)
        check(args.line, stock, parked, (-200.16, -155.37, 83.79, 22.23, 42.09))
        check(args.sprint, stock, parked, (-201.28, -155.37, 85.63, 16.84, 42.11))
    except (OSError, ValueError, KeyError) as exc:
        print(f'2103: {exc}', file=sys.stderr)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
