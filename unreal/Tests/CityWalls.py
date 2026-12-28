"""Срез исходных P35M до запекания (включая сарай, уже убранный у узла 205).

Из unreal после RestoreData — python -B Tests/CityWalls.py [каталог CSV].
© участники OpenStreetMap, ODbL 1.0. Оси и размеры в метрах UE. Только
tiles.mesh, без LOD, коллизий, игры и наземных измерений. Контакт означает
не точку, а общий отрезок граней, включая касание по ребру. Одна пара граней
не равна одному объекту. Дорожный материал встречается и вне проезжей части.
"""
from collections import Counter, defaultdict
import hashlib
import json
import math
from pathlib import Path
import sys
import xml.etree.ElementTree as XML

from CityExtent import E, EDGES, N, S, SOURCE_SHA256, W
from CityLinks import interval, write
from KharovskPoints import sections
from KharovskReference import DATA
from KharovskScale import OSM, ROOT, calibration
from ShedOrigin import closest, distance, draws, rectangle


def cells(tri):
    x, y, _ = zip(*tri)
    for i in range(math.floor(min(x)/4), math.floor(max(x)/4)+1):
        for j in range(math.floor(min(y)/4), math.floor(max(y)/4)+1):
            yield i, j


def cross(a, b, p):
    return (b[0]-a[0])*(p[1]-a[1])-(b[1]-a[1])*(p[0]-a[0])


def vertical(tri):
    """Привести вертикальную грань к одной или двум частям со стойкой a–b."""
    if abs(cross(*tri)) >= 1.e-10:
        return
    a, b, c = sorted(tri)
    if a[:2] == c[:2]:
        return
    if b[:2] == a[:2] or b[:2] == c[:2]:
        if b[:2] == c[:2]:
            a, c = c, a
        if abs(a[2]-b[2]) > 1.e-9:
            yield a, b, c
        return
    t = math.dist(a[:2], b[:2])/math.dist(a[:2], c[:2])
    mid = (*b[:2], a[2]+(c[2]-a[2])*t)
    if abs(b[2]-mid[2]) > 1.e-9:
        yield b, mid, a
        yield b, mid, c


def contact(a, b, c, road):
    """Клиппинг проекции по треугольнику дороги, затем по обеим границам Z."""
    span = interval(a, c, road)
    if not span:
        return
    t0, t1, z0, z1 = span
    lo, hi = 0., 1.
    for sign, z in zip((1, -1), sorted((a[2], b[2]))):
        p, q = sign*(z0-z-(c[2]-z)*t0), sign*(z1-z-(c[2]-z)*t1)
        if p < 0. and q < 0.:
            return
        if p < 0.:
            lo = max(lo, p/(p-q))
        if q < 0.:
            hi = min(hi, p/(p-q))

    def point(u):
        t = t0+(t1-t0)*u
        return (*(v+(w-v)*t for v, w in zip(a[:2], c[:2])), z0+(z1-z0)*u)

    if hi-lo > 1.e-8:
        return point(lo), point(hi)


def scan(tiles, reader=sections):
    mats = json.loads((DATA/"materials.json").read_bytes())
    surface = {i for i, m in enumerate(mats) if m.get("roadSurface") in ("road", "dirt")}
    grid, counts, walls = defaultdict(list), Counter(), Counter()
    for tile in tiles.values():
        for s, m, verts, faces in reader(tile):
            if m not in surface:
                continue
            counts[m] += len(faces)
            for i, face in enumerate(faces):
                tri = tuple(verts[k] for k in face)
                road = (tile["mesh"], s, m, i), tri
                for cell in cells(tri):
                    grid[cell].append(road)
    hits = []
    for tile in tiles.values():
        for s, m, verts, faces in reader(tile):
            if m in surface:
                continue
            for i, face in enumerate(faces):
                tri = tuple(verts[k] for k in face)
                parts = list(vertical(tri))
                if not parts:
                    continue
                walls[m] += 1
                # Через общую сетку попадают и треугольники соседних плиток.
                nearby = {key: t for cell in cells(tri) for key, t in grid.get(cell, ())}
                for key, road in nearby.items():
                    pts = [p for part in parts for p in contact(*part, road) or ()]
                    if pts:
                        hits.append(((tile["mesh"], s, m, i), key, min(pts), max(pts)))
    print("TILES", len(tiles), "ROAD", dict(counts), "VERTICAL", sum(walls.values()))
    print("PAIRS", len(hits), "BY WALL MATERIAL", dict(sorted(Counter(w[2] for w, *_ in hits).items())))
    return hits


