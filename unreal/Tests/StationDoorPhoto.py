"""Двери со стороны путей. Фактические проёмы P35M при прямом и косом взгляде.

Из unreal — python -B Tests/StationDoorPhoto.py --before Sash/After --after Door/After
С --photo Kharovskaya_railway_station_2013.jpg проверяются фото, EXIF и границы.
Macs24, 15.08.2013, CC BY-SA 3.0. © участники OpenStreetMap, ODbL 1.0.
Это сравнение геометрии вне UE. Экспозиция, отражения и свет не моделируются.
"""
import argparse
import json
import math
from pathlib import Path
from statistics import mean

from KharovskPoints import sections
from KharovskReference import DATA, ROOT
from KharovskScale import save
from StationFacade import OPENINGS, center, check, fit, geometry, project, source

# Четыре области исходного фото в порядке ВЛ, ВП, НЛ, НП.
# Включены пиксели на обоих концах интервала. Шаг измерения один пиксель.
PANES = {
    'D1': ((1838,1192,1865,1239), (1884,1193,1909,1239),
           (1837,1246,1864,1293), (1883,1246,1909,1292)),
    'D2': ((2211,1194,2233,1237), (2249,1195,2271,1237),
           (2211,1244,2233,1287), (2248,1244,2270,1286)),
}


def photo(file):
    from PIL import Image
    source(file)
    with Image.open(file) as im:
        lum = im.convert('L')

    def dark(seq,threshold):
        runs = []
        for i,l in seq:
            if l < threshold:
                if runs and i==runs[-1][-1]+1:
                    runs[-1].append(i)
                else:
                    runs.append([i])
        return [(r[0],r[-1]) for r in runs if len(r)>=12]

    # По пять строк поперёк каждой пары стёкол и семь столбцов вдоль
    # каждой створки. Пробы проходят в стороне от скоб ручек и перил.
    for name,x0,x1,left,right in [('D1',1827,1927,1847,1901),('D2',2203,2289,2216,2264)]:
        for threshold in (87,95,103):
            xs = [dark(((x,mean(lum.getpixel((x,j)) for j in range(y-2,y+3)))
                        for x in range(x0,x1)),threshold) for y in (1210,1251)]
            ys = [dark(((y,mean(lum.getpixel((i,y)) for i in range(x-3,x+4)))
                        for y in range(1180,1307)),threshold) for x in (left,right)]
            check(all(len(r)==2 for r in xs+ys), name+' missing photo panes')
            for k,ref in enumerate(PANES[name]):
                i,j = divmod(k,2)
                a,b = xs[i][j]
                c,d = ys[j][i]
                err = max(abs(u-v) for u,v in zip((a,c,b,d),ref))
                check(err <= (0 if threshold==95 else 1), name+' photo changed')


def rectangle(l,b,r,t):
    return [(l,t),(r,t),(r,b),(l,b)]


def area(poly):
    return abs(sum(a[0]*b[1]-a[1]*b[0] for a,b in zip(poly,poly[1:]+poly[:1])))/2


def intersect(poly,rect):
    # Отсекаем четырёхугольник проекции прямоугольником фотопромера.
    for k,value,sign in ((0,rect[0],1),(1,rect[1],1),(0,rect[2],-1),(1,rect[3],-1)):
        result = []
        for a,b in zip(poly,poly[1:]+poly[:1]):
            x,y = sign*(a[k]-value),sign*(b[k]-value)
            if x>=0:
                result.append(a)
            if (x>=0)!=(y>=0):
                result.append(tuple(s+(t-s)*x/(x-y) for s,t in zip(a,b)))
        poly = result
    return area(poly)


def iou(polys,ref):
    common = sum(intersect(p,r) for p in polys for r in ref)
    return common/(sum(map(area,polys))+sum(area(rectangle(*r)) for r in ref)-common)


def gaps(tris,axis,q,limit):
    # Интервалы, занятые рамой или откосом в сечении. Вычитаем их из
    # сплошного остекления, включая участки между соседними треугольниками.
    spans = []
    for tri in tris:
        v = []
        for a,b in zip(tri,tri[1:]+tri[:1]):
            if (a[axis]<=q)!=(b[axis]<=q):
                f = (q-a[axis])/(b[axis]-a[axis])
                v.append(a[1-axis]+f*(b[1-axis]-a[1-axis]))
        if v:
            spans.append((max(0,min(v)),min(limit,max(v))))
    start = 0.
    for a,b in sorted(spans+[(limit,limit)]):
        if b>=a:
            if a-start>50:
                yield start,a
            start = max(start,b)


