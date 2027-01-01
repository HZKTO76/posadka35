"""№81. Запись телеметрии C++ на карте в координатах UE. Вызов после LinePatrol."""
import csv
from bisect import bisect_right
from functools import lru_cache
from itertools import groupby
import math
from pathlib import Path
import subprocess
import sys

from PIL import Image, ImageDraw, ImageFont

W, H = 704, 396
S = 2
INK, MAP, ROAD, BRICK = '#0b1621', '#142330', '#43596a', '#25394a'
TEXT, DIM, SUN, GREEN, RED, BLUE = '#f1f3ee', '#acbdcd', '#ffcc78', '#58eac4', '#ff6857', '#85bfff'


def rows(f):
    with f.open(encoding='utf-8') as src:
        return list(csv.DictReader(src))


def px(x, y):
    # Север вверху. X в метрах на юг, Y на запад.
    return round(S*(65+1.22*(-y-1030))), round(S*(232+x*1.22))


def xy(row):
    return px(float(row['x_m']), float(row['y_m']))


@lru_cache(None)
def font(size, bold=False):
    return ImageFont.truetype('DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf', S*size)


def text(pen, x, y, line, color=TEXT, size=14, bold=False, anchor='lm'):
    pen.text((x*S, y*S), line, fill=color, anchor=anchor, font=font(size, bold))


def circle(pen, point, radius, color):
    x, y = point
    r = int(radius*S)
    pen.ellipse((x-r, y-r, x+r, y+r), fill=color)


