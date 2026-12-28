"""Регрессия 11 окон со стороны путей. Сравниваются парные экспорты P35M.

Из unreal — python -B Tests/StationSash.py --before Grilles/After --after Sash/After
С --photo Kharovskaya_railway_station_2013.jpg сверяются EXIF и полосы яркости.
Фото Macs24, 15.08.2013, CC BY-SA 3.0. © участники OpenStreetMap, ODbL 1.0.
"""
import argparse
from collections import defaultdict
import json
import math
from pathlib import Path
from statistics import median, mean
import struct

from KharovskScale import ROOT, save
from KharovskStation import check
from KharovskReference import DATA
from StationFacade import OPENINGS, source, geometry, fit, project

# Размеры в мм относительно нижней кромки стекла. Наружная нормаль T
# направлена к путям. Кольца замыкаются обратным ребром, торцы на откосах.
PROFILES = (
    ((51.5,693), (54,690.5), (60.5,690.5), (63,693), (63,743), (60.5,745.5),
     (54,745.5), (51.5,743)),
    ((51.5,1313.5), (54,1311), (60.5,1311), (63,1313.5), (63,1443), (67,1447),
     (67,1473), (63,1477), (63,1491.5), (60.5,1494), (54,1494), (51.5,1491.5)),
)
# Первая и последняя светлые строки двух поперечин в оригинале 3792×2007.
ROWS = {
    'W1': (1208,1213,1131,1149), 'W2': (1208,1213,1133,1150),
    'W3': (1208,1212,1137,1154), 'W4': (1209,1213,1141,1157),
    'W5': (1207,1211,1142,1156), 'W6': (1211,1214,1150,1164),
    'W7': (1211,1214,1157,1168), 'W8': (1212,1215,1159,1171),
    'W9': (1213,1215,1161,1173), 'W10': (1214,1216,1163,1175),
    'W11': (1214,1216,1165,1176),
}
EPS = .04  # отсев контакта торцов от пересечения с откосом, мм


def photo_bands(photo):
    if photo:
        from PIL import Image
        source(photo)
        with Image.open(photo) as im:
            grey = im.convert('L')
    for name, rows in ROWS.items():
        _,_,tl,tr,br,bl = OPENINGS[name]
        # W7 частично скрыто выступом. Измеряем справа от перекрытия.
        left = min(tl[0],bl[0]) if tl else 2338
        right = max(tr[0],br[0])
        top = mean((tl[1],tr[1])) if tl else tr[1]
        bottom = mean((bl[1],br[1])) if bl else br[1]
        height = bottom-top
        if photo:
            # Нижний квантиль яркости сохраняет поперечины, отсекая
            # разрозненные вертикали, накладки и прутки решёток.
            def light(y):
                values = sorted(grey.getpixel((x,y)) for x in range(left+4,right-7))
                i,r = divmod(len(values)-1,5)
                return (5-r)*values[i]+r*values[i+1] > 550
            for j,(low,high) in enumerate(((.28,.39),(.575,.71))):
                hits = [y for y in range(int(top),int(bottom))
                        if low < (bottom-y)/height < high and light(y)]
                check(hits and (min(hits),max(hits))==rows[2*j:2*j+2], name+' photo')
        yield name,top,bottom,*rows,*[(bottom-.5*(a+b))/height for a,b in zip(rows[::2],rows[1::2])], \
            *[(1+b-a)/height for a,b in zip(rows[::2],rows[1::2])]


def read(path):
    raw = path.read_bytes()
    magic,version,count = struct.unpack_from('<4sII',raw)
    check((magic,version)==(b'P35M',1), 'P35M revision')
    off = 12
    for _ in range(count):
        mi,n,m = struct.unpack_from('<III',raw,off)
        off += 12
        vs = raw[off:off+36*n]
        fs = raw[off+36*n:off+36*n+4*m]
        off += 36*n+4*m
        check(m%3==0 and off<=len(raw), 'section header')
        yield mi,vs,fs
    check(off==len(raw), 'file size')


