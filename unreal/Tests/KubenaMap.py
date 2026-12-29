"""Холодная и тёплая регистрация на осях дорог в метрах UE.
Из unreal/ после Kubena.cpp и экспорта NorthEnd —
python3 -B Tests/KubenaMap.py Saved/RootWater/Kubena --end Saved/NorthEnd --out Saved/RootWater
Карта P35M, игровая кромка MI78 при Z=-2 м. © участники OpenStreetMap, ODbL 1.0.
"""
import json
from pathlib import Path
import subprocess
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy.spatial import cKDTree

from NorthPlants import DATA, parts, write, check
from RootWater import configure, distances, files, geometry167, segments


def roads(exe,world,city):
    north=subprocess.check_output([exe,'--north'],text=True)
    route=np.fromstring(north,sep=' ').reshape(-1,2)
    check(len(route)==49 and np.allclose(route[0],np.array(world['roads'][151][-1])*.01) and
          np.allclose(route[-1],np.array(world['roads'][229][0])*.01),'north insert')
    paths=[np.array(p)*.01 for p in world['roads']]+[route]
    labels=[p[4] for p in city['E']]+['Молодёжная ул.']
    check(len(paths)==len(labels)==300,'axes')
    q=[]
    ids=[]
    for index,p in enumerate(paths):
        groups=[np.linspace(a,b,int(np.ceil(np.linalg.norm(b-a))),endpoint=False)
                for a,b in segments(p)]
        xyz=np.vstack(groups+[p[-1:]])
        check(np.linalg.norm(np.diff(xyz,axis=0),axis=1).max()<=1.000001,'road station spacing')
        q.append(xyz)
        ids.extend([index]*len(xyz))
    return np.concatenate(q),np.array(ids),labels,paths


def coverage(exe,q,ids,coast,c):
    # An upper bound for nearest-midpoint error excludes distant roads safely.
    far=np.linalg.norm(coast[:,1]-coast[:,0],axis=1).max()*.5
    d=cKDTree(coast.mean(1)).query(q)[0]
    close=d<=760.+far
    d[close]=distances(q[close],coast)
    d[~close]=np.inf
    offset=q-c
    nums=''.join(f'{x*100.:.8f} {y*100.:.8f}\n' for x,y in offset)
    status=subprocess.check_output([exe,'--probe'],input=nums,text=True)
    active=np.fromstring(status,sep=' ',dtype=int).reshape(-1,2).astype(bool)
    extent=abs(offset).max(1)
    live=np.array([extent<460.,extent<=520.,extent<890.,extent<=950.,*active.T])
    check(len(q)==len(active) and (live[0]<=live[1]).all() and (live[2]<=live[3]).all() and
          (live[4]<=live[5]).all() and live[4,d<760.].all(),'river coverage')
    candidates=(d<=390.)&~live[1]
    i=np.where(candidates)[0][np.argmin(d[candidates])]
    check(ids[i]==264 and d[i]<14.62 and live[3,i] and live[4,i],'Naberezhnaya')
    print('nearest missed warm',ids[i],q[i],round(d[i],4))
    return d,live,i


def clipped(p,axis,bound,above):
    mask=p[:,axis]>=bound if above else p[:,axis]<=bound
    if mask.all(): return p
    if not mask.any(): return p[:0]
    points=[]
    for i in range(len(p)):
        a,b=p[i-1],p[i]
        if mask[i]!=mask[i-1]:
            points.append(a+(b-a)*((bound-a[axis])/(b[axis]-a[axis])))
        if mask[i]: points.append(b)
    return np.asarray(points)


def wet(scene,box,probe):
    lo,hi=box.min(0),box.max(0)
    whole=visible=unsupported=0.
    polys=[]
    for _,key,path,o in scene:
        if key!='mesh': continue
        for m,v,f in parts(path):
            if m!=78: continue
            g=v[f]+o
            near=((g[:,:,:2].max(1)>lo)&(g[:,:,:2].min(1)<hi)).all(1)
            for t in g[near]:
                for j in range(2):
                    t=clipped(t,j,lo[j],True)
                    t=clipped(t,j,hi[j],False)
                if not len(t): continue
                def area(z):
                    x,y=z[:,:2].T
                    return abs(x@np.roll(y,1)-np.roll(x,1)@y)*.5
                a=area(t)
                whole+=a
                w=clipped(t,2,-2.,False)
                b=area(w) if len(w) else 0.
                if max(abs(probe-o[:2]))>=890.:
                    unsupported+=a-b
                if b>0.:
                    visible+=b
                    polys.append(w[:,:2])
    print('integrals m², terrain inside rectangle, below -2, dry outside active main tiles at 264',
          np.round([whole,visible,unsupported],1))
    return polys


