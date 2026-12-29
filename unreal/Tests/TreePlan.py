"""Plot observed tree/roof crossings and 19 proposed moves in city coordinates.
After TreeRoofs.py and TreeMove.py, run python3 -B Tests/TreePlan.py --out Saved/SoilCheck.
Map data © OpenStreetMap contributors, ODbL 1.0. Dates refer to source edits only.
"""
from collections import Counter
import csv
from functools import lru_cache
import hashlib
import math
from pathlib import Path
import xml.etree.ElementTree as XML

import numpy as np
from PIL import Image, ImageDraw, ImageFont

from KharovskPoints import cell
from KharovskScale import OSM,calibration
from NorthPlants import DATA,check,parts,write
from SpruceSoil import SPECIES,configure,files


def box(b):
    e,s,w,h,a = b[:5]
    return np.array([(s-math.sin(a)*x+math.cos(a)*y,-e-math.cos(a)*x-math.sin(a)*y)
                     for x,y in [(-w/2,-h/2),(-w/2,h/2),(w/2,h/2),(w/2,-h/2)]])


def outside(p,q):
    d = np.roll(p,-1,axis=0)-p
    v = q-p
    a = d[:,0]*v[:,1]-d[:,1]*v[:,0]
    if (a>=0).all() or (a<=0).all():
        return 0.
    t = np.clip((v*d).sum(1)/(d*d).sum(1),0.,1.)
    return np.linalg.norm(v-t[:,None]*d,axis=1).min()


def source(reg,coords):
    # Unique four-corner footprint. No translation, rotation or resizing
    # fitted to individual houses. Never transfer a date by proximity alone.
    points = {j:(s,-e) for j,c in coords.items() for e,s in [reg.original(*c)]}
    ways = []
    for el in XML.parse(OSM).iter('way'):
        tags = {t.get('k'):t.get('v') for t in el.iter('tag')}
        ids = [int(n.get('ref')) for n in el.iter('nd')]
        if tags.get('building') and len(ids)==5 and ids[0]==ids[-1] and len(set(ids))==4:
            ways.append((np.array([points[i] for i in ids[:-1]]),el.get('id'),
                         el.get('version'),el.get('timestamp'),tags.get('addr:street','')))
    return ways


def match(ways,wall):
    a = np.array([w[0] for w in ways])
    d = np.linalg.norm(a[:,:,None]-wall,axis=3)
    error = np.maximum(d.min(1).max(1),d.min(2).max(1))
    i,j = np.argsort(error)[:2]
    if error[i]>.10 or error[j]<=.10:
        return None
    return *ways[i],error[i],error[j]


def walls(file,origin,target):
    # The four full-height sides must actually exist in this P35M.
    for mi,v,f in parts(file):
        if mi not in (64,68,76,77):
            continue
        pos = v+origin
        d = np.linalg.norm(pos[:,None,:2]-target,axis=2)
        hit = (d.min(1)[f]<.001).all(1)&(np.ptp(pos[f,2],axis=1)>1.5)
        labels = d.argmin(1)[f[hit]]
        edges = {tuple(sorted(set(r))) for r in labels}
        if edges=={(0,1),(1,2),(2,3),(0,3)}:
            return mi,pos[f[hit]]
    raise ValueError('Missing walls '+str(target.mean(0)))


