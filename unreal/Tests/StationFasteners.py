"""Проверка центров 616 рельсовых креплений по фактическим граням двух экспортов."""
import argparse
import math
from pathlib import Path

from CityLinks import write
from KharovskPoints import sections
from KharovskScale import ROOT, calibration
from KharovskStation import check, head, profile


def inspect(root, tile, origin, basis, profiled=False):
    def local(p):
        x, y = p[0]-origin[0], p[1]-origin[1]
        return basis[0]*x+basis[1]*y, basis[0]*y-basis[1]*x, p[2]

    _, mi, vs, fs = list(sections(tile, root))[11]
    check(mi == 71, 'rail material')
    pts = list(map(local, vs))
    rails = [[tuple(pts[k] for k in face) for face in fs[96+528*i:624+528*i]] for i in (0, 1)]
    _, mi, vs, fs = list(sections(dict(tile, mesh='detail_39'), root))[2]
    expected = (109738,51282) if profiled else (90026,41426)
    check(mi == 1 and (len(vs),len(fs)) == expected, 'fixture material')
    pts = list(map(local, vs))
    ids = set()
    for item in range(616):
        start = 698+66*item
        track = item//308
        keys = {k for face in fs[start:start+66] for k in face}
        check(len(keys)==144 and not ids.intersection(keys), 'fixture connectivity')
        ids.update(keys)
        # Опираемся на десять треугольников прямоугольной подкладки, не на
        # центр массы всех деталей. Берём середину проекции её контура.
        base = [pts[k] for face in fs[start:start+10] for k in face]
        x,y,_ = zip(*base)
        station, centre = (max(x)+min(x))/2, (max(y)+min(y))/2
        a, b, _ = head(list(profile(rails[track],station)), centre)
        check(.0699 < b-a < .0701, 'unexpected rail head section')
        extent = max(abs(pts[k][0]) for k in keys)
        yield track,item,station,extent,centre,(a+b)/2
    check(len(ids)==88704, 'fixture vertices')
    # Все прочие грани MI1 проверяем отдельно на присутствие в диапазоне путей.
    check(all(not (79. <= abs(x) <= 95. and -12. <= y <= 0.)
              for k,(x,y,z) in enumerate(pts) if k not in ids), 'unexpected fixtures on taper')


def main(root, profiled=False):
    *_, world = calibration()
    tile, = [t for t in world['tiles'] if t['mesh']=='city_39']
    _, mi, vertices, faces = list(sections(tile))[5]
    check(mi==70, 'station plate')
    a,b,c = (vertices[k] for k in faces[916])
    center = tuple((u+v)/2 for u,v in zip(a,c))
    dx,dy = ((u-v)/150 for u,v in zip(b[:2],c[:2]))
    before, after = [list(inspect(root/key,tile,center,(dx,dy),profiled and key=='After')) for key in ('Before','After')]
    rows=[]
    for (track,item,st,ext,u,p),(track1,item1,st1,ext1,v,q) in zip(before,after):
        check((track,item)==(track1,item1) and abs(st-st1)<.00005, 'longitudinal drift')
        rows.append((track,item,st1,ext1,1000*(u-p),1000*(v-q),1000*((v-u)-(q-p)),1000*(v-u)))
    for track in range(2):
        group = [r for r in rows if r[0]==track]
        print('track',track, 'assemblies',len(group),'station', min(r[2] for r in group),max(r[2] for r in group))
        print('extent',max(r[3] for r in group),'worst offsets before, after, change in mm',
              *(max(abs(r[k]) for r in group) for k in (4,5,6)))
    shift=0. if profiled else 35.
    check(len(rows)==616 and all(r[3]<79. and abs(r[6])<.05 and abs(abs(r[7])-shift)<.05 for r in rows),
          'rail and fastener displacement differ')
    write(root/'Fasteners.csv', 'track assembly station_m max_abs_m before_mm after_mm delta_mm shift_mm',rows)


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('root',nargs='?',type=Path,default=ROOT/'Saved/KharovskStation')
    parser.add_argument('--rail-profile',action='store_true',help='input already gauged, compare RailSection anchors')
    args=parser.parse_args()
    main(args.root,args.rail_profile)