def points(vs):
    return [tuple(x*10 for x in p) for p in struct.iter_unpack('<3f24x',vs)]


def faces(fs):
    return list(struct.iter_unpack('<III',fs))


def dot(a,b):
    return sum(x*y for x,y in zip(a,b))


def sub(a,b):
    return tuple(x-y for x,y in zip(a,b))


def opening(glass,i):
    a,b,c = [glass[j] for j in (i*2,i*2+1,i*2+2)]
    width = math.dist(a,b)
    dx,dy,_ = (x/width for x in sub(b,a))
    check(abs(width-(1900 if i==22 else 1450)) < .03 and abs(c[2]-a[2]-2150)<.01,
          'glass dimensions')
    def local(p):
        x,y,z = sub(p,a)
        return (x*dx+y*dy, y*dx-x*dy, z)
    return width,local


def free_space(before, old_faces):
    # Отсев по геометрии обеих плиток, все материалы. Огибающая каждой
    # грани в координатах окна, в т.ч. при всех трёх вершинах за его краями.
    glass = points(before[14][1])
    floor = glass[0][2]
    candidates = []
    for section,(mi,v,f) in enumerate(before):
        vs = points(v)
        for j,tri in enumerate(faces(f)):
            if section==3 and j in old_faces:
                continue
            p,q,r = (vs[i] for i in tri)
            if max(p[2],q[2],r[2])>floor+690 and min(p[2],q[2],r[2])<floor+1495:
                candidates.append((mi,j,(p,q,r)))
    for name in ROWS:
        i = OPENINGS[name][0]
        width,local = opening(glass,i)
        back,front = -math.inf,math.inf
        for mi,j,tri in candidates:
            x,t,z = zip(*map(local,tri))
            if max(x)<=EPS or min(x)>=width-EPS:
                continue
            if max(t)<51.5-.02:
                back = max(back,max(t))
            elif min(t)>67+.02:
                front = min(front,min(t))
            else:
                raise ValueError(f'{name} occupied by MI{mi} face {j}')
        check(49.95<back<50.05, name+' expected upright')
        if i in (4,6,8,10,12):
            check(77.45<front<77.55, name+' expected grille')
        else:
            check(front>160., name+' unexpected grille')
        yield name,width,51.5-back,front-67 if front<160 else ''


