"""YardPlan.png and YardCells.csv. Run after TreeYardCheck.py with the same --out.
Static plan in world metres from P35M. Map © OpenStreetMap contributors, ODbL 1.0.
"""
from collections import Counter
import csv
import json
import numpy as np
from PIL import Image, ImageDraw
from KharovskPoints import cell
from NorthPlants import DATA, check, parts, write
from SpruceSoil import SPECIES, configure, files
from TreePlan import (S,INK,MUTED,SEA,OLD,PAPER,FIELD,viewport,arrow,dot,indicator,
                      label,px,line)

# Object descriptions from the surrounding detail mesh, not just the shader ID.
# Offset of the number relative to the old root in the city overview.
REVIEW = {
    (4,9,66): ('Скамейка',(52,20)),
    (5,6,6): ('Скамейка',(51,-19)),
    (15,5,24): ('Сплошная ограда',(36,43)),
    (15,6,12): ('Дуговая лестница',(-54,-12)),
    (34,5,1): ('Сплошная ограда',(-30,-20)),
    (34,9,11): ('Штакетник',(22,36)),
    (51,7,12): ('Т-образная опора',(-39,26)),
    (54,9,1): ('Штакетник',(-41,18)),
    (66,5,37): ('Надземные трубы',(-31,-32)),
    (99,5,9): ('Стенка бокса',(49,-22)),
    (106,10,4): ('Т-образная опора',(13,35)),
    (133,7,6): ('Стойка у стены',(-10,46)),
    (133,9,32): ('Штакетник',(37,-19))
}
LIMITATIONS = {
    'vertical':'Статическое пересечение выше 15 см. Видимость из машины не проверена.',
    'cutout':'Альфа MI80 выше 0,90 на mip0. Видимость при фильтрации и на дальних mip не проверена.',
    'overhead':'Наклонные грани выше 3 м. Видимость из машины не проверена.'
}
GOLD = '#bd7e24'

def key(r):
    return int(r['tile']),int(r['name'].split('_')[1]),int(r['instance'])


def collect(out):
    def read(name):
        with (out/('Yard'+name+'.csv')).open(encoding='utf-8') as f:
            return list(csv.DictReader(f))
    moves = {key(m):m for m in read('Moves')}
    targets = {key(m):m for m in read('Targets')}
    proof = read('Proof')
    check(moves.keys()==targets.keys()==REVIEW.keys() and len(proof)==23,'review yard inputs')
    rows = []
    for k,t in targets.items():
        m = moves[k]
        old,new = [np.array([float(m[state+'_'+c+'_cm'])*.01 for c in 'xy']) for state in ('old','new')]
        check(abs(np.linalg.norm(new-old)-float(m['shift_m']))<1.e-6,'move length')
        tests = [r for r in proof if key(r)==k]
        stages = {'Near','Mid','Far'} if m['name'] in SPECIES else {'Near'}
        check({r['lod'] for r in tests}==stages,'missing LOD')
        before = sum(int(r['prior_whole_pairs']) for r in tests)
        after = sum(int(r['proposed_buffered_pairs']) for r in tests)
        check(int(t['hits'])>0 and int(t['after_hits'])==0 and before>0 and after==0,'yard collision')
        rows.append(dict(key=k,old=old,new=new,cell=cell(*old),dest=cell(*new),t=t,m=m,
                         before=before,after=after,count=len(tests)))
    rows.sort(key=lambda r:(r['cell']=='-',r['cell'],r['key']))
    table = []
    for i,r in enumerate(rows,1):
        r['index'] = i
        t,m = r['t'],r['m']
        table.append([i,r['cell'],r['dest'],t['tile'],t['name'],t['instance'],
                      'detail_'+t['tile'],REVIEW[r['key']][0],t['class'],t['materials'],
                      m['shift_m'],t['high_m'],t['hits'],t['after_hits'],r['count'],
                      r['before'],r['after'],m['road_gap_lower_m'],LIMITATIONS[t['class']]])
    write(out/'YardCells.csv','id old_cell new_cell tile name instance mesh obstacle category materials '
          'shift_m high_m prior_edge_hits after_edge_hits lod_count prior_whole_pairs proposed_buffered_pairs '
          'road_gap_lower_m visibility_limit',table)
    check(all(r['cell']==r['dest'] for r in rows),'cell changed')
    print('KharovskPoints.cell',dict(Counter(r['cell'] for r in rows)))
    return rows


