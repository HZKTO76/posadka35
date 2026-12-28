"""Фронт Харовской со стороны путей, проверка исходных P35M вне движка.

Из unreal/ после RestoreData:
python -B Tests/StationFacade.py [--photo Kharovskaya_railway_station_2013.jpg]
                               [--meshes путь_к_P35M] [--out каталог]
Pillow нужен только с --photo. Метки размечены вручную по оригиналу 3792×2007.
Macs24, 15.08.2013, CC BY-SA 3.0. © участники OpenStreetMap, ODbL 1.0.
Проекция для сопоставления формы. GPS и геодезическая привязка камеры отсутствуют.
"""
import argparse
import hashlib
import json
from math import cos, dist, hypot, sin, sqrt
from pathlib import Path
from statistics import mean

from KharovskPoints import sections
from KharovskReference import DATA, ROOT
from KharovskScale import save

SOURCE = 'https://commons.wikimedia.org/wiki/File:Kharovskaya_railway_station_2013.jpg'
SHA = '1fec3ebf61a7e4551cd2119b73cd2b14ea3d08162944c79206404ae06efc97b3'
SIZE = (3792, 2007)
FOCAL = 21 * 4433.295324971494 / 25.4  # px, предполагается исходный шаг сенсора
# Номер первой грани MI84, первой грани откосов MI86 и углы по часовой
# от верхнего левого. Левый край W7 скрыт. Табличка MI168 в detail_39.
OPENINGS = {
    'W1': (0, 10, (633,1059), (779,1062), (779,1285), (632,1286)),
    'W2': (2, 18, (844,1061), (981,1064), (981,1282), (844,1284)),
    'W3': (8, 258, (1124,1072), (1241,1075), (1242,1278), (1123,1279)),
    'W4': (10, 266, (1325,1081), (1440,1083), (1440,1274), (1326,1275)),
    'W5': (12, 274, (1519,1084), (1624,1087), (1624,1272), (1520,1273)),
    'D1': (20, 404, (1825,1089), (1930,1093), (1929,1344), (1827,1345)),
    'W6': (22, 412, (2016,1094), (2124,1097), (2123,1272), (2016,1271)),
    'D2': (24, 420, (2201,1100), (2291,1104), (2292,1335), (2203,1336)),
    'W7': (14, 326, None, (2399,1111), (2399,1267), None),
    'W8': (16, 334, (2458,1112), (2534,1115), (2535,1267), (2459,1266)),
    'W9': (18, 342, (2588,1115), (2651,1117), (2652,1264), (2589,1263)),
    'W10': (4, 133, (2758,1119), (2823,1122), (2823,1260), (2759,1260)),
    'W11': (6, 141, (2855,1122), (2914,1124), (2915,1260), (2856,1260)),
    'Sign': (0, None, (1981,899), (2148,909), (2147,968), (1981,958)),
}
GABLES = {'Left': (59, (810,737)), 'Central': (461, (2074,743)), 'Right': (182, (2850,902))}
FIT = ('W1','W3','W5','W6','W8','W10', *GABLES)
# Низ карниза и верх тёмного цоколя. Видимые сечения без дверей и лестницы.
EDGES = (
    (38, 28, ((678,1002,1344), (892,1007,1339))),
    (294, 284, ((1314,1027,1332), (1544,1034,1328))),
    (440, 430, ((2093,1017,1315),)),
    (362, 352, ((2510,1072,1311), (2633,1076,1308))),
    (161, 151, ((2811,1083,1306), (2880,1085,1304))),
)
# На средней высоте светлые прутки и просветы в четырёх петлях.
BARS = {
    'W3': (1176, (1139,1150,1163,1174,1188,1199,1212,1223)),
    'W4': (1180, (1338,1349,1361,1373,1386,1397,1409,1420)),
    'W5': (1180, (1533,1543,1554,1564,1576,1586,1597,1607)),
    'W10': (1192, (2765,2771,2777,2783,2789,2795,2801,2807)),
    'W11': (1193, (2862,2868,2874,2879,2885,2891,2897,2902)),
}


def check(test, reason):
    if not test:
        raise ValueError(reason)


