"""Проверка центральной лестницы Харовской на P35M без UE, нужен NumPy.

Из unreal/ после экспорта пары city_39.p35, detail_39.p35
python -B Tests/StationEntry.py --before Saved/Doors/After --meshes Saved/Station/After --fixed
Флаги --fixed для ограждений и --steps для ступеней независимы.
Без обоих флагов — замер исходного состояния. Номера граней внутри MI от 0.
© Участники OpenStreetMap, ODbL 1.0. Допуски относятся к стыкам модели.
"""
import argparse
import json
from pathlib import Path
import numpy as np

from CityLinks import interval, write
from KharovskPoints import sections
from KharovskReference import DATA
from KharovskStation import check
from StationRegression import EPS, classify, check_pairs
from StationSash import read, faces, points

TOL = .00005  # 0,05 мм на совпадение кромок независимых сеток float32


def verify_replacement(before, after):
    """Все исходные индексы до динамического хвоста StreetLamps сохранены."""
    original,current = (list(read(path/'city_39.p35')) for path in (before, after))
    check(original[:5]==current[:5] and original[6:]==current[6:], 'unexpected city section')
    mi,x,y = original[5]
    material,v,f = current[5]
    check(mi==material==70 and len(f)-len(y)==64*12 and len(v)-len(x)==104*36, 'step count')
    check(x[:1554*36]==v[:1554*36] and x[1666*36:]==v[1666*36:len(x)] and y==f[:len(y)],
          'unexpected slab edit')
    slots = np.r_[776:832,len(y)//12:len(f)//12]
    stair = np.array(points(v))[np.array(faces(f))[slots]]*.001
    check_pairs(stair,stair)
    print('Steps +104 vertices and +64 triangles')

    old, new = (list(read(path/'detail_39.p35')) for path in (before, after))
    check(old[:1]==new[:1] and old[2:]==new[2:], 'changed unrelated section')
    mi, x, y = old[1]
    material, v, f = new[1]
    base, first = 20802, 11890
    nv, nf = (len(v)-len(x))//36, (len(f)-len(y))//12
    check(mi==material==66 and len(x)==22124*36 and len(y)==14378*12, 'review street lamps')
    check((nv, nf)==(2614, 2520), ('unexpected cost',nv,nf))
    check(x[:36*640]==v[:36*640] and x[36*1168:36*base]==v[36*1168:36*base], 'unrelated vertices')
    check(x[36*base:]==v[36*(base+nv):], 'lamp shell attributes')
    check(f[:12*first]==y[:12*first], 'unrelated indices')
    check(np.array_equal(np.array(faces(y))[first:]+nv,np.array(faces(f))[first+nf:]), 'lamp index shift')
    ids = np.r_[320:584, first:first+nf]
    triangles = np.asarray(faces(f))[ids]
    check(np.array_equal(np.unique(triangles), np.r_[640:1168, base:base+nv]), 'extra or unused vertices')
    records = np.frombuffer(v, dtype='<f4').reshape(-1,9)
    uv = records[triangles, 6:8].astype(float)
    a, b = uv[:,1]-uv[:,0], uv[:,2]-uv[:,0]
    check((abs(a[:,0]*b[:,1]-a[:,1]*b[:,0]) > 1.e-10).all(), 'degenerate UV')
    guard = np.array(points(v))[triangles]*.001
    check_pairs(guard, guard)
    # Контакт допустим лишь с площадкой, крыльями и покрытием под шестью опорами.
    allowed = {70: {774,775}, 86: {1198,1199,1206,1207}, 63: {1444,1448}}
    lo, hi = guard.min((0,1))-EPS, guard.max((0,1))+EPS
    nearby, supports = [], []
    for name in ('detail_39', 'city_39'):
        for index, (k, vs, fs) in enumerate(read(after/(name+'.p35'))):
            layer = np.array(points(vs))[np.array(faces(fs))]*.001
            mask = ((layer.max(1)>=lo)&(layer.min(1)<=hi)).all(1)
            if name=='detail_39' and index==1:
                mask[ids] = False
            nearby.append(layer[mask])
            supports.extend(name=='city_39' and i in allowed.get(k,()) for i in np.flatnonzero(mask))
    check_pairs(guard,np.concatenate(nearby),np.array(supports))
    print('Added', nv, 'vertices,', nf, 'triangles,', len(v)-len(x)+len(f)-len(y), 'bytes')


def geometry(folder):
    world = json.loads((DATA/'runtime/world.json').read_bytes())
    tile = next(t for t in world['tiles'] if t['mesh'] == 'city_39')
    mesh = {}
    for name, materials in [('city_39', {63, 70, 78, 86}), ('detail_39', {66, 168})]:
        for _, mi, vertices, faces in sections(dict(tile, mesh=name), folder):
            if mi in materials:
                mesh[mi] = np.asarray(vertices)[np.asarray(faces)]
    # Оси от неизменной таблички. X вправо на фасаде, Y от путей к зданию, Z вверх.
    p = mesh[168].reshape(-1, 3)
    centre = (p.min(0)+p.max(0))/2
    centre[2] = 0.
    x = p[p[:, 0].argmin()]-p[p[:, 0].argmax()]
    x[2] = 0.
    x /= np.linalg.norm(x)
    axes = np.array([x, (x[1], -x[0], 0.), (0., 0., 1.)]).T
    return {mi: (v-centre)@axes for mi, v in mesh.items()}


def near(t):
    return ((t.max(1) >= [-5.8, -5.5, .4]) & (t.min(1) <= [5.8, .04, 3.1])).all(1)


def test_rails(mesh, fixed, out):
    keys = np.flatnonzero(near(mesh[66]))
    rail = mesh[66][keys]
    check(len(keys) and np.isfinite(rail).all(), 'no entrance handrails')
    floor = []
    contacts = []
    for mi in (70, 86, 63, 78):
        idx = np.flatnonzero(near(mesh[mi]))
        other = mesh[mi][idx]
        # Только поверхности с положительной площадью в плане.
        n = np.cross(other[:, 1]-other[:, 0], other[:, 2]-other[:, 0])
        floor.extend(other[abs(n[:, 2]) > 1.e-5])
        lo, hi = other.min(1)-EPS, other.max(1)+EPS
        i, j = np.where(((rail.min(1)[:, None] <= hi) & (rail.max(1)[:, None] >= lo)).all(2))
        if not len(i):
            continue
        hit, through, flush = classify(rail[i], other[j])
        for k in np.flatnonzero(hit):
            contacts.append((keys[i[k]], mi, idx[j[k]], int(through[k]), int(flush[k])))
    cuts = [p for p in contacts if p[3]]
    print('MI66', len(rail), 'faces, through by MI', {mi: sum(p[1]==mi for p in cuts) for mi in (70,86,63,78)})
    # Стойки любой формы по длинным вертикальным рёбрам, включая открытые снизу.
    edges = np.stack((rail, np.roll(rail, -1, axis=1)), axis=2).reshape(-1, 2, 3)
    delta = abs(edges[:, 0]-edges[:, 1])
    slopes = []
    # Длинные наклонные участки, без коротких колен или швов.
    for sign in (-1, 1):
        angled = edges[(delta[:, 1] > .2) & (delta[:, 2] > .07) & (sign*edges[:, 0, 0] > 0)]
        if len(angled):
            _, dy, dz = (angled[:, 1]-angled[:, 0]).T
            slopes.append(np.median(dz/dy))
    print('Median rail angle along flight, deg', [round(float(np.degrees(np.arctan(s))), 3) for s in slopes])
    vertical = edges[(delta[:, 2] > .15) & (delta[:, :2].max(1) < TOL)]
    feet = []
    for edge in vertical:
        p = edge[edge[:, 2].argmin()]
        for group in feet:
            if np.linalg.norm(p[:2]-group[0][:2]) < .14:
                group.append(p)
                break
        else:
            feet.append([p])
    check(feet, 'no upright supports')
    supports = []
    for group in feet:
        points = np.unique(group, axis=0)
        x, y, z = points.mean(0)
        # Нижние концы вертикальных образующих на внешнем периметре
        # подпятника. На покатой опоре каждая точка имеет свою высоту.
        rim = edges[(delta[:, 2] > .003) & (delta[:, :2].max(1) < TOL)]
        lower = rim[np.arange(len(rim)), rim[:, :, 2].argmin(1)]
        candidates = lower[(np.linalg.norm(lower[:, :2]-(x, y), axis=1) < .08)
                           & (lower[:, 2] <= points[:, 2].max()+TOL)]
        radius = np.linalg.norm(candidates[:, :2]-(x,y), axis=1)
        foot = np.unique(candidates[radius >= radius.max()-.0002], axis=0)
        check(len(foot)>=4, 'undersampled footing')
        gaps = []
        for p in foot:
            top = max(q[2] for tri in floor if (q := interval(p, p, tri)))
            gaps.append((p[2]-top)*1000)
        supports.append((x, y, min(foot[:, 2]), len(foot), min(gaps), max(gaps)))
    for x, y, z, n, a, b in sorted(supports):
        print(f'foot XYZ {x:.4f} {y:.4f} {z:.4f} m, {n} points, gap {a:+.3f} .. {b:+.3f} mm')
    if out:
        write(out/'Supports.csv', 'x_m y_m z_min_m points min_gap_mm max_gap_mm', sorted(supports))
        write(out/'Contacts.csv', 'MI66_face city_MI city_face through coplanar', contacts)
    if fixed:
        check(not cuts, ('rail cuts through city geometry', cuts[:8]))
        check(len(slopes) == 2 and max(abs(s-160/311) for s in slopes)<.001, 'missing rail or incorrect direction')
        check(all(sum(s*x>0 for x,*_ in supports) == 3 for s in (-1,1)), 'missing side supports')
        check(max(abs(g) for p in supports for g in p[-2:]) <= 1000*TOL, 'rail foot gap or penetration')


def test_steps(mesh, fixed, out, check_grip):
    # Горизонтальную полку и радиус измеряем раздельно. Стыком
    # считается расстояние от задней кромки до предыдущего подступёнка.
    layers = mesh[70]
    tops = layers[near(layers) & (np.ptp(layers[:, :, 2], axis=1) < TOL)
                  & (np.ptp(layers[:, :, 0], axis=1) > 1.)
                  & (layers[:, :, 1].max(1) < -1.9)]
    runs = []
    last = layers[774:776, :, 1].min()
    for z in sorted(set(np.round(tops[:, 0, 2], 4)), reverse=True):
        pts = tops[abs(tops[:, 0, 2]-z)<.0001].reshape(-1, 3)
        lo, hi = pts.min(0), pts.max(0)
        first = 776+8*len(runs)
        riser = layers[first:first+2].reshape(-1,3)
        face = riser[:,1].min()
        radius = (lo[1]-face)*1000.
        if fixed:
            check(abs(radius-9.)<.05 and abs(lo[2]-riser[:,2].max()-.009)<TOL, 'nosing radius')
            check(abs(last-face-.311)<.0011 and abs(hi[0]-lo[0]-6.6)<TOL, 'changed run')
        runs.append((len(runs)+1, lo[0], hi[0], face, hi[1], lo[2], radius, (last-hi[1])*1000))
        last = face
    check(len(runs)==7, ('expected seven treads', len(runs)))
    gaps = [row[-1] for row in runs]
    print(f'Tread seams, mm {min(gaps):+.3f} .. {max(gaps):+.3f}')
    # Поперечник вдоль нижнего подступёнка и открытые участки боковых стенок.
    floor = [tri for mi in (63, 78) for tri in mesh[mi][near(mesh[mi])]]
    def section(a, b, count):
        profile = [q for tri in floor if (q := interval(a, b, tri))]
        rows = []
        for t in np.linspace(0., 1., count):
            x, y, z = a+(b-a)*t
            top = max(u+(v-u)*(t-i)/(j-i) for i,j,u,v in profile if i<=t<=j)
            rows.append((x, y, z, top, (z-top)*1000))
        return rows
    a,b = layers[824,:2]
    check(max(abs(p[1]-last) for p in (a,b)) < TOL, 'review lowest vertical face')
    line = section(a,b,501)
    sides = []
    for front,edge in [(1200,b),(1192,a)]:
        limit = mesh[86][front:front+2, :, 1].min()
        pts = layers[(abs(layers[:,:,0]-edge[0])<TOL).all(1)]
        spans = []
        for wall in pts:
            pair = wall[wall[:,2]<.72]
            if len(pair)!=2:
                continue
            u,v = sorted(pair,key=lambda p:p[1])
            if u[1]>=limit:
                continue
            if v[1]>limit:
                v = u+(v-u)*((limit-u[1])/(v[1]-u[1]))
            spans.append((u[1],v[1]))
            sides.extend(section(u,v,51))
        spans.sort()
        check(len(spans)==3 and abs(spans[0][0]-last)<TOL and abs(spans[-1][-1]-limit)<TOL,
              'side coverage')
        if fixed:
            check(all(abs(x[1]-y[0])<TOL for x,y in zip(spans,spans[1:])), 'side seam')
    high = max(p[-1] for p in line+sides)
    for label, rows in [('Riser', line), ('Sides', sides)]:
        if rows:
            g = [p[-1] for p in rows]
            print(f'{label} bottom vs ground, mm {min(g):+.3f} .. {max(g):+.3f}')
    if fixed and check_grip:
        rail = mesh[66][near(mesh[66])]
        heights = []
        for x in (-2.9,3.9):
            for j,_,_,edge,_,top,_,_ in runs:
                grip = max(q[2] for t in rail if (q:=interval((x,edge),(x,edge),t)))
                heights.append((j,x,edge,top,grip,grip-top))
        check(all(.920<h[-1]<.930 for h in heights), 'handrail height')
        if out:
            write(out/'Height.csv', 'step x_m y_m z_step_m z_upper_grip_m relative_height_m', heights)
    if out:
        write(out/'Steps.csv', 'step x_min_m x_max_m y_min_m y_max_m z_m nose_mm seam_mm', runs)
        write(out/'Bottom.csv', 'x_m y_m z_m ground_m gap_mm', line)
        write(out/'Sides.csv', 'x_m y_m z_m ground_m gap_mm', sides)
    if fixed:
        check(max(map(abs, gaps)) <= 1000*TOL, 'open tread gap or overlap')
        check(min(r[-1] for r in line+sides)>-25., 'excess embedment')
        check(high <= 1000*TOL, 'visible gap under staircase')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--meshes', type=Path)
    parser.add_argument('--before', type=Path)
    parser.add_argument('--out', type=Path)
    parser.add_argument('--fixed', action='store_true')
    parser.add_argument('--steps', action='store_true')
    args = parser.parse_args()
    if args.out:
        args.out.mkdir(exist_ok=True, parents=True)
    if args.before:
        check(args.meshes is not None, 'expected --meshes')
        verify_replacement(args.before, args.meshes)
    model = geometry(args.meshes)
    test_steps(model, args.steps, args.out, args.fixed)
    test_rails(model, args.fixed, args.out)
