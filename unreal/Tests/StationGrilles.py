"""Проверка решёток вокзала на двух парных экспортах P35M после правки путей.

Из unreal — python -B Tests/StationGrilles.py --before каталог --after каталог.
Сравнение обходится без движка и дополнительных библиотек.
"""
import argparse
import json
import math
from pathlib import Path
import struct
from statistics import mean

from KharovskPoints import sections
from KharovskReference import DATA
from KharovskScale import save
from KharovskStation import check
from StationFacade import BARS, OPENINGS, fit, geometry, project

# Первая грань MI84 и первая грань откосов MI86, индексация с нуля.
WINDOWS = {'W3': (8,258), 'W4': (10,266), 'W5': (12,274), 'W10': (4,133), 'W11': (6,141)}
EPS = .00008  # 0,08 мм, координаты исходника float32


def detail(folder):
    raw = (folder/'detail_39.p35').read_bytes()
    magic,version,n = struct.unpack_from('<4sII', raw)
    check((magic,version) == (b'P35M',1), 'detail format')
    offset = 12
    for _ in range(n):
        mi,nv,ni = struct.unpack_from('<III',raw,offset)
        offset += 12
        end = offset + 36*nv + 4*ni
        check(ni%3==0 and end<=len(raw), 'invalid section')
        yield mi,raw[offset:offset+36*nv],raw[offset+36*nv:end]
        offset = end
    check(offset == len(raw), 'trailing bytes')


def sub(a,b):
    return tuple(x-y for x,y in zip(a,b))


def dot(a,b):
    return sum(x*y for x,y in zip(a,b))


