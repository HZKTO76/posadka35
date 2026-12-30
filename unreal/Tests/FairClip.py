"""Контрольный монтаж с ходом машины по рассчитанным траекториям, вне UE."""
import csv
from functools import lru_cache
from pathlib import Path
import subprocess
import sys
from xml.etree import ElementTree as ET

from PIL import Image, ImageDraw, ImageFont

root = Path(sys.argv[1])
ink, white, green, gold = '#0c1b27', '#eaf2fa', '#67f1ca', '#ffbf58'
width, height = 1152, 648
chart = Image.new('RGB', (width, height), '#152735')
g = ImageDraw.Draw(chart)


@lru_cache
def face(n):
    return ImageFont.truetype('DejaVuSans-Bold.ttf', n)


def tag(draw, x, y, msg, color=white, size=26, anchor='lm'):
    draw.text((x, y), msg, font=face(size), fill=color, anchor=anchor)


def rows(name):
    with (root / ('fair-' + name + '.csv')).open(encoding='utf-8', newline='') as file:
        yield from csv.DictReader(file)


for stroke in ET.parse(root/'fair-road.svg').iter('{http://www.w3.org/2000/svg}polyline'):
    if stroke.get('stroke') == '#324958':
        poly = [tuple(map(float, xy.split(','))) for xy in stroke.get('points').split()]
        g.line([(x+16, y+22) for x, y in poly], '#304758', 2)

runs = {k: [] for k in ('Fair', 'Cash', 'Ward')}
for row in rows('path'):
    x, y = float(row['x_m']), float(row['y_m'])
    runs[row['leg']].append((100+.35*(1804-y), 211+.35*(515+x)))
for seg in ('Fair', 'Ward'):
    g.line(runs[seg], '#708390', 6)
for seg, msg, index, dy in [('Fair', '«Старлет»', 0, -42), ('Fair', 'Ярмарка', -1, 45), ('Ward', 'ЦРБ', -1, -48)]:
    x, y = runs[seg][index]
    g.ellipse((x-11, y-11, x+11, y+11), gold)
    tag(g, x, y+dy, msg, white, 26, 'mm')

steps = {int(r['tick']): r for r in rows('clip')}
photos = [Image.open(root / ('Fair-' + name + '.jpg')).resize((width, 482))
          for name in ('wide', 'close')]


def frame(tick):
    t = tick/120
    row = steps.get(tick)
    scene = row and int(row['phase']) < 9
    base = chart.copy()
    pen = ImageDraw.Draw(base)
    if scene:
        base.paste(photos[int(row['shot'])], (0, 83))
        pen.rectangle((0, 555, width, height), ink)
        phase = int(row['phase'])
        text = {3: 'У кассы ранен человек. Забрать деньги или помочь ему?',
                4: '3    Позвать Вики и разделиться', 5: '1    Вики берёт сумку. Друзья везут кассира.',
                6: 'Царёв даёт два коротких сигнала', 8: 'Кассира пристегнули. За рулём Утюг.'}[phase]
        if phase == 6:
            if int(row['lit']):
                text = 'E    Перехватить носилки'
            pen.rectangle((776, 572, 1112, 614), '#3c5866')
            pen.rectangle((1015, 572, 1112, 614), green)
            x = 776 + 336 * float(row['progress'])
            pen.rectangle((x-5, 566, x+5, 620), white)
    else:
        first = t < 3
        if not first:
            pen.line(runs['Fair'], gold, 6)
        text = 'Утюг и Царёв едут к ярмарке' if first else 'Кассир в Читырке. Вики везёт выручку.'
        if t >= 13:
            text = 'Друзья у ЦРБ. При плавной езде кассир отдаёт ключ.'
        for key, u, color in ([('Fair', t/3, gold)] if first else
                              [('Ward', (t-10)/3, green), ('Cash', (t-10)/1.8, gold)]):
            run = runs[key]
            n = int((len(run)-1)*min(1., max(0., u)))
            x, y = run[n]
            if n:
                pen.line(run[:n+1], color, 7)
            pen.ellipse((x-16, y-16, x+16, y+16), color, white, 4)
        tag(pen, 34, 479, 'Траектории по геометрии проекта, время пути сжато', white, 23)
        tag(pen, 34, 519, '© участники OpenStreetMap   ·   ODbL 1.0', '#92acbd', 21)
    pen.rectangle((0, 0, width, 82), ink)
    if not scene:
        pen.rectangle((0, 555, width, height), ink)
    tag(pen, 34, 40, '31    /    КАССА НА КОЛЁСАХ', green, 31)
    tag(pen, 1115, 40, 'Blender + C++    /    вне UE', white, 25, 'rm')
    tag(pen, 35, 598, text, gold if scene and phase == 6 else white, 29)
    return base.resize((576, 324), Image.Resampling.LANCZOS)


args = ['ffmpeg', '-v', 'error', '-y', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-s', '576x324',
        '-framerate', '12', '-i', 'pipe:0', '-f', 's16le', '-ar', '48000', '-ac', '2',
        '-i', 'fair.s16', '-c:v', 'libx264', '-crf', '25', '-pix_fmt', 'yuv420p', '-threads', '2',
        '-c:a', 'aac', '-b:a', '48k', '-movflags', '+faststart', 'Fair.mp4']
with subprocess.Popen(args, cwd=root, stdin=subprocess.PIPE) as encoder:
    for i in range(0, 16*120, 10):
        encoder.stdin.write(frame(i).tobytes())
if encoder.returncode:
    raise subprocess.CalledProcessError(encoder.returncode, args)
subprocess.run(['ffmpeg', '-v', 'error', '-xerror', '-i', 'Fair.mp4', '-f', 'null', '-'], cwd=root, check=True)
