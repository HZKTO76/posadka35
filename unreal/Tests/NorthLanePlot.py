"""NorthLanePlot.py Saved/North/Lanes after check_north_lanes.py --compare.
Uses MI63/75 from the project (incl. rebuilt city_96), telemetry and DejaVu Sans.
© OpenStreetMap contributors, ODbL 1.0.
"""
import argparse
import csv
import json
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont
from NorthLaneSupport import DATA, paving, trace


def draw(folder):
    scale = 2
    canvas = Image.new('RGB',(1620*scale,1080*scale),'#0d1923')
    pen = ImageDraw.Draw(canvas)
    bright,soft,gold,mint,red = '#ecf4ff','#aec4d2','#ffbc6d','#6de3ce','#fe938e'

    def pt(x,y):
        return round(x*scale),round(y*scale)

    def line(points,color,width=2):
        pen.line([pt(*p) for p in points],fill=color,width=width*scale,joint='curve')

    def label(x,y,text,size=23,color=bright,bold=False,anchor='lm'):
        font = ImageFont.truetype('DejaVuSans'+('-Bold' if bold else '')+'.ttf',size*scale)
        pen.text(pt(x,y),text,font=font,fill=color,anchor=anchor)

    def table(name):
        with (folder/(name+'.csv')).open() as file:
            return list(csv.DictReader(file))

    def project(x,y):
        return 63+4.1*(-y-1100),172+4.1*(x+1600)

    label(47,53,'Харовск   /   Молодёжная',43,bright,True)
    label(47,111,'Две полосы до узла 207     ·     дорожная геометрия P35M и телеметрия C++',25,soft)
    label(1570,55,'D1     /     СЕВЕР',22,mint,True,'rm')
    line([(45,143),(1574,143)],'#31465a')
    tile = Image.new('RGB',(760*scale,746*scale),'#162a34')
    ground = ImageDraw.Draw(tile)
    world = json.loads((DATA/'runtime/world.json').read_bytes())
    parts = paving(world,trace(folder),[Path('Saved/North/After'),DATA/'meshes'])[0]
    for key,fill in ((75,'#645947'),(63,'#596775')):
        for mi,tri in parts:
            if mi==key:
                ground.polygon([pt(x-44,y-162) for x,y in [project(*v[:2]) for v in tri]],fill)
    canvas.paste(tile,pt(44,162))
    paths = np.loadtxt(folder/'Paths.csv',delimiter=',',skiprows=1)
    for lane,color in [(6,mint),(7,gold)]:
        route = paths[paths[:,0]==lane]
        line([project(x,y) for x,y in route[:,2:4]],color,3)
        for s in np.arange(25.,270.,48.):
            k = np.argmin(np.abs(route[:,1]-route[0,1]-s))
            _,_,x,y,h,_ = route[k]
            u = np.array([-np.sin(h),np.cos(h)])
            v = np.array([u[1],-u[0]])
            o = np.array(project(x,y))
            line([o-8*u-v*4,o+3*u,o-8*u+v*4],color,2)

    def marker(x,y,lx,ly,name):
        a,b = project(x,y)
        line([(a,b),(lx,ly)],soft,1)
        pen.ellipse([pt(a-5,b-5),pt(a+5,b+5)],fill=bright)
        label(lx+(9 if lx>a else -9),ly,name,21,bright,True,'lm' if lx>a else 'rm')

    marker(-1577.3,-1250.8,625,343,'205')
    marker(-1577.3,-1195.1,368,216,'206')
    marker(-1428.3,-1107.,183,838,'207')
    marker(-1542.2,-1273.8,699,474,'Прежний конец')
    marker(-1510.41,-1139.27,328,530,'Неровность')
    marker(-1486.19,-1124.21,285,658,'Выбоина')
    line([(560,857),(765,857)],bright,3)
    for x in [560,765]:
        line([(x,850),(x,864)],bright)
    label(662,828,'50 м',20,soft,False,'mm')
    label(90,216,'С ↑',22,bright,True)
    label(48,945,'6    от узла 207',24,mint,True)
    label(361,945,'7    к узлу 207',24,gold,True)

    label(858,193,'Скорость потока к узлу 207',30,bright,True)
    label(858,235,'60 Гц    /    интервал выборки 0,1 с    /    км/ч',21,soft)
    motions = table('Motion')
    end = paths[-1,1]
    def gx(s):
        return 907+2.26*s
    def gy(v):
        return 546-v*6.3
    for v in [0,10,20,30,40]:
        line([(907,gy(v)),(1566,gy(v))],'#294254')
        label(890,gy(v),str(v),18,soft,False,'rm')
    for s in [0,50,100,150,200,250]:
        label(gx(s),571,str(s),18,soft,False,'mm')
    label(1566,571,'м',18,soft,False,'rm')
    for d,name in ((88.66,'1'),(60.4,'2')):
        x = gx(292.-d)
        line([(x,gy(0)),(x,gy(40))],'#557484',1)
        label(x,269,name,19,bright,True,'mm')
    for wet,color,lx,name in (('0',gold,907,'Сухо'),('1',mint,1080,'Мокро')):
        series = [(gx(292.+float(r['s'])-end),gy(float(r['speed'])*3.6))
                  for r in motions if r['lane']=='7' and r['wet']==wet]
        line(series,color,3)
        label(lx,612,name,22,color,True)
    label(858,673,'Патрули    /    максимальная скорость',27,bright,True)
    label(858,712,'108 проездов   ·   оба направления   ·   30, 60 и 120 Гц',21,soft)
    before,after = [table(key) for key in ('PatrolBefore','Patrol')]
    for y,key,text in [(769,'hump_mps','1    Неровность'),(822,'pit_mps','2    Объезд выбоины')]:
        label(858,y,text,24)
        for rows,col,x in ((before,red,1291),(after,mint,1450)):
            speed = max(float(r[key]) for r in rows)*3.6
            label(x,y,f'{speed:.1f}'.replace('.',','),25,col,True,'rm')
        label(1340,y,'→',26,soft,False,'mm')
        label(1473,y,'км/ч',22,soft)
    for x,rows,color,name in ((858,before,red,'До'),(1188,after,mint,'После')):
        n = sum(int(r['body_cross'])>0 for r in rows if r['road']=='229' and r['lane']=='7')
        label(x,894,f'{name}   {n} / 54',29,color,True)
    label(858,942,'Заезды с выходом габарита за ось на полосе 7',21,soft)
    line([(45,989),(1574,989)],'#31465a')
    label(45,1032,'Источник   ·   автономные тесты Posadka35, без UE и подвески   /   © участники OpenStreetMap, ODbL 1.0',22,soft)
    canvas.resize((1620,1080),Image.Resampling.LANCZOS).save(folder/'Lanes.png')


if __name__=='__main__':
    arg = argparse.ArgumentParser()
    arg.add_argument('folder',type=Path)
    draw(arg.parse_args().folder)