def additions(before, after):
    check((before/'city_39.p35').read_bytes() == (after/'city_39.p35').read_bytes(), 'city_39 changed')
    old,new = list(detail(before)),list(detail(after))
    check(len(old)==len(new) and old[:1]==new[:1] and old[2:]==new[2:], 'changed unrelated section')
    mi,v,f = old[1]
    mat,w,g = new[1]
    # StreetLamps удаляет 2×58 прежних граней, затем добавляет корпуса
    # с закодированными в UV свойствами металла. Вставка до этого хвоста.
    n = len(v)//36
    if n == 15884 and len(f)//12 == 11258:
        base,first = 14562,8770
        check(all(a<-12 and b<-12 for a,b in struct.iter_unpack('<24x2f4x',v[36*base:])),
              'review StreetLamps')
    else:
        check(n==14794 and len(f)//12==8886, 'unknown detail MI66 revision')
        base,first = n,8886
    nv,nf = (len(w)-len(v))//36,(len(g)-len(f))//12
    check(mi==mat==66 and nv>0 and nf>0, 'expected extra MI66 geometry')
    check(w[:36*base]==v[:36*base] and w[36*(base+nv):]==v[36*base:], 'old vertex changed')
    check(g[:12*first]==f[:12*first], 'old index changed')
    lamps = list(struct.iter_unpack('<I', f[12*first:]))
    shifted = list(struct.iter_unpack('<I', g[12*(first+nf):]))
    check(shifted==[(i+nv,) for i, in lamps], 'lamps reindexed incorrectly')
    vertices = list(struct.iter_unpack('<8f4B',w[36*base:36*(base+nv)]))
    faces = list(struct.iter_unpack('<III',g[12*first:12*(first+nf)]))
    check(faces and {i for tri in faces for i in tri} == set(range(base,base+len(vertices))),
          'expected independent MI66 geometry, all new vertices referenced')
    for t in vertices:
        check(all(map(math.isfinite,t)) and abs(math.hypot(*t[3:6])-1.)<.001, 'vertex attributes')
    for face in faces:
        a,b,c = (vertices[i-base] for i in face)
        u,v = sub(c[:3],a[:3]),sub(b[:3],a[:3])
        n = tuple(u[j-2]*v[j-1]-u[j-1]*v[j-2] for j in range(3))
        size = math.hypot(*n)
        check(size>1.e-5 and min(dot(n,t[3:6]) for t in (a,b,c)) > .85*size, 'winding or normal')
    return base,first,nv,nf


def boxes(mesh):
    def points(mi,i,n):
        vs,fs = mesh[mi]
        return [vs[k] for f in fs[i:i+n] for k in f]

    # До окон при обработке StreetNormals добавляются 54 грани.
    # В исходном MI66 их ещё нет.
    offset = {2016:0,2266:54}.get(len(mesh[66][1]))
    check(offset in (0,54), 'review city MI66')
    for name,(i,j) in WINDOWS.items():
        glass = points(84,i,2)
        wall = points(86,j,8)
        frame = points(66,1082+offset+11*i,18)
        sill = points(66,1082+offset+11*i+18,4)
        x,y,z = zip(*glass)
        front = min(p[1] for p in wall)
        inside = min(p[1] for p in frame)
        bottom = max(p[2] for p in sill)
        shape = max(x)-min(x), max(z)-min(z), min(y)-front, inside-front, bottom-min(z)
        check(math.dist(shape,(1.45,2.15,.16,.11,.02)) < EPS, f'{name} changed opening')
        yield name, ((min(x),max(x)),(front,inside),(bottom,max(z)))


def profile(tris, axis, value):
    """Силуэт среза нормализованных треугольников XZ в плоскости окна."""
    spans = []
    for tri in tris:
        samples = []
        for p,q in zip(tri,tri[1:]+tri[:1]):
            if (p[axis] <= value) != (q[axis] <= value):
                t = (value-p[axis])/(q[axis]-p[axis])
                samples.append((1-t)*p[1-axis]+t*q[1-axis])
        if samples:
            spans.append((min(samples), max(samples)))
    merged = []
    for a,b in sorted(spans):
        if merged and a <= merged[-1][1]+1.e-4:
            a,b = merged[-1][0],max(merged[-1][1],b)
            merged.pop()
        merged.append((a,b))
    return merged


def pattern(name,tris,bounds):
    # Четыре узкие прямоугольные петли, поперечины только между ними.
    (x0,x1),_,(z0,z1) = bounds
    outline = [[((x-x0)/(x1-x0),(z-z0)/(z1-z0)) for x,y,z in t] for t in tris]
    cuts = []
    for h in (.25,.75):
        bars = [(a+b)/2 for a,b in profile(outline,1,h) if .08 < (a+b)/2 < .92]
        check(len(bars)==8, f'{name} expected eight verticals at {h}: {bars}')
        cuts.append(bars)
        centers = []
        for i,(a,b) in enumerate(zip(bars[::2],bars[1::2])):
            centers.append((a+b)/2)
            check(.075 < b-a < .125 and abs(centers[-1]-(.19+.207*i))<.03, name+' loop')
    for i in range(9):
        x = (centers[0]-.1 if i==0 else centers[-1]+.1 if i==8 else
             (bars[i-1]+bars[i])/2)
        spans = profile(outline,0,x)
        mid = any(a<.53 and b>.47 for a,b in spans)
        check(mid==(i%2==0), f'{name} middle connector {i} at {x}')
        if i%2:
            check(all(any(a<h and b>h for a,b in spans) for h in (.06,.94)),
                  f'{name} stems at {x}')


    return list(map(mean,zip(*cuts)))


def inspect(before,after,profile_rows=None):
    cam = fit(geometry(None)[0])
    start,first,nv,nf = additions(before,after)
    world = json.loads((DATA/'runtime/world.json').read_bytes())
    tile = next(t for t in world['tiles'] if t['mesh']=='city_39')
    near = dict(tile,mesh='detail_39')
    city = list(sections(tile,before))
    old = list(sections(near,before))
    plate = [old[23][2][i] for f in old[23][3] for i in f]
    dx,dy,_ = sub(min(plate),max(plate))
    length = math.hypot(dx,dy)
    check(old[23][1]==168 and abs(length-2.7)<EPS, 'expected station sign axis')
    dx,dy = dx/length,dy/length
    def local(p):
        x,y = p[0]-plate[0][0],p[1]-plate[0][1]
        return x*dx+y*dy, x*dy-y*dx, p[2]

    def pixel(x,y,z):
        p = x*dx+y*dy+plate[0][0], x*dy-y*dx+plate[0][1], z
        return project(cam,p)

    windows = dict(boxes({mi: (list(map(local,vs)),fs) for _,mi,vs,fs in city if mi in (66,84,86)}))
    # Проверяем свободный объём по всем прежним треугольникам обеих
    # плиток. AABB в осях окна даёт консервативную оценку, в том числе
    # если треугольник пересекает проём, а все три вершины снаружи.
    for section,mi,vs,fs in city+old:
        pts = list(map(local,vs))
        for j,(a,b,c) in enumerate(fs):
            p,q,r = pts[a],pts[b],pts[c]
            if max(p[2],q[2],r[2]) < 2.45 or min(p[2],q[2],r[2]) > 4.59:
                continue
            bounds = [(min(v),max(v)) for v in zip(p,q,r)]
            for name,box in windows.items():
                if all(lo+EPS < b and a < hi-EPS for (a,b),(lo,hi) in zip(bounds,box)):
                    raise ValueError(f'{name} not empty at section {section}, MI{mi} face {j}')
    _,mi,vs,fs = list(sections(near,after))[1]
    pts = list(map(local,vs[start:start+nv]))
    groups = {name: [] for name in windows}
    for j,f in enumerate(fs[first:first+nf],first):
        tri = [pts[k-start] for k in f]
        # Весь треугольник должен лежать в одном выпуклом проёме.
        names = [key for key,box in windows.items()
                 if all(a-EPS<=v<=b+EPS for p in tri for (a,b),v in zip(box,p))]
        check(len(names)==1, f'face {j} outside clear reveal')
        groups[names[0]].append(tri)
    for name,tris in groups.items():
        check(tris, name+' absent')
        bounds = windows[name]
        rods = pattern(name,tris,bounds)
        coords = list(zip(*(p for t in tris for p in t)))
        clear = [v*1000 for (a,b),u in zip(bounds,coords) for v in (min(u)-a,b-max(u))]
        check(clear[3] > .08, f'{name} touches original bars')
        # Центры вертикальных прутков на высоте связей. Для проверки
        # только рисунка отдельно сопоставляем X в долях ширины проёма.
        if profile_rows is not None:
            (x0,x1),(front,_),(bottom,top) = bounds
            z = (bottom+top-.02)/2
            depth = (min(coords[1])+max(coords[1]))/2
            a,b = (pixel(x,front,z)[0] for x in (x0,x1))
            _,_,tl,tr,br,bl = OPENINGS[name]
            left,right = (tl[0]+bl[0])/2,(tr[0]+br[0])/2
            y,bars = BARS[name]
            for i,(u,ref) in enumerate(zip(rods,bars),1):
                xp,yp = pixel(x0+u*(x1-x0),depth,z)
                aligned = left+(right-left)*(xp-a)/(b-a)
                profile_rows.append((name,i,u,ref,y,xp,yp,math.hypot(xp-ref,yp-y),aligned,aligned-ref))
        yield name,WINDOWS[name][0],len(tris),*clear


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--before',type=Path,required=True)
    cli.add_argument('--after',type=Path,required=True)
    cli.add_argument('--out', type=Path)
    args=cli.parse_args()
    bars = []
    rows = list(inspect(args.before,args.after,bars))
    check(len(bars)==40, 'missing bars')
    out = args.out or args.after
    out.mkdir(exist_ok=True,parents=True)
    save(out/'BarProfile.csv','window bar u photo_x photo_y x y error_px aligned_x aligned_dx',bars)
    for column,name in [(7,'image XY'),(9,'opening-normalized X')]:
        errors = [abs(row[column]) for row in bars]
        print(name,'RMS px',math.sqrt(mean(x*x for x in errors)), 'max px',max(errors))
    save(out/'Grilles.csv','window glass_face triangles left_mm right_mm front_mm frame_mm sill_mm top_mm',rows)
    for name,face,n,*gaps in rows:
        print(name,face,n,'clearance mm',*(round(x,3) for x in gaps))
