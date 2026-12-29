"""Сравнение одинаковых кадров MirrorView. Аргументы каталог кадров, журнал
кузова, отчёт MirrorClearance, каталог исходных панелей, каталог новых дверей.
"""
from pathlib import Path
import sys,struct,csv,gzip
import numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy.spatial.transform import Rotation

folder,telemetry,report,src,split=map(Path,sys.argv[1:])
def data(p):
    opener=gzip.open if p.suffix=='.gz' else open
    with opener(p,'rt') as stream:
        return {int(r['tick']):r for r in csv.DictReader(stream) if r['trial']=='asphalt'
                and r['side']=='-1' and r['hz']=='120' and r.get('door','10')=='10'}

def trim(path):
    with path.open('rb') as f:
        _,_,n=struct.unpack('<4sII',f.read(12))
        for _ in range(n):
            mat,count,indices=struct.unpack('<III',f.read(12))
            v=np.fromfile(f,'<f',count=count*9).reshape(-1,9)
            if mat==1:
                return v[:,:3].copy()
            f.seek(indices*4,1)
    raise ValueError(path)

body,after=data(telemetry),data(report)
part=trim(split/'niva_mirror_l.p35')
old=set(map(tuple,trim(src/'klassik_10.p35')))
points=np.array([v for v in part if tuple(v) in old])*.01
assert len(points)>=1135
image=Image.new('RGB',(1664,1836),'#101922')
draw=ImageDraw.Draw(image)
def text(x,y,content,color,size,style='Regular',anchor='la'):
    font=ImageFont.truetype('/usr/share/fonts/truetype/open-sans/OpenSans-'+style+'.ttf',size)
    draw.text((x,y),content,fill=color,font=font,anchor=anchor)

def fmt(n,precision):
    return f'{n:.{precision}f}'.replace('.',',')
text(24,14,'Нива 21214    /    Левое зеркало при перевороте','#ebf2f8',38,'Bold')
text(1640,28,'BLENDER 4.3 CYCLES    •    ВНЕ UE','#afc3d5',22,'Bold','ra')
text(24,73,'До    /    часть двери','#ff997c',26,'Semibold')
text(840,73,'После    /    отдельное крепление','#7de3c1',26,'Semibold')
for i,t in enumerate((205,215,257)):
    p,q=body[t],after[t]
    r=Rotation.from_quat([float(p['q'+k]) for k in 'xyzw'])
    low=1000*(float(p['body_z'])+r.apply(points)[:,2].min())
    z=float(q['low_mm'])
    y=116+i*548
    for j,label in enumerate(('before','after')):
        key=f'{t}_wide' if t==257 else f'{t}'
        shot=Image.open(folder/f'{key}_{label}.png')
        assert shot.size==(800,480)
        image.paste(shot,(24+j*816,y))
    y+=493
    text(24,y,f'Такт {t}    •    {fmt(float(p["time"]),3)} с    •    {fmt(float(p["speed"])*3.6,1)} км/ч','#d1ddea',22,'Semibold')
    if i<2:
        text(804,y,f'Под асфальтом на {fmt(-low,1)} мм','#ff997c',22,'Regular','ra')
        text(840,y,f'Зазор между зеркалом и асфальтом  {fmt(z,3)} мм','#7de3c1',22)
    else:
        text(804,y,'Зеркало осталось на двери','#ff997c',22,'Regular','ra')
        text(840,y,'Зеркало скользит по асфальту позади машины','#7de3c1',22)
text(24,1770,'Геометрия P35M и позы C++ при 120 Гц    /    Одинаковые камеры в каждой паре    /    Студийная сцена','#afc3d5',23)
image.save(folder/'NivaMirror.jpg',quality=91,subsampling=0)
