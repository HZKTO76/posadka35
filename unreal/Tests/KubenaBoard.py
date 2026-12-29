"""Из unreal/ после обоих ракурсов Blender — python3 -B Tests/KubenaBoard.py Saved/RootWater"""
from pathlib import Path
import hashlib
import json
import sys

from PIL import Image, ImageDraw, ImageFont


def verify(ok,message):
    if not ok:raise ValueError(message)


def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()


def image_pair(folder,water):
    before,after=[folder/(s+'.png') for s in ('Before','After')]
    view=json.loads((folder/'View.json').read_bytes())
    data=json.loads((folder/'Blender.json').read_bytes())
    same=('registered','components','root_disk','sector')
    verify(data['poses']['Before']==data['poses']['After'] and
           all(data[k][0]==data[k][1] for k in same),'different cameras or vegetation')
    verify(all(p[6]==p[7] for p in view['plants']) and
           all(Path(s[0]).stem!='detail_73' for s in view['static']),'unexpected group')
    v=[a for p,a in data['assets'].items() if Path(p).name=='kubena_73.p35']
    verify(len(v)==1 and v[0]['sha256']==water and v[0]['triangles']==data['added_triangles']==274,
           'stale water mesh in '+str(folder))
    verify(data['road']==264 and data['car']==[-1577.3,212.8] and data['water'][1:]==[-1430.,-390.,0.],
           'water tile or camera station drift')
    verify(data['meadow_sha256']==digest(folder/'Flora.json') and
           data['tree_cells_sha256']==digest(Path(view['cells'])),'stale vegetation')
    verify(before.is_file() and after.is_file() and digest(before)!=digest(after),'missing pair')
    return [Image.open(p).convert('RGB') for p in (before,after)],data


def draw(out):
    water=digest(out/'kubena_73.p35')
    frames=[]
    for name,height in [('High',36.),('Bank',2.4)]:
        pair,data=image_pair(out/name,water)
        verify(abs(data['eye'][2]-data['surface'][3]-height)<1.e-5,'height offset')
        frames.extend(pair)
    w,h=frames[0].size
    verify(all(im.size==(w,h) for im in frames) and w>=800,'rerender at width >=800')
    result=Image.new('RGB',(2*w+72,2*h+265),'#101822')
    pen=ImageDraw.Draw(result)
    def label(x,y,t,size,bold=False,color='#e2eaf4'):
        try:font=ImageFont.truetype('DejaVuSans'+('-Bold' if bold else '')+'.ttf',size)
        except OSError:font=ImageFont.truetype('arialbd.ttf' if bold else 'arial.ttf',size)
        pen.text((x,y),t,font=font,fill=color)
    label(24,17,'Кубена  /  ул. Набережная, начало дороги 264',34,True)
    label(24,73,'До    ·    Декор 73 выгружен',24,True,'#ffbe9f')
    label(w+48,73,'После    ·    Вода загружена отдельно',24,True,'#7ddcd2')
    for i,im in enumerate(frames):
        x=24+(w+24)*(i%2)
        y=114+(h+16)*(i//2)
        result.paste(im,(x,y))
    label(24,2*h+145,'Blender Cycles    /    P35M проекта    /    Верхняя камера на 36 м над дорогой, нижняя на 2,4 м. В каждой паре один ракурс.',21,True)
    label(24,2*h+184,'Сравнение регистрации одной поверхности MI167. Рельеф MI78, деревья и свет одинаковы. Стекло, освещение и LOD приближённые.',20)
    label(24,2*h+220,'Кадры вне UE 5.6. Источник геометрии — «Посадка 35». Карта © участники OpenStreetMap, ODbL 1.0.',19,False,'#a9bdd2')
    result.save(out/'KubenaBoard.jpg',quality=96,subsampling=0)
    print('paired cameras verified, water',water)


if __name__=='__main__':
    draw(Path(sys.argv[1]))