def movie(folder):
    base = Image.new('RGB', (W*S, H*S), MAP)
    pen = ImageDraw.Draw(base)
    data = rows(folder/'line-patrol-1-2.csv')
    clock = [float(a['time_s']) for a in data]
    case, = [r for r in rows(folder/'line-patrol.csv') if
             (r['route'], r['start_stars'], r['hz'], r['wet'], r['comparison']) == ('1','2','60','0','0')]
    assert case['status']=='clear' and case['wheel_mask']=='0' and case['overlap_frames']=='0'
    start, gate, finish = [float(case[k]) for k in ('turn_s','gate_s','end_s')]
    assert abs(finish-clock[-1]) < .001
    for (kind, _), path in groupby(rows(folder/'line-map.csv'), key=lambda a: (a['kind'], a['id'])):
        points = list(map(xy, path))
        if kind == 'house':
            pen.polygon(points, fill=BRICK, outline='#324453')
        elif len(points)>1:
            pen.line(points, fill=ROAD, width=4*S, joint='curve')
    trail = list(map(xy, data))
    pen.line(trail, fill='#487a76', width=S*4, joint='curve')
    g = trail[clock.index(gate)]
    circle(pen, g, 8, SUN)
    circle(pen, g, 5, INK)
    circle(pen, trail[-1], 8, GREEN)
    circle(pen, trail[-1], 5, INK)
    text(pen, 669, 93, 'С', DIM, 12, True)
    pen.polygon([(673*S,103*S),(668*S,116*S),(673*S,113*S),(678*S,116*S)], fill=DIM)
    text(pen, 589, 93, 'Молодёжная', TEXT, 12, True, 'rm')
    text(pen, 254, 314, 'Энергетиков', DIM, 13, True)
    text(pen, 475, 310, 'Пост №3', SUN, 12, True, 'rm')
    pen.rectangle([0,0,W*S,71*S],fill=INK)
    text(pen, 18, 18, '№81    /    ДО ГРАНИЦЫ РАЙОНА', GREEN, 13, True)
    text(pen, 18, 47, 'Объездная со снимком приказа', TEXT, 21, True)
    text(pen, 686, 17, 'Телеметрия C++   /   вне UE', DIM, 13, True, 'rm')
    text(pen, 686, 46, 'ВАЗ-2114   ·   сухо   ·   60 Гц   ·   ×8', TEXT, 13, False, 'rm')
    pen.rectangle([0,72*S,340*S,105*S],fill=INK)
    for x, label, tint in [(23,'Читырка',GREEN),(130,'ДПС',BLUE),(205,'Шипы',RED)]:
        circle(pen, (x*S,88*S), 5,tint)
        text(pen,x+11,88,label,tint,13,True)
    text(pen, 24, 144, 'Уровень розыска', DIM, 13)
    text(pen, 24, 263, '100 м', DIM, 11)
    pen.line((24*S,275*S,146*S,275*S),fill=DIM,width=S)
    for x in (24,146):
        pen.line((x*S,271*S,x*S,279*S),fill=DIM,width=S)
    pen.rectangle([0,348*S,W*S,H*S],fill=INK)
    text(pen, 684,382,'© участники OpenStreetMap   ·   ODbL',DIM,10,False,'rm')
    text(pen, 20,382,'Расчёт патрулей на заданном пути',DIM,11)
    total = math.ceil((finish-start+2)*2.5)+26
    movie_file = folder/'Line.mp4'
    with subprocess.Popen(['ffmpeg','-loglevel','error','-y','-f','rawvideo','-pix_fmt','rgb24',
                           '-s',f'{W}x{H}','-r','20','-i','pipe:0','-an','-c:v','libx264','-threads','3',
                           '-crf','22','-pix_fmt','yuv420p','-movflags','+faststart',str(movie_file)],
                          stdin=subprocess.PIPE) as enc:
        for j in range(total):
            t = min(finish,start-2+j*.4)
            i = bisect_right(clock,t)-1
            r = data[i]
            screen = base.copy()
            draw = ImageDraw.Draw(screen)
            stars = int(r['stars'])
            elapsed = float(r['lost_s'])
            state, tint = ('Уход от ДПС',TEXT) if t<start else (
                ('Розыск снят',GREEN) if not stars else (
                ('В поле зрения',RED) if int(r['in_sight']) else ('Идёт поиск',SUN)))
            for k in range(5):
                x = 31+27*k
                draw.rounded_rectangle((S*(x-7),S*159,S*(x+12),S*166),radius=3*S,fill=SUN if k<stars else ROAD)
            text(draw,23,189,state,tint,18,True)
            if elapsed>0:
                text(draw,24,216,f'Без контакта   {elapsed:.1f} с'.replace('.',','),TEXT)
            else:
                text(draw,24,216,f'{max(0,round(float(r["kmh"])))} км/ч',TEXT)
            draw.line(trail[:i+1], fill=GREEN, width=4*S, joint='curve')
            if r['block_x'] and float(r['reach'])>0.:
                bx, by = px(float(r['block_x']), float(r['block_y']))
                for d in range(-2,3):
                    draw.line((bx+(3*d-1)*S,by-5*S,bx+(3*d+1)*S,by+5*S),fill=RED,width=2*S)
            # При отзыве патруль может продолжать ехать без маячков.
            for k in range(stars):
                if not r[f'u{k}_x']:
                    continue
                p = px(float(r[f'u{k}_x']),float(r[f'u{k}_y']))
                circle(draw,p,6,INK);circle(draw,p,4,BLUE)
            circle(draw,trail[i],8,INK);circle(draw,trail[i],5,GREEN)
            # Обрезаем точки ушедших за границу карты экипажей до титров.
            screen.paste(base.crop((0,348*S,W*S,H*S)),(0,348*S))
            screen.paste(base.crop((0,0,W*S,72*S)),(0,0))
            if t<start:
                msg='Впереди развилка'
            elif t<gate:
                msg='По приказу успеваем до закрытия'
            elif not stars:
                msg='На стоянке. Утюг проверяет зеркало'
            elif int(r['in_sight']):
                msg='Пост позади. Поворот перед шипами'
            else:
                msg='За поворотом патрули потеряли Читырку'
            text(draw,20,363,msg,TEXT,15,True)
            text(draw,684,363,f'{t:.1f} с'.replace('.',','),GREEN,16,True,'rm')
            enc.stdin.write(screen.resize((W,H),Image.Resampling.LANCZOS).tobytes())
        enc.stdin.close()
        assert enc.wait()==0
    print(movie_file.stat().st_size,'bytes /',total,'frames')


if __name__=='__main__':
    movie(Path(sys.argv[1]))
