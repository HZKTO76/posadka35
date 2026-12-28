"""Plot the MI62 control series from SpruceMip.py with Pillow and DejaVu Sans."""
from functools import lru_cache
from PIL import Image, ImageDraw, ImageFont
import numpy as np


@lru_cache(maxsize=36)
def font(size,bold):
    return ImageFont.truetype('DejaVuSans'+('-Bold' if bold else '')+'.ttf',size)


def pct(value,n=2):
    return f'{100*value:.{n}f}'.replace('.',',')+'%'


def plot(file,source,raw,scaled,mips,summary,worse):
    bg,bright,dim,rule = '#0c1721','#f0f4fa','#b2c3cf','#29404f'
    gold,green,blue = '#ffc077','#77ebce','#a2c5ff'
    canvas = Image.new('RGB',(1880,1390),bg)
    pen = ImageDraw.Draw(canvas)

    def text(x,y,title,size=23,fill=bright,bold=False,anchor='lm'):
        pen.text((x,y),title,fill=fill,font=font(size,bold),anchor=anchor)

    def line(x,y,x2,y2,color=rule,w=2):
        pen.line((x,y,x2,y2),fill=color,width=w)

    text(52,59,'Харовск   /   Еловая ветвь   ·   MI62',43,bright,True)
    text(1828,59,'РАСЧЁТ НА CPU    /    ДО СЖАТИЯ BC7',24,gold,True,'rm')
    text(54,119,'Альфа исходной текстуры проекта   ·   порог 0,33   ·   все маски показаны в одинаковой рамке UV',25,dim)
    line(52,162,1828,162)
    text(52,216,'Покрытие ветви',32,bright,True)
    text(52,265,'Слева исходник и увеличение. Справа два варианта mip 5.',23,dim)
    for i,(a,label,size,color) in enumerate(((source,'Исходник','640 × 1024',gold),
                                             (raw[0],'Растяжение','1024 × 1024',bright),
                                             (raw[5],'Среднее','32 × 32',blue),
                                             (scaled[5],'Коррекция','32 × 32',green))):
        x = 54+i*215
        cut = a>=.33
        mask = Image.fromarray(255*cut.astype(np.uint8))
        res = Image.Resampling.LANCZOS if a.shape[0]>320 else Image.Resampling.NEAREST
        mask = mask.resize((180,288),resample=res)
        pen.rectangle([x,303,x+179,590],fill='#223748')
        canvas.paste('#d4f0db',(x,303,x+180,591),mask)
        text(x+90,630,label,22,color,True,'mm')
        text(x+90,672,size,21,dim,False,'mm')
        text(x+90,717,pct(cut.mean()),29,color,True,'mm')
    line(921,200,921,749)
    text(966,216,'Одинаковое разрешение mip',32,bright,True)
    for x,title in [(970,'Mip'),(1190,'Сетка'),(1396,'Среднее'),(1600,'Коррекция'),(1824,'Δ к mip 0')]:
        text(x,278,title,22,dim,False,'lm' if x==970 else 'rm')
    line(967,305,1828,305)
    for j,(level,edge,_,box,adjusted,_,_,delta) in enumerate(mips):
        y = 335+j*39
        text(976,y,str(level),22)
        text(1190,y,f'{edge} × {edge}',21,dim,False,'rm')
        text(1396,y,pct(box),22,blue,False,'rm')
        text(1600,y,pct(adjusted),22,green,False,'rm')
        value = f'{100*delta:+.2f}'.replace('.',',')+' п. п.'
        text(1824,y,value,21,gold if abs(delta)>.01 else dim,False,'rm')
    line(52,779,1828,779)
    text(52,832,'Изменение ошибки выборки',30,bright,True)
    text(52,880,'Доля площади проекции при сдвиге между кадрами',22,dim)
    for i,(color,label) in enumerate(((gold,'Только mip 0'),(blue,'Среднее'),(green,'Коррекция'))):
        x = 57+i*262
        line(x,929,x+28,929,color,8)
        text(x+42,929,label,21,color,True)
    for value in (0,5,10,15,20):
        y = 1199-value*11
        text(110,y,f'{value}%',19,dim,False,'rm')
        line(127,y,883,y)
    for i in range(6):
        x = 186+i*126
        rows = summary[i*3:i*3+3]
        for k,(row,color) in enumerate(zip(rows,(gold,blue,green))):
            left = x-37+k*26
            pen.rectangle((left,1199-round(row[8]*1100),left+18,1199),fill=color)
        text(x,1236,f'{rows[0][1]:.0f} м',21,dim,False,'mm')
    line(921,816,921,1248)
    text(967,832,'Среднее по 54 режимам',30,bright,True)
    text(967,880,'5, 17 и 41 км/ч   ·   30, 60 и 120 Гц   ·   256 пар фаз',22,dim)
    for x,title in [(966,'Вариант'),(1410,'Покрытие'),(1630,'Скачок'),(1824,'Ошибка Δ')]:
        text(x,946,title,22,dim,False,'lm' if x==966 else 'rm')
    line(967,972,1828,972)
    for i,(data,title,color) in enumerate(zip(summary[-3:],('Только mip 0','Среднее','Коррекция'),(gold,blue,green))):
        y = 1007+49*i
        text(966,y,title,23,color,True)
        text(1410,y,pct(data[4]),24,bright,False,'rm')
        text(1630,y,f'{100*data[6]:.3f}'.replace('.',',')+' п. п.',23,bright,False,'rm')
        text(1824,y,pct(data[8]),24,bright,False,'rm')
    text(967,1165,'Скачок — изменение суммарной видимой площади ветви.',22,dim)
    ranges = ', '.join(str(round(d)) for d in sorted(set(worse)))
    text(967,1205,f'На {ranges} м в {len(worse)} режимах после коррекции скачок больше,',22,dim)
    text(967,1239,'чем при выборке исходной маски только с mip 0.',22,dim)
    line(52,1275,1828,1275)
    text(52,1312,'Источник   ·   t_c632fa37092a67be.png   /   проекция 1,25 × 2 м   /   2560 × 1440   /   горизонтальное поле зрения 90°',21,dim)
    text(52,1355,'Выборка только с mip 0 — расчётное допущение. Поведение UE 5.6, стриминг, BC7, TSR и движение камеры в игре требуют проверки.',21,dim)
    canvas.save(file)
