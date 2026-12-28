"""Из unreal/ — python3 -B Tests/StationRegression.py PR46/After Facade/After --porches Saved/Porches/After

Сопоставляем реальные треугольники P35M. Между новыми деталями и остальной
геометрией допускаются только торцы на боковых откосах пяти проёмов.
© Участники OpenStreetMap, ODbL 1.0. Геометрия проекта без запуска UE.
"""
import argparse
import hashlib
import json
from pathlib import Path
import numpy as np

import KharovskStation as station
from CityWalls import scan
from KharovskPoints import sections
from KharovskReference import DATA, ROOT
from KharovskStation import check

PR46 = ('6b186e1ea4e7bdbd5bb1320103bfac3bf83193d408524403438e236be50ff0df',
        'f0d92644168aa92d69a27e63f2e884be373df2984815ce8e075195529ead2f1a')
EPS = .00002  # м, порог различения стыка и проникновения в координатах P35M
JAMBS = (258, 266, 274, 133, 141)


def nav(tiles, folder, porches):
    def read(tile):
        name = tile['mesh']
        fixed = porches if (porches/(name+'.p35')).is_file() else None
        return sections(tile, folder if name == 'city_39' else fixed)
    hits = scan(tiles, read)
    rows = sorted((*w, *r, *(round(t, 5) for t in a+b)) for w, r, a, b in hits)
    digest = hashlib.sha256(json.dumps(rows, separators=(',', ':')).encode()).hexdigest()
    check(len(rows) == 2468 and digest == 'd51eadf67475f16a456400d26c466b092eefee38ece4685b4ef1203144108757',
          ('CityWalls contacts differ from PR46', len(rows), digest))


def classify(a, b):
    """SAT для пар треугольников. Различаем совпадение кромок и наложение площадей."""
    def basis(t):
        edges = np.roll(t, -1, axis=1)-t
        n = np.cross(edges[:, 0], edges[:, 1])
        return edges, n/np.linalg.norm(n, axis=1)[:, None]

    u, x = basis(a)
    v, y = basis(b)
    same_plane = np.linalg.norm(np.cross(x, y), axis=1) < 1.e-6
    gap = np.full(len(a), -np.inf)
    area = np.full(len(a), -np.inf)

    def test(normal, result):
        length = np.linalg.norm(normal, axis=1)
        normal = normal/np.maximum(length[:, None], 1.e-16)
        p, q = (np.einsum('ijk,ik->ij', t, normal) for t in (a, b))
        d = np.maximum(p.min(1)-q.max(1), q.min(1)-p.max(1))
        np.maximum(result, d, out=result, where=length > 1.e-14)
    for n in (x, y):
        test(n, gap)
    for i in range(3):
        test(np.cross(u[:, i], x), area)
        test(np.cross(v[:, i], y), area)
        for j in range(3):
            test(np.cross(u[:, i], v[:, j]), gap)
    hit = (gap <= EPS) & (~same_plane | (area <= EPS))
    return hit, hit & (gap < -EPS), hit & same_plane & (area < -EPS)


def check_pairs(new, other, jamb=None):
    """Отсев по коробкам, затем оси разделения, включая лежащие в одной плоскости грани."""
    lo, hi = other.min(1), other.max(1)
    contacts = cut = cover = forbidden = 0
    for start in range(0, len(new), 64):
        t = new[start:start+64]
        i, j = np.where(((t.min(1)[:, None] <= hi+EPS) & (t.max(1)[:, None] >= lo-EPS)).all(2))
        i += start
        if jamb is None:
            i, j = i[i < j], j[i < j]
        if not len(i):
            continue
        hit, crossing, coplanar = classify(new[i], other[j])
        contacts += hit.sum()
        cut += crossing.sum()
        cover += coplanar.sum()
        if jamb is not None:
            forbidden += (hit & ~jamb[j]).sum()
    print('self' if jamb is None else 'environment', 'touch or hit', contacts, 'through', cut,
          'coplanar overlap', cover, 'forbidden contacts', forbidden)
    check(not (cut or forbidden or cover), 'review grille intersections')


