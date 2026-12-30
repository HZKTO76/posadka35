"""№22. Скорая у ЦРБ, переезд и западная окраина Харовска.
Из unreal/ после RestoreData. Python, NumPy, SciPy, Pillow, TrafficGround.
  python -B Tests/WestRoute.py Content/PosadkaData Saved/West --ground Saved/TrafficGround
Сравнивает вычисленную трассу с PosadkaWestRoad.h. Ключ --write обновляет её.
Оси UE, метры. P35M и © участники OpenStreetMap, ODbL 1.0. Без движущегося трафика.
"""
import argparse
import json
from pathlib import Path
import subprocess
import sys

import numpy as np
from scipy.spatial import cKDTree

from CafeRoute import drive, right, unit
from DebtRoute import chain
from DitchRoute import distance, lanes
from GateRoute import table
from RiverRoute import clear, height, site
from ShrubSearch import heights
from StationRoad import buildings, project
from StationSash import read
from TrafficEndSurface import paving


HEADING = 2.2
BAYS = [(540., 655.), (1000., 1110.), (2830., 2950.)]


def header(nodes, s, z):
    lines = ['// №22. Из Tests/WestRoute.py по P35M и world.json. Метры UE, ось Y на запад.',
             '// © Участники OpenStreetMap, ODbL 1.0. Конец пути у вымышленного мотеля.',
             '#pragma once', '', 'namespace PosadkaWest', '{', 'struct Point {double X,Y,Z;};',
             f'inline constexpr double Heading={HEADING};', 'inline constexpr Point Road[]={']
    for x, y, h in np.c_[nodes, np.interp(distance(nodes), s, z)]:
        lines.append(f'    {{{x:.5f},{y:.5f},{h:.6f}}},')
    lines += ['};', 'struct Bay {double A,B;};', 'inline constexpr Bay Bays[]={']
    lines.extend(f'    {{{a:.1f},{b:.1f}}},' for a, b in BAYS)
    return '\n'.join(lines+['};', '}', ''])

def trace(roads, poi):
    f = unit(roads[113][0]-roads[113][1])
    start = poi['црб']+4.8*right(f)+6.5*f
    # Кольцо по переулкам позволяет развернуться без заднего хода.
    road = chain(roads, [-108, -120, -74, -73, -72, -71, -70, -296, -69,
                        -60, -61, -63, -13, -12, -11, -10, -9, -8, -7, -6, -5, -3, -2, -1])
    assert np.array_equal(road[0], roads[113][0]) and np.array_equal(road[-1], roads[0][0])
    road[np.all(road == roads[60][0], axis=1)] += (1.1, 1.4)
    axis = unit(roads[0][1]-roads[0][0])
    turn = roads[0][0]+136.*axis
    end = turn+25.*axis+4.40*right(axis)
    # Мягкое перестроение от ручки каталки к оси дороги на малой скорости.
    ramp = [start+(3.+24.*u)*f-(4.8*u**3*(10.-15.*u+6.*u*u))*right(f) for u in np.linspace(0.,1.,9)]
    return np.array([start, *ramp, *road, turn, end-7.*axis, end])


