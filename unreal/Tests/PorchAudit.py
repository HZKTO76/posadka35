"""Аудит двух экспортов Porches.cpp после обработки фонарей, до редактора.

Из unreal — python -B Tests/PorchAudit.py [папка экспортов].
Источник картографии © участники OpenStreetMap, ODbL 1.0.
"""
from collections import Counter
import math
from pathlib import Path
import sys
import xml.etree.ElementTree as XML

from CityExtent import EDGES
from CityLinks import write
from CityWalls import PORCHES, gap, scan
from KharovskPoints import sections
from KharovskScale import OSM, ROOT, calibration
from ShedOrigin import distance, rectangle


def check(test, detail):
    if not test:
        raise ValueError(detail)


def geometry(tile, folder):
    """Для побайтной сверки вершин огранённых и сглаженных поверхностей."""
    data = (folder/(tile['mesh']+'.p35')).read_bytes()
    pos = 12
    for s, mat, p, f in sections(tile, folder):
        pos += 12
        raw = [data[i:i+36] for i in range(pos, pos+36*len(p), 36)]
        pos += 36*len(p)+12*len(f)
        yield s, mat, [(tuple(p[i] for i in face), tuple(raw[i] for i in face)) for face in f]
    check(pos == len(data), 'unexpected data size')


def house(building, sign):
    e, s, w, d, yaw = building
    c, r = math.cos(yaw), math.sin(yaw)
    def local(pt):
        dx, dy = pt[0]-s, pt[1]+e
        return sign*(-r*dx-c*dy)-w/2, sign*(c*dx-r*dy)+d*.12, pt[2]
    return local


def compare(tile, root, city, sites, detail):
    """Отбор пристройки в локальной системе дома независимо от номеров граней."""
    label = tile['mesh']
    left = list(geometry(tile, root/'Before'))
    right = list(geometry(tile, root/'After'))
    check(len(left) == len(right), label)
    removed = Counter()
    plate, same = 0, 0
    for (s, m, faces), (t, n, kept) in zip(left, right):
        check((s, m) == (t, n), label)
        skip = set()
        board = set()
        for key, (local, low, high) in sites.items():
            d = city['B'][key][3]
            size = min(1.5, d/4)
            if m not in ({1, 71, 76, 81, 66, 73} if detail else {65, 70, 76, 77}):
                continue
            for i, (tri, _) in enumerate(faces):
                pts = list(map(local, tri))
                if not all(-.051 <= x <= 2.301 and -size-.201 <= y <= size+1.151
                           and low-.001 <= z <= high+2.960 for x, y, z in pts):
                    continue
                if detail and m in (66, 73):
                    check(key == 2041 and all(abs(x-2.0085)<.009 and abs(y)<.701 for x,y,z in pts), 'sign')
                    board.add(i)
                else:
                    check(i not in skip, 'overlapping porches')
                    skip.add(i)
                    removed[key] += 1
        cursor = 0
        for i, (tri, raw) in enumerate(faces):
            if i in skip:
                continue
            new, after = kept[cursor]
            cursor += 1
            if i in board:
                plate += 1
                loc = sites[2041][0]
                for p, q, a, b in zip(tri, new, raw, after):
                    x, y, z = loc(p)
                    check(math.dist((x-2., y, z), loc(q)) < .00003 and a[8:] == b[8:], 'sign moved off axis')
            else:
                check(raw == after, (label, m, i))
                same += 1
        check(len(kept) == cursor, label)
    check(plate == (12 if label == 'detail_82' else 0), 'sign count')
    check(all(removed[k] == (132 if detail else 46) for k in sites), removed)
    return label, same, sum(removed.values()), plate