def seams(new, city):
    """На двух концах каждого прутка проверяем все 8 углов по реальным соседним граням."""
    _, _, vertices, faces = city[13]
    walls = np.array(vertices)[np.array(faces)]
    def nearest(p, targets):
        # Расстояние к проекции внутри треугольника или к ближайшей точке его рёбер.
        a, b, c = targets.transpose(1, 0, 2)
        normal = np.cross(b-a, c-a)
        normal /= np.linalg.norm(normal, axis=1)[:, None]
        edges = np.roll(targets, -1, axis=1)-targets
        delta = p[:, None, None, :]-targets
        weights = (delta*edges).sum(3)/(edges*edges).sum(2)
        nearest = delta-edges*np.clip(weights, 0., 1.)[:, :, :, None]
        gap = np.linalg.norm(nearest, axis=3).min(2)
        inside = ((np.cross(edges, delta)*normal[:, None, :]).sum(3) >= 0.).all(2)
        plane = abs((delta[:, :, 0]*normal).sum(2))
        return np.where(inside, plane, gap).min(1)
    ends = {'weld': [], 'jamb': []}
    for bars, first in zip(new.reshape(5, 39, 16, 3, 3), JAMBS):
        for i, rod in enumerate(bars):
            for side in (0, 1):
                p = rod[::2, side]
                if i >= 33 and (i-33)%2 == side:
                    index = first+2*side
                    ends['jamb'].extend(nearest(p, walls[index:index+2]))
                else:
                    tri = bars[np.arange(len(bars)) != i].reshape(-1, 3, 3)
                    near = ((tri.min(1) <= p.max(0)+EPS) & (tri.max(1) >= p.min(0)-EPS)).all(1)
                    check(near.any(), 'no host for weld')
                    ends['weld'].extend(nearest(p, tri[near]))
    for name, distance in ends.items():
        print(name, 'ends', len(distance)//8, 'worst gap mm', 1000*max(distance))
        check(max(distance) <= EPS, 'seam separation')


def compare(before, after, tile, allow_base):
    for name, sha in zip(('city_39.p35', 'detail_39.p35'), PR46):
        check(hashlib.sha256((before/name).read_bytes()).hexdigest() == sha, 'PR46 source '+name)
    check((before/'city_39.p35').read_bytes() == (after/'city_39.p35').read_bytes(), 'city collider changed')
    near = dict(tile, mesh='detail_39')
    old, new = (list(sections(near, root)) for root in (before, after))
    check(old[:1] == new[:1] and old[2:] == new[2:], 'unexpected detail section changed')
    _, material, vertices, faces = new[1]
    first = 8770  # вставка MI66 перед корпусами StreetLamps
    count = len(faces)-len(old[1][3])
    check(material == 66 and count >= 0, 'MI66 revision')
    if not count:
        check(allow_base and old == new, 'no new grille geometry')
        return
    prior = np.array(old[1][2])[np.array(old[1][3])]
    current = np.array(vertices)[np.array(faces)]
    check(np.array_equal(np.concatenate((current[:first], current[first+count:])), prior), 'MI66 drift')
    check(count == 5*39*16, 'review number of bars')
    extra = current[first:first+count]
    low, high = extra.min((0, 1))-EPS, extra.max((0, 1))+EPS
    check(np.all(low > (380., 345., 2.4)) and np.all(high < (440., 370., 4.65)), 'outside facade')
    here, allowed = [], []
    for source, layer in ((tile, list(sections(tile, before))), (near, old)):
        for _, m, v, f in layer:
            if not f:
                continue
            tri = np.array(v)[np.array(f)]
            ix = np.flatnonzero(((tri.max(1) >= low) & (tri.min(1) <= high)).all(1))
            here.append(tri[ix])
            allowed.extend(source is tile and m == 86 and any(start <= i < start+4 for start in JAMBS)
                           for i in ix)
    print('new triangles', count)
    check_pairs(extra, np.vstack(here), np.array(allowed, dtype=bool))
    check_pairs(extra, extra)
    seams(extra, list(sections(tile, before)))


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('before', type=Path)
    cli.add_argument('after', type=Path)
    cli.add_argument('--out', type=Path, default=ROOT/'Saved/StationRegression')
    cli.add_argument('--porches', type=Path, help='run the full CityWalls test with the fixed porches')
    cli.add_argument('--grilles', type=Path, help='intermediate pair before the transom pass')
    cli.add_argument('--baseline', action='store_true', help='allow an identical PR46 pair')
    args = cli.parse_args()
    world = json.loads((DATA/'runtime/world.json').read_bytes())
    check(hashlib.sha256((DATA/'runtime/world.json').read_bytes()).hexdigest() ==
          '991843321fbaa1a7939afa440bcad8e967ff116a34efcd9413905742d1f0f051', 'graph or tile metadata changed')
    tiles = {t['mesh']: t for t in world['tiles'] if t['mesh']}
    compare(args.before, args.grilles or args.after, tiles['city_39'], args.baseline)
    if args.grilles:
        import StationSash
        StationSash.main(argparse.Namespace(photo=None, before=args.grilles,
                                            after=args.after, out=args.out))
    station.main(argparse.Namespace(photo=None, meshes=args.after, fixed=True, out=args.out))
    reference = ROOT/'Docs/Handoff/Kharovsk/Station/After'
    for name in ('Station.csv', 'Gauges.csv', 'StationLights.csv', 'Occlusion.csv'):
        check((reference/name).read_text() == (args.out/name).read_text(), name+' changed from PR46')
    if args.porches:
        nav(tiles, args.after, args.porches)
    print('StationRegression OK')


if __name__ == '__main__':
    main()
