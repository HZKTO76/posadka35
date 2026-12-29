"""Pair the six rendered frames, preserving the entire view. Python 3 and Pillow.
Inputs at the path supplied: high_before.png, high_after.png, door_before.png,
door_after.png, sill_before.png, sill_after.png. Metadata from views.csv.
"""
import argparse
import csv
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont


def font(size, bold=False):
    name = 'DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf'
    try:
        return ImageFont.truetype(name, size)
    except OSError:
        return ImageFont.truetype('arialbd.ttf' if bold else 'arial.ttf', size)


def board(args):
    with args.table.open(newline='', encoding='utf-8') as stream:
        table = {row['case']: row for row in csv.DictReader(stream)}
    w, h = 632, 474
    gap, edge, top, label = 10, 24, 136, 47
    width = 2*w + 2*edge + gap
    height = top + 3*(h + label + 39) + 66
    canvas = Image.new('RGB', (width, height), '#10151b')
    draw = ImageDraw.Draw(canvas)
    ink, grey, mint = '#f2f5f8', '#aec1cb', '#65e1c1'

    def title(x, y, text, size=22, color=ink, bold=False, align='lm'):
        draw.text((x, y), text, font=font(size, bold), anchor=align, fill=color)

    title(edge, 39, 'Нива 21214   /   Удар в левый борт', 37, ink, True)
    title(width-edge, 42, f'Стойка B     ·     {args.tick/120*1000:g} мс после удара', 22, grey, align='rm')
    draw.line((edge, 79, width-edge, 79), '#42505c', 2)
    title(edge, 111, 'До правки', 26, ink, True)
    title(edge+w-8, 111, 'Высота от 47,5 до 101,5 см', 20, grey, align='rm')
    title(edge+w+gap, 111, 'После правки', 26, mint, True)
    title(width-edge-8, 111, 'Кромка высотой 18 см', 20, grey, align='rm')
    rows = (('high', 'Верх стойки', 'upper_mm'), ('door', 'Шов двери', 'door_mm'), ('sill', 'Порог', 'sill_mm'))
    for i, (name, part, field) in enumerate(rows):
        y = top + i*(h + label + 39)
        draw.rectangle((edge, y, width-edge, y+label), '#1e2933')
        title(edge+12, y+23, part, 21, ink, True)
        base, updated = [table[name+'_'+v] for v in ('before', 'after')]
        if any(base[k] != updated[k] for k in ('hit_cm', 'speed_mps')):
            raise ValueError('mismatched impact inputs')
        z, speed = float(base['hit_cm']), float(base['speed_mps'])
        caption = f'Высота удара {z:g} см     /     {speed:g} м/с     ·     {3.6*speed:g} км/ч'
        title(width-edge-12, y+23, caption.replace('.', ','), 20, grey, align='rm')
        for j, version in enumerate(('before', 'after')):
            with Image.open(args.input/f'{name}_{version}.png') as frame:
                if frame.width*3 != frame.height*4:
                    raise ValueError('expected 4:3 uncropped frames')
                x = edge+j*(w+gap)
                canvas.paste(frame.convert('RGB').resize((w,h), Image.Resampling.LANCZOS), (x, y+label))
            data = table[f'{name}_{version}']
            at = float(data['applied_cm'])
            shift = float(data[field])
            caption = f'Расчёт на высоте {at:g} см     ·     Сдвиг каркаса {shift:.1f} мм'
            title(x+9, y+label+h+19, caption.replace('.', ','), 19, mint if j else grey)
    title(edge, height-34, 'Blender 4.3 Cycles   /   Вне UE', 22, mint, True)
    title(width-edge, height-34, 'Геометрия P35M    ·    Одна камера и одинаковый свет', 20, grey, align='rm')
    canvas.save(args.input/'PillarHeight.jpg', quality=95, subsampling=0)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('input', type=Path)
    cli.add_argument('table', type=Path, help='views.csv generated alongside the P35M panels')
    cli.add_argument('--tick', type=int, default=36)
    board(cli.parse_args())