def draw(out,roads,q,d,live,marker,polys):
    S=2
    img=Image.new('RGB',(1780*S,1040*S),'#101924')
    pen=ImageDraw.Draw(img)
    ink='#ecf5f9'
    dim='#b3c5d4'
    orange='#ff8971'
    blue='#28668e'
    green='#49e6ab'
    yellow='#ffd775'
    def font(sz,bold):
        family='DejaVuSans'+('-Bold' if bold else '')+'.ttf'
        try: return ImageFont.truetype(family,sz*S)
        except OSError: return ImageFont.truetype('arialbd.ttf' if bold else 'arial.ttf',sz*S)
    def text(x,y,s,size=22,color=ink,bold=False,anchor='la'):
        pen.text((x*S,y*S),s,font=font(size,bold),fill=color,anchor=anchor)
    text(46,31,'Кубена  /  загрузка воды у дорог Харовска',42,bold=True)
    text(46,95,'Холодный старт в каждой точке оси. Шаг до 1 м. В расчёте — точки не далее 390 м от игрового берега.',23,dim)
    zoom=.38
    mask=d<=390.
    check((abs(q[mask]+[1360.,333.])*zoom<[294.,409.]).all(),'map crop')
    for panel,j in enumerate([0,4]):
        x=46+panel*863
        top=208
        W,H=825,593
        pen.rectangle((x*S,top*S,(x+W)*S,(top+H)*S),fill='#1e3040')
        def pos(p):
            return np.array([x+W/2. -zoom*(p[1]+333.),top+H/2.+zoom*(p[0]+1360.)])*S
        tile=Image.new('RGB',(W*S,H*S),'#1e3040')
        ctx=ImageDraw.Draw(tile)
        def local(p):return tuple(pos(p)-[x*S,top*S])
        text(x,152,['До  ·  декор 73','После  ·  отдельная поверхность'][panel],29,bold=True)
        for p in polys:
            ctx.polygon([local(k) for k in p],fill=blue)
        # The same underlying bank is shown twice. Colour on the street = registration.
        for p in roads:
            ctx.line([local(k) for k in p],fill='#627488',width=2*S)
        for status in (True,False):
            shown=mask&(live[j]==status)
            rgb=green if status else orange
            for p in q[shown]:
                a,b=local(p)
                if not (-5<=a<=W*S+5 and -5<=b<=H*S+5): continue
                r=1.85*S
                ctx.ellipse((a-r,b-r,a+r,b+r),fill=rgb)
        p=local(q[marker])
        xx,yy=p
        ctx.line([(xx,yy),(xx-48*S,yy-54*S),(35*S,yy-54*S)],fill=yellow,width=2*S)
        ctx.ellipse((xx-7*S,yy-7*S,xx+7*S,yy+7*S),fill=yellow,outline='#132435',width=S)
        img.paste(tile,(x*S,top*S))
        text(x+34,top+yy/S-82,'Набережная 264',18,yellow,True)
        text(x+W-37,top+19,'С ↑',18,dim,True,'ra')
        xa=x+W-40-zoom*200.
        pen.line((xa*S,(top+H-26)*S,(x+W-40)*S,(top+H-26)*S),fill=ink,width=3*S)
        text(x+W-40,top+H-53,'200 м',17,ink,False,'ra')
        n=int((mask&~live[j]).sum())
        text(x,818,f'Пропуски    {n:,} / {int(mask.sum()):,}'.replace(',',' '),28,orange if n else green,True)
    for x,name,color in [(46,'Берег по MI78',blue),(350,'Вода загружена',green),(650,'Вода отсутствует',orange),
                         (970,'Набережная 264, 14,61 м от кромки',yellow)]:
        pen.rectangle((x*S,888*S,(x+21)*S,909*S),fill=color)
        text(x+32,885,name,21)
    text(46,935,'Расчёт по P35M и функции загрузки C++. Карта показывает регистрацию меша, без проверки видимости лучом или в UE.',19,dim)
    text(46,972,'Источник — геометрия игры, world.json и вставка 299. © участники OpenStreetMap, ODbL 1.0.',19,dim)
    img.resize((1780,1040),Image.Resampling.LANCZOS).save(out/'Kubena.png')


def main():
    exe=Path(sys.argv.pop(1)).resolve()
    opt=configure()
    opt.out.mkdir(exist_ok=True,parents=True)
    world=json.loads((DATA/'runtime/world.json').read_bytes())
    city=json.loads((DATA/'osm.json').read_bytes())
    check(opt.end,'pass --end')
    scene=list(files(opt,world))
    water,_,coast,box=geometry167(scene)
    c=water['detail_73'][1][:2]
    q,ids,names,paths=roads(exe,world,city)
    d,live,marker=coverage(exe,q,ids,coast,c)
    print('all axes, stations',len(paths),len(q))
    print('registered detail/city/water     cold and warm',live.sum(1))
    rows=[]
    for radius in (50.,100.,200.,390.,700.):
        keep=d<=radius
        counts=(~live[:,keep]).sum(1)
        print('radius',int(radius),'stations',keep.sum(),'misses',counts)
        rows.append([int(radius),keep.sum(),*counts])
    write(opt.out/'KubenaCoverage.csv','radius_m stations detail_cold detail_warm city_cold city_warm water_cold water_warm',rows)
    rows=[]
    for j in np.unique(ids[d<=390.]):
        keep=(ids==j)&(d<=390.)
        rows.append([j,names[j],round(d[keep].min(),4),keep.sum(),*(~live[:,keep]).sum(1)])
    write(opt.out/'KubenaRoads.csv','road title nearest_m stations detail_cold detail_warm city_cold city_warm water_cold water_warm',rows)
    polys=wet(scene,box,q[marker])
    draw(opt.out,paths,q,d,live,marker,polys)


if __name__=='__main__':
    main()