def load(opt):
    reg,coords,_,_,_,city,world = calibration()
    ways = source(reg,coords)
    scene = {p.stem:(p,origin) for j,key,p,origin in files(opt,world) if key=='mesh'}
    def read(name):
        with (opt.out/name).open(encoding='utf-8') as stream:
            return list(csv.DictReader(stream))
    roofs = {(int(r['tile']),r['species'],int(r['instance'])):r for r in read('Roofs.csv')}
    rows,checks,footprints,attached = [],[],{},{}
    districts = Counter()
    homes = [box(b) for b in city['B']]
    centres = np.array([b.mean(0) for b in homes])
    for r in read('TreeMoves.csv'):
        tile,name,i = key = int(r['tile']),r['name'],int(r['instance'])
        old,new = [np.array([float(r[k+'_'+s+'_cm'])*.01 for s in ('x','y')]) for k in ('old','new')]
        check(abs(np.linalg.norm(new-old)-float(r['shift_m']))<1.e-6,'move length')
        event = roofs[key]
        mesh = event['mesh']
        path,origin = scene[mesh]
        mi = int(event['mi'])
        faces = [int(a) for a in event['faces'].split()]
        v,f = next((v,f) for m,v,f in parts(path) if m==mi)
        involved = v[f[faces]]+origin
        # Keep only the specific roof planes connected along a shared edge.
        # A small separate annex has no assigned building way.
        candidate = np.where(np.linalg.norm(centres-old,axis=1)<160.)[0]
        gap,index = min((outside(homes[j],old),j) for j in candidate)
        near = gap<.60
        result = None
        wall_id = digest = ''
        if near:
            house = homes[index]
            wall_id,actual = walls(path,origin,house)
            original_id,original = walls(DATA/'meshes'/path.name,origin,house)
            check(wall_id==original_id and np.array_equal(actual,original),'building geometry changed')
            digest = hashlib.sha256(actual.astype('<f8').tobytes()).hexdigest()
            result = match(ways,house)
            if result:
                footprints[index] = result
        if not near:
            # Two small shed planes on the outskirts have no reliable way ID.
            # Use the diagonal shared by both triangles of the single roof.
            check(len(faces)==1 and mi==65,'review detached roof')
            z = faces[0]
            involved = v[f[[z,z+1]]]+origin
            check(np.array_equal(involved[0,[0,2]],involved[1,:2]),'review roof diagonal')
            _,raw,idx = next(b for b in parts(DATA/'meshes'/path.name) if b[0]==mi)
            check(np.array_equal(involved,raw[idx[[z,z+1]]]+origin),'shed geometry changed')
            digest = hashlib.sha256(involved.astype('<f8').tobytes()).hexdigest()
        attached[key] = involved
        location = cell(*old)
        districts[tile,location,cell(*new),name in SPECIES] += 1
        rows.append((tile,name,i,old,new,index if near else None,mesh,mi))
        meta = result[1:] if result else ('',)*6
        checks.append([tile,name,i,location,cell(*new),mesh,mi,event['faces'],index if near else '',
                       wall_id,digest,*meta])
    check(len(rows)==len(roofs)==19,'review changed crossings')
    write(opt.out/'TreeBuildings.csv','tile species instance old_cell new_cell mesh roof_mi roof_faces '
          'building_index wall_mi wall_or_shed_xyz_sha256 osm_way version timestamp street corner_max_m second_m',checks)
    groups = sorted({k[:3] for k in districts})
    check(len(footprints)==5 and sum(r[5] in footprints for r in rows)==6,'review OSM correspondence')
    check(len({r[5] for r in rows if r[5] is not None})==12,'review wall contacts')
    summary = []
    for tile in sorted({r[0] for r in rows}):
        chosen = [r for r in rows if r[0]==tile]
        n = sum(r[1] in SPECIES for r in chosen)
        previous,current = [' '.join(sorted(set(cell(*r[field]) for r in chosen))) for field in (3,4)]
        summary.append([tile,n,len(chosen)-n,len(chosen),previous,current,len({r[5] for r in chosen if r[5] in footprints})])
    write(opt.out/'TreeTiles.csv','tile spruces birches total old_cells new_cells dated_houses',summary)
    write(opt.out/'TreeDistricts.csv','tile old_cell new_cell spruces birches total',
          [[*k,districts[k+(True,)],districts[k+(False,)],sum(districts[k+(x,)] for x in (True,False))]
           for k in groups])
    print('verified wall groups',len({r[5] for r in rows if r[5] is not None}),'OSM buildings',len(footprints),
          'paired trees',sum(r[5] in footprints for r in rows))
    print('dated ways',[(j,ref[1],ref[3][:10],round(ref[5],4)) for j,ref in footprints.items()])
    return world,scene,homes,rows,footprints,attached


