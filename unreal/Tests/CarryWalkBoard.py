"""Compose a matched pair and the six time-coded frames exported by CarryWalkView."""
import argparse
import csv
import json
import math
from pathlib import Path

from PIL import Image, ImageDraw

from PortraitBoard import check, digest, font


LABELS = ('До   /   Неподвижная поза', 'Удержание в приседе', 'Подъём из приседа',
          'Первый шаг', 'Перенос веса', 'Второй шаг', 'Остановка')


def verify(data, stills, frames):
    record = json.loads((frames/'cameras.json').read_text())
    check(record['engine'] == 'CYCLES' and record['scale'] == 100, 'full-size Cycles frames')
    check(set(record['views']) == {'walk'}, 'single fixed camera')
    path = stills/'times.csv'
    check(digest(path) == record['times_csv_sha256'], 'capture times')
    times = {}
    with path.open(newline='') as stream:
        for row in csv.DictReader(stream):
            idx = int(row['id'])
            if idx != 0:
                check(idx not in times, 'duplicate capture')
                times[idx] = float(row['time'])
    check(set(times) == set(range(1, 7)), 'six timed poses')
    for i, t in times.items():
        check(math.isfinite(t) and t >= 0. and (i == 1 or t > times[i-1]), 'capture order')
    for name in ('utug', 'kasper'):
        check(digest(data/'runtime'/(name+'.rig')) == record['rigs'][name], name)
        for i in range(7):
            key = f'{i:03d}-{name}.bin'
            check(digest(stills/key) == record['poses'][key], key)
        check(record['poses']['000-'+name+'.bin'] != record['poses']['003-'+name+'.bin'],
              'unchanged pose for '+name)
        check(len({record['poses'][f'{i:03d}-{name}.bin'] for i in times}) == 6,
              'repeated walking pose for '+name)
    for key, sha in record['maps'].items():
        check(digest(data/key) == sha, key)
    for i in range(7):
        path = frames/f'{i:03d}-walk.png'
        check(digest(path) == record['frames'][path.name], path.name)
    return record, times


def board(record, times, frames, pair):
    w, h = record['views']['walk'][-2:]
    indices = [0, 3] if pair else range(1, 7)
    cols = 2 if pair else 3
    rows = len(indices)//cols
    width, height = cols*(w+12)+48, rows*(h+70)+142
    sheet = Image.new('RGB', (width, height), '#111921')
    draw = ImageDraw.Draw(sheet)
    draw.text((30, 16), 'Утюг и Каспер', font=font(45, True), fill='#f4f6f5')
    title = 'ПЕРВЫЙ ШАГ' if pair else 'ДВИЖЕНИЕ ПО КАДРАМ'
    draw.text((width-30, 30), 'ПОСАДКА 35     /     СВАДЬБА     /     '+title,
              font=font(26, True), fill='#acbecd', anchor='rt')
    for k, i in enumerate(indices):
        x = 30+(k % cols)*(w+12)
        y = 72+(k//cols)*(h+70)
        label = 'После   /   Первый шаг' if pair and i else LABELS[i]
        color = '#86e7c2' if i else '#c8d1d9'
        draw.rectangle((x, y+13, x+6, y+45), fill=color)
        draw.text((x+20, y+8), label, font=font(29, True), fill=color)
        if i:
            draw.text((x+w-8, y+11), f'{times[i]:.3f} с'.replace('.', ','),
                      font=font(27, True), fill='#c8d1d9', anchor='rt')
        with Image.open(frames/f'{i:03d}-walk.png') as img:
            check(img.size == (w, h), 'frame resolution')
            sheet.paste(img, (x, y+58))
    draw.text((30, height-63), 'Blender '+record['blender']+' Cycles     /     Сетки P35H и позы из C++'
              '     /     Одна камера и свет     /     Вне Unreal Engine', font=font(26), fill='#b5c3ce')
    sheet.save(frames/('Pair.jpg' if pair else 'Steps.jpg'), quality=95, subsampling=0, optimize=True)


def compare(data, stills, frames):
    record, times = verify(data, stills, frames)
    for pair in (True, False):
        board(record, times, frames, pair)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('data', 'stills', 'frames'):
        cli.add_argument(key, type=Path)
    compare(**vars(cli.parse_args()))
