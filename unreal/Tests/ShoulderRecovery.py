"""From unreal/ run Tests/ShoulderRecovery.py DIR after both --reference replays.
The envelope is the deepest vertex across both sides and surfaces at each
Step. A marker counts a Step with one or more collapsed or inverted faces.
"""
import csv
from itertools import product
from pathlib import Path
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont


def sample(path, car):
    keys = product((1,-1),(0,1),(0,10,20),range(24,265))
    with path.open() as stream:
        rows = list(csv.DictReader(stream))
    if len(rows)!=2*2*3*241:
        raise ValueError('incomplete recovery')
    cols = ('before_mm','lowest_mm','before_turns','turns')
    traces = np.empty((len(rows),4))
    for i,(r,key) in enumerate(zip(rows,keys)):
        if (car,*key)!=tuple(int(r[k]) for k in ('id','side','wet','camber','tick')):
            raise ValueError(('wrong replay order',key))
        traces[i] = [float(r[name]) for name in cols]
    if not np.isfinite(traces).all() or (traces[:,3]!=0).any():
        raise ValueError('invalid current contact')
    if (traces[:,1]<traces[:,0]-.001).any():
        raise ValueError('increased penetration')
    points = traces.reshape(4,3,241,4)
    return np.maximum(0.,-points[:,:,:,:2].min(axis=0)),points[:,:,:,2].sum(axis=0)


def sheet(folder):
    scale = 2
    img = Image.new('RGB',(1440*scale,856*scale),'#101923')
    draw = ImageDraw.Draw(img)
    before,after,mark = '#ffac68','#60eac3','#ff6c86'
    fg,muted = '#eef4fa','#b8cfde'

    def text(x,y,s,size=18,color=fg,bold=False,anchor='lm'):
        name = 'DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf'
        font = ImageFont.truetype(name,size*scale)
        draw.text((x*scale,y*scale),s,font=font,fill=color,anchor=anchor)

    def line(points,color,width=1):
        draw.line([(x*scale,y*scale) for x,y in points],color,width*scale)

    def mm(v):
        return f'{v:.3f}'.replace('.',',')

    text(38,42,'Две секунды после замина обода',34,bold=True)
    text(38,85,'Максимальная глубина под плоскостью дороги, мм    /    Обе стороны    /    Сухое и мокрое покрытие',21,muted)
    for x,label,color in [(40,'До',before),(164,'После',after),(326,'Выворот грани до правки',mark)]:
        line([(x,132),(x+36,132)],color,4)
        text(x+46,132,label,18,color,True)
    text(1400,132,'Развал колеса по модулю',18,muted,anchor='rm')
    for i,(model,car,name) in enumerate([('R13',3,'ВАЗ-2114  /  R13'),('MT',17,'Нива  /  MT')]):
        data,counts = sample(folder/f'{model}.csv',car)
        y = 248+291*i
        text(38,y-55,name,23,bold=True)
        for j,angle in enumerate(['0 рад','0,10 рад','0,20 рад']):
            x = 80+453*j
            w,h = 407,158
            text(x+w,y-25,angle,18,muted,True,'rm')
            values = data[j]
            a,b = values.max(axis=0)
            if values.min()<2.5 or max(a,b)>4.25:
                raise ValueError('change vertical scale to fit trace')
            text(x,y-25,mm(a),18,before,True)
            text(x+69,y-25,'→',18,muted)
            text(x+96,y-25,mm(b)+' мм',18,after,True)
            for k in range(8):
                level = 2.5+k/4.
                gy = y+h*(4.25-level)/1.75
                line([(x,gy),(x+w,gy)],'#344453' if k%2==0 else '#253442')
                if k%2==0:
                    text(x-8,gy,f'{level:.1f}'.replace('.',','),15,muted,anchor='rm')
            for k in range(5):
                gx = x+k*w/4
                line([(gx,y),(gx,y+h)],'#304050')
                text(gx,y+h+21,['0','0,5','1','1,5','2 с'][k],15,muted,anchor='mm')
            for k,color in enumerate((before,after)):
                line([(x+w*t/240,y+h*(4.25-v)/1.75) for t,v in enumerate(values[:,k])],color,2)
            for t in np.flatnonzero(counts[j]):
                gx = x+w*t/240
                line([(gx,y+h-9),(gx,y+h)],mark,3)
    text(38,774,'В каждом графике показан худший результат четырёх заездов на каждом шаге. Вверху указаны пики за две секунды.',18)
    text(38,814,'P35M    /    C++ Step    /    DXC и Vulkan SwiftShader    /    120 Гц    /    Вне Unreal Engine',18,muted)
    img.resize((1440,856),Image.Resampling.LANCZOS).save(folder/'Recovery.png')


if __name__=='__main__':
    sheet(Path(sys.argv[1]))