# Main sheet highlights five locations. The atlas includes every affected tree.
INK = '#19364a'
MUTED = '#506a75'
SEA = '#00796f'
OLD = '#b34b13'
PAPER = '#f7f8f3'
FIELD = '#e4eee9'
WALL = '#8d928e'
HOUSE = '#d4d8d2'
FOCUS = '#f3d1a0'
S = 2


@lru_cache(maxsize=None)
def font(size,bold=False):
    for name in (('NotoSans-Bold.ttf','DejaVuSans-Bold.ttf','arialbd.ttf') if bold else
                 ('NotoSans-Regular.ttf','DejaVuSans.ttf','arial.ttf')):
        try:
            return ImageFont.truetype(name,size*S)
        except OSError:
            continue
    raise ValueError('install Noto Sans or DejaVu Sans')


def label(d,x,y,text,size=18,color=INK,bold=False,anchor='lm'):
    d.text((x*S,y*S),text,font=font(size,bold),fill=color,anchor=anchor)


def px(p):
    return [tuple(q) for q in np.rint(np.asarray(p)*S).astype(int)]


def line(d,p,color,width=1):
    d.line(px(p),fill=color,width=round(width*S),joint='curve')


def dot(d,p,r,color,edge=None,width=1):
    x,y = p
    d.ellipse(((x-r)*S,(y-r)*S,(x+r)*S,(y+r)*S),fill=color,outline=edge,width=round(width*S))


def arrow(d,a,b,tree=True):
    a,b = np.array(a),np.array(b)
    v = b-a
    length = np.linalg.norm(v)
    u = v/length
    side = np.array([-u[1],u[0]])
    h = min(11.,length*.20)
    radius = min(7.,length*.16)
    tip = b-u*(radius+2.)
    for color,wide in [('white',7),(INK,3.4)]:
        line(d,[a,b],color,wide)
        line(d,[tip+(-u+side*.58)*h,tip,tip+(-u-side*.58)*h],color,wide)
    dot(d,a,radius+2,'white')
    dot(d,a,radius,'white',OLD,3.4)
    if tree:
        dot(d,b,radius+1.8,'white')
        dot(d,b,radius,SEA)
    else:
        for r,c in ((radius+3.,'white'),(radius+1.,SEA)):
            d.polygon(px([b+[0,-r],b+[r,0],b+[0,r],b+[-r,0]]),fill=c)


def panel_data(scene,rows):
    # Grey roads and sand-coloured roof planes are projections of real paired
    # triangles. The same 2D view is used for both root coordinates.
    points = np.array([r[3] for r in rows])
    groups = {k:[] for k in ('roof','road')}
    for name,(file,offset) in scene.items():
        for mi,v,f in parts(file):
            if mi not in (63,75,65,68,70,80):
                continue
            t = (v+offset)[f]
            low,high = t[:,:,:2].min(1),t[:,:,:2].max(1)
            if not (((points>=low.min(0)-85.)&(points<=high.max(0)+85.)).all(1)).any():
                continue
            q = t[:,:,:2]
            a,b = q[:,1]-q[:,0],q[:,2]-q[:,0]
            ok = abs(a[:,0]*b[:,1]-a[:,1]*b[:,0])>.12
            if ok.any():
                groups['road' if mi in (63,75) else 'roof'].append(q[ok])
    return {k:np.vstack(v) for k,v in groups.items() if v}


def viewport(center,scale,w,h):
    def view(p):
        delta = np.asarray(p)-center
        return np.stack((w*.5-delta[...,1]*scale,h*.5+delta[...,0]*scale),axis=-1)
    return view


def indicator(d,w,h,scale,length):
    start = np.array([20.,h-18.])
    end = start+[length*scale,0]
    d.rounded_rectangle((9*S,(h-57)*S,(end[0]+12)*S,(h-6)*S),radius=6*S,fill=PAPER)
    label(d,start[0],h-40,f'{length} м',16,INK,True)
    line(d,[start-[0,6],start,end,end-[0,6]],INK,2)
    dot(d,[w-28,32],21,PAPER)
    label(d,w-28,23,'С',14,INK,True,'mm')
    d.polygon(px([[w-28,32],[w-22,46],[w-28,43],[w-34,46]]),fill=INK)


