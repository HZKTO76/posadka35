"""Харовск за границей старой сетки. Из unreal — python -B Tests/CityExtent.py

Источник © участники OpenStreetMap, ODbL 1.0. Сравнивается только исходная
картография. Контур place=town не устанавливает административной границы.

Разрезы заданы в старой проекции. Столбцы wgs — перепроецирование этих же
частей на местную касательную WGS84. Для линий складываются длины хорд.
Высоты, ширина покрытия, отношения и составные объекты не учитываются.
"""
from collections import Counter, defaultdict
import hashlib
import math
from pathlib import Path
import sys
import xml.etree.ElementTree as XML

from KharovskCoverage import MAIN, MINOR, centre
from KharovskReference import name
from KharovskScale import OSM, ROOT, calibration, save


SOURCE_SHA256 = "990e1a58f6671390cc20e60914fabaff854fbe6310b7fcffb81768f00ed1b252"
TOWN = 113942293
# Метры UE в локальной проекции, X на юг, Y на запад.
N, S, E, W = -1577.3, 1335., -1588.4, 1972.4
EDGES = (("N", 0, N), ("S", 0, S), ("E", 1, E), ("W", 1, W))
ZONES = ("NW", "N", "NE", "W", "frame", "E", "SW", "S", "SE")


def zone(p):
    x, y = p
    ns = "N" if x < N else "S" if x > S else ""
    ew = "E" if y < E else "W" if y > W else ""
    return ns+ew or "frame"


def inside(p, ring):
    # Луч в сторону +X. Вершина на высоте луча учитывается с одной стороны.
    x, y = p
    return sum((a[1] > y) != (b[1] > y) and
               x < a[0]+(b[0]-a[0])*(y-a[1])/(b[1]-a[1])
               for a, b in zip(ring, ring[1:])) % 2 == 1


def lerp(p, q, t):
    return tuple(u+(v-u)*t for u, v in zip(p, q))


def segments(p, q, ring):
    """Разрезать линию по контуру, сторонам рамки и рамке с запасом 100 м."""
    dx, dy = q[0]-p[0], q[1]-p[1]
    cuts = {0., 1.}
    for a, b in zip(ring, ring[1:]):
        ex, ey = b[0]-a[0], b[1]-a[1]
        det = dx*ey-dy*ex
        if det:
            x, y = a[0]-p[0], a[1]-p[1]
            t, u = (x*ey-y*ex)/det, (x*dy-y*dx)/det
            if 0. < t < 1. and 0. <= u <= 1.:
                cuts.add(t)
    for side, k, v in EDGES:
        if p[k] != q[k]:
            for d in (v, v+(-100. if side in ("N", "E") else 100.)):
                t = (d-p[k])/(q[k]-p[k])
                if 0. < t < 1.:
                    cuts.add(t)
    cuts = sorted(cuts)
    for a, b in zip(cuts, cuts[1:]):
        m = lerp(p, q, (a+b)/2)
        if inside(m, ring):
            yield lerp(p, q, a), lerp(p, q, b), m


def area(loop):
    return abs(math.fsum(x*v-y*u for (x, y), (u, v) in zip(loop, loop[1:]+loop[:1])))/2


def areas(ring, key, reg):
    """Отсечение четырьмя полуплоскостями. Контур на входе замкнут."""
    points = ring[:-1]
    for side, k, v in EDGES:
        keep_lower = (side in ("N", "E")) == (side in key)
        result = []
        for a, b in zip(points, points[1:]+points[:1]):
            if (a[k] < v) == keep_lower:
                result.append(a)
            if (a[k] < v) != (b[k] < v):
                result.append(lerp(a, b, (v-a[k])/(b[k]-a[k])))
        points = result
    # Длинные отрезки старой плоскости после перепроецирования криволинейны.
    fine = []
    for a, b in zip(points, points[1:]+points[:1]):
        steps = max(1, math.ceil(math.dist(a, b)/10.))
        fine.extend(reg.estimate(lerp(a, b, i/steps)) for i in range(steps))
    return area(points), area(fine)


def boundary_cuts(ue, city, reg, ways, pts, dates, ring):
    """Узлы степени 1 у рамки. Записываем и выходы за контур place=town."""
    edges = defaultdict(list)
    for edge, (a, b, *_) in enumerate(city["E"]):
        edges[a].append(edge)
        edges[b].append(edge)
    border = {i: xy for i, xy in ue.items() if any(abs(xy[k]-v) < 1.e-6 for _, k, v in EDGES)}
    if len(border) != 24 or any(len(edges[i]) != 1 for i in border):
        raise ValueError("review edge nodes")
    cuts = []
    for wid, (nodes, tags, stamp) in ways.items():
        if tags.get("highway") not in MAIN or tags.get("area") == "yes":
            continue
        title = tags.get("name", "")
        for i, j in zip(nodes, nodes[1:]):
            p, q = pts[i], pts[j]
            for side, k, v in EDGES:
                if (p[k] < v) == (q[k] < v):
                    continue
                hit = lerp(p, q, (v-p[k])/(q[k]-p[k]))
                if not (N-1.e-6 <= hit[0] <= S+1.e-6 and E-1.e-6 <= hit[1] <= W+1.e-6):
                    continue
                distances = sorted((math.dist(hit, xy), n) for n, xy in border.items())
                error, node = distances[0]
                edge, = edges[node]
                if error > .050001 or distances[1][0] < 1. or name(city["E"][edge][4]) != name(title):
                    raise ValueError(f"ambiguous border match {wid}/{node}")
                cuts.append([side, node, edge, title, wid, stamp, i, j, max(dates[i], dates[j]),
                             int(inside(hit, ring)), *ue[node], *(round(x, 5) for x in hit),
                             round(error, 5), *(round(x, 9) for x in reg.geographic(*hit))])
    if (len(cuts) != len(border) or {r[1] for r in cuts} != border.keys() or sum(r[9] for r in cuts) != 21
            or Counter(r[0] for r in cuts) != Counter(N=18, W=3, S=2, E=1)):
        raise ValueError("review clipped axes")
    return sorted(cuts)


