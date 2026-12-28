"""Разрывы у края прежнего экспорта. Из unreal — python -B Tests/CityLinks.py

N/E без направлений и проездов L. Никаких изменений игрового графа.
Проверяются только P35M из tiles.mesh. Источник © участники OpenStreetMap,
ODbL 1.0. Картография не подтверждает фактический проезд на местности.
"""
from collections import defaultdict
import hashlib
import heapq
import json
import math
from pathlib import Path
import sys
import xml.etree.ElementTree as XML

from CityExtent import EDGES, E, N, S, W, SOURCE_SHA256, TOWN, boundary_cuts, lerp, segments
from KharovskPoints import sections
from KharovskReference import DATA
from KharovskScale import OSM, ROOT, calibration, save


def interval(p, q, tri):
    """Пересечение отрезка с треугольником в XY через барицентрические координаты."""
    def area(a, b, c):
        return (b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0])

    det = area(*tri)
    if abs(det) < 1.e-10:
        return None
    lo, hi = 0., 1.
    za = zb = 0.
    for i, (_, _, z) in enumerate(tri):
        a, b = tri[i-2], tri[i-1]
        u, v = area(a, b, p)/det, area(a, b, q)/det
        za += z*u
        zb += z*v
        if u < 0. and v < 0.:
            return None
        if u < 0.:
            lo = max(lo, u/(u-v))
        if v < 0.:
            hi = min(hi, u/(u-v))
    if hi-lo > 1.e-9:
        return lo, hi, za+(zb-za)*lo, za+(zb-za)*hi
    return None


def nearby(world, path):
    """Не считать ближайшую плитку единственным источником полигонов."""
    materials = json.loads((DATA/"materials.json").read_bytes())
    box = [(min(values)-6., max(values)+6.) for values in zip(*path)]

    def hits(points):
        return all(max(v[k] for v in points) >= low and min(v[k] for v in points) <= high
                   for k, (low, high) in enumerate(box))

    for tile in world["tiles"]:
        if not tile["mesh"]:
            continue
        for section, material, verts, faces in sections(tile):
            if not verts or not hits(verts):
                continue
            mat = materials[material]
            kind = mat.get("roadSurface", "ground" if mat.get("ground") else "other")
            for index, face in enumerate(faces):
                tri = [verts[j] for j in face]
                if hits(tri):
                    yield kind, material, tile["mesh"], section, index, tri


def trace(faces, path):
    """По проекции в XY, с перекрывающимися слоями и высотами относительно нуля UE."""
    rows = []
    start = 0.
    for segment, (p, q) in enumerate(zip(path, path[1:])):
        length = math.dist(p, q)
        for kind, material, mesh, section, index, tri in faces:
            hit = interval(p, q, tri)
            if hit:
                lo, hi, z0, z1 = hit
                rows.append((start+length*lo, start+length*hi, kind, material, mesh,
                             section, index, segment, z0, z1))
        start += length
    return sorted(rows)


def merged(rows, kinds):
    out = []
    for a, b, kind, *_ in sorted(rows):
        if kind not in kinds:
            continue
        if not out or a > out[-1][1]+1.e-7:
            out.append([a, b])
        else:
            out[-1][1] = max(out[-1][1], b)
    return out


def profile(faces, road, width):
    """Поперечные срезы покрытия и вертикальных граней перед узлом 205."""
    a, b = road[-2:]
    length = math.dist(a, b)
    dx, dy = ((v-u)/length for u, v in zip(a, b))
    for station in (-2., -1., 0.):
        x, y = b[0]+station*dx, b[1]+station*dy
        for _, mat, mesh, section, index, tri in faces:
            # Проверяем строго вертикальные треугольники со стойкой.
            if len({v[:2] for v in tri}) != 2:
                continue
            local = [((u-x)*dx+(v-y)*dy, (u-x)*dy-(v-y)*dx, z) for u, v, z in tri]
            intersections = [lerp(p, q, -p[0]/(q[0]-p[0])) for p, q in zip(local, local[1:]+local[:1])
                             if (p[0] < 0.) != (q[0] < 0.)]
            if len(intersections) != 2:
                continue
            offset = intersections[0][1]
            if abs(offset) > width/2:
                continue
            za, zb = sorted(v[2] for v in intersections)
            pos = x+offset*dy, y-offset*dx
            for kind, surf, tile, group, face, surface in faces:
                if kind != "road":
                    continue
                hit = interval(pos, pos, surface)
                if hit and za <= hit[2] <= zb:
                    yield station, offset, *pos, hit[2], za, zb, mat, mesh, section, index, surf, tile, group, face


