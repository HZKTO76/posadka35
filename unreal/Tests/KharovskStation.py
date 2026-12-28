"""Станция Харовская. Автономный контроль фактических граней P35M из unreal.

python -B Tests/KharovskStation.py [--photo station22.jpg] [--meshes каталог] [--out каталог]
Для необязательного чтения EXIF нужен Pillow. По умолчанию — сохранённые данные EXIF.
Источник GPS — Svetlov Artem, Харовская 2022-05.jpg, Wikimedia Commons, CC0 1.0.
Геометрия картографии © участники OpenStreetMap, ODbL 1.0. Проверка вне UE.
"""
import argparse
from collections import defaultdict
import hashlib
import math
from pathlib import Path

from CityLinks import interval, write
from KharovskPoints import cell, sections
from KharovskScale import ROOT, calibration
from ShedOrigin import distance

PHOTO_SHA = '691903ac7008c3c71de112d5028fb107162dc91c133b6681a1fc2d0b3e06585a'
DMS = ((59, 56, 51.007200), (40, 12, 3.099959))
DATE = '2022:05:05 22:37:14'


def check(test, reason):
    if not test:
        raise ValueError(reason)


def camera(photo):
    dms = DMS
    if photo:
        from PIL import Image
        check(hashlib.sha256(photo.read_bytes()).hexdigest() == PHOTO_SHA, 'unexpected photo revision')
        with Image.open(photo) as img:
            info = img.getexif()
            gps, exif = info.get_ifd(34853), info.get_ifd(34665)
            dms = tuple(tuple(map(float, gps[i])) for i in (2, 4))
            check((gps[1], gps[3], dms) == ('N', 'E', DMS), 'GPS differs')
            check(exif[36867] == DATE and exif[41989] == 26 and img.size == (4032, 2268), 'EXIF differs')
            check(17 not in gps and 6 not in gps, 'review camera bearing and height')
    return tuple(d+m/60+s/3600 for d, m, s in dms)


def plane(abc):
    """Функция высоты поверхности внутри невырожденного треугольника."""
    a, b, c = abc
    det = cross(a, b, c)
    return lambda p: a[2]+((b[2]-a[2])*cross(a,p,c)+(c[2]-a[2])*cross(a,b,p))/det


def cross(a, b, c):
    return (b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0])


def area(poly):
    return abs(math.fsum(cross(poly[0], p, q) for p, q in zip(poly[1:], poly[2:])))/2


def clip(poly, side):
    result = []
    for a, b in zip(poly, poly[1:]+poly[:1]):
        u, v = side(a), side(b)
        if u >= 0:
            result.append(a)
        if (u >= 0) != (v >= 0):
            result.append(tuple(x+u/(u-v)*(y-x) for x, y in zip(a,b)))
    return result


def overlap(decks, layer):
    """Площадь в плане по полным треугольникам. Материалы могут перекрываться."""
    projected, above, worst = 0., 0., 0.
    for tri in decks:
        z = plane(tri)
        sign = math.copysign(1., cross(*tri))
        x0, x1 = min(p[0] for p in tri), max(p[0] for p in tri)
        for face in layer:
            if max(p[0] for p in face)<x0 or min(p[0] for p in face)>x1:
                continue
            poly = face
            for a, b in zip(tri, tri[1:]+tri[:1]):
                poly = clip(poly, lambda p: sign*cross(a,b,p))
            if area(poly) < 1.e-9:
                continue
            projected += area(poly)
            worst = max(worst, max(p[2]-z(p) for p in poly))
            above += area(clip(poly, lambda p: p[2]-z(p)))
    return projected, above, worst


def profile(triangles, station):
    """Пересечение вертикальной плоскостью, включая вертикальные стороны рельсов."""
    for tri in triangles:
        pts = []
        for a, b in zip(tri, tri[1:]+tri[:1]):
            if (a[0]<station) != (b[0]<station):
                t = (station-a[0])/(b[0]-a[0])
                pts.append(tuple(x+t*(y-x) for x, y in zip(a[1:], b[1:])))
        if len(pts)==2:
            yield tuple(sorted(pts))


