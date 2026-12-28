"""Контроль пяти ячеек вне выборки именованных перекрёстков.

Из unreal/ после RestoreData — python Tests/KharovskPoints.py
© Участники OpenStreetMap, ODbL 1.0. Общий источник с городом в игре.
Векторная проверка прогонов дорог и стен P35M, без наземной съёмки.
"""
import csv
from itertools import permutations
import json
import math
from pathlib import Path
import struct
import sys
import xml.etree.ElementTree as XML

import KharovskReference as ref
from KharovskScale import calibration, OUTPUT

# Ячейка, индекс roads, срез ломаной, контрольная вершина, way, node.
ROADS = (
    ("D1", 169, 1, 7, 4, 361803504, 3662317136),
    ("A3", 253, 0, 5, 4, 151564868, 1643887577),
    ("B4", 47, 0, 3, 1, 722838459, 7371828525),
    ("C4", 87, 0, 4, 1, 117459535, 5261650730),
)
# Ячейка, индекс B в osm.json, way.
HOUSES = (("A4", 2304, 544295952), ("A4", 2324, 544295953),
          ("A4", 2325, 544295955), ("A4", 2332, 544295954),
          ("A3", 1517, 544310864), ("A3", 1525, 544310863))


def cell(x, y):
    a, b = math.floor((1972.4-y)/890.2), math.floor((x+1577.3)/728.075)
    return "ABCD"[a]+str(b+1) if 0 <= a < 4 and 0 <= b < 4 else "-"


def average(points):
    return tuple(sum(values)/len(points) for values in zip(*points))


def sub(a, b):
    return a[0]-b[0], a[1]-b[1]


def sections(tile, meshes=None):
    folder = ref.DATA/"meshes" if meshes is None else meshes
    raw = (folder/(tile["mesh"]+".p35")).read_bytes()
    magic, version, n = struct.unpack_from("<4sII", raw)
    if magic != b"P35M" or version != 1:
        raise ValueError("expected P35M version 1")
    off = 12
    cx, cy, cz = tile["center"]
    for section in range(n):
        material, nv, ni = struct.unpack_from("<III", raw, off)
        off += 12
        vertices = [((x+cx)/100., (y+cy)/100., (z+cz)/100.)
                    for x, y, z in struct.iter_unpack("<fff24x", raw[off:off+36*nv])]
        off += 36*nv
        faces = list(struct.iter_unpack("<III", raw[off:off+4*ni]))
        off += 4*ni
        if any(max(tri) >= nv for tri in faces):
            raise ValueError("bad P35M indices")
        yield section, material, vertices, faces
    if off != len(raw):
        raise ValueError("bad P35M size")


def road_face(tile, materials, p):
    # Включаем точку на ребре и на конце дороги. Площадь в XY ненулевая.
    for section, material, vertices, faces in sections(tile):
        kind = materials[material].get("roadSurface")
        if kind not in ("road", "dirt"):
            continue
        for i, tri in enumerate(faces):
            xy = [sub(vertices[j], p) for j in tri]
            d = [x*v-y*u for (x, y), (u, v) in zip(xy, xy[1:]+xy[:1])]
            if abs(sum(d)) > 1.e-6 and (min(d) >= -1.e-5 or max(d) <= 1.e-5):
                return section, material, kind, i
    raise ValueError(f"missing road surface {tile['mesh']} {p}")


def walls(tile, rectangle):
    # Из B берём только адрес искомых стен. Центр измеряем заново по P35M.
    e, s, w, h, a = rectangle[:5]
    target = [(s-math.sin(a)*x+math.cos(a)*y, -e-math.cos(a)*x-math.sin(a)*y)
              for x in (-w/2, w/2) for y in (-h/2, h/2)]
    for section, material, vertices, faces in sections(tile):
        hit = {i: k for i, p in enumerate(vertices) for k, q in enumerate(target)
               if math.dist(p[:2], q) < .001}
        corners, sides = {}, set()
        for tri in faces:
            if not all(j in hit for j in tri):
                continue
            labels = tuple(sorted({hit[j] for j in tri}))
            height = [vertices[j][2] for j in tri]
            if len(labels) == 2 and max(height)-min(height) > 1.5:
                sides.add(labels)
                corners.update((hit[j], vertices[j][:2]) for j in tri)
        if sides == {(0, 1), (0, 2), (1, 3), (2, 3)}:
            return section, material, list(corners.values())
    raise ValueError(f"missing walls {tile['mesh']} {e} {s}")