def components(city, world):
    """Связность N/E без направлений. Неиспользуемые индексы учитываются отдельно."""
    graph = defaultdict(list)
    lengths = []
    for i, ((a, b, *_), line) in enumerate(zip(city["E"], world["roads"])):
        length = math.fsum(map(math.dist, line, line[1:]))/100.
        if length <= 0.:
            raise ValueError(f"invalid edge {i}")
        lengths.append(length)
        graph[a].append((b, i, length))
        graph[b].append((a, i, length))
    unused = sorted(set(range(len(city["N"])))-set(graph))
    group, rows = {}, []
    for start in sorted(graph):
        if start in group:
            continue
        group[start] = start
        seen, stack = set(), [start]
        while stack:
            for j, edge, _ in graph[stack.pop()]:
                seen.add(edge)
                if j not in group:
                    group[j] = start
                    stack.append(j)
        nodes = sorted(n for n, k in group.items() if k == start)
        rows.append((start, len(nodes), len(seen), math.fsum(lengths[i] for i in seen),
                     " ".join(map(str, nodes)), " ".join(map(str, sorted(seen)))))
    if (unused != [53, 128, 139, 185, 224, 228, 229]
            or [r[:3] for r in rows] != [(0, 223, 291), (148, 7, 6), (206, 2, 1), (216, 2, 1)]):
        raise ValueError("review road components")
    rows.append(("unused", len(unused), 0, 0., " ".join(map(str, unused)), ""))
    return graph, group, rows


def shortest(graph, start, end):
    queue = [(0., start, ())]
    done = set()
    while queue:
        d, node, edges = heapq.heappop(queue)
        if node in done:
            continue
        done.add(node)
        if node == end:
            return d, edges
        for n, edge, length in graph[node]:
            if n not in done:
                heapq.heappush(queue, (d+length, n, edges+(edge,)))
    return None, ()


def in_frame(a, b):
    """Длина части отрезка, лежащей в старой рамке (включая границу)."""
    start, stop = 0., 1.
    for k, low, high in ((0, N, S), (1, E, W)):
        if b[k] == a[k]:
            if not low <= a[k] <= high:
                return 0.
            continue
        t0, t1 = sorted((v-a[k])/(b[k]-a[k]) for v in (low, high))
        start, stop = max(start, t0), min(stop, t1)
    return math.dist(a, b)*max(0., stop-start)


def spans(ids, pts, cuts):
    """Соседние пересечения открытой линии в порядке исходных рёбер."""
    if not ids or ids[0] == ids[-1]:
        raise ValueError("closed or empty way needs a separate traversal")
    if len(cuts) < 2 or len({r[4] for r in cuts}) != 1:
        raise ValueError("need at least two cuts on one way")
    events = []
    for row in cuts:
        side, node = row[:2]
        where = [i for i, pair in enumerate(zip(ids, ids[1:])) if pair == tuple(row[6:8])]
        if len(where) != 1:
            raise ValueError("missing or ambiguous directed segment")
        i, = where
        a, b = pts[ids[i]], pts[ids[i+1]]
        if side not in {"N", "S", "E", "W"}:
            raise ValueError("unknown frame side")
        _, k, v = next(edge for edge in EDGES if edge[0] == side)
        if (a[k]-v)*(b[k]-v) >= 0.:
            raise ValueError("tangent or vertex on frame")
        t = (v-a[k])/(b[k]-a[k])
        hit = lerp(a, b, t)
        low, high = ((E, W), (N, S))[k]
        if not low < hit[1-k] < high or math.dist(hit, row[12:14]) > 1.e-5:
            raise ValueError("corner or displaced cut")
        entering = (b[k] > a[k]) == (side in ("N", "E"))
        events.append((i, t, node, hit, entering))
    events.sort()
    for (i, t, start, p, entered), (j, u, end, q, returned) in zip(events, events[1:]):
        if (i == j and t == u) or entered == returned:
            raise ValueError("non-alternating cuts")
        middle = ids[i+1:j+1]
        path = [p, *(pts[n] for n in middle), q]
        length = math.fsum(map(math.dist, path, path[1:]))
        retained = math.fsum(map(in_frame, path, path[1:]))
        if abs(retained-(length if entered else 0.)) > 1.e-6:
            raise ValueError("mixed coverage, check intervening crossings")
        yield start, end, middle, path, length, entered


def write(path, header, rows):
    save(path, header, [[round(v, 6) if isinstance(v, float) else v for v in row] for row in rows])


