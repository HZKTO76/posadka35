"""План поворота на исходных мешах P35M по двум замерам TrafficCorners.cpp.
Из unreal/ после RestoreData, Pillow с DejaVu Sans
python3 -B Tests/TrafficCornerPlot.py BeforeTrace.csv Before60.csv AfterTrace.csv After60.csv Corner.png
Вместо итогов для всей серии можно передать stdout одного запуска для 5 1394.5.
© Участники OpenStreetMap, ODbL 1.0.
"""
import argparse
import csv
import json
import math
from pathlib import Path
import struct

from PIL import Image, ImageDraw, ImageFont

from KharovskPoints import sections
from KharovskReference import DATA

BRIGHT = '#eaf2f8'
SOFT = '#c5d4df'
MINT = '#7cf4ce'
SALMON = '#ff947c'
LANE = '#f3f4ff'
OTHER = '#f6d187'
ROAD = {63: '#536674', 75: '#906c50'}
ZOOM = 2
BW, BH = 848, 640
PX = 24.5
W, H = 1780, 1190


def fmt(value, places=1):
    return f'{value:.{places}f}'.replace('.', ',')


def px(x, y):
    return (round(x*ZOOM), round(y*ZOOM))


def label(pen, x, y, text, size=24, color=BRIGHT, bold=False, anchor='lm'):
    font = ImageFont.truetype('DejaVuSans'+('-Bold' if bold else '')+'.ttf', size*ZOOM)
    pen.text(px(x,y),text,font=font,anchor=anchor,fill=color)


def plot(x, y):
    return px(BW*.5-(y-317.5)*PX, BH*.5+(x-49.5)*PX)


def lane_points(selected=(4,5)):
    # Format and order as in PosadkaTraffic::Decode. Keep every vertex of
    # both complete lines. No spline, curve fit or rendered road markings.
    lanes = {}
    with (DATA/'runtime/traffic.bin').open('rb') as src:
        if struct.unpack('<4sII',src.read(12)) != (b'P35T',1,10):
            raise ValueError('expected stock traffic.bin')
        for i in range(10):
            n, loop = struct.unpack('<II',src.read(8))
            pts = list(struct.iter_unpack('<ff12x',src.read(n*20)))
            if i in selected:
                if loop:
                    raise ValueError('paired open routes required')
                lanes[i] = pts
    return lanes


def scene():
    world = json.loads((DATA/'runtime/world.json').read_bytes())
    plan = Image.new('RGB',px(BW,BH),'#20313f')
    pen = ImageDraw.Draw(plan)
    # 5 m grid in UE coordinates. North up, east to the right.
    for n in range(35,65,5):
        pen.line([plot(n,338),plot(n,296)],fill='#304350',width=ZOOM)
    for n in range(300,340,5):
        pen.line([plot(34,n),plot(65,n)],fill='#304350',width=ZOOM)
    layers = {mi:[] for mi in ROAD}
    for tile in world['tiles']:
        cx,cy,_ = tile['center']
        if not tile['mesh'] or math.dist((cx*.01,cy*.01),(49.5,317.5)) > 290.:
            continue
        for _,mi,v,f in sections(tile):
            if mi in ROAD:
                for face in f:
                    tri = [plot(*v[i][:2]) for i in face]
                    if all(max(a)>=0 and min(a)<=lim*ZOOM for a,lim in zip(zip(*tri),(BW,BH))):
                        layers[mi].append(tri)
    for mi in (75,63):
        if not layers[mi]:
            raise ValueError('missing road data')
        for tri in layers[mi]:
            pen.polygon(tri,fill=ROAD[mi])
    for i,pts in lane_points().items():
        color = LANE if i==5 else OTHER
        screen = [plot(*p) for p in pts]
        pen.line(screen,fill=color,width=3*ZOOM,joint='curve')
        # Arrows aligned with the actual line, one at either side of the trace.
        for point in ((54.2,331.),(39.,310.)):
            k = min(range(1,len(pts)-1), key=lambda k:math.dist(point,pts[k]))
            x,y = screen[k]
            dx,dy = (v-u for u,v in zip(screen[k-1],screen[k+1]))
            c,s = dx/math.hypot(dx,dy),dy/math.hypot(dx,dy)
            pen.polygon([(x+ZOOM*(c*u-s*v),y+ZOOM*(s*u+c*v))
                         for u,v in ((13,0),(-11,8),(-11,-8))],fill=color)
    label(pen,25,36,'Север ↑',21,SOFT)
    a,b = px(26,86),px(26+5*PX,86)
    pen.line([a,b],fill=SOFT,width=3*ZOOM)
    label(pen,26+2.5*PX,66,'5 м',19,SOFT,False,'mm')
    return plan


def rows(path):
    with path.open(encoding='utf-8') as file:
        return [r for r in csv.DictReader(file) if
                (r['model'],r['wet'],r['start_ms'],r['near']) == ('18','1','8','1')]