def openings(tris):
    # Ищем все световые проёмы шире 50 мм независимо от их количества.
    # Проверяем горизонтальные и вертикальные сечения с шагом 25 мм.
    found = {}
    for y in range(12,2950,25):
        for l,r in gaps(tris,1,y,1350):
            for b,t in gaps(tris,0,(l+r)/2,2950):
                if b<y<t:
                    key = tuple(round(c/5) for c in (l,b,r,t))
                    found[key] = (l,b,r,t)
    return sorted(found.values(),key=lambda box:(-round(box[1]/10),box[0]))


def measurements(meshes,tile,name,cam):
    layer = {mi:(v,f) for _,mi,v,f in sections(tile,meshes) if mi in (66,68,84,86)}
    face,reveal,*ref = OPENINGS[name]
    glass,idx = layer[84]
    a,b,c = (glass[k] for k in idx[face])
    width = math.dist(a,b)
    check(abs(width-1.35)<.00005 and abs(c[2]-b[2]-2.95)<.00005
          and len(set(idx[face]+idx[face+1]))==4, name+' glazing plane')
    ex,ey = (u/width for u in (b[0]-a[0],b[1]-a[1]))

    def local(p):
        x,y,z = (1000*(v-u) for v,u in zip(p,a))
        return x*ex+y*ey,y*ex-x*ey,z

    def pixel(x,z,t=0.):
        return project(cam,(a[0]+(x*ex-t*ey)/1000,a[1]+(x*ey+t*ex)/1000,a[2]+z/1000))

    ox,ot,oz = local(cam[0])
    check(ot>20000, 'camera must face the trackside doors')
    # Отдельные наружные стёкла, если они есть, должны заполнять по
    # одному полю. Их глубину определяем по вершинам MI84. Исходный
    # сплошной лист сохраняется в глубине как внутренняя поверхность.
    inserts = []
    for tri in idx:
        pts = [local(glass[j]) for j in tri]
        x,t,z = zip(*pts)
        if min(x)>0 and max(x)<1350 and min(z)>0 and max(z)<2950 and min(t)>0.1:
            inserts.append(pts)
    depths = [t for tri in inserts for _,t,_ in tri]
    depth = mean(depths) if depths else 0.
    if inserts:
        check(len(inserts)==8 and 0<depth<160 and max(depths)-min(depths)<.05, name+' glazing')
    front,oblique = [],[]
    for mi in (66,86):
        vs,fs = layer[mi]
        for f in (fs if mi==66 else fs[reveal:reveal+8]):
            tri = [local(vs[j]) for j in f]
            x,t,z = zip(*tri)
            if min(x)<-.05 or max(x)>1350.05 or min(t)<-.05 or max(t)>160.05:
                continue
            if min(z)<-.05 or max(z)>2950.05:
                continue
            front.append([(u,h) for u,d,h in tri])
            # Луч от фиксированной камеры через точку рамы до наружного стекла.
            oblique.append([(ox+(u-ox)*(ot-depth)/(ot-d),oz+(h-oz)*(ot-depth)/(ot-d)) for u,d,h in tri])
    frontal,visible = openings(front),openings(oblique)
    check(len(frontal)==len(visible) and len(visible) in (1,4), (name,frontal,visible))
    if inserts:
        for l,b,r,t in frontal:
            # Четыре угла, два треугольника, общее ребро по диагонали.
            pts = rectangle(l,b,r,t)
            ids = [{i for u,d,h in tri for i,q in enumerate(pts) if math.dist((u,h),q)<.05}
                   for tri in inserts]
            ids = [ids3 for ids3 in ids if len(ids3)==3]
            check(len(ids)==2 and len(ids[0]|ids[1])==4 and
                  max(ids[0]&ids[1])-min(ids[0]&ids[1])==2, name+' inset does not fill opening')
        for (l,b,r,t),(x,z,u,h) in zip(frontal,visible):
            check(l-.05<=x<u<=r+.05 and b-.05<=z<h<=t+.05, name+' ray outside glazing')
    # В локальной метрике сопоставляем только габариты наружного проёма
    # с четырьмя исходными опорами. Масштаб одинаков для всех четырёх стёкол.
    image = [pixel(x,z,160) for x,z in rectangle(0,0,1350,2950)]

    def extent(q):
        tl,tr,br,bl = q
        return ((tl[0]+bl[0])/2,(tl[1]+tr[1])/2),((tr[0]+br[0])/2,(bl[1]+br[1])/2)

    m,n = extent(image)
    p,q = extent(ref)
    absolute = [[pixel(x,z,depth) for x,z in rectangle(*box)] for box in visible]
    def align(point):
        return tuple(c+(x-a)*(d-c)/(b-a) for x,a,b,c,d in zip(point,m,n,p,q))
    aligned = [[align(point) for point in quad] for quad in absolute]
    # Ручки измеряем отдельно. Ось хвата видна на тёмном фоне стекла.
    # На снимке светлая линия отражения может не совпасть с осью трубы.
    metal,steel_faces = layer[68]
    steel = [local(metal[j]) for j in sorted({i for f in steel_faces for i in f})]
    handles = []
    for k,(a0,b0) in enumerate(((350,675),(675,1000))):
        group = [(x,t,z) for x,t,z in steel if a0<x<b0 and 0<t<160 and 700<z<1040]
        if not group:
            continue
        x,t,z = zip(*group)
        mid = (min(z)+max(z))/2
        ring = [(u,d,h) for u,d,h in group if abs(h-mid)<.05]
        check(len(ring)>=12, name+' missing grip')
        local_view = [align(pixel(u,h,d)) for u,d,h in ring]
        u,d,h = center(ring)
        xp,yp = align(pixel(u,h,d))
        sx,_ = zip(*local_view)
        left,right,y = (1853,1893,1270) if name=='D1' else (2222,2257,1266)
        handles.append((name,k+1,min(x),max(x),min(t),max(t),min(z),max(z),min(sx),max(sx),
                        xp,yp,xp-(left,right)[k],yp-y))
    return frontal,visible,absolute,aligned,depth,handles


