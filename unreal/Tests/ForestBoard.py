"""From unreal/ after ForestView.py and paired ForestBlender.py:
python3 -B Tests/ForestBoard.py Saved/ForestRange/Views
Projection and registration counts are evaluated before occlusion.
Map © OpenStreetMap contributors, ODbL 1.0.
"""
from pathlib import Path
import hashlib,json,math,sys
import numpy as np
from PIL import Image,ImageDraw,ImageFont
from ForestCells import WORLD

root=Path(sys.argv[1])
v=json.loads((root/'View.json').read_bytes())
render=json.loads((root/'Blender.json').read_bytes())
assert v['index']==2374 and all(v[k]==render[k] for k in ('eye','car','pitch','heading','fov','origin','sector','sites_sha256','registered','components','root_disk','surface'))
assert render['poses']['Before']==render['poses']['After']
assert render['thresholds_m']==v['thresholds_m']
W,H=1800,1610
bg='#101920'
text='#F2F6F9'
secondary='#B4C5CA'
gold='#FFD178'
aqua='#75E3CF'
dim='#344A55'
board=Image.new('RGB',(W,H),bg)
d=ImageDraw.Draw(board)
fonts={}
def font(size,bold):
    if (size,bold) not in fonts:
        fonts[size,bold]=ImageFont.truetype('DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf',size)
    return fonts[size,bold]
def label(x,y,msg,size=22,color=text,bold=False,anchor='la'):
    d.text((x,y),msg,font=font(size,bold),fill=color,anchor=anchor)
def number(n):
    return f'{n:,}'.replace(',',' ')
def line(x0,y0,x1,y1,color=dim,w=2):
    d.line((x0,y0,x1,y1),fill=color,width=w)
label(42,20,'ХАРОВСК     /     ДИАГНОСТИКА ЗАГРУЗКИ ДЕРЕВЬЕВ',21,aqua,True)
label(1758,20,'P35M    ×    BLENDER CYCLES    /    БЕЗ UE',21,gold,True,'ra')
label(40,57,'Лес на дальнем плане',47,text,True)
label(1758,72,'Ось 37 в world.json   ·   шаг 2374   ·   обзор 73°   ·   наклон −11°',23,secondary,False,'ra')
# One fixed normalized crop, no perspective or exposure changes.
crop=(.744,.151,.998,.318)
sources=[]
for i,state in enumerate(('Before','After')):
    x=42+869*i
    label(x,130,'До' if not i else 'После',29,gold if not i else aqua,True)
    label(x+846,135,'По расстоянию до плитки' if not i else 'С проверкой групп по стволам',22,secondary,False,'ra')
    path=root/(state+'.png')
    im=Image.open(path).convert('RGB')
    sources.append(im)
    assert im.width==render['width'] and abs(im.width*9/16.-im.height)<1
    board.paste(im.resize((846,476),Image.Resampling.LANCZOS),(x,180))
    box=tuple(round(a*sz) for a,sz in zip(crop,(im.width,im.height)*2))
    a,b,c,e=tuple(round(q*s) for q,s in zip(crop,(846,476)*2))
    d.rectangle((x+a,180+b,x+c,180+e),outline=bg,width=5)
    d.rectangle((x+a+1,181+b,x+c-1,179+e),outline=gold if not i else aqua,width=3)
    piece=im.crop(box)
    board.paste(piece.resize((846,round(846*piece.height/piece.width)),Image.Resampling.LANCZOS),(x,710))
label(42,666,'Один и тот же участок горизонта',23,text,True)
near,far=map(round,v['distances'])
label(1758,666,f'Фрагмент исходного кадра   ·   дополнительные деревья на расстоянии {near}–{far} м',21,secondary,False,'ra')
line(42,1048,1758,1048)
label(42,1064,'Сектор перед камерой',26,text,True)
label(756,1064,'Регистрация объектов',26,text,True)
# Project world coordinates to a plan view. Heading points up. 1 metre = 1.0 px.
map_image=Image.new('RGB',(676*2,422*2),'#172630')
md=ImageDraw.Draw(map_image)
eye=np.array(v['eye'][:2])
forward=np.array(v['heading'])
right=np.array([-forward[1],forward[0]])
def project(p):
    q=np.array(p)-eye
    return (round(676+2*(q@right)),round(810-2*(q@forward)))
