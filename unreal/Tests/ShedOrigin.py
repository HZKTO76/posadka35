"""Статическая проверка происхождения сарая у узла 205 без запуска игры.

Из unreal после RestoreData выполнить python -B Tests/ShedOrigin.py.
Источник k.osm © участники OpenStreetMap, ODbL 1.0.
"""
import math
import xml.etree.ElementTree as XML

from KharovskPoints import sections
from KharovskScale import OSM, calibration


def distance(p, a, b):
    """Расстояние в плане до отрезка с учётом концов."""
    dx, dy = b[0]-a[0], b[1]-a[1]
    x, y = p[0]-a[0], p[1]-a[1]
    den = dx*dx+dy*dy
    t = max(0., min(1., (x*dx+y*dy)/den)) if den else 0.
    return math.hypot(x-dx*t, y-dy*t)


def closest(p, outlines):
    return min((distance(p, a, b), key) for key, line in outlines for a, b in zip(line, line[1:]))


def rectangle(row):
    e, s, w, d, angle = row[:5]
    c, r = math.cos(angle), math.sin(angle)
    return [(s-r*u*w/2+c*v*d/2, -e-c*u*w/2-r*v*d/2) for u, v in
            ((1, 1), (-1, 1), (-1, -1), (1, -1), (1, 1))]


def draws(first):
    # Формула из js/util.js:12–15. Номер первого отсчёта начинается с единицы.
    mask = 0xffffffff
    s = 1954+(first-1)*0x6d2b79f5
    for _ in range(8):
        s = (s+0x6d2b79f5) & mask
        t = ((s ^ (s >> 15))*(s | 1)) & mask
        t ^= (t+(t ^ (t >> 7))*(61 | t)) & mask
        yield (t ^ (t >> 14))/2**32


def main():
    reg, coords, ue, _, _, city, world = calibration()
    pts = {i: (s, -e) for i, ll in coords.items() for e, s in [reg.original(*ll)]}
    polygons = []
    for way in XML.parse(OSM).getroot().iter("way"):
        tags = {t.get("k"): t.get("v") for t in way.iter("tag")}
        if tags.get("building") not in (None, "no"):
            polygons.append((int(way.get("id")), [pts[int(n.get("ref"))] for n in way.iter("nd")]))
    osm, way = closest(ue[205], polygons)
    ue_gap, home = closest(ue[205], ((i, rectangle(b)) for i, b in enumerate(city["B"])))
    if (way, home) != (732275045, 2558) or home in city["X"]:
        raise ValueError("review building reference")
    print(f"OSM way {way} at {osm:.6f} m, B[{home}] at {ue_gap:.6f} m")

    # Независимая проверка размещения по js/world.js:166,208,262–263.
    e, s, _, depth, yaw = city["B"][home]
    c, r = math.cos(yaw), math.sin(yaw)
    x, z, w, d, h, _, _, door = draws(79604)
    u, v = -6.+12.*x, -depth/2.-6.-5.*z
    width, size = 3.2+2.3*w, 2.8+d
    centre = s-u*r+v*c, -e-u*c-v*r
    tile, = [t for t in world["tiles"] if t["mesh"] == "city_96"]
    def local(p):
        dx, dy = p[0]-centre[0], p[1]-centre[1]
        return -dy*c-dx*r, dx*c-dy*r, p[2]

    def bounds(vertices, faces, first, end):
        return [(min(q), max(q)) for q in zip(*(local(vertices[k]) for f in faces[first:end] for k in f))]

    mesh = list(sections(tile))
    _, mat, verts, faces = mesh[6]
    walls = bounds(verts, faces, 164, 172)
    entry = bounds(verts, faces, 180, 190)
    _, roof_id, rv, rf = mesh[3]
    roof = bounds(rv, rf, 44, 46)
    gap = closest(ue[205], [(0, rectangle((-centre[1], centre[0], width, size, yaw)))])[0]
    # Наружная поверхность кровли лежит на h − 5 и h + 55 см от верха основания.
    height = entry[2][0]+2.+.6*h
    expected = [-width/2, width/2, -size/2, size/2, (-.2+.4*door)*width, height-.05, height+.55]
    actual = [*walls[0], *walls[1], sum(entry[0])/2, *roof[2]]
    error = max(map(lambda a, b: abs(a-b), expected, actual))
    if (mat, roof_id) != (76, 65) or error > .0002:
        raise ValueError("shed geometry changed")
    print(f"Predicted centre {centre}, distance to wall {gap:.6f} m, maximum error {error:.7f} m")
    j = math.floor((centre[0]+1560.)/5.+.5)
    axis, edge = closest(centre, ((i, [(x/100., y/100.) for x, y in line])
                                 for i, line in enumerate(world["roads"])))
    if j >= 0 or edge != 151 or axis >= 7.4:
        raise ValueError("review procedural road distance")
    print(f"Old grid row {j}, fallback 60 m, distance to axis {edge} is {axis:.6f} m")


if __name__ == "__main__":
    main()