def gap(a, b, p, q):
    """Точный минимум по двум полным отрезкам в XY, включая их концы."""
    if cross(a, b, p)*cross(a, b, q) < 0. and cross(p, q, a)*cross(p, q, b) < 0.:
        return 0.
    return min(distance(a, p, q), distance(b, p, q), distance(p, a, b), distance(q, a, b))


# Плитка, первая грань, B, отсчёт генератора или 0 для постройки из B, знак.
SHEDS = [(15, 198, 2385, 77412, -1), (16, 434, 1690, 72109, -1), (62, 1204, 1256, 69471, 1),
         (96, 164, 2558, 79604, 1), (99, 872, 2585, 0, 1)]
# Плитка, первая грань выступа MI70, дом B, сторона, исходный way здания.
PORCHES = [(95, 10, 37, 1, 544285681), (96, 74, 2558, 1, 732275045),
           (82, 294, 2041, 1, 544296010), (82, 1542, 2596, -1, 732275126),
           (82, 1574, 2597, -1, 732275127), (36, 138, 396, 1, 544298389),
           (109, 510, 2567, -1, 732275057), (111, 74, 1364, -1, 544310875)]


def objects(city, tiles, polygons):
    def section(n, mat):
        mesh = f"city_{n}"
        (s, _, verts, faces), = [row for row in sections(tiles[mesh]) if row[1] == mat]
        return mesh, s, verts, faces

    for n, j, k, first, sign in SHEDS:
        mesh, s, verts, faces = section(n, 76)
        e, x, width, depth, angle = city["B"][k]
        if first:
            a, b, w, d, *_ = draws(first)
            u, v = -6+12*a, (-depth/2-6-5*b)*sign
            x += -u*math.sin(angle)+v*math.cos(angle)
            e += u*math.cos(angle)+v*math.sin(angle)
            width, depth = 3.2+2.3*w, 2.8+d
        predicted = rectangle((e, x, width, depth, angle))[:4]
        corners = [verts[i][:2] for f in (faces[j], faces[j+2]) for i in f[:2]]
        error = max(min(math.dist(p, q) for q in corners) for p in predicted)
        dist, way = closest((x, -e), polygons.items())
        if error > .0002 or (not first and way != 732275111):
            raise ValueError(f"review shed {mesh} {error}")
        yield ("generated" if first else "mapped", mesh, s, 76, j, 26, k, first, way, dist, error)

    for n, j, k, sign, way in PORCHES:
        mesh, s, verts, faces = section(n, 70)
        e, x, w, d, angle = city["B"][k]
        # Предшествующие 10 граней фундамента выступают на 8 см с каждой стороны.
        def bounds(start, end):
            uv = []
            for f in faces[start:end]:
                for i in f:
                    dx, dy = verts[i][0]-x, verts[i][1]+e
                    c, r = math.cos(angle), math.sin(angle)
                    uv.append((sign*(-r*dx-c*dy), c*dx-r*dy))
            return [v for a in zip(*uv) for v in (min(a), max(a))]
        actual = bounds(j-10, j)+bounds(j, j+22)[:2]
        expected = [-w/2-.08, w/2+.08, -d/2-.08, d/2+.08, w/2-.05, w/2+1.95]
        error = max(abs(a-b) for a, b in zip(actual, expected))
        outline = [(way, polygons[way])]
        if error > .0002 or max(closest(pt, outline)[0] for pt in rectangle(city["B"][k])) > .10:
            raise ValueError(f"review porch {mesh}/{k}")
        yield ("porch", mesh, s, 70, j, 22, k, 0, way, closest((x, -e), outline)[0], error)


def heights(tiles, mesh, s, keys, spans):
    """Высота стенки крыльца над дорогой по всему отрезку контакта."""
    _, _, verts, faces = list(sections(tiles[mesh]))[s]
    values = []
    for key in keys:
        start = key[-1]//2*2
        quad = {verts[i] for f in faces[start:start+2] for i in f}
        levels = {p[2] for p in quad}
        if len(quad) != 4 or len(levels) != 2 or len({p[:2] for p in quad}) != 2:
            raise ValueError(f"review rectangular wall {key}")
        values.extend(max(levels)-p[2] for p in spans[key])
    return min(values), max(values)