def point(distance,delta):
    return project(eye+distance*(forward*math.cos(delta)+right*math.sin(delta)))
angle=math.radians(.5*v['fov'])
for linepoints in json.loads(WORLD.read_bytes())['roads']:
    p=[project(np.array(pt[:2])*.01) for pt in linepoints]
    md.line(p,fill='#36515C',width=4)
for radius in (100.,200.,310.,390.):
    arc=[point(radius,a) for a in np.linspace(-angle,angle,128)]
    md.line(arc,fill='#658693' if radius<390 else '#BDCFCE',width=3)
for side in (-angle,angle):md.line([project(eye),point(390.,side)],fill='#8CA5AE',width=3)
for new in (False,True):
    for path,x,y,z,yaw,scale,old,live,trunk,sector,tile,index in v['plants']:
        if not trunk or not live or old==new or not sector:continue
        a,b=project((x,y))
        r=6 if new else 4
        md.ellipse((a-r,b-r,a+r,b+r),fill=gold if new else aqua)
q,r=project(eye)
md.polygon([(q-12,r+6),(q+12,r+6),(q,r-18)],fill=text)
board.paste(map_image.resize((676,422),Image.Resampling.LANCZOS),(42,1115))
for radius in (310,390):
    a,b=point(radius,0.)
    x,y=42+a//2,1115+b//2
    d.rectangle((x-39,y-11,x+39,y+11),fill=bg)
    label(x,y,f'{radius} м',16,text,True,'mm')
label(398,1504,'Камера',17,secondary)
label(762,1121,'Число объектов',20,secondary)
label(1475,1121,'До',21,gold,True,'ra')
label(1758,1121,'После',21,aqua,True,'ra')
for j,(k,desc) in enumerate((('sector','Стволы в секторе 73°'),('root_disk','Стволы в круге 390 м'),('registered','Все экземпляры растений'),('components','Компоненты ISM'))):
    top=1160+54*j
    line(758,top-8,1758,top-8)
    label(760,top,desc,26)
    label(1475,top,number(v[k][0]),27,text,True,'ra')
    label(1758,top,number(v[k][1]),27,aqua,True,'ra')
line(758,1368,1758,1368)
for x,color,msg in [(758,aqua,'Загружены в обоих случаях'),(1230,gold,'Добавлены в секторе')]:
    d.ellipse((x,1396,x+15,1411),fill=color)
    label(x+27,1387,msg,21)
added=v['sector'][1]-v['sector'][0]
label(758,1436,f'Дополнительно загружено {added} деревьев. Часть закрыта домами и кронами.',22,secondary)
enter,root_enter,hold=v['thresholds_m']
label(758,1477,f'Подсчёт до проверки видимости. Пороги загрузки {enter} и {root_enter} м, выгрузки {hold} м.',22,secondary)
line(42,1548,1758,1548)
label(42,1562,f'Источник — Posadka35 P35M, Sites.csv и world.json   ·   {render["renderer"]}, {render["samples"]} spp   ·   © OpenStreetMap contributors, ODbL 1.0',19,secondary)
board.save(root/'ForestBoard.jpg',quality=96,subsampling=0)
# Identical camera frustum and region. Pixel differences are not a count of visible trees.
a,b=map(lambda im:np.asarray(im,dtype='i2'),sources)
delta=abs(a-b).max(2)
x,y,right_edge,bottom=box
sub=delta[y:bottom,x:right_edge]
assert np.sum(sub>=48)>20
metrics=dict(index=v['index'],camera_xyz_m=v['eye'],crop_xyxy_px=box,crop_pixels=int(sub.size),delta_48=int(np.sum(sub>=48)),
             renderer=render['renderer'],width=render['width'],samples=render['samples'],registered=v['registered'],
             sha256={state:hashlib.sha256((root/(state+'.png')).read_bytes()).hexdigest() for state in ('Before','After')})
(root/'Comparison.json').write_text(json.dumps(metrics,indent=2))
print(metrics)
