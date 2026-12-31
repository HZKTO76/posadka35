"""Схема №65 по телеметрии HeirRoad.py. Из unreal/
python3 -B Tests/HeirPlan.py Content/PosadkaData Saved/Heir
"""
import argparse
import json
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont

from HeirRoad import PARK, ROMA, bank


def chart(data, out):
    world = json.loads((data/'runtime/world.json').read_bytes())
    coast, deck = bank(data, world)
    path = np.loadtxt(out/'heir-path.csv', delimiter=',', skiprows=1)
    walk = np.loadtxt(out/'heir-walk.csv', delimiter=',', skiprows=1)
    assert np.allclose(path[-1,:2], PARK) and np.allclose(walk[-1,:2], ROMA)
    roads = [np.array(r)[:,:2]*.01 for r in world['roads'] if len(r)>1]
    white, gray, mint, gold = '#f1f5fb', '#adbfcd', '#70efc8', '#ffc276'
    bg, base, water = '#0a131f', '#142331', '#5fb3eb'
    page = Image.new('RGB', (964,758), bg)

    def text(img, pos, label, size, colour=white, bold=False, anchor='la'):
        font = ImageFont.truetype('DejaVuSans'+('-Bold' if bold else '')+'.ttf', size)
        d = ImageDraw.Draw(img)
        box = d.textbbox(pos,label,font=font,anchor=anchor)
        assert box[0]>=0 and box[2]<=img.width and box[3]<=img.height
        d.text(pos, label, font=font, fill=colour, anchor=anchor, stroke_fill=bg, stroke_width=2)

    def plan(size, center, ratio, close):
        img = Image.new('RGB', size, base)
        d = ImageDraw.Draw(img)

        def pixel(p):
            return tuple(np.round(np.array(size)/2+(p[:2]-center)[::-1]*[-ratio,ratio]).astype(int))

        def line(points, ink, width):
            d.line([pixel(p) for p in points], fill=ink, width=width)

        def dot(pos, ink):
            x,y = pixel(pos)
            d.ellipse((x-6,y-6,x+6,y+6),fill=ink,outline=bg,width=2)
            return x,y

        for road in roads:
            line(road,'#314557',20 if close else 2)
        for segment in coast:
            line(segment,water,4 if close else 2)
        for triangle in deck:
            d.polygon([pixel(p) for p in triangle],fill='#506579')
        line(path, mint, 5 if close else 3)
        if close:
            line(walk, gold, 4)
            x,y = dot(PARK,mint)
            text(img,(x-9,y-13),'Читырка',14,mint,True,'ra')
            x,y = dot(ROMA,gold)
            text(img,(x-12,y-6),'Рома',14,gold,True,'ra')
            text(img,(x+53,y+13),'Настил',14,gray,True)
            text(img,(20,54),'Кромка Кубены',15,water,True)
        else:
            x,y=dot(path[0],mint)
            text(img,(x-10,y-8),'ДК',16,mint,True,'ra')
            x,y=dot(PARK,mint)
            text(img,(x-8,y-6),'Стоянка',15,mint,True,'ra')
            x,y=dot(path[np.argmin(abs(path[:,0]+315.18))],gold)
            text(img,(x+12,y-8),'Стык',14,gold,True)
        length = 5 if close else 100
        right = size[0]-16
        d.line((right-length*ratio,size[1]-16,right,size[1]-16),fill=gray,width=2)
        text(img,(right,size[1]-39),f'{length} м',13,gray,False,'ra')
        return img

    text(page,(20,13),'65   /   Наследник',24,white,True)
    text(page,(944,19),'Харовск   ·   Данные проекта   ·   Север вверху',15,gray,False,'ra')
    text(page,(20,60),f'От ДК до съезда   ·   {path[-1,3]:.0f} м',17,mint,True)
    text(page,(474,60),'От водительской двери к Роме   ·   19,3 м',17,gold,True)
    page.paste(plan((432,592),np.array([-501.,-422.]),.47,False),(20,94))
    page.paste(plan((470,405),np.array([-1064.,-399.]),8.,True),(474,94))
    text(page,(474,518),'Перепад опоры за кадр на всём пути',17,white,True)
    text(page,(474,549),'Частота              Обычный ход           22 км/ч у стыка',15,gray)
    peaks=np.genfromtxt(out/'heir-speed.csv',delimiter=',',skip_header=1,usecols=[0,6])
    stats=np.loadtxt(out/'heir-road.csv', delimiter=',', skiprows=1)
    assert np.allclose(abs(peaks[1::2,1]),stats[:,-1])
    for i,hz in enumerate((30,60,120)):
        a,b=abs(peaks[peaks[:,0]==hz,1])
        y=579+34*i
        text(page,(474,y),f'{hz} Гц',16,white,True)
        text(page,(606,y),f'{a:.1f} мм'.replace('.',','),16,gold,True)
        text(page,(787,y),f'{b:.1f} мм'.replace('.',','),16,mint,True)
    text(page,(20,704),'Схема проверки вне UE   /   P35M, world.json, HeirRoad.py   /   Трафик и подвеска не моделировались',14,gray)
    text(page,(20,728),'Дороги © участники OpenStreetMap, ODbL 1.0',13,gray)
    page.save(out/'HeirPlan.png',optimize=True)


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('data',type=Path)
    cli.add_argument('out',type=Path)
    args=cli.parse_args()
    chart(args.data,args.out)
