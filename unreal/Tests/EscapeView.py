"""Карта двух проездов №58 из EscapeChase и EscapeRoad. Нужны Pillow, DejaVu Sans и ffmpeg."""
from collections import defaultdict
from functools import lru_cache
from pathlib import Path
import argparse
import bisect
import csv
import subprocess
from PIL import Image, ImageDraw, ImageFont

INK, MAP, ROAD = '#0e1824', '#142432', '#374b59'
PAPER, DULL, RED = '#f6f3e9', '#acc0ce', '#ff6c65'
GOLD, MINT = '#ffc274', '#5ce5c0'
W, H, TOP, BOTTOM = 960, 640, 90, 515


def read(path):
    with path.open(encoding='utf-8') as f:
        return list(csv.DictReader(f))


def at(x, y):
    # UE X направлен к югу, Y к западу.
    return round(690 - .72 * float(y)), round(320 + .72 * float(x))


def xy(row):
    return at(row['x_m'], row['y_m'])


@lru_cache(None)
def font(size, bold=False):
    return ImageFont.truetype('DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf', size)


def note(d, p, text, size=16, color=PAPER, bold=False, anchor='lm', halo=0):
    d.text(p, text, font=font(size, bold), fill=color, anchor=anchor,
           stroke_width=halo, stroke_fill=INK)


def mark(d, p, r, color, border=INK):
    x, y = p
    d.ellipse((x-r, y-r, x+r, y+r), fill=color, outline=border, width=2)


def base(folder):
    groups = defaultdict(list)
    for r in read(folder/'escape-map.csv'):
        groups[r['kind'], r['id']].append(xy(r))
    im = Image.new('RGB', (W, H), MAP)
    d = ImageDraw.Draw(im)
    for (kind, _), pts in groups.items():
        if kind == 'house':
            d.polygon(pts, fill='#263947', outline='#304555')
        if kind == 'road':
            d.line(pts, ROAD, width=4)
    d.rectangle((0, 0, W, TOP), INK)
    d.rectangle((0, BOTTOM, W, H), INK)
    note(d, (30, 28), 'ПОСАДКА 35    /    ХАРОВСК    +    №58', 15, MINT, True)
    note(d, (30, 60), 'Город слышит', 28, PAPER, True)
    note(d, (930, 28), 'ТЕЛЕМЕТРИЯ C++    /    ВНЕ UE', 15, DULL, True, 'rm')
    d.line([(32, 483), (104, 483)], DULL, 2)
    note(d, (32, 463), '100 м', 14, DULL, halo=2)
    note(d, (905, 128), 'С', 17, DULL, True, 'mm', 2)
    d.polygon([(905, 144), (898, 169), (905, 162), (912, 169)], fill=DULL)
    note(d, (30, 617), 'Заданное движение Читырки   /   ДПС и поток из проекта   /   © участники OpenStreetMap, ODbL 1.0',
         14, DULL)
    return im


def labels(d, rides):
    for i, route in enumerate(rides):
        p = xy(next(r for r in route if r['driver'] == 'utug'))
        x, y = p
        color = (MINT, GOLD)[i]
        mark(d, p, 7, color)
        note(d, (x+13, y+5), ('Ленина', 'Калинина')[i], 17, color, True, halo=2)
    for row, name in [(rides[0][0], 'Банк'), (rides[0][-1], 'Рома')]:
        p = xy(row)
        mark(d, p, 7, PAPER)
        note(d, (p[0]+13, p[1]-3), name, 17, PAPER, True, halo=2)


def still(folder, background, stats):
    rides = [read(folder/f'escape-chase-{i}.csv') for i in (1, 2)]
    im = background.copy()
    d = ImageDraw.Draw(im)
    note(d, (930, 60), 'Сухо   /   60 Гц   /   Сторож дал показания', 18, PAPER, anchor='rm')
    for i, ride in enumerate(rides):
        line = [xy(r) for r in ride]
        d.line(line, INK, 8)
        d.line(line, (MINT, GOLD)[i], 4)
        stat = stats[i+1, 1]
        note(d, (30, 540+i*35), ('01   Ленина', '02   Калинина')[i], 18, (MINT, GOLD)[i], True)
        for x, title, field in [(242, 'Розыск снят', 'clear_s'), (480, 'Передача руля', 'swap_s'), (745, 'У Ромы', 'finish_s')]:
            note(d, (x, 540+i*35), title+'   '+format(float(stat[field]), '.2f').replace('.', ',')+' с', 16)
    # Общая часть не должна принять цвет последнего отрисованного пути.
    common = set(xy(r) for r in rides[0])
    path = [xy(r) for r in rides[1]]
    for a, b in zip(path, path[1:]):
        if any((a[0]+i, a[1]+j) in common for i in range(-2, 3) for j in range(-2, 3)):
            d.line((a,b), PAPER, 4)
    note(d, (35, 125), '━  Общий участок', 16, PAPER, True, halo=2)
    labels(d, rides)
    im.save(folder/'EscapeMap.jpg', quality=89, subsampling=0, optimize=True)