def unique(candidates, expected, tolerance):
    # Выбор по форме, без координат центра и подгонки поворота или масштаба.
    ranked = sorted(candidates)
    if (len(ranked) < 2 or ranked[0][0] > tolerance or ranked[1][0] <= tolerance
            or ranked[0][1] != expected):
        raise ValueError(f"unexpected or ambiguous match for way {expected}: {ranked[:2]}")
    return ranked[0], ranked[1][0]


def main():
    reg, coords, _, _, _, city, world = calibration()
    materials = json.loads((ref.DATA/"materials.json").read_bytes())
    points = {i: reg.metric(*ll) for i, ll in coords.items()}
    doc = XML.parse(ref.OSM).getroot()
    dates = {int(n.get("id")): n.get("timestamp", "") for n in doc.iter("node")}
    ways = {int(w.get("id")): ({t.get("k"): t.get("v") for t in w.iter("tag")},
                                [int(p.get("ref")) for p in w.iter("nd")], w.get("timestamp", ""))
            for w in doc.iter("way")}

    def tile_at(p):
        return min((t for t in world["tiles"] if t["mesh"]),
                   key=lambda t: math.dist(p, [v/100. for v in t["center"][:2]]))

    rows = []

    def record(grid, key, way, node, p, q, tile, section, mat, kind, face, err, second):
        if cell(*p) != grid or cell(*q) != grid or math.dist(p, q) > 5.:
            raise ValueError(f"review location {grid} {key}: {p} vs {q}")
        rows.append([grid, key, way, ways[way][2], node, dates.get(node, ""), tile["mesh"],
                     section, mat, kind, face, *(round(v, 3) for v in
                     (*p, *q, math.dist(p, q), err, second, *reg.estimate(p), math.dist(reg.estimate(p), q)))])

    for grid, edge, begin, end, index, way, node in ROADS:
        geo = [tuple(v/100. for v in pt) for pt in world["roads"][edge]]
        span = geo[begin:end]
        title = ref.name(city["E"][edge][4])
        candidates = []
        for wid, (tags, ids, _) in ways.items():
            if not tags.get("highway") or ref.name(tags.get("name", "")) != title:
                continue
            for k in range(len(ids)-len(span)+1):
                part = ids[k:k+len(span)]
                for seq in (part, part[::-1]):
                    err = max(math.dist(sub(b, a), sub(points[j], points[i]))
                              for a, b, i, j in zip(span, span[1:], seq, seq[1:]))
                    candidates.append((err, wid, seq))
        (err, _, ids), second = unique(candidates, way, .5)
        if ids[index-begin] != node:
            raise ValueError(f"road node changed at {edge}")
        p = geo[index]
        tile = tile_at(p)
        record(grid, f"roads[{edge}][{index}]", way, node, p, points[node], tile,
               *road_face(tile, materials, p), err, second)

    footprints = {}
    for wid, (tags, ids, _) in ways.items():
        if tags.get("building") and len(ids) == 5 and ids[0] == ids[-1]:
            outline = [points[i] for i in ids[:-1]]
            centre = average(outline)
            footprints[wid] = centre, [sub(p, centre) for p in outline]
    for grid, index, way in HOUSES:
        house = city["B"][index]
        tile = tile_at((house[1], -house[0]))
        section, mat, corners = walls(tile, house)
        p = average(corners)
        local = [sub(c, p) for c in corners]
        candidates = [(min(max(map(math.dist, local, order)) for order in permutations(offsets)), wid)
                      for wid, (_, offsets) in footprints.items()]
        (err, _), second = unique(candidates, way, .15)
        record(grid, f"B[{index}]", way, "", p, footprints[way][0], tile,
               section, mat, "walls", "", err, second)

    if len(rows) != 10 or set(row[0] for row in rows) != {"A3", "A4", "B4", "C4", "D1"}:
        raise ValueError("incomplete extra marks")
    dest = Path(sys.argv[1]) if len(sys.argv) > 1 else OUTPUT/"Points.csv"
    dest.parent.mkdir(parents=True, exist_ok=True)
    with dest.open("w", encoding="utf-8", newline="") as stream:
        writer = csv.writer(stream, lineterminator="\n")
        writer.writerow("cell ue_key osm_way way_utc osm_node node_utc mesh section material "
                        "type triangle ue_x_m ue_y_m map_x_m map_y_m delta_m shape_m runner_up_m "
                        "trial_x_m trial_y_m trial_m".split())
        writer.writerows(rows)
    print(f"{len(rows)} checks in {len(set(row[0] for row in rows))} cells, "
          f"max separation {max(row[-6] for row in rows):.3f} m")


if __name__ == "__main__":
    main()
