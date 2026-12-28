"""Top-down P35M and 10 Hz telemetry from NorthDrive.
From unreal/ run python -B Tests/NorthPlot.py BeforeDir AfterDir DriveDir
Requires Pillow and DejaVu Sans. © OpenStreetMap contributors, ODbL 1.0.
"""
import argparse
import csv
import json
import math
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

from KharovskPoints import sections
from KharovskReference import DATA

WHITE = '#e7edf3'
SUB = '#bbcbdc'
CYAN = '#75ecd1'
GOLD = '#ffb975'


def records(file):
    with file.open(encoding='utf-8') as src:
        return [{k:float(v) for k,v in r.items()} for r in csv.DictReader(src)]


def draw(before, after, out):
    trace = records(out/'Trace.csv')
    runs = records(out/'Drive.csv')
    if len(runs)!=96 or not all(r['contact_mask']==15 for r in trace):
        raise ValueError('review traces')
    world = json.loads((DATA/'runtime/world.json').read_bytes())
    tile, = [t for t in world['tiles'] if t['mesh']=='city_96']
    w,h = 1776,1190
    scale = 2
    canvas = Image.new('RGB',(w*scale,h*scale),'#0e1823')
    pen = ImageDraw.Draw(canvas)

    def pt(x,y):
        return round(scale*x),round(scale*y)

    def line(points,color,width=2):
        pen.line([pt(*p) for p in points],fill=color,width=width*scale,joint='curve')

    def label(x,y,title,sz=24,fg=WHITE,bold=False,anchor='lm'):
        font = ImageFont.truetype('DejaVuSans'+('-Bold' if bold else '')+'.ttf',sz*scale)
        pen.text(pt(x,y),title,fill=fg,anchor=anchor,font=font)

    def selected(stage,direction):
        return [r for r in trace if r['after']==stage and r['id']==3 and r['lane_m']==1.375
                and r['direction']==direction and r['wet']==1]

    label(32,47,'Молодёжная улица    /    205 — 206',44,bold=True)
    label(w-32,47,'Харовск   ·   D1   /   расчёт вне UE',29,CYAN,True,'rm')
    label(32,108,'ВАЗ-2114   /   Мокрая дорога   /   Серый — асфальт MI63, охра — обочины MI75   /   Стрелки по ходу движения',25,SUB)
    for stage,folder in enumerate([before,after]):
        start = 32+866*stage
        base = 209
        bw,bh = 846,405
        label(start,170,['ДО','ПОСЛЕ'][stage],30,[GOLD,CYAN][stage],True)
        data = [r for r in runs if r['after']==stage and r['hz']==120]
        off = sum(r['off_'+k] for k in ('fl','fr','rl','rr') for r in data)
        count = sum(4*r['ticks'] for r in data)
        msg = f'Проб вне асфальта    {off:,.0f} из {count:,.0f}'.replace(',',' ')
        label(start+bw,170,msg,25,SUB,False,'rm')
        plan = Image.new('RGB',(bw*scale,bh*scale),'#233342')
        def local(x,y):
            return pt(bw*.5-(y+1223.)*11.,bh*.5+(x+1585.)*11.)
        layer = ImageDraw.Draw(plan)
        for _,mi,v,f in sections(tile,folder):
            if mi in (63,75):
                for face in f:
                    layer.polygon([local(*v[i][:2]) for i in face],fill='#916745' if mi==75 else '#697b86')
        for direction,tint in [(1,'#adf8fa'),(-1,'#adf8fa')]:
            points = [local(r['x_m'],r['y_m']) for r in selected(stage,direction)]
            layer.line(points,fill=tint,width=3*scale,joint='curve')
            for index in (34,93,148):
                x,y=points[index]
                a,b=points[index+2]
                c,d=(a-x)/math.hypot(a-x,b-y),(b-y)/math.hypot(a-x,b-y)
                layer.polygon([(x+c*u*scale-d*v*scale,y+d*u*scale+c*v*scale)
                               for u,v in [(11,0),(-9,-7),(-9,7)]],fill=tint)
        canvas.paste(plan,pt(start,base))
        case, = [r for r in data if r['id']==3 and r['direction']==1 and r['wet']==1 and r['lane_m']==1.375]
        dx = f"{case['off_path_m_fl']:.2f} м".replace('.',',')
        label(start+bw/2,base+281,'Путь с левым передним колесом',22,WHITE,False,'mm')
        label(start+bw/2,base+310,'вне асфальта от 205 к 206',22,WHITE,False,'mm')
        label(start+bw/2,base+356,dx,33,[GOLD,CYAN][stage],True,'mm')
        label(start+142,base+245,'206',23,WHITE,True,'mm')
        label(start+704,base+245,'205',23,WHITE,True,'mm')
        line([(start+36,base+355),(start+146,base+355)],SUB,3)
        label(start+91,base+378,'10 м',19,SUB,False,'mm')
        label(start+bw-24,base+32,'Север ↑',20,SUB,False,'rm')
    label(32,667,'Высота под левым передним колесом, см',29,bold=True)
    label(w-32,667,'205 → 206    /    отсчёты через 0,1 с',24,SUB,False,'rm')
    def graph(s,z):
        return 115+1570*(s+7)/82,966-5.4*(z-90)
    for z in [90,100,110,120,130]:
        line([graph(-7,z),graph(75,z)],'#324758')
        label(92,graph(0,z)[1],str(z),21,SUB,False,'rm')
    for s in [0,10,20,30,40,50,60,67.117259]:
        x,y = graph(s,90)
        line([(x,y),(x,y-270)],'#324758',1)
        label(x,y+26,str(round(s,1) if s>65 else s).replace('.',','),20,SUB,False,'mm')
    for stage,color in enumerate([GOLD,CYAN]):
        line([graph(r['s_m'],r['cm_fl']) for r in selected(stage,1)],color,4)
        label(32+117*stage,1042,['До','После'][stage],23,color,True)
    label(w-32,1042,'Положение центра автомобиля по оси от узла 205, м',23,SUB,False,'rm')
    label(32,1098,'Сумма проб для ВАЗ-2114 и Нивы, оба направления, сухо и мокро, по оси и в правой полосе. Шаг шасси 1/120 с.',23)
    label(32,1151,'P35M   /   C++ APosadkaCar::Step   /   Стенд с лучами по треугольникам',22,SUB)
    label(w-32,1151,'© Участники OpenStreetMap   ·   ODbL 1.0',22,SUB,False,'rm')
    canvas.resize((w,h),Image.Resampling.LANCZOS).save(out/'NorthDrive.png')


if __name__=='__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('before','after','out'):
        cli.add_argument(key,type=Path)
    args = cli.parse_args()
    draw(args.before,args.after,args.out)
