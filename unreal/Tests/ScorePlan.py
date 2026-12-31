"""Схема выезда из №65 к боксу №49 по результатам ScoreRoad.py."""
import argparse
import csv
import json
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont
from ScoreRoad import path, route


def chart(data, out):
    world = json.loads((data/'runtime/world.json').read_bytes())
    roads = [np.array(r)*.01 for r in world['roads']]
    xy, fw, s, _, _, _, gear = path(route(roads))
    switch, = np.flatnonzero(np.diff(gear))+1
    with (out/'score-stops.csv').open(encoding='utf-8-sig') as f:
        stops = list(csv.DictReader(f))
    with (out/'score-road.csv').open(encoding='utf-8-sig') as f:
        runs = list(csv.DictReader(f))
    assert [int(row['hz']) for row in runs] == [30,60,120]
    assert [row['point'] for row in stops] == ['park','shift','edge','anton']
    ids = [np.argmin(abs(s-float(row['arc_m']))) for row in stops]
    assert ids[:2]==[0,switch] and ids[-1]==len(s)-1
    for i,row in zip(ids,stops):
        assert np.allclose(xy[i],[float(row[k]) for k in ('x_m','y_m')],atol=1.e-6,rtol=0.)
    edge = ids[2]
    bg, road, ink, dim = '#0b141e','#344a5c','#f3f7f7','#b5c6d2'
    mint, gold, ochre = '#79f0c3','#ffc36d','#f8a88b'
    page = Image.new('RGB',(992,703),bg)
    fonts = {}
    def label(img, x, y, msg, color=ink, size=15, bold=False, align='la'):
        if (bold,size) not in fonts:
            fonts[bold,size] = ImageFont.truetype('DejaVuSans'+('-Bold' if bold else '')+'.ttf',size)
        d = ImageDraw.Draw(img)
        font = fonts[bold,size]
        x1,y1,x2,y2 = d.textbbox((x,y),msg,font,anchor=align)
        assert x1>0 and y1>0 and x2<img.width and y2<img.height, msg
        d.text((x,y),msg,color,font,anchor=align,stroke_width=2,stroke_fill=bg)

    def number(val):
        return f'{val:.2f}'.replace('.',',')

    def panel(size, center, scale, zoom=False):
        img = Image.new('RGB',size,'#172635')
        d = ImageDraw.Draw(img)
        def pix(p):
            return tuple(np.rint((p[:2]-center)[::-1]*[-scale,scale]+np.array(size)*.5).astype(int))
        for r in roads:
            if len(r)>1:
                d.line([pix(p) for p in r],road,3 if not zoom else 62)
        for a,b,col in [(switch,edge,mint),(0,switch,gold),(edge,len(s)-1,ochre)]:
            seg = [pix(p) for p in xy[a:b+1] if not zoom or np.linalg.norm(p-center)<30]
            if len(seg)>1:
                d.line(seg,bg,9)
                d.line(seg,col,4)
        def dot(i, color):
            x,y = pix(xy[i])
            d.ellipse((x-6,y-6,x+6,y+6),color,bg,2)
            return x,y
        if zoom:
            x,y = dot(0,gold)
            label(img,x+12,y-7,'Стоянка',gold,14,True)
            x,y = dot(switch,ink)
            label(img,x-11,y-6,'Смена передачи',ink,14,True,'ra')
            x,y = pix(xy[switch+31])
            label(img,x+13,y-5,'К дороге',mint,14,True)
        else:
            x,y = dot(0,gold)
            label(img,x-10,y-11,'Мост',gold,16,True,'ra')
            x,y = dot(-1,ochre)
            label(img,x+12,y-7,'Бокс Антона',ochre,16,True)
            for i in (1300,3400,5100,7400):
                f = fw[i]
                n = np.array([-f[1],f[0]])
                d.polygon([pix(xy[i]+offset) for offset in (20*f, -12*f+11*n, -12*f-11*n)],mint,bg)
        length = 2 if zoom else 100
        y = size[1]-16
        d.line((16,y,16+length*scale,y),dim,2)
        label(img,16,y-21,f'{length} м',dim,13)
        return img

    label(page,22,15,'66    /    Старые счёты',ink,24,True)
    label(page,966,21,'Кубена   →   Каменная     ·     ВАЗ-2114',dim,17,False,'ra')
    page.paste(panel((548,550),(xy.min(axis=0)+xy.max(axis=0))/2,.51),(22,68))
    label(page,596,68,'Выезд от моста',ink,19,True)
    label(page,963,72,f'{number(s[switch])} м назад',gold,15,True,'ra')
    page.paste(panel((374,205),xy[switch]+[3.8,.65],15,True),(595,105))
    label(page,596,326,f'Весь путь     {number(s[-1])} м',mint,18,True)
    label(page,596,358,f'Съезд у бокса     {number(s[-1]-s[edge])} м',ochre,16)
    label(page,596,414,'Перепад высоты под колесом',ink,18,True)
    label(page,596,446,'Максимум за один кадр',dim)
    for i,row in enumerate(runs):
        y = 486+42*i
        value = max(float(row[k+'_mm']) for k in ('fl','fr','rl','rr'))
        label(page,596,y,f"{row['hz']} Гц",ink,15,True)
        ImageDraw.Draw(page).rectangle((668,y+4,668+4*value,y+14),gold)
        label(page,963,y,number(value)+' мм',gold,15,True,'ra')
    label(page,22,638,'Вне UE     /     Кинематический расчёт по world.json и сеткам P35M. Без трафика и работы подвески.',dim)
    label(page,22,669,'Дороги © участники OpenStreetMap, ODbL 1.0     ·     Tests/ScoreRoad.py',dim,13)
    page.save(out/'ScorePlan.png',optimize=True)


if __name__=='__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('data',type=Path)
    cli.add_argument('out',type=Path)
    args = cli.parse_args()
    chart(args.data,args.out)