def zoom(data,indices,w,h):
    world,scene,homes,rows,ways,attached,shapes = data
    active = [rows[i] for i in indices]
    roots = np.array([q for r in active for q in r[3:5]])
    center = .5*(roots.min(0)+roots.max(0))
    span = np.ptp(roots,axis=0)
    scale = min(w/(span[1]+16.),h/(span[0]+13.),w/32.)
    if indices==[0]:
        scale = min(scale,w/63.)
        center[0] -= 7.
    view = viewport(center,scale,w,h)
    im = Image.new('RGB',(w*S,h*S),FIELD)
    d = ImageDraw.Draw(im)
    spacing = 10. if scale<15. else 5.
    for ax,dim,sign in ((0,h,1),(1,w,-1)):
        offset = (dim*.5-sign*center[ax]*scale)%(spacing*scale)
        for q in np.arange(offset,dim,spacing*scale):
            line(d,[(0,q),(w,q)] if ax==0 else [(q,0),(q,h)],'#d9e5df',.7)
    def included(q):
        return ((q.max(1)>=[0,0])&(q.min(1)<=[w,h])).all(1)
    for kind,color in (('road','#b8c6ce'),('roof','#cbcfc9')):
        triangles = view(shapes[kind])
        for t in triangles[included(triangles)]:
            d.polygon(px(t),fill=color,outline=color,width=S)
    houses = view(np.array(homes))
    targets = {r[5] for r in active}
    for i in np.where(included(houses))[0]:
        focused = i in targets
        d.polygon(px(houses[i]),fill=FOCUS if focused else HOUSE,outline='#916840' if focused else WALL,
                  width=(2 if focused else 1)*S)
    for r in active:
        if r[5] is None:
            a,b = attached[r[:3]]
            quad = np.vstack((a,b[2]))[:,:2]
            d.polygon(px(view(quad)),fill=FOCUS,outline='#916840',width=2*S)
    for i,r in enumerate(active,1):
        a,b = view(r[3]),view(r[4])
        arrow(d,a,b,r[1] in SPECIES)
        if len(active)>1:
            p = a+np.array([-23.,0.])
            dot(d,p,11,INK)
            label(d,*p,str(i),14,'white',True,'mm')
    indicator(d,w,h,scale,5 if scale>10. else 10)
    return im


def city_map(data,w,h):
    world,scene,homes,rows,ways,attached,_ = data
    im = Image.new('RGB',(w*S,h*S),FIELD)
    d = ImageDraw.Draw(im)
    scale = min(w/4420.,h/3460.)
    view = viewport(np.array([-160.,185.]),scale,w,h)
    for home in homes:
        d.polygon(px(view(home)),fill='#849893')
    for road in world['roads']:
        line(d,view(np.array(road)*.01),'#a9b8c3',1.55)
    for road in world['roads']:
        line(d,view(np.array(road)*.01),'#fdfcf5',.65)
    offsets = {132:(-16,48),120:(-1,-18),108:(29,48),24:(-6,-18),
               133:(-27,49),44:(31,-18),119:(0,49),96:(10,44),22:(-33,15)}
    for tile,off in offsets.items():
        pts = [view(r[3]) for r in rows if r[0]==tile]
        pt = np.mean(pts,axis=0)
        x,y = pt+off
        for a in pts:
            line(d,[a,[x,y]],SEA,1.5)
            dot(d,a,3,OLD)
        d.rounded_rectangle(((x-22)*S,(y-13)*S,(x+22)*S,(y+13)*S),radius=6*S,fill=INK)
        label(d,x,y,str(tile),16,'white',True,'mm')
    indicator(d,w,h,scale,500)
    return im