def head(lines, centre):
    side = [(a, b) for a, b in lines if max(abs(p[0]-centre) for p in (a,b))<.45]
    top = max(p[1] for pair in side for p in pair)
    # Условное сечение на 13 мм ниже верха. В исходнике грани строго отвесны.
    z = top-.013
    edges = sorted(u+(v-u)*(z-h)/(k-h) for ((u,h),(v,k)) in side if (h<z)!=(k<z))
    check(len(edges)==2, ('review rail cross section', centre, edges))
    return edges[0], edges[1], top


def read(tile, folder, local):
    by_mat = defaultdict(list)
    for _, mat, vertices, faces in sections(tile, folder):
        if mat not in (63,66,70,71,75,78):
            continue
        pts = list(map(local, vertices))
        for face in faces:
            tri = [pts[i] for i in face]
            if max(p[0] for p in tri)<-82 or min(p[0] for p in tri)>70:
                continue
            if max(p[1] for p in tri)<(-22. if mat==71 else -.5) or min(p[1] for p in tri)>8.55:
                continue
            by_mat[mat].append(tri)
    return by_mat


def lighting(tile, folder, local, decks):
    """Привязка фонарей к world.json и контакт нижнего кольца каждой стойки."""
    detail = dict(tile, mesh='detail_39')
    mesh = list(sections(detail, folder))
    def points(section, start, length):
        _, _, vs, fs = mesh[section]
        return [vs[k] for k in {i for f in fs[start:start+length] for i in f}]
    check([mesh[k][1] for k in (1,3,10)]==[66,71,72], 'light materials')
    rows = []
    for j in range(7):
        x, y, z = tile['lights'][j]
        lens = points(10,2*j,2)
        pole = points(3,748+12*j,12)
        shell = points(1,1928+10*j,10)
        centre = tuple(sum(v)*100./len(v) for v in zip(*lens))
        check(abs(centre[0]-x)<.01 and abs(centre[1]-y)<.01 and z==597, 'lamp XY')
        check(abs(min(p[2] for p in shell)-centre[2]/100-.01)<.0001, 'lamp shade')
        base = min(p[2] for p in pole)
        errors = [q[2]-res[2] for q in map(local,pole) if q[2]-base<.02
                  for tri in decks if (res:=interval(q,q,tri))]
        check(len(errors)>=6 and max(map(abs,errors))<.0001, ('pole contact', j, errors))
        rows.append((j,x,y,z,centre[2]-606.00335693359375,max(map(abs,errors))))
    return rows