def main(args):
    if args.photo:
        photo(args.photo)
    cam = fit(geometry(None)[0])
    world = json.loads((DATA/'runtime/world.json').read_bytes())
    tile = next(t for t in world['tiles'] if t['mesh']=='city_39')
    masks,windows,corners,centers,pulls = [],[],[],[],[]
    for side,folder in [('Before',args.before),('After',args.after)]:
        if folder is None:
            continue
        for name,bounds in PANES.items():
            ref = [(l-.5,t-.5,r+.5,b+.5) for l,t,r,b in bounds]
            full,visible,absolute,aligned,depth,handles = measurements(folder,tile,name,cam)
            pulls.extend(handles)
            expected = 0. if side=='Before' else args.depth
            check(abs(depth-expected)<.05, f'{name} expected MI84 glazing at {expected} mm')
            check(len(full)==(1 if side=='Before' else 4), name+' unexpected pane count')
            masks.append((side,name,len(full),iou(absolute,ref),iou(aligned,ref)))
            for k,(u,v) in enumerate(zip(full,visible)):
                windows.append((side,name,k+1,depth,*u,*v))
                if len(full)==1:
                    continue  # исходная общая область не имеет четырёх отдельных центров
                l,t,r,b = ref[k]
                target = rectangle(l,b,r,t)
                for dest,j in ((corners,range(4)),(centers,[None])):
                    for i in j:
                        a,x,y = (center(group) if i is None else group[i]
                                 for group in (target,absolute[k],aligned[k]))
                        dest.append((name,k+1,i,*a,*x,*y,math.dist(a,x),math.dist(a,y)))
    args.out.mkdir(parents=True,exist_ok=True)
    save(args.out/'DoorOverlap.csv','stage door panes camera_iou local_iou',masks)
    save(args.out/'DoorGlass.csv','stage door field T_mm x0_mm z0_mm x1_mm z1_mm ray_x0_mm ray_z0_mm ray_x1_mm ray_z1_mm',windows)
    for row in masks:
        print(*row)
    if args.after:
        check(len(centers)==8 and len(corners)==32 and len(pulls)==4, 'door control points')
        save(args.out/'DoorHandles.csv',
             'door leaf x0_mm x1_mm T0_mm T1_mm z0_mm z1_mm left_px right_px mid_x mid_y dx_px dy_px',pulls)
        for tag,rows in [('Centers',centers),('Corners',corners)]:
            save(args.out/('Door'+tag+'.csv'),
                 'door field corner ref_x ref_y x y aligned_x aligned_y camera_px local_px',rows)
            for field,label in ((-2,'camera'),(-1,'local')):
                errs = [r[field] for r in rows]
                print(tag,label,'RMS px',math.sqrt(mean(x*x for x in errs)),'max px',max(errs))


if __name__=='__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--before',type=Path,required=True)
    cli.add_argument('--after',type=Path)
    cli.add_argument('--photo',type=Path)
    cli.add_argument('--depth',type=float,default=60.,
                     help='MI84 offset in mm, use 0 for the deep single-glass prototype')
    cli.add_argument('--out',type=Path,default=ROOT/'Saved/StationDoorPhoto')
    main(cli.parse_args())