def anchors(tile, folder, city, selected):
    result = {}
    for n, j, k, sign, _ in selected:
        if tile['mesh'] != f'city_{n}':
            continue
        b = city['B'][k]
        local = house(b, sign)
        sides = []
        for _, mat, verts, faces in sections(tile, folder):
            if mat == 70:
                z = [verts[i][2] for f in faces[j-10:j] for i in f]
            if mat in (64, 76, 77):
                for face in faces:
                    pts = list(map(local, (verts[i] for i in face)))
                    if all(abs(x)<.0002 and abs(abs(y-.12*b[3])-b[3]/2)<.0002 for x,y,_ in pts):
                        sides.append(pts)
        check(len(sides) == 2, (k, 'rear wall'))
        top = max(p[2] for tri in sides for p in tri)
        check(all(abs(min(p[2] for p in tri)-max(z))<.0002 for tri in sides), k)
        check(top-max(z)>2.5 and len({p for tri in sides for p in tri}) == 4, k)
        result[k] = local, min(z), max(z)
    return result


def main(root):
    _, _, ue, _, _, city, world = calibration()
    tiles = {t['mesh']: t for t in world['tiles'] if t['mesh']}
    selected = PORCHES[:6]
    targets = {f'city_{r[0]}' for r in selected}
    house_ways = {int(w.get('id')): {t.get('k'): t.get('v') for t in w.iter('tag')}
                  for w in XML.parse(OSM).getroot().iter('way') if w.get('id') == '544296010'}
    check(house_ways[544296010].get('addr:housenumber') == '3'
          and house_ways[544296010].get('addr:street') == 'переулок Строителей', 'address')
    delta = []
    for name in sorted(targets):
        tile = tiles[name]
        sites = anchors(tile, root/'Before', city, selected)
        delta.append(compare(tile, root, city, sites, False))
        delta.append(compare(dict(tile, mesh=name.replace('city_', 'detail_')), root, city, sites, True))
    write(root/'Delta.csv', 'layer same_triangles removed_triangles plaque_triangles', delta)
    def contacts(folder):
        return scan(tiles, lambda tile: sections(tile, folder if tile['mesh'] in targets else None))
    before, after = (contacts(root/name) for name in ('Before', 'After'))
    ends = {i:p for i,p in ue.items() if any(abs(p[k]-v)<1.e-6 for _,k,v in EDGES)}
    cuts = []
    for i, p in sorted(ends.items()):
        def near(hits):
            return sum(distance(p, a, b) <= 50 for _, _, a, b in hits)
        cuts.append((i, *p, near(before), near(after)))
    check(len(cuts) == 24 and [(i,a,b) for i,_,_,a,b in cuts if a or b] == [(205,50,0)], 'cuts')
    write(root/'Cuts.csv', 'node x_m y_m pairs_50m_before pairs_50m_after', cuts)
    def key(record):
        wall, road, a, b = record
        return wall[:3], road, a, b
    old, new = [Counter(map(key, hits)) for hits in (before, after)]
    evidence = []
    axes = [[(x/100., y/100.) for x, y in line] for line in world['roads']]
    for n, j, k, sign, way in PORCHES:
        group = [h for h in before if h[0][0] == f'city_{n}' and h[0][2] == 70 and j <= h[0][3] < j+22]
        nearest, i = min((gap(a,b,p,q), i) for _,_,a,b in group for i,line in enumerate(axes)
                         for p,q in zip(line,line[1:]))
        edge = city['E'][i]
        width = edge[5] if len(edge)>5 else None
        overlap = width/2-nearest if width else None
        selected_here = overlap is not None and overlap > .5
        if selected_here:
            check(all(h[1][2] in (63, 75) for h in group), 'road surface')
            old.subtract(map(key, group))
        base = rectangle(city['B'][k])
        clearance = min(gap(a,b,p,q) for a,b in zip(base,base[1:]) for p,q in zip(axes[i],axes[i][1:]))
        if selected_here:
            check(clearance > width/2, 'mapped building intersects the street')
        evidence.append((k, way, i, width, clearance, nearest, overlap, len(group), int(selected_here)))
    check(+old == new and not -old and len(before)-len(after)==145, 'other contact changes')
    write(root/'Porches.csv', 'B way edge width_m building_m contact_m intrusion_m pairs removed', evidence)
    print('24 cuts verified, node 205 at 50 m 50 -> 0; all contacts', len(before), '->', len(after))
    print('Unchanged triangles, removed, plaque', *(sum(values) for values in list(zip(*delta))[1:]))


if __name__ == '__main__':
    main(Path(sys.argv[1]) if len(sys.argv)>1 else ROOT/'Saved/Porches')
