"""Схема по Places.csv, PlaceNodes.csv и действующим осям дорог UE.

Из unreal/: python3 -B Tests/KharovskPlacesMap.py Saved/Places
Нужен Pillow с DejaVu Sans. © Участники OpenStreetMap, ODbL 1.0.
"""
import argparse
from collections import defaultdict
import csv
import json
from math import cos, dist, hypot, pi, sin
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

from KharovskPlaces import DATA, GROUPS, check

INK = '#1c3041'
MUTED = '#536474'
PAPER = '#f6f6f1'
PALETTE = ('#285f83', '#176d50', '#973d46', '#55458e',
           '#9b5416', '#a33666', '#26516d', '#496528')
COLORS = dict(zip(GROUPS, PALETTE))
# Cropped UE frame. North up, east right. X south and Y west, metres.
NORTH, WEST, SCALE = -810., 600., .74
W, H = 1660, 1080
RADIUS = 17


def project(x, y):
    return round((WEST-float(y))*SCALE), round((float(x)-NORTH)*SCALE)


def segment(p, a, b):
    x, y = b[0]-a[0], b[1]-a[1]
    t = min(1., max(0., ((p[0]-a[0])*x + (p[1]-a[1])*y)/max(1., x*x+y*y)))
    return hypot(p[0]-a[0]-t*x, p[1]-a[1]-t*y)


def crossing(a, b, c, d):
    def side(x, y, p):
        return (y[0]-x[0])*(p[1]-x[1]) - (y[1]-x[1])*(p[0]-x[0])
    return side(a, b, c)*side(a, b, d) < 0 and side(c, d, a)*side(c, d, b) < 0


def place(points):
    # Protect every real anchor, including unplaced labels, and all prior leader lines.
    r = RADIUS
    labels, stems = {}, []
    offsets = [(0, 0)]
    for radius in range(r+12, 145, 3):
        offsets.extend((round(radius*cos(k*pi/24)), round(radius*sin(k*pi/24))) for k in range(48))
    for n, a in points.items():
        check(0 < a[0] < W and 0 < a[1] < H, f'outside map {n}')
        for dx, dy in offsets:
            p = a[0]+dx, a[1]+dy
            if not (r+6 < p[0] < W-r-6 and r+6 < p[1] < H-r-6):
                continue
            if any(dist(p, b) < r+8 or segment(b, a, p) < 7 for k, b in points.items() if k != n):
                continue
            if any(dist(p, b) < 2*r+4 or segment(b, a, p) < r+4 for b in labels.values()):
                continue
            if any(segment(p, c, d) < r+4 or crossing(a, p, c, d) for c, d in stems):
                continue
            labels[n] = p
            if a != p:
                stems.append((a, p))
            break
        else:
            raise ValueError(f'no safe label position for {n}')
    return labels, stems


def text(draw, x, y, value, size, color=INK, bold=False, anchor='lm', limit=None):
    face = 'DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf'
    font = ImageFont.truetype(face, size)
    box = draw.textbbox((x, y), str(value), font, anchor)
    if limit is not None:
        check(box[0] >= limit[0] and box[2] <= limit[1], f'label width {value}, {box}, {limit}')
    draw.text((x, y), str(value), color, font, anchor)
    return box


def disk(d, p, r, color, edge=None, width=1):
    x, y = p
    d.ellipse((x-r, y-r, x+r, y+r), color, edge, width)


def number(d, p, n, color, r):
    x, y = p
    disk(d, p, r, color, 'white', 2)
    text(d, x, y-1, str(n), 17 if r > 15 else 15, 'white', True, 'mm', (x-r+1, x+r-1))


def basemap(rows, nodes):
    city = json.loads((DATA/'osm.json').read_bytes())
    world = json.loads((DATA/'runtime/world.json').read_bytes())
    frame = Image.new('RGB', (W, H), '#e7e9df')
    d = ImageDraw.Draw(frame)
    for poly in city['forest']:
        d.polygon([project(s, -e) for e, s in poly], '#d1e1d2')
    for key, width, col in [('river', 26, '#b5d4e0'), ('stream', 6, '#b5d4e0'), ('rail', 4, '#89989f')]:
        d.line([project(s, -e) for e, s in city[key]], col, width, joint='curve')
    for j, (e, s, w, h, a, *_) in enumerate(city['B']):
        if j in city['X'] or j == 2381:
            continue
        d.polygon([project(s-sin(a)*x+cos(a)*y, -e-cos(a)*x-sin(a)*y)
                   for x, y in [(-w/2, -h/2), (w/2, -h/2), (w/2, h/2), (-w/2, h/2)]], '#c9cdc5')
    for width, col in [(7, '#c2c7bf'), (4, '#fffefa')]:
        for road in world['roads']:
            d.line([project(x*.01, y*.01) for x, y in road], col, width, joint='curve')
    # Only the cropped B–D / 2–4 portion in this plate, not a claim of whole-city coverage.
    for j in range(1, 5):
        x, y = project(-1577.3+728.075*j, 1972.4-890.2*j)
        for u in range(0, W, 15):
            d.line((u, y, u+7, y), '#849497', 1)
        for v in range(0, H, 15):
            d.line((x, v, x, v+7), '#849497', 1)
    for row in rows:
        k = row['id']
        path = nodes[k]
        check(len(path) == int(row['vertices']) and
              dist(tuple(sum(v)/len(path) for v in zip(*path)),
                   (float(row['x_south_m']), float(row['y_west_m']))) < .00001, 'source anchor '+k)
        if len(path) > 1:
            if row['shape'] == 'контур':
                path = path+[path[0]]
            d.line([project(*p) for p in path], '#859399', 2, joint='curve')
    coords = {r['id']: project(r['x_south_m'], r['y_west_m']) for r in rows}
    labels, leaders = place(coords)
    for a, b in leaders:
        d.line((a, b), 'white', 5)
        d.line((a, b), INK, 2)
        disk(d, a, 5, INK, 'white', 1)
    for row in rows:
        k = row['id']
        number(d, labels[k], k, COLORS[row['category']], RADIUS)
    for x, y in labels.values():
        check(not (x < 115 and y < 154 or x < 315 and y > H-105), 'legend overlap')
    d.rounded_rectangle((20, 18, 86, 120), radius=10, fill='white')
    text(d, 53, 43, 'С', 21, INK, True, 'mm')
    d.polygon([(53, 61), (36, 104), (53, 93), (70, 104)], INK)
    d.rounded_rectangle((20, H-75, 284, H-15), radius=10, fill='white')
    d.line([(38, H-52), (38, H-40), (38+round(200*SCALE), H-40), (38+round(200*SCALE), H-52)], INK, 3)
    text(d, 200, H-46, '200 м', 20, INK, True)
    d.rectangle((0, 0, W-1, H-1), outline='#c6ccc7', width=2)
    print(len(labels), 'non-overlapping markers,', len(leaders), 'leader lines')
    return frame