def draw(data,out,atlas):
    rows,ways = data[3:5]
    panels = [([0],'Молодёжная  ·  ель № 86'),([10,12],'Герцена  ·  две ели'),
              ([14,15,16],'Три ели у одного дома'),([1,2,17],'Две ели и берёза у перекрытий'),
              ([18],'Берёза у длинного здания')]
    if atlas:
        groups = [[0],[1],[2,17],[3],[18],[4],[5],[6],[7],[8],[9],[10,12],[11,13],[14,15],[16]]
        check(sorted(sum(groups,[]))==list(range(19)),'missing tree')
        panels = []
        for ids in groups:
            r = rows[ids[0]]
            title = 'Здание B'+str(r[5]) if r[5] is not None else 'Отдельная кровля'
            if r[5] in ways:
                title = ways[r[5]][4]
            panels.append((ids,title))
    else:
        panels.insert(0,([], 'Харовск  ·  9 плиток UE'))
    w,h = (620,314) if atlas else (640,389)
    pad,gutter,header = 44,22,151
    W = pad*2+w*3+2*gutter
    H = header+(h+119)*(len(panels)//3)+105
    im = Image.new('RGB',(W*S,H*S),PAPER)
    d = ImageDraw.Draw(im)
    label(d,pad,33,'ХАРОВСК    /    ПЛАН ПЕРЕСАДОК    /    P35M',17,SEA,True)
    label(d,pad,87,'Все 19 деревьев' if atlas else 'Стволы у крыш и перекрытий',42,INK,True)
    label(d,pad,129,'17 елей и 2 берёзы   ·   Сдвиг от 4,16 до 13,70 м   ·   Центр ствола заглублён на 5 см',19,MUTED)
    x = W-pad-592
    arrow(d,[x+12,77],[x+98,77])
    label(d,x+121,77,'С прежнего места',19,INK,True)
    dot(d,[x+390,77],7,SEA)
    label(d,x+405,77,'Ель',18)
    d.polygon(px([[x+474,68],[x+483,77],[x+474,86],[x+465,77]]),fill=SEA)
    label(d,x+492,77,'Берёза',18)
    label(d,W-pad,128,'Вид сверху   ·   Север вверху   ·   Масштаб указан на каждой карте',17,MUTED,False,'rm')
    for j,(ids,name) in enumerate(panels):
        x = pad+(w+gutter)*(j%3)
        y = header+(j//3)*(h+119)
        active = [rows[i] for i in ids]
        line(d,[[x,y+5],[x+w,y+5]],'#c2d1cb',1.)
        label(d,x,y+34,name,23,INK,True)
        if active:
            tile = active[0][0]
            label(d,x+w,y+35,'Плитка '+str(tile),17,SEA,True,'rm')
            field = zoom(data,ids,w,h)
            shift = '    '.join((f'{i})  ' if len(active)>1 else '')+
                                f'{np.linalg.norm(r[4]-r[3]):.2f} м'.replace('.',',') for i,r in enumerate(active,1))
            ref = ways.get(active[0][5])
            if ref:
                note = f'OSM {ref[1]}  ·  {ref[3][:10]}'
            else:
                note = f'{active[0][6]}  ·  MI{active[0][7]}'
            caption = ('Сдвиг  ' if len(active)<2 else '')+shift
        else:
            field = city_map(data,w,h)
            caption,note = 'Номера плиток размещения','19 пересадок'
        im.paste(field,(x*S,(y+61)*S))
        label(d,x,y+h+87,caption,17,INK,True)
        label(d,x+w,y+h+87,note,16,MUTED,False,'rm')
    line(d,[(pad,H-95),(W-pad,H-95)],'#b9c7c5',1.)
    label(d,pad,H-67,'Контуры из проекта и проекции крыш P35M. Даты относятся к правкам объектов OSM. Положение деревьев выбрано для игры.',18,MUTED)
    label(d,pad,H-33,'© Участники OpenStreetMap, ODbL 1.0   ·   Схема по экспорту проекта для Unreal Engine 5.6   ·   Без наземной съёмки',17,MUTED)
    im.resize((W,H),Image.Resampling.LANCZOS).save(out/('TreeAtlas.png' if atlas else 'TreePlan.png'))


if __name__=='__main__':
    opt = configure()
    data = load(opt)
    data += (panel_data(data[1],data[3]),)
    draw(data,opt.out,False)
    draw(data,opt.out,True)