def bake(points):
    dense = np.array(list(drive(points, radius=6.6)))[:, 0]
    arc = distance(dense)
    s = np.linspace(0., arc[-1], 1+int(arc[-1]//2.2))
    return np.round(np.column_stack([np.interp(s, arc, v) for v in dense.T]), 5)


def samples(nodes):
    arc = distance(nodes)
    s = np.linspace(0., arc[-1], 1+int(np.ceil(arc[-1]*5)))
    xy = np.column_stack([np.interp(s,arc,v) for v in nodes.T])
    # Захват по обе стороны точки, как в Course::Yaw. Опоры колёс по прежней базе.
    v = np.column_stack([np.interp(s+HEADING,arc,row)-np.interp(s-HEADING,arc,row) for row in nodes.T])
    v = v/np.linalg.norm(v,axis=1,keepdims=True)
    return s, xy, v


def ground_test(data, tiles, binary, xy, fw):
    # Берём только высоту и наклоны TrafficGround с опорами фургона.
    # Габарит торпеды не подходит, поэтому проверяем весь кузов и зеркала ниже.
    rows = ['torp '+' '.join(f'{a} {b} .33' for a in (1.15,-1.15) for b in (-.73,.73))]*5
    rows += [str(len(tiles))]+[t['mesh']+' '+' '.join(map(str,t['center'])) for t in tiles]
    rows.extend(f'0 0 3 {x} {y} {h}' for (x,y),h in zip(xy,np.arctan2(fw[:,1],fw[:,0])))
    proc=subprocess.run([binary,data,'--heights'],input='\n'.join(rows)+'\n',text=True,capture_output=True)
    print(proc.stderr, end='', file=sys.stderr)
    proc.check_returncode()
    return np.fromstring(proc.stdout,sep=' ').reshape(len(xy),3)


def wheel_probe(data, selected, xy, fw):
    chunks = [slice(i, i+380) for i in range(0, len(xy), 380)]
    layers = paving({'tiles':selected}, [(xy[sl],None) for sl in chunks], [data/'meshes'])
    contact = np.stack([xy+a*fw+b*right(fw) for a,b in [(0.,0.),(1.15,-.73),(1.15,.73),(-1.15,-.73),(-1.15,.73)]],axis=1)
    floor, materials = [], []
    for part,sl in zip(layers,chunks):
        pts = contact[sl].reshape(-1,2)
        all_h = []
        for material in (63,75,78):
            tri = [q for mi,q in part if mi==material]
            all_h.append(heights(np.array(tri),pts) if tri else np.full(len(pts),-np.inf))
        floor.append(np.max(all_h,axis=0))
        materials.append(np.array([63,75,78])[np.argmax(all_h,axis=0)])
    return np.concatenate(floor).reshape(-1,5),np.concatenate(materials).reshape(-1,5)


def around(data, tiles, xy):
    # Сначала отбрасываем объекты, чьи описанные окружности далеко от маршрута.
    search = cKDTree(xy)
    folder = data/'meshes'
    def mesh(key):
        for _, v, ix in read(folder/(key+'.p35')):
            raw = np.frombuffer(v, '<f4').reshape(-1, 9)[:, :3].astype(float)*.01
            if len(ix):
                yield raw[np.frombuffer(ix, '<u4').reshape(-1, 3)]
    foliage = {}
    for tile in tiles:
        offset = np.array(tile['center'])*.01
        for name in (tile['mesh'], tile['deco']):
            if name:
                for faces in mesh(name):
                    yield faces+offset, name
        for group in tile['foliage']:
            name = group['mesh']
            if name not in foliage:
                tree = np.concatenate(list(mesh(name)))
                foliage[name] = (tree, np.linalg.norm(tree[:, :, :2], axis=2).max())
            tree, radius = foliage[name]
            for x, y, z, yaw, scale in group['instances']:
                center = np.array([x, y, z])*.01
                if search.query(center[:2])[0]>3.3+radius*scale:
                    continue
                a = np.deg2rad(yaw)
                c, t = np.cos(a), np.sin(a)
                yield tree@np.array([[c, t, 0.], [-t, c, 0.], [0., 0., 1.]])*scale+center, name


def candidates(data, tiles, xy, z):
    search = cKDTree(xy)
    for faces, name in around(data, tiles, xy):
        lo, hi = faces.min(1), faces.max(1)
        use = (hi[:, 2]>=z.min()+.14) & (lo[:, 2]<z.max()+3.2)
        ids = np.flatnonzero(use)
        if len(ids)==0:
            continue
        middle = (lo[ids, :2]+hi[ids, :2])*.5
        radii = np.linalg.norm((hi[ids, :2]-lo[ids, :2])*.5,axis=1)
        delta, index = search.query(middle, distance_upper_bound=radii.max()+3.26)
        index = np.minimum(index,len(xy)-1)
        near = (delta<=radii+3.25) & (hi[ids,2]>=z[index]-.08) & (lo[ids,2]<z[index]+3.05)
        if near.any():
            yield faces[ids[near]], name


def tested_boxes(tri, xy, fw, floor, width):
    # Сечение каркаса в ориентации и на высоте по опорам TrafficGround.
    dx, dy = (tri[:, :, :2]-xy[:, None]).transpose(2,0,1)
    x = dx*fw[:,0:1]+dy*fw[:,1:2]
    y = dy*fw[:,0:1]-dx*fw[:,1:2]
    z = tri[:, :, 2]-floor[:,0:1]
    pitch, roll = floor[:,1:2], floor[:,2:3]
    up = z*np.cos(pitch)-x*np.sin(pitch)
    u = x*np.cos(pitch)+z*np.sin(pitch)
    v = y*np.cos(roll)-up*np.sin(roll)
    w = up*np.cos(roll)+y*np.sin(roll)
    use = ((u.max(1)>=-2.25)&(u.min(1)<=2.25)&(v.max(1)>=-width)&(v.min(1)<=width)&
           (w.max(1)>=.26)&(w.min(1)<=2.50))
    matches = np.flatnonzero(use)
    if not len(matches):
        return matches
    local = np.stack([u[use],v[use],w[use]-1.38],axis=2)
    extent = np.array([[2.25,w0,1.12] for w0 in width[use]])
    # Точный SAT треугольник против коробки, включая косые и узкие стенки.
    def separates(axis):
        projection = (local*axis[:,None,:]).sum(2)
        limit = (abs(axis)*extent).sum(1)
        return (projection.min(1)>limit)|(projection.max(1)<-limit)
    edges = local-np.roll(local,1,axis=1)
    clear = separates(np.cross(edges[:,0],edges[:,1]))
    for edge in edges.transpose(1,0,2):
        for axis in np.eye(3):
            clear |= separates(np.cross(edge,axis))
    return matches[~clear]


def collision(candidates, s, xy, fw, floor):
    search = cKDTree(xy)
    width = np.full(len(s),1.11)
    for a,b in BAYS:
        width[(a-1<=s)&(s<=b+1)] += .45
    count = 0
    for rows,name in candidates:
        for start in range(0,len(rows),1500):
            faces = rows[start:start+1500]
            lo,hi = faces[:,:,:2].min(1),faces[:,:,:2].max(1)
            near = search.query_ball_point((lo+hi)*.5, np.linalg.norm((hi-lo)*.5,axis=1)+3.25)
            idx = np.repeat(np.arange(len(near)), [len(ids) for ids in near])
            if not len(idx):
                continue
            j = np.concatenate(near).astype(int)
            count += len(j)
            i = tested_boxes(faces[idx],xy[j],fw[j],floor[j],width[j])
            assert not len(i), (name,s[j[i[0]]],xy[j[i[0]]])
    return count

def departure(data, world, pose, f):
    ground, mesh = site(data, world, pose)
    cot = np.array([-258.324446, -769.920400])
    assert np.linalg.norm(pose-cot-4.25*f)<.0001
    # Нижняя оценка зазора до носилок с распахивающимися задними дверями.
    reserve = (pose-cot)@f-2.15-.78-1.12
    assert reserve>.19
    # Полная зона вымаха обеих створок. Боковые 76 см + запас до 100°.
    q = pose-2.54*f
    clear(mesh, q, f, height(ground,q), (.39, .96, 1.20))
    clear(mesh, pose, f, height(ground,pose), (2.25, 1.11, 1.20))
    for travel in np.linspace(0., 2.10, 43):
        p = cot+travel*f
        clear(mesh, p, f, height(ground,p), (1.12, .47, .86))
    return reserve


def probe_bays(data, tiles, binary, s, xy, fw):
    rows = []
    for a,b in BAYS:
        k = np.flatnonzero((s>=a)&(s<=b))
        assert np.ptp(fw[k],axis=0).max()<.0001 and b-a>=50.
        for shift in (-.45,-.225,.225,.45):
            moved = xy[k]+shift*right(fw[k])
            surface = ground_test(data,tiles,binary,moved,fw[k])
            h, material = wheel_probe(data,tiles,moved,fw[k])
            step = abs(np.diff(h[:,1:],axis=0)).max()
            assert (material==63).all() and step<.05
            rows.append([a,b,shift,len(k),*np.round([1000.*step,abs(surface[:,2]).max()],6)])
    return rows


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('data',type=Path)
    cli.add_argument('out',type=Path)
    cli.add_argument('--ground',type=Path,required=True)
    cli.add_argument('--write',action='store_true')
    args = cli.parse_args()
    data,out = args.data,args.out
    out.mkdir(parents=True,exist_ok=True)
    world = json.loads((data/'runtime/world.json').read_bytes())
    osm = json.loads((data/'osm.json').read_bytes())
    roads = [np.array(line)*.01 for line in world['roads']]
    poi = {q['id']: np.array(q['position'][:2])*.01 for q in world['poi']}
    nodes = bake(trace(roads,poi))
    s,xy,fw = samples(nodes)
    arc = distance(nodes)
    assert np.diff(arc).min()>2. and np.diff(arc).max()<5.
    assert np.diff(s).max()<=.20 and xy[-1,1]>1800.
    reserve = departure(data,world,xy[0],fw[0])
    # Выбираем все плитки вокруг маршрута. Декор и растения идут
    # в отдельный тест ориентированного кузова, ниже.
    tiles = [t for t in world['tiles'] if t['mesh'] and
             np.any(np.max(abs(np.array(t['center'][:2])*.01-xy[::90]),axis=1)<260.)]
    z = ground_test(data,tiles,args.ground,xy,fw)
    assert np.isfinite(z).all()
    yaw = np.unwrap(np.arctan2(fw[:,1],fw[:,0]))
    assert abs(np.diff(yaw)).max()<.05
    h,material = wheel_probe(data,tiles,xy,fw)
    assert np.isfinite(h).all()
    # Последние 10 м — манёвр на обочину. Два правых колеса на грунте.
    soil = material[:,1:]==78
    assert not soil[s<s[-1]-10.].any() and not soil[:,[0,2]].any() and soil[-1].sum()==2
    step = np.r_[0.,abs(np.diff(h[:,1:],axis=0)).max(1)]
    assert step.max()<.17 and step[s>=15.].max()<.055
    # Поправка на габарит скорой вместо описанной окружности легковой машины.
    gap = buildings(osm['B'],xy)+np.hypot(2.16,.85)-np.hypot(2.25,1.11)
    assert gap.min()>2.
    rows = probe_bays(data, tiles, args.ground, s, xy, fw)
    selected = list(candidates(data,tiles,xy,z[:,0]))
    pairs = collision(selected,s,xy,fw,z)
    # Проекция высоты в игре по узлам, уклон по двум осям. Повтор в
    # номинальном положении без крена подвески и ударов в руль.
    levels = np.interp(arc,s,z[:,0])
    def level(t):
        return np.interp(t,arc,levels)
    grade = np.arctan2(level(s+1.15)-level(s-1.15),np.minimum(s+1.15,s[-1])-np.maximum(s-1.15,0.))
    assert collision(selected,s,xy,fw,np.c_[level(s),grade,s*0.])==pairs
    lane = list(lanes(data/'runtime/traffic.bin'))
    stops = []
    for name,d in [('doors',0.),('call',.46*s[-1]),('end',s[-1])]:
        p = np.array([np.interp(d,s,v) for v in xy.T])
        clearance = min(project(line,p)[0] for line in lane)
        assert clearance>(2.5 if name=='end' else 90.)
        angle = np.interp(d,s,yaw)
        stops.append([name,*np.round([d,*p,level(d),np.arctan2(np.sin(angle),np.cos(angle)),clearance],6)])
    target = Path(__file__).resolve().parents[1]/'Source/Posadka35/PosadkaWestRoad.h'
    result = header(nodes,s,z[:,0])
    if args.write:
        target.write_text(result,encoding='utf8',newline='\n')
    if target.read_text(encoding='utf8')!=result:
        raise ValueError('Road data changed, inspect before updating with --write')
    table(out/'west-bays.csv','from_m to_m offset_m poses wheel_step_mm bank_rad',rows)
    table(out/'west-stops.csv','id arc_m x_m y_m z_m yaw_rad nearest_lane_m',stops)
    table(out/'west-check.csv','nodes total_m poses contacts offset_poses offset_contacts door_gap_m '
          'building_gap_m curb_mm other_step_mm soil_contacts triangle_pairs_per_sweep',
          [[len(nodes),round(s[-1],6),len(s),4*len(s),sum(r[3] for r in rows),4*sum(r[3] for r in rows),
            *np.round([reserve,gap.min(),1000.*step.max(),1000.*step[s>=15.].max()],6),soil.sum(),pairs]])
    table(out/'west-path.csv','arc_m x_m y_m z_m yaw_rad pitch_rad roll_rad front_l front_r rear_l rear_r '
          'wheel_step_mm house_m',(np.round(v,6) for v in np.c_[s,xy,z[:,0],yaw,z[:,1:],h[:,1:],step*1000.,gap]))
    draw(out/'west-route.svg',roads,np.array(osm['rail'])[:,::-1]*(1,-1),xy,s)
    print((out/'west-check.csv').read_text(),(out/'west-stops.csv').read_text())


def draw(output, roads, rail, center, arc):
    teal, gold, white, pale = '#5ee0c7', '#ffc775', '#f4f8fa', '#b6c8d8'
    parts = ['<svg xmlns="http://www.w3.org/2000/svg" width="1080" height="738" viewBox="0 0 1080 738">',
             '<title>Харовск · На запад</title>',
             '<rect width="1080" height="738" fill="#0f1a26"/>',
             '<g font-family="DejaVu Sans, sans-serif" stroke-linecap="round" stroke-linejoin="round">']

    def text(x, y, s, color=white, size=17, weight=400):
        parts.append(f'<text x="{x}" y="{y}" fill="{color}" font-size="{size}" font-weight="{weight}">{s}</text>')

    def rect(x, y, w, h, color, r=4):
        parts.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{color}"/>')

    def dot(p, color=white):
        x, y = p
        parts.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="6" fill="{color}" stroke="#16202b" stroke-width="2"/>')

    def line(p, color, w=3):
        pts = ' '.join(f'{x:.1f},{y:.1f}' for x, y in p)
        parts.append(f'<polyline points="{pts}" stroke="{color}" fill="none" stroke-width="{w}"/>')

    def xy(p):
        return [688, 441]+p[..., ::-1]*(-.34, .34)

    text(24, 44, '22   /   На запад', size=26, weight=700)
    text(567, 44, f'ЦРБ   →   западный выезд       {arc[-1]:.0f} м', teal, 20, 700)
    parts.append('<defs><clipPath id="map"><rect x="24" y="68" width="1032" height="496" '
                 'rx="8"/></clipPath></defs><g clip-path="url(#map)">')
    rect(24, 68, 1032, 496, '#1b2e40')
    for road in roads:
        p = xy(road)
        if (p.max(0) > (24, 68)).all() and (p.min(0) < (1056, 564)).all():
            line(p, '#40566c', 5)
    line(xy(rail), '#0d1824', 7)
    line(xy(rail), pale, 2)
    parts.append('</g>')
    line(xy(center[::5]), teal, 5)
    stop = np.searchsorted(arc,arc[-1]*.46)
    for k in (0, stop, -1):
        dot(xy(center[k]))
    rect(854, 337, 78, 36, '#122130')
    text(870, 362, 'ЦРБ', size=19, weight=700)
    rect(40, 186, 219, 53, '#122130')
    text(57, 209, 'Западный выезд', size=18, weight=700)
    text(57, 229, 'Стоянка у мотеля', pale, 15)
    line([xy(center[stop]), (714, 386), (714, 427)], white, 1.6)
    rect(658, 427, 233, 56, '#122130')
    text(673, 450, 'Ответ Царёву', size=17, weight=700)
    text(673, 472, f'Остановка на {arc[stop]:.0f} м', pale, 16)
    for index,(a,b) in enumerate(BAYS):
        line(xy(center[(arc>=a)&(arc<=b)][::4]),gold,8)
        x,y = xy(center[np.searchsorted(arc,(a+b)/2)])
        line([(x, y), (x, 175)], gold, 1.5)
        rect(x-62, 136, 124, 39, '#122130')
        text(x-52, 161, f'{int(a)}–{int(b)} м', gold, 15, 700)
    rect(47, 472, 316, 68, '#122130')
    text(69, 515, '↑ С', white, 19, 700)
    line([(133, 509), (218, 509)], white)
    text(235, 515, '250 м', pale)
    text(24, 602, 'У ЦРБ', size=19, weight=700)
    text(24, 634, 'Первые 14 м проехать медленно.', size=16)
    text(24, 660, 'Перепад у бордюра до 16,2 см.', pale, 16)
    text(389, 602, 'Три прямые', gold, 19, 700)
    text(389, 634, 'В коридоре можно отклониться', size=16)
    text(389, 660, 'от оси на 45 см в обе стороны.', pale, 16)
    text(732, 602, 'У мотеля', size=19, weight=700)
    text(732, 634, 'Съезд направо на обочину.', size=16)
    text(732, 660, 'До оси ближней полосы 2,55 м.', pale, 16)
    text(24, 712, 'Статическая проверка P35M вне UE. Мотель вымышленный.', pale, 15)
    text(708, 712, '© Участники OpenStreetMap, ODbL 1.0', pale, 15)
    parts.append('</g></svg>')
    output.write_text('\n'.join(parts)+'\n', encoding='utf-8')


if __name__ == '__main__':
    main()
