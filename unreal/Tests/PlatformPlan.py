"""Plan diagram from the measured PlatformRef P35M polylines. Requires Pillow and DejaVu."""
from pathlib import Path
import argparse
import numpy as np
from PIL import Image,ImageDraw,ImageFont
from PlatformRef import WAYS,main,offsets,check

INK='#172c3c'
DIM='#485e70'
GREEN='#0d6956'
A,B='#ae4717','#5d449e'
TRACK='#637784'
PAPER='#f6f6f0'


def diagram(opt):
    ways,front,rear,tracks=main(opt)
    w,h=1720,1150
    im=Image.new('RGB',(w,h),PAPER)
    d=ImageDraw.Draw(im)
    def text(x,y,label,size,colour=INK,bold=False,anchor='lm',limit=None):
        font=ImageFont.truetype('DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf',size)
        l,t,r,b=d.textbbox((x,y),label,font=font,anchor=anchor)
        check(0<=l<r<w and 0<=t<b<h and (not limit or r-l<=limit),(label,l,t,r,b))
        d.text((x,y),label,font=font,anchor=anchor,fill=colour)
    def number(x,n=2):
        return f'{x:.{n}f}'.replace('.',',').replace('-','−')
    text(58,48,'Харовская    /    Перрон и две линии карты',39,INK,True)
    text(1662,50,'B3      ·      P35M     /     OpenStreetMap',23,DIM,True,'rm')
    for x,c,v in [(60,A,'1131208679'),(354,B,'1131208680'),(655,GREEN,'Перрон MI70'),(965,TRACK,'Оси путей MI71')]:
        d.line((x,112,x+45,112),fill=c,width=9)
        text(x+62,112,v,23,c,True)
    text(1662,112,'Линии OSM от 12.01.2023',22,DIM,False,'rm')
    # Longitudinal overview. Vertical exaggeration of four is labelled explicitly.
    def chart(s,t):return round(860+3*s),round(395-12*t)
    def stroke(points,c,width):
        d.line([chart(*p) for p in points],fill=c,width=width)
    d.rectangle((110,149,1610,685),fill='#ffffff')
    for n in range(-250,251,50):
        x,y=chart(n,0)
        d.line((x,149,x,685),fill='#dce2e3',width=2)
        text(x,712,number(n,0),19,DIM,False,'mm')
    for n in range(-20,21,5):
        x,y=chart(0,n)
        d.line((110,y,1610,y),fill='#bccaca' if n==0 else '#e7ebeb',width=2)
        text(89,y,number(n,0),19,DIM,False,'rm')
    for j,track in enumerate(tracks):
        p=track[:,0]
        t=np.interp(250,*p.T)
        subset=np.vstack((p[(p[:,0]>-250)&(p[:,0]<250)],[250,t]))
        if p[0,0]<=-250:subset=np.vstack(([-250.,np.interp(-250,*p.T)],subset))
        stroke(subset,TRACK,4)
        text(1634,chart(250,t)[1],str(j),22,TRACK,True)
    d.polygon([chart(*p) for p in np.vstack((front,rear[::-1]))],fill=GREEN)
    text(1006,309,'P35M    ·    150 × 4,8 м',24,'white',True,'mm')
    for way,c in zip(WAYS,(A,B)):
        p=ways[way]
        stroke(p,c,5)
        for s,t in p:
            x,y=chart(s,t)
            d.ellipse((x-7,y-7,x+7,y+7),fill='white',outline=c,width=4)
    # Station cross section inside the main straight.
    for t in range(163,681,16):
        if not 270<=t<=339:d.line((860,t,860,t+7),fill=INK,width=2)
    text(876,184,'S = 0',19,DIM,True)
    text(110,760,'Слева направо к югу вдоль путей     ·     S, м',23,INK,True)
    text(1610,760,'Поперёк путей T, м     ·     масштаб увеличен в 4 раза',22,DIM,False,'rm')
    d.line((58,796,1662,796),fill='#b3c2c5',width=2)
    text(58,835,'Сечение в плане при S = 0',28,INK,True)
    def t0(p):
        p=p[np.argsort(p[:,0])]
        return np.interp(0,*p.T)
    def x0(t):return round(244+t*46)
    d.line((60,951,1068,951),fill='#98a9b1',width=2)
    for i in (0,1):
        tr=tracks[i]
        x=x0(t0(tr[:,0]))
        text(x,885,'Ось '+str(i),21,TRACK,True,'mm')
        d.line((x,904,x,980),fill=TRACK,width=2)
        for k in (1,3):
            d.rectangle((x0(t0(tr[:,k])),921,x0(t0(tr[:,k+1])),981),fill=TRACK)
    a,b=x0(t0(front)),x0(t0(rear))
    d.rectangle((a,914,b,988),fill=GREEN)
    text((a+b)/2,951,'Перрон',23,'white',True,'mm')
    left,right=[x0(t0(ways[name])) for name in WAYS]
    for x,c in ((left,A),(right,B)):d.line((x,913,x,993),fill=c,width=6)
    for u,v,gap in [(left,a,t0(front)-t0(ways[WAYS[0]])),(b,right,t0(ways[WAYS[1]])-t0(rear))]:
        d.line((u,1010,v,1010),fill=INK,width=2)
        for x in [u,v]:d.line((x,1003,x,1017),fill=INK,width=2)
        text((u+v)/2,1035,number(gap)+' м',22,INK,True,'mm')
    d.line((1090,815,1090,1048),fill='#b3c2c5',width=2)
    text(1132,838,'Ближайшая кромка перрона',26,INK,True)
    for name,c,y,edge in zip(WAYS,(A,B),(906,971),(front,rear)):
        text(1132,y,name,25,c,True)
        text(1658,y,number(offsets(ways[name],edge)[0],3)+' м',28,c,True,'rm')
    text(1132,1030,'Минимум по всей длине каждой линии',23,DIM)
    text(58,1095,'Выгрузка P35M и местная проекция карты. Кромки и ширина в OSM не указаны.',21,INK)
    text(1662,1095,'© Участники OpenStreetMap    ·    ODbL 1.0',20,DIM,False,'rm')
    im.save(opt.out/'PlatformPlan.png')


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--meshes',type=Path,default=Path('Saved/DoorKit/Combined/After'))
    cli.add_argument('--out',type=Path,default=Path('Saved/PlatformRef'))
    diagram(cli.parse_args())