def source(path):
    from PIL import Image
    check(hashlib.sha256(path.read_bytes()).hexdigest() == SHA, 'review photo revision')
    with Image.open(path) as im:
        ex = im.getexif().get_ifd(34665)
        check(im.size == SIZE and ex[36867] == '2013:08:15 20:35:03' and ex[37386] == 21
              and ex[41488] == 2 and abs(float(ex[41486])-4433.295325) < 1.e-5, 'EXIF differs')
        grey = im.convert('L')
    for name, (y, bars) in BARS.items():
        # Усреднение 3×3. Между петлями три светлые перемычки,
        # на фоне третьей петли частично виден оконный переплёт.
        def light(x):
            return mean(grey.getpixel((i,j)) for i in range(x-1,x+2) for j in range(y-1,y+2))
        gaps = [light((a+b)//2) for a,b in zip(bars,bars[1:])]
        check(min(map(light, bars)) > 100 and min(gaps[1::2]) > 110
              and mean(gaps[1::2]) > mean(gaps[::2])+40, name+' contrast')
    for _, _, samples in EDGES:
        for x, low, high in samples:
            for y in (low, high):
                check(mean(grey.getpixel((i,y-2))-grey.getpixel((i,y+1))
                           for i in range(x-4,x+4)) > 25, f'edge {x},{y}')


def dot(a,b):
    return sum(x*y for x,y in zip(a,b))


def center(points):
    return tuple(map(mean, zip(*points)))


def geometry(folder):
    world = json.loads((DATA/'runtime/world.json').read_bytes())
    tile = next(t for t in world['tiles'] if t['mesh'] == 'city_39')
    shapes = {}
    for stem, targets in [('city_39', {13:86,14:84}), ('detail_39', {23:168})]:
        for section, mi, vertices, faces in sections(dict(tile, mesh=stem), folder):
            if section in targets:
                check(targets[section] == mi, f'{stem} section {section} changed')
                shapes[mi] = vertices, faces

    def points(mi, i, count):
        vs, fs = shapes[mi]
        return sorted({vs[j] for f in fs[i:i+count] for j in f})

    controls, samples, edges, jambs = {}, [], [], []
    for name, (i, jamb, *photo) in OPENINGS.items():
        mi = 168 if jamb is None else 84
        p = sorted(points(mi, i, 2), key=lambda t: (-round(t[2],3), -t[0]))
        check(len(p) == 4 and p[0][2] > p[3][2], f'{name} not a rectangle')
        if jamb is not None:
            reveal = points(86, jamb, 8)
            check(all(any(dist(a,b)<.001 for a in reveal) for b in p), name+' missing reveals')
        for k, q, a in zip(('TL','TR','BR','BL'), photo, (p[0],p[1],p[3],p[2])):
            if q is not None:
                samples.append((name,k,mi,i,a,q))
                if jamb is not None:
                    # Край остекления в 16 см за стеной может быть закрыт
                    # откосом. Сохраняем отдельную видимую кромку проёма.
                    b, = [v for v in reveal if abs(dist(v,a)-.16)<.0001]
                    jambs.append((name,k,jamb,b,q,a))
        if None not in photo:
            controls[name] = center(p), center(photo)
    for name, (i, q) in GABLES.items():
        p = points(86,i,24)
        top = [a for a in p if a[2] > max(b[2] for b in p)-.001]
        # Каждая наклонная тяга имеет два крайних ребра. Берём ближние к путям.
        lip = sorted(top, key=lambda t:t[1])[:2]
        check(len(top) == 4 and .04 < dist(*lip) < .06, name+' changed')
        controls[name] = center(lip), q
        samples.append((name,'apex',86,i,center(lip),q))
    for cornice, base, marks in EDGES:
        for label, i, k in [('cornice', cornice, 1), ('base', base, 2)]:
            p = sorted(points(86,i,2), key=lambda a:a[2])
            edge = p[:2] if k == 1 else p[-2:]
            edges.extend((label,i,*edge,m[0],m[k]) for m in marks)
    return controls, samples, edges, jambs


# Фиксируем исходную камеру и не подгоняем её заново по изменённому мешу.
# Рабочая гипотеза — глаз Z=2.3 м в UE, квадратные пиксели, центр в центре
# кадра, без коррекции дисторсии. EXIF не восстанавливает кроп и ресэмплинг.
def camera(params):
    x,y,yaw,pitch,roll = params
    s,c = sin(yaw),cos(yaw)
    a,b = sin(pitch),cos(pitch)
    r = -c,s,0.
    u = -s*a,-c*a,b
    right = tuple(i*cos(roll)+j*sin(roll) for i,j in zip(r,u))
    up = tuple(j*cos(roll)-i*sin(roll) for i,j in zip(r,u))
    return (x,y,2.3),right,up,(s*b,c*b,a)


def project(cam,p):
    eye,right,up,forward = cam
    d = tuple(a-b for a,b in zip(p,eye))
    check(dot(d,forward) > 0, 'behind camera')
    scale = FOCAL / dot(d,forward)
    return SIZE[0]/2 + scale*dot(d,right), SIZE[1]/2 - scale*dot(d,up)


def fit(raw):
    # Пять параметров pinhole в базисе UE (XY влево/вглубь),
    # метод Гаусса — Ньютона по девяти точкам в плоскости снимка.
    def residual(params):
        cam = camera(params)
        return [a-b for name in FIT for p,q in [raw[name]] for a,b in zip(project(cam,p),q)]
    params = [453.,324.,-.85,.06,-.02]
    for _ in range(20):
        err = residual(params)
        jac = []
        for k, h in enumerate([.0001,.0001,1.e-6,1.e-6,1.e-6]):
            cols = [residual(params[:k]+[params[k]+d]+params[k+1:]) for d in (h,-h)]
            jac.append([(a-b)/(2*h) for a,b in zip(*cols)])
        matrix = [[dot(a,b) for b in jac]+[-dot(a,err)] for a in jac]
        for k in range(len(matrix)):
            check(matrix[k][k] > 1.e-7, 'singular calibration')
            pivot = matrix[k] = [v/matrix[k][k] for v in matrix[k]]
            for j,row in enumerate(matrix):
                if j != k:
                    matrix[j] = [a-row[k]*b for a,b in zip(row,pivot)]
        step = [r[-1] for r in matrix]
        params = [a+b for a,b in zip(params,step)]
        if max(map(abs,step)) < 1.e-7:
            return camera(params)
    raise ValueError('fit failed to converge')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--photo', type=Path)
    parser.add_argument('--meshes', type=Path)
    parser.add_argument('--out', type=Path, default=ROOT/'Saved/Kharovsk/Facade')
    args = parser.parse_args()
    if args.photo:
        source(args.photo)
    raw = geometry(None)
    cam = fit(raw[0])
    check(dist(cam[0],(453.015416,324.404591,2.3)) < .001, 'review calibration data')
    controls, samples, edges, jambs = geometry(args.meshes) if args.meshes else raw
    rows, lines = [], []
    for name,k,mi,i,p,q in samples:
        x,y = project(cam,p)
        rows.append((name,k,mi,i,*p,*q,x,y,x-q[0],y-q[1],hypot(x-q[0],y-q[1])))
    for label,i,a,b,x,y in edges:
        left,right = sorted((project(cam,a),project(cam,b)))
        t = (x-left[0])/(right[0]-left[0])
        check(0 <= t <= 1, label+' outside segment')
        v = left[1]+(right[1]-left[1])*t
        lines.append((label,i,x,y,v,v-y))
    rim = []
    for name,k,i,p,q,glass in jambs:
        xy = project(cam,p)
        rim.append((name,k,i,*p,*q,*xy,dist(xy,q),dist(xy,project(cam,glass))))
    check(len(rim)==50, 'review openings')
    centers = []
    for name,(p,q) in controls.items():
        xy = project(cam,p)
        centers.append((name, 'fit' if name in FIT else 'holdout', *p,*q,*xy,dist(xy,q)))
    check(len(rows) == 57 and len(centers) == 16 and len(lines) == 18, 'landmarks missing')
    groups = {'fit': [r[-1] for r in centers if r[1]=='fit'],
              'holdout': [r[-1] for r in centers if r[1]=='holdout'],
              'corners_and_apices': [r[-1] for r in rows],
              'outer_reveals': [r[-2] for r in rim],
              'glass_recess_parallax': [r[-1] for r in rim],
              'holdout_corners': [r[-1] for r in rows if r[0] not in FIT]}
    for key in ('cornice','base'):
        groups[key+'_vertical'] = [abs(r[-1]) for r in lines if r[0]==key]
    metrics = {k: {'count':len(v), 'rms':sqrt(mean(x*x for x in v)), 'max':max(v)} for k,v in groups.items()}
    result = dict(source=SOURCE,sha256=SHA,photo_verified=bool(args.photo),
                  credit='Macs24, 2013-08-15, https://creativecommons.org/licenses/by-sa/3.0/',
                  eye_m=cam[0],right=cam[1],up=cam[2],forward=cam[3],resolution=SIZE,
                  frame='UE world, pinhole estimate, centered crop, fixed eye Z, no GPS',
                  lens_mm=21,assumed_sensor_width_mm=SIZE[0]*21/FOCAL,focal_px=FOCAL,errors_px=metrics)
    args.out.mkdir(exist_ok=True,parents=True)
    (args.out/'Camera.json').write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8')
    save(args.out/'Reprojection.csv','object point MI first_face X_m Y_m Z_m ref_x ref_y x y dx dy error_px',rows)
    save(args.out/'Centers.csv','object group X_m Y_m Z_m ref_x ref_y x y error_px',centers)
    save(args.out/'Reveals.csv','object point MI86_face X_m Y_m Z_m ref_x ref_y x y error_px recess_px',rim)
    save(args.out/'Edges.csv','edge first_face x ref_y y dy_px',lines)
    print(json.dumps(metrics,indent=2))


if __name__ == '__main__':
    main()
