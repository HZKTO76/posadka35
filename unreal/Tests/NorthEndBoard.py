"""Plot P35M contact cuts. From unreal/ after NorthEndSurface.py:
python3 -B Tests/NorthEndBoard.py Saved/VergeCheck
Requires NumPy, Pillow and DejaVu Sans. © OpenStreetMap contributors, ODbL 1.0.
"""
import argparse
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont


def board(folder):
    def table(key):
        return np.genfromtxt(folder/('End'+key+'.csv'),delimiter=',',names=True,dtype=None,encoding='utf-8')
    cross,wheel,metrics,geometry = map(table,('Cross','Wheel','Wheels','Geometry'))
    high = 2
    page = Image.new('RGB',(1660*high,1120*high),'#0e1a24')
    draw = ImageDraw.Draw(page)
    ink,sub,old,new,soil,grid = '#efF6fd','#adbed0','#ffad70','#55e1bc','#96a8b9','#314659'
    def pt(x,y):
        return round(x*high),round(y*high)
    def line(points,color,width=2):
        draw.line([pt(*p) for p in points],fill=color,width=high*width,joint='curve')
    def text(x,y,msg,size=22,color=ink,bold=False,anchor='lm'):
        font = ImageFont.truetype('DejaVuSans'+('-Bold' if bold else '')+'.ttf',size*high)
        draw.text(pt(x,y),msg,font=font,anchor=anchor,fill=color)
    def number(value):
        return f'{value:.2f}'.replace('.',',')
    text(54,55,'Харовск    /    Молодёжная',44,ink,True)
    text(54,112,'Дорога 229    ·    Профиль кромки у узла 207',25,sub)
    for x,c,t in ((1032,old,'До'),(1180,new,'После'),(1390,soil,'Грунт')):
        line([(x,95),(x+48,95)],c,5)
        text(x+60,95,t,24,c,True)
    line([(54,151),(1606,151)],grid)

    def plot(rows,y,low,upper,title,axis):
        text(55,y,title,29,ink,True)
        baseline = y+340
        def gx(v): return 124+1030*(v-low)/(upper-low)
        def gy(v): return baseline-v*1.23
        for z in (0,50,100,150,200):
            line([(124,gy(z)),(1154,gy(z))],grid,1)
            text(111,gy(z),str(z),18,sub,False,'rm')
        text(111,gy(230),'Z, мм',16,sub,False,'rm')
        for v in range(low,upper+1):
            line([(gx(v),gy(225)),(gx(v),baseline)],grid if v else '#627788',1)
            text(gx(v),baseline+23,str(v),18,sub,False,'mm')
        mask = (rows['distance_m']>=low)&(rows['distance_m']<=upper)
        data = rows[mask]
        for field,color in (('terrain_z',soil),('before_z',old),('after_z',new)):
            x,z = data['distance_m'],data[field]
            if field=='terrain_z':
                path = list(zip(gx(x),gy(z*1000.)))
                draw.polygon([pt(124,baseline),*[pt(*p) for p in path],pt(1154,baseline)],'#273947')
                line(path,soil,3)
            else:
                # Hide ground-only runs so the line of contact stays visible.
                above = z-data['terrain_z']>.00001
                if above.any():
                    ids = np.flatnonzero(above)
                    s = slice(max(0,ids[0]-1),ids[-1]+2)
                    line(list(zip(gx(x[s]),gy(z[s]*1000.))),color,4)
        text(638,baseline+59,axis,20,sub,False,'mm')
    plot(cross,198,-5,5,'Поперёк дороги, в 1,50 м за узлом','Поперечное смещение от оси, м')
    plot(wheel,641,-1,5,'Сход с полотна по следу левого переднего колеса','Расстояние от узла 207 по направлению дороги, м')
    line([(1200,185),(1200,1032)],grid)
    text(1245,208,'Кромка над грунтом',23,ink,True)
    text(1245,249,'По всем внешним рёбрам',19,sub)
    text(1245,304,'До',20,old,True)
    text(1245,351,number(geometry['rim_max_mm'][0])+' мм',39,old,True)
    text(1245,418,'После',20,new,True)
    text(1245,465,'< 0,001 мм',38,new,True)
    if geometry['rim_max_mm'][1]>=.001:
        raise ValueError('review edge lift')
    text(1245,526,'Заглубление до '+number(-geometry['rim_min_mm'][1])+' мм',19,sub)
    line([(1245,584),(1600,584)],grid)
    text(1245,652,'Перепад за 2 см пути',23,ink,True)
    text(1245,696,'Максимум по трём линиям',19,sub)
    for j,(stage,c,caption) in enumerate((('Before',old,'До'),('After',new,'После'))):
        subset = metrics[metrics['stage']==stage]
        peak = subset['max_band_step_mm'].max()
        text(1245,754+110*j,caption,20,c,True)
        text(1245,800+110*j,number(peak)+' мм',39,c,True)
    text(1245,976,'7 схем колёс из world.json',19,sub)
    text(1245,1006,f'{subset["rays"].sum():,} луча на вариант'.replace(',',' '),19,sub)
    line([(54,1059),(1606,1059)],grid)
    text(54,1088,'P35M   ·   Внизу показан след «Гранита» на оси дороги   ·   Расчёт высот без подвески и UE',19,sub)
    text(1606,1088,'© OpenStreetMap contributors   ·   ODbL 1.0',17,sub,False,'rm')
    page.resize((1660,1120),Image.Resampling.LANCZOS).save(folder/'NorthEnd.png')


if __name__=='__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('folder',type=Path)
    board(cli.parse_args().folder)