def far(x, y):
    # Прямоугольный запас по каждой стороне, без скругления углов.
    return max(N-x, x-S, E-y, y-W) > 100.


def inventory(reg, ways, pts, dates, ring):
    stats = {k: Counter() for k in ZONES}
    sources = []
    for wid, (nodes, tags, stamp) in ways.items():
        h = tags.get("highway")
        if h in MAIN | MINOR and tags.get("area") != "yes":
            kind = "main" if h in MAIN else "lane"
        elif tags.get("railway") == "rail":
            kind = "rail"
        elif tags.get("building") not in (None, "no") and len(nodes) > 3 and nodes[0] == nodes[-1]:
            kind = "building"
        else:
            continue
        path = [pts[i] for i in nodes]
        records = defaultdict(Counter)
        if kind == "building":
            p = centre(path)
            if p and inside(p, ring):
                records[zone(p)]["count"] += 1
                stats[zone(p)]["far_building"] += int(far(*p))
        else:
            for p, q in zip(path, path[1:]):
                for a, b, m in segments(p, q, ring):
                    key = zone(m)
                    records[key]["old"] += math.dist(a, b)
                    records[key]["wgs"] += math.dist(reg.estimate(a), reg.estimate(b))
                    if kind == "main" and far(*m):
                        stats[key]["far_main"] += math.dist(a, b)
        for key, values in records.items():
            if kind == "building":
                stats[key][kind] += values["count"]
            else:
                stats[key][kind] += values["old"]
                stats[key][kind+"_wgs"] += values["wgs"]
            if key != "frame":
                sources.append([key, kind, wid, tags.get("name", ""), stamp, max(dates[i] for i in nodes),
                                values["count"], round(values["old"], 4), round(values["wgs"], 4)])
    for key in ZONES:
        stats[key]["area"], stats[key]["area_wgs"] = areas(ring, key, reg)
    outside = sum((s for k, s in stats.items() if k != "frame"), Counter())
    if (outside["building"] != 624 or outside["far_building"] != 537 or stats["frame"]["building"] != 2234
            or len({r[2] for r in sources if r[1] == "main"}) != 54
            or abs(outside["area"]+stats["frame"]["area"]-area(ring)) > .001):
        raise ValueError("review outer coverage")
    # Независимое отсечение OGR в старой плоскости, допуск 1 см и 0,01 м².
    reference = {"main": 16466.3113, "lane": 1795.9887, "rail": 7823.3044, "area": 3078673.5414}
    if any(abs(outside[key]-value) > .01 for key, value in reference.items()):
        raise ValueError("legacy projection differs from reference")
    stats["outside"] = outside
    return stats, sorted(sources)


def main(out):
    # Учитывать обычный checkout с CRLF под Windows.
    if hashlib.sha256(OSM.read_bytes().replace(b"\r\n", b"\n")).hexdigest() != SOURCE_SHA256:
        raise ValueError("OSM changed, review contour, dates and counts")
    reg, coords, ue, _, _, city, _ = calibration()
    pts = {i: (s, -e) for i, ll in coords.items() for e, s in [reg.original(*ll)]}
    osm = XML.parse(OSM).getroot()
    dates = {int(n.get("id")): n.get("timestamp") for n in osm.iter("node")}
    ways = {int(w.get("id")): ([int(n.get("ref")) for n in w.iter("nd")],
                               {t.get("k"): t.get("v") for t in w.iter("tag")}, w.get("timestamp"))
            for w in osm.iter("way")}
    ids, tags, date = ways[TOWN]
    ring = [pts[i] for i in ids]
    if (tags.get("place") != "town" or tags.get("name") != "Харовск" or tags.get("boundary")
            or date != "2023-04-21T07:25:44Z" or len(set(ids)) != 24 or ids[0] != ids[-1]
            or not inside(pts[335978687], ring)):
        raise ValueError("review settlement outline")
    cuts = boundary_cuts(ue, city, reg, ways, pts, dates, ring)
    stats, sources = inventory(reg, ways, pts, dates, ring)
    fields = "area area_wgs main main_wgs lane lane_wgs rail rail_wgs building far_main far_building".split()
    rows = [(k, *(round(v[f], 4) for f in fields)) for k, v in stats.items()]
    out.mkdir(parents=True, exist_ok=True)
    save(out/"Extent.csv", "zone old_m2 wgs_m2 main_m main_wgs_m lane_m lane_wgs_m rail_m rail_wgs_m "
         "building_centres main_beyond_100_m centres_beyond_100", rows)
    save(out/"Cuts.csv", "side ue_node ue_road street osm_way way_utc node_a node_b latest_node_utc "
         "in_town ue_x_m ue_y_m cut_x_m cut_y_m delta_m approx_lat approx_lon", cuts)
    save(out/"OuterWays.csv", "zone type osm_way name way_utc latest_node_utc building_centres old_m wgs_m",
         sources)
    print(f"{len(cuts)} edge nodes, maximum separation {max(r[14] for r in cuts):.5f} m")
    print(f"Outside old frame within place=town {TOWN} from {date}")
    print(" ".join(f"{k}={stats['outside'][k]:.3f}" for k in fields))


if __name__ == "__main__":
    main(Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT/"Saved/Kharovsk/Extent")