def overview(world,rows,w,h):
    im = Image.new('RGB',(w*S,h*S),FIELD)
    d = ImageDraw.Draw(im)
    scale = .142
    view = viewport(np.array([-130.,192.]),scale,w,h)
    for j,t in enumerate(world['tiles']):
        if not t['mesh']:
            continue
        for mi,v,f in parts(DATA/'meshes'/(t['mesh']+'.p35')):
            if mi not in (65,68,70):
                continue
            q = v[f]
            a,b = q[:,1]-q[:,0],q[:,2]-q[:,0]
            roofs = q[abs(a[:,0]*b[:,1]-a[:,1]*b[:,0])>2.]
            for tri in view(roofs[:,:,:2]+np.array(t['center'][:2])*.01):
                d.polygon(px(tri),fill='#acbbb5')
    for road in world['roads']:
        line(d,view(np.array(road)*.01),'#acbbc3',1.7)
    for road in world['roads']:
        line(d,view(np.array(road)*.01),PAPER,.7)
    # Grid limits reproduce KharovskPoints.cell. Points beyond stay outside.
    a,b = view([-1577.3,1972.4])
    dx,dy = scale*890.2,scale*728.075
    for j in range(5):
        x,y = a+dx*j,b+dy*j
        line(d,[(a,y),(a+4*dx,y)],'#73948f',1)
        line(d,[(x,b),(x,b+4*dy)],'#73948f',1)
        if j<4:
            dot(d,[x+dx/2,b+4*dy+16],12,PAPER)
            label(d,x+dx/2,b+4*dy+16,'ABCD'[j],15,MUTED,True,'mm')
            label(d,a-16,y+dy/2,str(j+1),15,MUTED,True,'mm')
    for r in rows:
        point = view(r['old'])
        badge = point+REVIEW[r['key']][1]
        color = OLD if r['cell']=='-' else INK
        line(d,[point,badge],'white',3)
        line(d,[point,badge],color,1.5)
        dot(d,point,3,color,'white',.7)
        dot(d,badge,13,color,'white',1)
        label(d,*badge,str(r['index']),14,'white',True,'mm')
    indicator(d,w,h,scale,250)
    return im


def detail(scene,r,w,h):
    a,b = r['old'],r['new']
    center = (a+b)*.5
    scale = min(w/(abs(b[1]-a[1])+5.),h/(abs(b[0]-a[0])+6.),w/11.)
    view = viewport(center,scale,w,h)
    im = Image.new('RGB',(w*S,h*S),FIELD)
    d = ImageDraw.Draw(im)
    for ax,dim,sign in ((0,h,1),(1,w,-1)):
        offset = (dim*.5-sign*center[ax]*scale)%(2*scale)
        for q in np.arange(offset,dim,2*scale):
            line(d,[(0,q),(w,q)] if ax==0 else [(q,0),(q,h)],'#d2e2da',.8)
    items = []
    for j,kind,path,origin in scene:
        if np.abs(origin[:2]-center).max()>280.:
            continue
        for mi,v,f in parts(path):
            if mi==78 or not len(f):
                continue
            tri = view(v[f,:2]+origin[:2])
            keep = ((tri.max(1)>=[0,0])&(tri.min(1)<=[w,h])).all(1)
            if not keep.any():
                continue
            active = kind=='deco' and j==r['key'][0] and str(mi) in r['t']['materials'].split()
            layer = 3 if active else (2 if kind=='deco' else (0 if mi in (63,75) else 1))
            items.append((layer,tri[keep]))
    for layer,triangles in sorted(items,key=lambda p:p[0]):
        color = ['#c1cfd6','#ced4ce','#93aaa4',GOLD][layer]
        for t in triangles:
            d.polygon(px(t),fill=color)
            if layer in (2,3):
                line(d,np.vstack((t,t[0])),color,2.4 if layer==3 else 1.25)
    arrow(d,view(a),view(b),r['m']['name'] in SPECIES)
    indicator(d,w,h,scale,2)
    return im


def number(x):
    return f'{float(x):.2f}'.replace('.',',')