def main(out):
    if hashlib.sha256(OSM.read_bytes().replace(b"\r\n", b"\n")).hexdigest() != SOURCE_SHA256:
        raise ValueError("OSM changed, review clipped ways")
    reg, coords, ue, _, _, city, world = calibration()
    pts = {i: (s, -e) for i, ll in coords.items() for e, s in [reg.original(*ll)]}
    osm = XML.parse(OSM).getroot()
    dates = {int(n.get("id")): n.get("timestamp") for n in osm.iter("node")}
    ways = {int(w.get("id")): ([int(n.get("ref")) for n in w.iter("nd")],
                               {t.get("k"): t.get("v") for t in w.iter("tag")}, w.get("timestamp"))
            for w in osm.iter("way")}
    ring = [pts[n] for n in ways[TOWN][0]]
    graph, group, parts = components(city, world)
    grouped = defaultdict(list)
    for cut in boundary_cuts(ue, city, reg, ways, pts, dates, ring):
        grouped[cut[4]].append(cut)
    links, runs, gap = [], [], []
    for way, cuts in sorted(grouped.items()):
        if len(cuts) < 2:
            continue
        ids, tags, stamp = ways[way]
        for a, b, middle, path, length, retained in spans(ids, pts, cuts):
            distance, edges = shortest(graph, a, b)
            depth = max(max(0., N-x, x-S, E-y, y-W) for x, y in path)
            town = math.fsum(math.dist(s, t) for p, q in zip(path, path[1:]) for s, t, _ in segments(p, q, ring))
            wgs = [reg.estimate(p) for p in path]
            links.append((way, tags["name"], stamp, a, b, group[a], group[b], int(retained), length,
                          math.dist(path[0], path[-1]), depth, town, math.fsum(map(math.dist, wgs, wgs[1:])),
                          distance, " ".join(map(str, edges))))
            station = 0.
            for i, (n, point) in enumerate(zip([None, *middle, None], path)):
                if i:
                    station += math.dist(path[i-1], point)
                ue_id = a if not i else b if i == len(path)-1 else None
                runs.append((way, i, ue_id, n, dates.get(n), *point, station, *reg.geographic(*point)))
            if way == 696479752:
                gap = path
    if [(r[0], r[3], r[4], r[7], r[-1]) for r in links] != [
            (114443865, 111, 112, 1, "286 225 226"), (696479752, 205, 206, 0, "")]:
        raise ValueError("review retained and clipped spans")
    if ([row[3] for row in runs if row[0] == 696479752] != [None, 9341749599, 9341749600, None]
            or abs(links[1][8]-68.322515) > .001 or links[1][11] or links[1][13] is not None):
        raise ValueError("review gap shape or route")
    if city["E"][151][1] != 205 or len(city["E"][151]) < 6:
        raise ValueError("review profile at node 205")
    faces = list(nearby(world, gap))
    rows = trace(faces, gap)
    road = merged(rows, {"road", "dirt"})
    ground = merged(rows, {"ground"})
    length = links[1][8]
    # Исходное состояние. После исправления обновить эталон и проверить проезд в игре.
    reference = [0., length, 0., 4.17852, 64.03528, length]
    if (len(ground) != 1 or len(road) != 2 or {r[3] for r in rows} != {63, 65, 76, 78}
            or any(abs(a-b) > .001 for a, b in zip(ground[0]+road[0]+road[1], reference))):
        raise ValueError("review projected P35M layers")
    line = [(x/100., y/100.) for x, y in world["roads"][151]]
    walls = sorted(profile(faces, line, city["E"][151][5]))
    nearest = {s: min((abs(r[1]) for r in walls if r[0] == s), default=math.inf) for s in (-2., -1., 0.)}
    if len(walls) != 8 or any(abs(v-w) > .001 for v, w in zip(nearest.values(), (.22062, .19174, .16286))):
        raise ValueError("review wall and road overlap")
    print(f"UE 205 to 206, outside frame {length:.3f} m, road gap {road[1][0]-road[0][1]:.3f} m")
    print("Nearest vertical face across road at -2, -1, 0 m", *(round(v, 4) for v in nearest.values()))
    out.mkdir(parents=True, exist_ok=True)
    write(out/"Components.csv", "first_node node_count road_count length_m nodes roads", parts)
    write(out/"Links.csv", "osm_way name way_utc ue_from ue_to component_a component_b in_frame length_m "
          "chord_m max_axis_overrun_m in_town_m wgs_m graph_m graph_roads", links)
    save(out/"Line.csv", "osm_way seq ue_node osm_node node_utc x_m y_m station_m approx_lat approx_lon",
         [(*r[:5], *(round(v, 9) for v in r[5:])) for r in runs])
    write(out/"Surface.csv", "start_m end_m layer material mesh section triangle segment z0_m z1_m", rows)
    write(out/"Walls.csv", "station_from_205_m left_m x_m y_m road_z_m min_z_m max_z_m material mesh section "
          "triangle road_material road_mesh road_section road_triangle", walls)


if __name__ == "__main__":
    main(Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT/"Saved/Kharovsk/Links")