def movie(folder, background, stat):
    ride = read(folder/'escape-chase-2-fast.csv')
    times = [float(r['time_s']) for r in ride]
    track = [xy(r) for r in ride]
    base_frame = background.copy()
    bd = ImageDraw.Draw(base_frame)
    note(bd, (930, 60), 'Калинина   /   Сухо   /   60 Гц   /   Темп водителя ×2', 17, PAPER, anchor='rm')
    bd.line(track, '#62828e', 3)
    for idx, name in [(0, 'Банк'), (next(i for i, r in enumerate(ride) if r['driver']=='utug'), 'Обмен'), (-1, 'Рома')]:
        x, y = track[idx]
        note(bd, (x+13, y-6), name, 16, PAPER, True, halo=2)
        mark(bd, (x, y), 6, PAPER)
    note(bd, (30, 544), 'Розыск', 17, DULL)
    note(bd, (790, 545), '●  ДПС', 16, RED, anchor='rm')
    note(bd, (930, 545), '●  У сторожа', 16, GOLD, anchor='rm')
    fps, frames = 10, 210
    with subprocess.Popen(['ffmpeg', '-y', '-v', 'error', '-f', 'rawvideo', '-pixel_format', 'rgb24',
                           '-video_size', f'{W}x{H}', '-r', str(fps), '-i', '-', '-an', '-c:v', 'libx264',
                           '-threads', '2', '-crf', '23', '-preset', 'medium', '-pix_fmt', 'yuv420p',
                           '-movflags', '+faststart', str(folder/'Escape.mp4')], stdin=subprocess.PIPE) as proc:
        for frame in range(frames):
            # Задерживаемся в точке смены водителя и ускоряем свободную дорогу.
            t = min(times[-1], frame*.48 if frame<70 else
                    33.6+(frame-70)*.16 if frame<103 else 38.88+(frame-103)*.8)
            k = bisect.bisect_right(times, t)-1
            r = ride[k]
            im = base_frame.copy()
            d = ImageDraw.Draw(im)
            if k:
                d.line(track[:k+1], MINT, 4)
            for i in range(5):
                a, b = f'u{i}_x', f'u{i}_y'
                if not r[a]:
                    continue
                q = [at(e[a], e[b]) for e in ride[max(0, k-10):k+1] if e[a]]
                if len(q)>1:
                    d.line(q, '#a75b59', 2)
                mark(d, q[-1], 7, GOLD if i==1 else RED)
            mark(d, track[k], 9, MINT, PAPER)
            n = int(r['stars'])
            for i in range(5):
                mark(d, (125+20*i, 545), 8, RED if i<n else ROAD)
            state = ('У Ромы' if t>=times[-1] else 'Погоня окончена' if not n else
                     'ДПС видит Читырку' if r['in_sight']=='1' else 'Поиск по кварталам')
            if abs(t-float(stat['swap_s']))<1.9:
                state = 'Руль перешёл к Утюгу' if r['driver']=='utug' else 'Остановка во дворе'
            note(d, (242, 545), state, 17, PAPER, True)
            note(d, (30, 579), 'За рулём   /   '+('Царёв' if r['driver']=='tsarev' else 'Утюг'), 18, MINT, True)
            note(d, (930, 579), f'{times[k]:.1f} с'.replace('.', ','), 18, PAPER, True, 'rm')
            d.line([(340, 580), (820, 580)], ROAD, 4)
            d.line([(340, 580), (340+480*t/times[-1], 580)], MINT, 4)
            proc.stdin.write(im.tobytes())
        proc.stdin.close()
        assert proc.wait()==0


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('folder', type=Path)
    parser.add_argument('--movie', action='store_true')
    args = parser.parse_args()
    rows = read(args.folder/'escape-chase.csv')
    stats = {(int(r['route']), int(r['factor'])): r for r in rows
             if (r['hz'], r['wet'], r['help'])==('60', '0', '1')}
    background = base(args.folder)
    still(args.folder, background, stats)
    if args.movie:
        movie(args.folder, background, stats[2, 2])
