"""Сравнение сухой Кубены по двум старым и одной новой камере.
Из unreal/ после KubenaBoard.py, KubenaMaps.py и экспорта материала.
python3 -B Tests/KubenaRippleBoard.py Saved/RootWater/Ripple
© участники OpenStreetMap, ODbL 1.0.
"""
import csv
import json
from pathlib import Path
import sys

import numpy as np
from PIL import Image,ImageDraw,ImageFont

from KubenaRipple import digest

PATCH={'High':(460,200,760,280),'Bank':(470,213,862,299),'Shore':(380,240,790,360)}
LABEL={'High':'01   /   36 м над Набережной','Bank':'02   /   2,4 м над дорогой','Shore':'03   /   1,2 м над берегом'}


def verify(good,message):
    if not good:raise ValueError(message)


def frames(folder,name):
    report=json.loads((folder/(name+'.json')).read_bytes())
    source=Path(report['prior'])
    prior=json.loads(source.read_bytes())
    verify(digest(source)==report['prior_sha256'],'source geometry report changed')
    verify(all(digest(Path(path))==expected for path,expected in report['inputs'].items()),'input drift')
    verify(report['water_sha256']==digest(Path(prior['water'][0])) and
           report['geometry']==prior['geometry'] and report['pose'][-1]==prior['seed'],'geometry or lighting drift')
    if name not in ('Shore','Macro'):
        verify(report['pose']==prior['poses']['After'] and report['eye']==prior['eye'],'camera drift')
    else:
        verify(abs(report['eye'][2]+1.57793741-1.2)<1.e-6,'bank height')
    verify(report.get('rain',0)==int(name=='Rain'),'weather state')
    if name=='Rain':
        dry=json.loads((folder/'Bank.json').read_bytes())
        verify(report['pose']==dry['pose'] and report['before']==dry['after'],'rain camera')
    return [Image.open(report[k]).convert('RGB') for k in ('before','after')]


def measure(frame,name,stage):
    x,y,w,h=PATCH[name]
    rgb=np.asarray(frame)[y:h,x:w,:3].astype(float)
    # Encoded 8-bit display luma, not physical luminance or EV.
    value=rgb@[.2126,.7152,.0722]
    stats=np.percentile(value,[1,50,95,99])
    high=(rgb>=254.).all(2).sum()
    low=(rgb<=1.).all(2).sum()
    print(name,stage,'p01 / median / p95 / p99',stats.round(2),'clipped',high,'black',low)
    return [name,stage,x,y,w,h,value.size,*stats.round(4),high,low]


def detail(folder):
    PATCH.update(Rain=PATCH['Bank'],Macro=(540,45,860,135))
    rows=[]
    proof=Image.new('RGB',(1864,1320),'#111d27')
    pen=ImageDraw.Draw(proof)
    def label(x,y,msg,sz,bold=False,color='#e6f0f1'):
        try:f=ImageFont.truetype('DejaVuSans'+('-Bold' if bold else '')+'.ttf',sz)
        except OSError:f=ImageFont.truetype('arialbd.ttf' if bold else 'arial.ttf',sz)
        pen.text((x,y),msg,font=f,fill=color)
    label(24,16,'Кубена  /  Мелководье и отклик воды на дождь',36,True)
    for j,(name,titles) in enumerate([('Macro',['До    ·    Берег с высоты 1,2 м','После    ·    Берег с высоты 1,2 м']),
                                       ('Rain',['Сухая поверхность    ·    rain = 0','Полный дождь только на воде    ·    rain = 1'])]):
        y=115+564*j
        for i,im in enumerate(frames(folder,name)):
            verify(im.size==(896,504),'new crop required')
            label(24+i*920,y-40,titles[i],24,True,'#7ddcd2' if i else '#c8daed')
            proof.paste(im,(24+i*920,y))
            rows.append(measure(im,name,'before' if not i else 'after'))
    label(24,1201,'Blender Cycles  /  Диагностика вне UE 5.6. На нижней паре меняется только отклик поверхности. Освещение и погода сцены постоянны.',21,True)
    label(24,1241,'Время материала 0 с. Цвет, уклон нормали, шероховатость и прозрачность рассчитаны по картам KubenaFlow и KubenaDepth.',20)
    label(24,1279,'Источник — P35M «Посадки 35». Данные карты © участники OpenStreetMap, ODbL 1.0.',19,False,'#a8bace')
    proof.save(folder/'KubenaOptics.jpg',quality=95,subsampling=0)
    return rows


def main(folder):
    rows=[]
    pairs=[]
    for name in PATCH:
        pair=frames(folder,name)
        verify(all(im.size==(896,504) for im in pair),'new crop required for this resolution')
        for im,state in zip(pair,['before','after']):rows.append(measure(im,name,state))
        pairs.append((name,pair))
    if '--detail' in sys.argv:rows.extend(detail(folder))
    with (folder/'RippleOptics.csv').open('w',encoding='utf8',newline='') as fp:
        writer=csv.writer(fp,lineterminator='\n')
        writer.writerow('camera stage x0 y0 x1 y1 pixels Y01 Y50 Y95 Y99 white black'.split())
        writer.writerows(rows)
    w,h=896,504
    board=Image.new('RGB',(1864,3*h+287),'#111d27')
    pen=ImageDraw.Draw(board)
    def label(x,y,msg,sz,bold=False,color='#e6f0f1'):
        try:f=ImageFont.truetype('DejaVuSans'+('-Bold' if bold else '')+'.ttf',sz)
        except OSError:f=ImageFont.truetype('arialbd.ttf' if bold else 'arial.ttf',sz)
        pen.text((x,y),msg,font=f,fill=color)
    label(24,17,'Кубена  /  Сухой день у Набережной',36,True)
    label(24,73,'До    ·    MI167',25,True,'#c8daed')
    label(944,73,'После    ·    Рябь и глубина',25,True,'#7ddcd2')
    for j,(name,pair) in enumerate(pairs):
        y=114+j*(h+15)
        for i,frame in enumerate(pair):
            board.paste(frame,(24+i*(w+24),y))
        text=LABEL[name]
        pen.rectangle((24,y,378,y+42),fill='#111d27')
        label(37,y+8,text,19,True)
    y=3*h+161
    label(24,y,'Blender Cycles  /  Диагностика материала вне UE 5.6. В каждой паре одинаковы камеры, свет, рельеф, растения и сетка воды.',22,True)
    label(24,y+42,'Сухой кадр при t = 0 с. Отражения и прозрачность приближённые. Геометрия P35M и карты глубины исходного игрового берега MI78.',20)
    label(24,y+79,'Источник — «Посадка 35». Данные карты © участники OpenStreetMap, ODbL 1.0.',19,False,'#a8bace')
    board.save(folder/'KubenaRipple.jpg',quality=95,subsampling=0)


if __name__=='__main__':
    main(Path(sys.argv[1]))