def draw(opt,world,rows):
    panels = [(4,9,66),(66,5,37),(34,9,11)]
    scene = list(files(opt,world))
    w,h,pad = 690,490,42
    side,gutter = 366,18
    W,H = 2*pad+w+3*(side+gutter),1348
    im = Image.new('RGB',(W*S,H*S),PAPER)
    d = ImageDraw.Draw(im)
    label(d,pad,30,'ХАРОВСК     /     ДВОРЫ     /     ПРОВЕРКА ГЕОМЕТРИИ P35M',17,SEA,True)
    label(d,pad,79,'13 деревьев у оград и дворовых построек',38,INK,True)
    label(d,pad,119,'5 елей и 8 берёз на 10 плитках UE   ·   После переноса ни одно из этих деревьев не пересекает дворовые объекты',18,MUTED)
    arrow(d,[1300,46],[1370,46])
    label(d,1390,46,'Перенос ели',17,INK,True)
    arrow(d,[1550,46],[1620,46],False)
    label(d,1640,46,'Перенос берёзы',17,INK,True)
    line(d,[(1300,86),(1371,86)],GOLD,4)
    label(d,1390,86,'Детали с указанными материалами',17,MUTED)
    y = 178
    label(d,pad,153,'Ячейки проверки    /    Номера в таблице',18,INK,True)
    im.paste(overview(world,rows,w,h),(pad*S,y*S))
    for j,k in enumerate(panels):
        x = pad+w+gutter+j*(side+gutter)
        r = next(r for r in rows if r['key']==k)
        label(d,x,153,str(r['index'])+'    '+REVIEW[k][0],18,INK,True)
        label(d,x+side,153,number(r['m']['shift_m'])+' м',17,SEA,True,'rm')
        im.paste(detail(scene,r,side,h),(x*S,y*S))
    Y = y+h+34
    X = [54,128,243,390,615,890,1070,1200,1370,1490,1650]
    headers = ['№','Ячейка','Плитка','Модель / №','Объект','MI','Сдвиг, м','Верх, м','LOD','Пары до','После с ветром']
    for x,title in zip(X,headers):
        label(d,x,Y,title,17,MUTED,True)
    for i,r in enumerate(rows):
        y = Y+37+i*34
        t = r['t']
        if i%2==0:
            d.rectangle((pad*S,(y-16)*S,(W-pad)*S,(y+16)*S),fill='#e7efea')
        if i>0 and r['cell']!=rows[i-1]['cell']:
            line(d,[(pad,y-17),(W-pad,y-17)],'#becfc9')
        out = r['cell']=='-'
        vals = [r['index'],'Вне' if out else r['cell'],'detail_'+t['tile'],t['name']+' / '+t['instance'],
                REVIEW[r['key']][0],' '.join(sorted(t['materials'].split())),number(r['m']['shift_m']),
                number(t['high_m']),r['count'],r['before'],r['after']]
        for j,(x,v) in enumerate(zip(X,vals)):
            color = SEA if j==10 else OLD if out and j in (0,1) else INK
            label(d,x,y,str(v),17,color,j in (0,1,10))
    line(d,[(pad,1172),(W-pad,1172)],'#b7c9c3',1)
    notes = [
        'Два ствола севернее границы сетки отмечены как «Вне». Все 13 остались в своих ячейках или за их пределами. Север на картах вверху.',
        '«Верх» — высшая точка контакта ствола над грунтом. Пары треугольников посчитаны по всем указанным LOD дерева и статической геометрии.',
        'После переноса учтён запас на ветер 4 см для ели и 9 см для берёзы. У штакетника проверена альфа > 0,90 на mip0. Видимость в игре требует проверки.',
        '© Участники OpenStreetMap, ODbL 1.0   ·   Схема по геометрии проекта UE 5.6   ·   Позиции деревьев подобраны для игры, наземной съёмки нет.'
    ]
    for i,text in enumerate(notes):
        label(d,pad,1201+36*i,text,17,MUTED)
    im.resize((W,H),Image.Resampling.LANCZOS).save(opt.out/'YardPlan.png')


if __name__=='__main__':
    options = configure()
    draw(options,json.loads((DATA/'runtime/world.json').read_bytes()),collect(options.out))
