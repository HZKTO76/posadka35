"""Render the measured C++ blink trace with Pillow, without a plotting dependency."""
import argparse
import csv
import math
from pathlib import Path

from PIL import Image, ImageDraw
from PortraitBoard import font


def chart(source, dest):
    with source.open(newline='') as f:
        data = list(csv.DictReader(f))
    if [float(row['closed']) for row in data] != [i/256. for i in range(257)]:
        raise ValueError('Expected a complete blink sweep')
    ink, muted, grid = '#152E44', '#476079', '#D5DFE6'
    old, new = '#B14A28', '#087168'
    page = Image.new('RGB', (2400, 1520), '#F6F9FC')
    draw = ImageDraw.Draw(page)

    def text(x, y, label, size, color=ink, bold=False, anchor='lm'):
        draw.text((2*x, 2*y), label, font=font(size*2, bold), fill=color, anchor=anchor)

    def line(points, color, width=1):
        draw.line([(round(2*x), round(2*y)) for x, y in points], fill=color, width=width*2, joint='curve')

    def degrees(x):
        return math.degrees(math.acos(max(-1., min(1., x))))

    text(48, 47, 'Каспер  /  Моргание', 31, bold=True)
    text(48, 88, 'Код C++ проекта UE 5.6   ·   257 положений века   ·   Красная футболка', 18, muted)
    for i, (label, color) in enumerate([('До', old), ('После', new)]):
        x = 890+i*120
        line([(x, 58), (x+30, 58)], color, 4)
        text(x+40, 58, label, 19, color, True)
    metrics = [('bad_', 'Углы треугольников с обратной нормалью', 100, 'Максимум', max),
               ('dot_t_', 'Наибольший поворот касательной за один шаг, °', 120, 'Максимум', max),
               ('projection_', 'Длина проекции единичной касательной', 1, 'Минимум', min)]
    for i, (col, title, scale, label, select) in enumerate(metrics):
        y = 141+i*179
        text(47, y, title, 19, bold=True)
        for step in range(5):
            x = 100+211*step
            line([(x, y+30), (x, y+142)], grid)
            if i == 2:
                text(x, y+165, str(step*25)+'%', 16, muted, anchor='mm')
        for level in (0, .5, 1.):
            h = y+142-112*level
            text(82, h, f'{scale*level:g}'.replace('.', ','), 15, muted, anchor='rm')
            line([(100, h), (944, h)], grid)
        text(994, y+24, label, 17, muted)
        for k, (side, color) in enumerate([('before', old), ('after', new)]):
            v = [float(row[col+side]) for row in data]
            if i == 1:
                v = [degrees(x) for x in v]
            points = [(100+844*j/256., y+142-112*x/scale) for j, x in enumerate(v)]
            line(points, color, 3)
            number = [f'{select(v):.0f}', f'{select(v):.2f}°', f'{select(v):.4f}'][i]
            text(994, y+65+47*k, number.replace('.', ','), 26, color, True)
    text(520, 705, 'Степень закрытия века', 17, ink, True, 'mm')
    text(48, 739, 'Шаг равен 1/256 движения. В игре за один кадр веко может пройти несколько шагов.', 16, muted)
    page.resize((1200, 760), Image.Resampling.LANCZOS).save(dest)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('source', type=Path)
    cli.add_argument('dest', type=Path)
    chart(**vars(cli.parse_args()))
