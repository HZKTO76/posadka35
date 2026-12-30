"""Compare both builds' 136 trials and draw the post gaps from their 96 clipped meshes.

python3 Tests/HoodFoldCheck.py DIR [--meshes]
DIR/{before,after}/ contains after.csv, triangles.csv and (with --meshes) shots/after/36/.
"""
import argparse
import csv
import math
from pathlib import Path
from statistics import median

from PIL import Image, ImageDraw, ImageFont

from HoodSlideCheck import load
from HoodTimeline import SPEED


def compare(root, meshes):
    old, new = (load(root/state, 'after') for state in ('before', 'after'))
    if old.keys() != new.keys() or len(old) != 136:
        raise ValueError('expected 136 matched trials')
    sustained = [k for k in old if k[3] in SPEED]
    if len(sustained) != 72:
        raise ValueError('missing sustained contact')
    for key, row in new.items():
        prev = old[key]
        if any(row[k] != prev[k] for k in ('pitch_36', 'mask_36')):
            raise ValueError(f'hinge or latch changed {key}')
        if int(row['most_in_step']) > 6:
            raise ValueError(f'trace budget {key}')
        if key in sustained:
            if int(row['inside']) or float(row['fold_mm']) <= 0:
                raise ValueError(f'unresolved contact {key}')
        elif key[3] in ('jump', 'remove'):
            if int(row['hits']) != 1 or float(row['fold_mm']) <= 0:
                raise ValueError(f'stale contact {key}')
        elif any(row[k] != prev[k] for k in row if k != 'step_us'):
            raise ValueError(f'unexpected change in control {key}')
    for state, data in [('before', old), ('after', new)]:
        times = [float(data[k]['step_us']) for k in sustained]
        print(f'{state}: median of 72 step means {median(times):.2f} us')
    if meshes:
        for name in ['hubs.csv']+[f'torp_{i}.p35' for i in range(15) if i != 1]:
            a, b = ((root/s/'shots/after/36'/name).read_bytes() for s in ('before', 'after'))
            if a != b:
                raise ValueError(f'unexpected movement outside hood in {name}')
        print('14 other parts and hubs identical')


def measure(path):
    table = {}
    with path.open(encoding='utf8', newline='') as f:
        for row in csv.DictReader(f):
            key = row['case'], int(row['side']), int(row['tick'])
            gap = float(row['triangle_gap_mm'])
            if (key in table or not math.isfinite(gap)
                    or (gap < 0) != (int(row['triangles_behind']) > 0)):
                raise ValueError(f'invalid triangle data {key}')
            table[key] = gap
    expected = {(c, s, t) for c in SPEED for s in (1, -1) for t in range(1, 13)}
    if table.keys() != expected:
        raise ValueError('missing or unexpected snapshots')
    return table


def draw(root):
    board = Image.new('RGB', (1750, 1170), '#0e1823')
    pen = ImageDraw.Draw(board)
    light, muted, good, bad = '#f5f9ff', '#b0c3d3', '#77ebc6', '#ffb283'

    def text(x, y, line, size, color=light, bold=False, anchor='lm'):
        font = ImageFont.truetype('DejaVuSans'+('-Bold' if bold else '')+'.ttf', size)
        pen.text((x, y), line, font=font, fill=color, anchor=anchor)

    text(36, 51, 'ВАЗ-2114   /   Зазор между капотом и стойкой, мм', 42, bold=True)
    text(1710, 51, 'C++   /   вне UE', 30, good, True, 'rm')
    text(38, 112, 'После второго удара   •   Стойка 40 мм   •   Угол 89°   •   Первые 100 мс   •   Шаг 1/120 с', 27, muted)
    for i, state in enumerate(('before', 'after')):
        data = measure(root/state/'triangles.csv')
        low = min(data.values())
        count = sum(x < 0 for x in data.values())
        if i and count:
            raise ValueError('regression in post clearance')
        print(f'{state}: {count}/96 snapshots with penetration, worst gap {low:.3f} mm')
        y = 178 + 464*i
        color = (bad, good)[i]
        text(38, y, ('До правки', 'После правки')[i], 32, color, True)
        text(1710, y, f'Кадров с пересечением   {count} из 96     /     Минимум   {low:.3f} мм'.replace('.', ','),
             27, color, True, 'rm')
        text(38, y+55, 'Вдоль грани, м/с', 23, muted)
        text(275, y+55, 'мс', 23, muted)
        for t in range(1, 13):
            x = 376 + (t-1)*116
            text(x, y+55, f'{1000*t/120:.2f}'.replace('.', ','), 23, muted, anchor='mm')
            for j, case in enumerate(SPEED):
                for k, side in enumerate((1, -1)):
                    z = y + 100 + j*86 + k*41
                    value = data[case, side, t]
                    if t == 1:
                        speed = f'{SPEED[case]:+.1f}'.replace('.', ',') if SPEED[case] else '0'
                        text(38, z, speed, 25, bold=True)
                        text(177, z, f'сторона {side:+}', 21, muted)
                    pen.rounded_rectangle((x-56, z-19, x+56, z+18), 5,
                                          '#913b27' if value < 0 else '#193744' if value < 5 else '#1c2b39')
                    text(x, z, f'{value:.2f}'.replace('.', ','), 23, light, value < 0, 'mm')
    text(38, 1120, 'Каждая ячейка даёт минимум по треугольникам P35M в пределах грани. Отрицательный зазор означает пересечение.', 24, muted)
    board.save(root/'Timeline.png')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('root', type=Path)
    cli.add_argument('--meshes', action='store_true')
    args = cli.parse_args()
    compare(args.root, args.meshes)
    draw(args.root)