def legend(draw, rows, x, y):
    desc = {'стены': 'стены', 'центр': 'центр', 'граница': 'контур',
            'вывеска': 'вывеска', 'маркер': 'маркер', 'проверить': '—'}
    for col in (0, 1):
        left, top = x+col*550, y
        for category in list(GROUPS)[col*4:col*4+4]:
            tint = COLORS[category]
            text(draw, left, top+18, category, 22, tint, True, limit=(left-1, left+535))
            draw.line((left, top+39, left+520, top+39), '#d9deda', 2)
            top += 62
            for row in (row for row in rows if row['category'] == category):
                number(draw, (left+15, top), row['id'], tint, 15)
                text(draw, left+40, top, row['label'], 20, limit=(left+38, left+392))
                text(draw, left+414, top, row['cell'], 16, MUTED, True, 'mm')
                text(draw, left+520, top, desc[row['evidence']], 17, MUTED, False, 'rm', (left+435, left+522))
                top += 37
            top += 4
        check(top <= y+H+5, 'legend too high')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('directory', type=Path)
    out = parser.parse_args().directory
    with (out/'Places.csv').open(encoding='utf-8') as f:
        rows = list(csv.DictReader(f))
    check([r['source'] for r in rows] == [s.key for group in GROUPS.values() for s in group],
          'refresh places before mapping')
    nodes = defaultdict(list)
    with (out/'PlaceNodes.csv').open(encoding='utf-8') as f:
        for row in csv.DictReader(f):
            if row['role'] == 'primary':
                nodes[row['id']].append((float(row['x_south_m']), float(row['y_west_m'])))
    frame = basemap(rows, nodes)
    sheet = Image.new('RGB', (2820, 1420), PAPER)
    d = ImageDraw.Draw(sheet)
    text(d, 32, 52, 'Харовск', 51, INK, True)
    text(d, 352, 56, f'{len(rows)} ориентира для детализации', 33, INK)
    text(d, 2788, 54, 'ПОСАДКА 35    /    КАРТА ПРОВЕРКИ    /    UE 5.6', 21, MUTED, True, 'rm')
    text(d, 32, 109, 'Линия от номера ведёт к точке привязки. Пунктир показывает границы ячеек городской сетки проекта.', 21, MUTED)
    text(d, 1722, 109, 'Номер, краткое название, ячейка и подтверждение в данных игры', 21, MUTED)
    sheet.paste(frame, (32, 146))
    legend(d, rows, 1722, 146)
    d.line((32, 1244, 2788, 1244), '#bdc7c9', 2)
    text(d, 32, 1276, 'Что проверено', 23, INK, True)
    text(d, 270, 1276, 'Стены — четыре стороны здания в исходном P35M. Центр — положение вокзала или паровоза. Контур — внешняя граница поля.', 21)
    text(d, 32, 1316, 'Вывеска и маркер подтверждают только игровые обозначения. Прочерк означает, что связь с геометрией игры ещё нужно проверить.', 21, MUTED)
    text(d, 32, 1352, 'Знак вопроса у «Мира» и музея относится к назначению здания. Граница сквера у паровоза неизвестна. Номера отражают категории, посещаемость не оценивалась.', 21, MUTED)
    text(d, 32, 1392, '© Участники OpenStreetMap · ODbL 1.0 · openstreetmap.org/copyright   /   k.osm и экспорт проекта · даты, версии и ссылки в Places.csv и PlaceNodes.csv', 19, MUTED)
    text(d, 2788, 1392, 'Фрагмент карты · без полевой проверки', 19, MUTED, True, 'rm')
    sheet.save(out/'Places.png')


if __name__ == '__main__':
    main()
