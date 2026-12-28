"""TrafficEnds --trace. From unreal/ with Python, Pillow and DejaVu Sans."""
import argparse
import csv
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont


def read(path):
    with path.open(encoding='utf-8') as f:
        rows = list(csv.DictReader(f))
    return [[(float(r['seconds']),float(r['from_j21_m'])) for r in rows if int(r['slot'])==i]
            for i in range(9)]


def chart(before,after,out):
    yellow,cyan,ink,muted = '#ffb474','#71e4cd','#edf4fa','#b3c5d6'
    image = Image.new('RGB',(3504,2280),'#101c28')
    p = ImageDraw.Draw(image)

    def xy(x,y):
        return round(2*x),round(2*y)

    def text(x,y,s,size,color=ink,bold=False,anchor='lm'):
        f = ImageFont.truetype('DejaVuSans'+('-Bold' if bold else '')+'.ttf',size*2)
        p.text(xy(x,y),s,font=f,anchor=anchor,fill=color)

    def line(a,b,colour,width=1):
        p.line([xy(*a),xy(*b)],fill=colour,width=2*width)

    text(38,51,'Харовск    /    очередь у перекрёстка J21',42,bold=True)
    text(1714,51,'Телеметрия C++   ·   вне UE',26,cyan,True,'rm')
    text(38,110,'Улица Менжинского    /    Полоса 5, сухо    /    Девять машин, 60 Гц    /    Каждая линия показывает движение одной машины',23,muted)
    base,updated = read(before),read(after)
    if not (all(len(row)==451 for row in updated) and all(0<len(row)<451 for row in base)):
        raise ValueError('wrong J21 comparison')
    for col,(rows,tag,shade) in enumerate(((base,'ДО',yellow),(updated,'ПОСЛЕ',cyan))):
        left=109+854*col
        pos=lambda t,d:(left+16.3*t,314-2.56*d)
        text(left,177,tag,26,shade,True)
        text(left+733,177,'Расстояние от перекрёстка, м',21,muted,anchor='rm')
        for dist in (-150,-100,-50,0,44.724):
            x,y=pos(0,dist)
            line((x,y),pos(45,dist),'#698fa6' if dist==0 else '#374b5e')
            text(x-12,y,'+45' if dist>0 else str(dist),20,muted,anchor='rm')
        for t in range(0,46,5):
            x,y=pos(t,-165)
            line((x,y),pos(t,44.724),'#2c4053')
            text(x,y+27,str(t),20,muted,anchor='mm')
        for row in rows:
            points=[xy(*pos(t,d)) for t,d in row]
            p.line(points,shade,width=5,joint='curve')
            x,y=points[-1]
            p.ellipse((x-7,y-7,x+7,y+7),fill=ink)
        text(left,795,'Время с начала заезда, с',21,muted)
    text(38,867,'Через 45 с',25,cyan,True)
    text(255,867,'Раньше все девять машин исчезали. Теперь четыре стоят за перекрёстком, пять ждут перед ним.',23)
    m=lambda s:824+17*s
    line((m(-41),951),(m(44.724),951),'#51677c',50)
    line((m(0),908),(m(0),994),ink,3)
    for row in updated:
        x=m(row[-1][1])
        p.rounded_rectangle([xy(x-39.78,935),xy(x+39.78,967)],radius=12,fill=cyan)
        line((x-30,938),(x-30,964),'#162e3b',4)
        line((x+17,938),(x+17,964),'#162e3b',7)
    text(m(0),1022,'J21',21,ink,True,'mm')
    text(m(-8.6),1022,'−8,60 м',21,muted,anchor='mm')
    text(m(19.974),1022,'+19,97 м',21,muted,anchor='mm')
    text(38,1091,'PosadkaTraffic::Flow    /    traffic.bin    /    Схема вдоль полосы, отсчёты через 0,1 с',21,muted)
    text(1714,1091,'© участники OpenStreetMap    ·    ODbL 1.0',21,muted,anchor='rm')
    image.resize((1752,1140),Image.Resampling.LANCZOS).save(out)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    for name in ('before','after','out'):
        parser.add_argument(name,type=Path)
    chart(**vars(parser.parse_args()))