def main(args):
    reg, _, _, _, _, city, world = calibration()
    lat, lon = camera(args.photo)
    east, x = reg.original(lat, lon)
    p = x, -east
    rail = [(s, -e) for e, s in city['rail']]
    delta, segment = min((distance(p,a,b), i) for i,(a,b) in enumerate(zip(rail,rail[1:])))
    check(segment==33 and cell(*p)=='B3' and abs(delta-1.520566)<.0001, 'review camera registration')
    a,b = rail[segment:segment+2]
    dx,dy = ((u-v)/math.dist(a,b) for v,u in zip(a,b))

    def local(point):
        u,v = point[0]-x, point[1]+east
        return dx*u+dy*v, dx*v-dy*u, point[2]

    tile, = [t for t in world['tiles'] if t['mesh']=='city_39']
    # Посадка источников в PosadkaMode отбирает семь исходных XYZ.
    # Другая плитка с дублированным светом также потребует ревизии.
    offsets = [q for t in world['tiles'] for q in t['lights'] if abs(q[2]-597.) < .01
               and any(abs(q[0]-x)<.01 and abs(q[1]-y)<.01 for x, y, _ in tile['lights'][:7])]
    check(offsets == tile['lights'][:7], 'ambiguous station lights')
    data = read(tile, args.meshes, local)
    decks = [tri for tri in data[70] if abs(cross(*tri))>1.e-5 and
             all(-81.121<u<68.882 and 3.278<v<8.081 for u,v,z in tri)]
    check(abs(sum(map(area, decks))-720.)<.01, 'station platform footprint changed')
    lo,hi = min(v[0] for t in decks for v in t), max(v[0] for t in decks for v in t)
    print('EXIF' if args.photo else 'Recorded EXIF', DATE, lat, lon, 'UE', p, 'to rail polyline', delta)
    print('EXIF height, azimuth and GPS accuracy unknown. Nominal image width angle at 26 mm',
          math.degrees(2*math.atan(18/26)))
    stations = sorted([lo+.01, 0., hi-.01, *(lo+.5+i for i in range(150))])
    survey, gauges = [], []
    for st in stations:
        lines = list(profile(data[71], st))
        for idx, offset in enumerate((-4.68, .12, -11.28, -16.28, -21.28)):
            left, right = head(lines, offset), head(lines, offset+1.52)
            gauges.append((st, idx, (right[0]-left[1])*1000, (sum(left[:2])+sum(right[:2]))/4))
            if idx==1:
                u,v,za = left
                w,r,zb = right
        deck_line = list(profile(decks, st))
        edge = min(a for a,b in deck_line)
        end = max(b for a,b in deck_line)
        check(abs(end[0]-edge[0]-4.8)<.001, 'platform width')
        survey.append((st,u,v,w,r,(w-v)*1000,(w+r-u-v)*500,za,zb,edge[0],edge[1],edge[1]-zb,end[1]))
    row, = [r for r in survey if r[0]==0.]
    print('At camera cross section', row)
    stats = [min(r[5] for r in survey), max(r[5] for r in survey),
             min(r[11] for r in survey), max(r[11] for r in survey)]
    print('Gauge mm min/max, platform minus nearest rail m min/max', stats)
    layers = [(m,*overlap(decks, data[m])) for m in (63,75,78)]
    print('Plan overlaps, above platform, worst penetration', layers)
    check(abs(layers[-1][1]-720)<.01, 'missing ground faces')
    curb = [tri for tri in data[70] if area(tri)>1.e-5 and
            all(-81.121<u<68.882 and 8.025<v<8.532 for u,v,z in tri)]
    stripes = [tri for tri in data[66] if area(tri)>1.e-5 and
               all(-81.121<u<68.882 and 3.278<v<8.081 for u,v,z in tri)]
    check(abs(sum(map(area,curb))-75.)<.01 and abs(sum(map(area,stripes))-36.)<.01, 'curb and stripes')
    strip_above = overlap(decks,stripes)
    check(abs(strip_above[1]-36.)<.01 and abs(strip_above[2]-.015)<.0001, 'marking clearance')
    check(all(overlap(curb,data[m])[1]<.01 for m in (63,78)), 'curb buried')
    lights = lighting(tile,args.meshes,local,decks)
    print('All gauges',len(gauges),min(r[2] for r in gauges),max(r[2] for r in gauges))
    print('Max lamp base error in m', max(row[-1] for row in lights))
    if not args.meshes:
        check(max(abs(r[5]-1450.) for r in survey)<.1 and abs(row[11]+.387)<.001, 'recheck source')
    if args.fixed:
        check(max(abs(r[2]-1520.) for r in gauges)<1., 'rail clear width')
        check(overlap(decks,curb)[1]<.01, 'curb over deck')
        check(all(abs(r[11]-.2)<.001 for r in survey), 'low platform offset')
        check(all(r[11]>0. for r in survey) and all(r[2]<.01 for r in layers), 'deck still buried')
    args.out.mkdir(parents=True, exist_ok=True)
    write(args.out/'Station.csv', 'station_m left_outer_m left_inner_m right_inner_m right_outer_m gauge_mm '
          'centre_spacing_mm left_top_m right_top_m edge_offset_m edge_z_m edge_above_rail_m rear_z_m', survey)
    write(args.out/'Gauges.csv', 'station_m p35_track clear_mm axis_m', gauges)
    write(args.out/'StationLights.csv','index x_cm y_cm world_z_cm shift_cm pole_error_m',lights)
    write(args.out/'Occlusion.csv', 'material overlap_m2 above_m2 max_rise_m', layers)


if __name__=='__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--photo',type=Path)
    parser.add_argument('--meshes',type=Path)
    parser.add_argument('--out',type=Path,default=ROOT/'Saved/Kharovsk/Station')
    parser.add_argument('--fixed',action='store_true')
    main(parser.parse_args())