def data(trace, totals):
    row, = [r for r in rows(totals) if int(r['path'])==5 and float(r['station_m'])==1394.5 and r['hz']=='60']
    points = [{k:float(v) for k,v in r.items()} for r in rows(trace)]
    if row['status']!='ok' or not points or abs(len(points)-int(row['samples'])/6.)>1.:
        raise ValueError('incomplete 60 Hz run')
    for p in points:
        if not 35.<p['x_m']<64. or not 299.<p['y_m']<336. or abs(p['side_m'])>float(row['max_error_m'])+.001:
            raise ValueError('wrong trace for these totals')
    return points, row


def vehicle(plan, trace, color):
    # Traffic safety envelope, NOT body dimensions. Show the measured yaw
    # and four nominal hubs of model 18 at the trace point nearest the apex.
    pen = ImageDraw.Draw(plan)
    points = [plot(r['x_m'],r['y_m']) for r in trace]
    pen.line(points,fill='#12212b',width=11*ZOOM,joint='curve')
    pen.line(points,fill=color,width=7*ZOOM,joint='curve')
    for x,y in points:
        pen.ellipse((x-3*ZOOM,y-3*ZOOM,x+3*ZOOM,y+3*ZOOM),fill='#142031')
    apex = min(trace,key=lambda r:abs(r['station_delta_m']))
    c,s = math.cos(apex['yaw_rad']), math.sin(apex['yaw_rad'])
    def local(u,v):
        return plot(apex['x_m']+c*u-s*v,apex['y_m']+s*u+c*v)
    box = [local(u,v) for u,v in ((2.34,.95),(2.34,-.95),(-2.34,-.95),(-2.34,.95))]
    pen.polygon(box,fill='#182734',outline=color,width=3*ZOOM)
    for u,y in ((1.165,.715),(-1.035,.70)):
        for v in (-y,y):
            x,b = local(u,v)
            pen.ellipse((x-4*ZOOM,b-4*ZOOM,x+4*ZOOM,b+4*ZOOM),fill=BRIGHT)
    pen.polygon([local(u,v) for u,v in ((.65,0.),(-.35,-.45),(-.35,.45))],fill=color)


def draw(before_trace, before, after_trace, after, out):
    runs = [data(before_trace,before),data(after_trace,after)]
    canvas = Image.new('RGB',px(W,H),'#0e1823')
    pen = ImageDraw.Draw(canvas)
    label(pen,32,51,'Нива ДПС на мокром повороте',44,bold=True)
    label(pen,W-32,51,'Харовск   /   расчёт вне UE',29,MINT,True,'rm')
    label(pen,32,111,'Маршрут 5   ·   пикет 1 394,5 м   /   Старт за 28 м со скоростью 28,8 км/ч   /   Движущаяся цель в 24 м впереди на старте',25,SOFT)
    base = scene()
    for i,((trace,row),color) in enumerate(zip(runs,(SALMON,MINT))):
        start = 32+i*(W-64-BW)
        label(pen,start,174,('ДО','ПОСЛЕ')[i],31,color,True)
        label(pen,start+BW,174,'Макс. отклонение от оси полосы   '+fmt(float(row['max_error_m']),2)+' м',26,BRIGHT,True,'rm')
        plan = base.copy()
        vehicle(plan,trace,color)
        canvas.paste(plan,px(start,210))
        label(pen,start,895,'Скорость у вершины',25,SOFT)
        label(pen,start+BW,895,fmt(float(row['apex_ms'])*3.6)+' км/ч',26,BRIGHT,True,'rm')
        label(pen,start,944,'Шагов со ступицей за пределами дороги',25,SOFT)
        label(pen,start+BW,944,row['off_wheel']+' из '+row['samples'],26,color,True,'rm')
    pen.line([px(32,987),px(W-32,987)],fill='#344955',width=2*ZOOM)
    label(pen,32,1028,'Белая линия — своя полоса, жёлтая — встречная. Точки — центр машины каждые 0,1 с. Контур — габарит трафика.',24)
    label(pen,32,1085,'Асфальт MI63 и грунт MI75 по треугольникам P35M в плане. Измерения в пределах 12 м по обе стороны вершины, 60 Гц.',24,SOFT)
    label(pen,32,1144,'traffic.bin   /   C++ Chase::Advance   /   Без коллизий сцены и подвески',23,SOFT)
    label(pen,W-32,1144,'© Участники OpenStreetMap   ·   ODbL 1.0',22,SOFT,False,'rm')
    canvas.resize((W,H),Image.Resampling.LANCZOS).save(out)


if __name__=='__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('before_trace','before','after_trace','after','out'):
        cli.add_argument(key,type=Path)
    draw(**vars(cli.parse_args()))