def main(out):
    if hashlib.sha256(OSM.read_bytes().replace(b"\r\n", b"\n")).hexdigest() != SOURCE_SHA256:
        raise ValueError("review OSM snapshot")
    reg, coords, ue, _, _, city, world = calibration()
    pts = {i: (s, -e) for i, ll in coords.items() for e, s in [reg.original(*ll)]}
    polygons = {int(w.get("id")): [pts[int(n.get("ref"))] for n in w.iter("nd")]
                for w in XML.parse(OSM).getroot().iter("way")
                if any(t.get("k") == "building" and t.get("v") != "no" for t in w.iter("tag"))}
    tiles = {t["mesh"]: t for t in world["tiles"] if t["mesh"]}
    axes = [[(x/100., y/100.) for x, y in line] for line in world["roads"]]
    ends = {i: p for i, p in ue.items() if any(abs(p[k]-v) < 1.e-6 for _, k, v in EDGES)}
    hits = scan(tiles)
    rows, groups, spans = [], defaultdict(list), defaultdict(list)
    ring = [(N, E), (S, E), (S, W), (N, W), (N, E)]
    for w, r, a, b in hits:
        axis, edge = min((gap(a, b, p, q), i) for i, line in enumerate(axes) for p, q in zip(line, line[1:]))
        node_gap, node = min((distance(p, a, b), i) for i, p in ue.items())
        end_gap, end = min((distance(p, a, b), i) for i, p in ends.items())
        frame = min(gap(a, b, p, q) for p, q in zip(ring, ring[1:]))
        rows.append((*w, *r, *a, *b, edge, axis, node, node_gap, end, end_gap, frame))
        spans[w].extend((a, b))
        groups[w].append((axis, edge, node_gap, node, end_gap, end))
    report, covered = [], set()
    for kind, mesh, s, m, j, count, k, draw, way, dist, err in objects(city, tiles, polygons):
        keys = [(mesh, s, m, f) for f in range(j, j+count) if (mesh, s, m, f) in groups]
        contacts = [row for key in keys for row in groups[key]]
        axis, edge, *_ = min(contacts)
        end_gap, end = min(row[4:] for row in contacts)
        line = axes[edge]
        building = city["B"][k]
        base = rectangle(building)
        b_way = closest((building[1], -building[0]), polygons.items())[1] if draw else way
        original = polygons[b_way]
        residual = max(closest(pt, [(b_way, original)])[0] for pt in base)
        elevation = heights(tiles, mesh, s, keys, spans) if kind == "porch" else (None, None)

        def clearance(path):
            return min(gap(a, b, p, q) for a, b in zip(path, path[1:]) for p, q in zip(line, line[1:]))
        report.append((kind, mesh, s, m, j, k, draw, way, dist, err, len(keys), len(contacts),
                       edge, axis, clearance(base), b_way, residual, clearance(original), end, end_gap, *elevation))
        covered.update(keys)
    near = [row for row in rows if row[-1] <= 50]
    print("FRAME", len(ends), "WITHIN 50 M", Counter((row[0], row[2], row[-3]) for row in near))
    if (len(ends) != 24 or len(near) != 96 or len(hits) != 2241 or any(r[-2] > 50 for r in near)
            or any(r[:4] not in covered for r in rows if r[-1] <= 50 or r[2] == 76)):
        raise ValueError("review frame or unclassified MI76 contacts")
    out.mkdir(exist_ok=True, parents=True)
    write(out/"Contacts.csv", "mesh section mat tri road_mesh road_section road_mat road_tri x0 y0 z0 x1 y1 z1 "
          "edge axis_m node node_m frame_node frame_node_m frame_m", rows)
    write(out/"Objects.csv", "kind mesh section mat first B draw nearest_way centre_outline_m fit_error_m faces pairs "
          "edge axis_m B_axis_m B_way B_corner_error_m B_osm_axis_m frame_node frame_node_m "
          "porch_min_height_m porch_max_height_m", report)


if __name__ == "__main__":
    main(Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT/"Saved/CityWalls")