def sections_changed(before,after,old):
    check((before/'detail_39.p35').read_bytes()==(after/'detail_39.p35').read_bytes(),
          'detail_39 changed')
    new = list(read(after/'city_39.p35'))
    check(new[:3]==old[:3] and new[4:]==old[4:], 'unrelated sections changed')
    mi,v,f = old[3]
    mat,w,g = new[3]
    check(mi==mat==66 and (len(v)//36,len(f)//12)==(4532,2266), 'baseline MI66')
    check((len(w)-len(v),len(g)-len(f))==(748*36,374*12), 'profile cost')
    return v,faces(f),w,faces(g)


def band_faces(glass_face):
    first = 1314 if glass_face==22 else 1082+11*glass_face
    # StreetNormals::Smooth добавляет 54 грани перед переплётами.
    return first+12+54


def verify(before,after,meshes,changed,bands):
    v,old,w,new = sections_changed(before,after,meshes)
    # StreetNormals::Smooth после правки всегда дописывает 54 вершины
    # дуг. Только этим вершинам в 108 прежних треугольниках нужен сдвиг.
    base = 4478
    def remap(i):
        return i+748 if i>=base else i
    check(sum(max(t)>=base for t in old)==108, 'review arcs')
    affected = {k for j in changed for k in old[j]}
    check(len(affected)==132 and all(tuple(map(remap,t))==new[j] for j,t in enumerate(old))
          and all(affected.isdisjoint(t) for j,t in enumerate(old) if j not in changed), 'old topology')
    check(v[base*36:]==w[(base+748)*36:] and
          all(v[i*36:i*36+36]==w[i*36:i*36+36] for i in range(base) if i not in affected),
          'old attributes')
    added = set(range(base,base+748))
    changed = sorted(changed)+list(range(len(old),len(new)))
    check({k for j in changed for k in new[j]}==affected|added, 'missing vertices')
    glass = points(meshes[14][1])
    vs = points(w)
    normals = list(struct.iter_unpack('<12x3f12x',w))
    uv = list(struct.iter_unpack('<24x2f4x',w))
    check(all(math.isfinite(q) for i in affected|added for q in uv[i]), 'invalid UV')
    # Привязываем каждую вершину к торцу ближайшего проёма. Проверяем
    # реальную боковую поверхность каждого ребра, независимо от порядка граней.
    table = {name:opening(glass,OPENINGS[name][0]) for name in ROWS}
    rings = defaultdict(list)
    errors = defaultdict(list)
    key = {}
    for i in affected|added:
        for name,(width,local) in table.items():
            x,t,z = local(vs[i])
            if min(abs(x),abs(width-x))>=EPS or abs(t-60.)>15.:
                continue
            dist,k,r = min((math.dist((t,z),point),k,r) for k,profile in enumerate(PROFILES)
                           for r,point in enumerate(profile))
            deviation = math.hypot(dist,min(abs(x),abs(width-x)))
            check(deviation < .02, f'{name} profile vertex {i} off {deviation} mm')
            key[i] = name,k,r,int(x>width/2)
            errors[name].append(deviation)
            bands[name,k].append(vs[i])
            break
        check(i in key, f'unexpected vertex {i}')
    for j in changed:
        a,b,c = new[j]
        ids = [key[i] for i in new[j]]
        check(len({t[:2] for t in ids})==1 and len(set(ids))==3, 'mixed profiles')
        name,k = ids[0][:2]
        index = {t[2] for t in ids}
        edges = [r for r in index if (r+1)%len(PROFILES[k]) in index]
        check(len(edges)==1 and len(index)==2, 'wrong profile edge')
        r = edges[0]
        rings[name,k,r].append({t[2:] for t in ids})
        (u1,v1),(u2,v2) = sub(uv[c],uv[a]),sub(uv[b],uv[a])
        check(abs(u1*v2-u2*v1)>1.e-6, 'collapsed UV')
        u,vv = sub(vs[c],vs[a]),sub(vs[b],vs[a])
        n = tuple(u[d-2]*vv[d-1]-u[d-1]*vv[d-2] for d in range(3))
        size = math.hypot(*n)
        check(size>1 and all(abs(math.hypot(*normals[i])-1)<.001
              and dot(n,normals[i])>.999*size for i in new[j]), 'normal or winding')
        # При обходе заданного контура наружная нормаль профиля
        # в плоскости T,Z равна (dZ,-dT).
        dt,dz = sub(PROFILES[k][(r+1)%len(PROFILES[k])],PROFILES[k][r])
        local = table[name][1]
        _,nt,nz = sub(local(n),local((0,0,0)))
        check(nt*dz-nz*dt>0., 'inward face')
    for name in ROWS:
        check(len(errors[name])==80, name+' vertex count')
        for k,profile in enumerate(PROFILES):
            for r in range(len(profile)):
                triangles = rings[name,k,r]
                check(len(triangles)==2 and len(set.union(*triangles))==4, name+' incomplete quad')
                diagonal = set.intersection(*triangles)
                check(len({i for i,j in diagonal})==len({j for i,j in diagonal})==2,
                      name+' overlapping quad')
        yield name,max(errors[name])


def compare(rows,geom,fs,glass,bands):
    # Одна камера StationFacade по исходным центрам стёкол и фронтонам.
    # Сравниваем середины огибающих двух профилей, в исходнике две
    # ближайшие рейки из трёх. Лишняя средняя исчезает как отдельная зона.
    cam = fit(geometry(None)[0])
    world = json.loads((DATA/'runtime/world.json').read_bytes())
    cx = next(t['center'] for t in world['tiles'] if t['mesh']=='city_39')
    for name,top,bottom,y0,y1,y2,y3,*_ in rows:
        mi84 = OPENINGS[name][0]
        first = band_faces(mi84)
        for k,y in enumerate(((y0+y1)/2,(y2+y3)/2)):
            j = first+4*k
            before = [geom[i] for f in fs[j:j+2] for i in f]
            record = []
            for group in (before,bands[name,k]):
                mid = [(min(v)+max(v))/2 for v in zip(*group)]
                xyz = tuple((a/10+b)/100 for a,b in zip(mid,cx))
                u = (mid[2]-glass[2*mi84][2])/2150
                record.extend((u,project(cam,xyz)[1]-y,bottom-u*(bottom-top)-y))
            yield name,k,y,*record


def main(args):
    rows = list(photo_bands(args.photo))
    meshes = list(read(args.before/'city_39.p35'))
    check(meshes[14][0]==84 and meshes[13][0]==86 and meshes[3][0]==66, 'review sections')
    geom = points(meshes[3][1])
    fs = faces(meshes[3][2])
    glass = points(meshes[14][1])
    changed,table = set(),[]
    for name in ROWS:
        mi84,mi86 = OPENINGS[name][:2]
        first = band_faces(mi84)
        width,local = opening(glass,mi84)
        # Сохраняются три квада. Третий теперь образует часть широкой
        # передней плоскости, а выступ на 1460 мм создаётся новыми гранями.
        for h,(role,z,height) in enumerate((('lower_back',718.,50.), ('upper_back',1402.5,178.),
                                             ('upper_front',1378.25,129.5))):
            j = first+2*h
            changed.update((j,j+1))
            ids = sorted(set(fs[j]+fs[j+1]))
            x,t,u = zip(*(local(geom[i]) for i in ids))
            old = (max(u)+min(u))/2
            check(max(abs(old-(.27,.5,.75)[h]*2150),abs(max(u)-min(u)-55.))<.01,
                  name+' baseline position')
            table.append((name,mi84,mi86,j-54,j,min(ids),max(ids),role,old/2150,old,z/2150,z,height))
    full = meshes + list(read(args.before/'detail_39.p35'))
    free = list(free_space(full,changed))
    if args.after:
        bands = defaultdict(list)
        measured = list(verify(args.before,args.after,meshes,changed,bands))
        comparison = list(compare(rows,geom,fs,glass,bands))
        print('11 windows, 22 profiles OK, max vertex error (mm)',max(v for _,v in measured))
    args.out.mkdir(exist_ok=True,parents=True)
    save(args.out/'SashPhoto.csv','window top bottom thin_y0 thin_y1 broad_y0 broad_y1 thin_u broad_u thin_h broad_h',rows)
    save(args.out/'SashTargets.csv','window MI84 MI86 raw_face baked_face v0 v3 role old_u old_mm slot_u slot_mm slot_span_mm',table)
    save(args.out/'SashClearance.csv','window width_mm to_vertical_mm to_grille_mm',free)
    if args.after:
        save(args.out/'SashError.csv','window max_error_mm',measured)
        save(args.out/'SashProjection.csv',
             'window band ref_y old_u old_camera_dy old_local_dy new_u new_camera_dy new_local_dy',comparison)
        check(len(comparison)==22, 'incomplete profile projection')
        for k,label in ((4,'Camera'),(5,'Opening-normalized')):
            check(sum(r[k+3]**2 for r in comparison)<sum(r[k]**2 for r in comparison),
                  label+' projection error grew')
            for i,side in ((k,'before'),(k+3,'after')):
                d = [row[i] for row in comparison]
                print(label,side,'RMS px',math.sqrt(mean(x*x for x in d)),'max px',max(map(abs,d)))
    print('Median centers, thickness, relative to opening height',*(median(col) for col in list(zip(*rows))[-4:]))


if __name__=='__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--before', type=Path, required=True)
    cli.add_argument('--after', type=Path)
    cli.add_argument('--photo', type=Path)
    cli.add_argument('--out', type=Path, default=ROOT/'Saved/StationSash')
    main(cli.parse_args())
