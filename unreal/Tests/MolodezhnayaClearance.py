"""Из unreal после Tests/Molodezhnaya.cpp — python Tests/MolodezhnayaClearance.py Saved/Molodezhnaya/Baked

Контроль сечения дороги и треугольников основных и ближних слоёв.
Проверка поверхности на CPU, без движения машины и запросов к Chaos.
"""
import argparse
from collections import Counter
import csv
import json
import math
from pathlib import Path

from CityExtent import lerp
from CityLinks import interval, merged, profile, trace
from KharovskPoints import sections
from KharovskReference import DATA

WIDTH = 6.50
WINDOW = (-12., 0.)
HEIGHT = (1.45, 3.75)


def clip(poly, axis, lower, upper):
    """Отсечение выпуклой грани в 3D, в том числе вертикальных стен."""
    for sign, limit in ((1, lower), (-1, upper)):
        out = []
        for p, q in zip(poly, poly[1:]+poly[:1]):
            a, b = (p[axis]-limit)*sign, (q[axis]-limit)*sign
            if a >= 0.:
                out.append(p)
            if (a >= 0.) != (b >= 0.):
                out.append(lerp(p, q, a/(a-b)))
        poly = out
    return poly


def local_frame(world):
    start, end = [(x/100., y/100.) for x, y in world["roads"][151][-2:]]
    length = math.dist(start, end)
    if end != (-1577.3, -1250.8) or length < -WINDOW[0]:
        raise ValueError("road 151 changed")
    dx, dy = ((b-a)/length for a, b in zip(start, end))

    def local(p):
        x, y = p[0]-end[0], p[1]-end[1]
        return x*dx+y*dy, x*dy-y*dx, p[2]

    return local


def nearby(world, baked, local):
    # Исключаем секции по их фактическим вершинам, а не по центру плитки.
    materials = json.loads((DATA/"materials.json").read_bytes())
    box = ((-16., 5.), (-5., 5.))
    for tile in world["tiles"]:
        for key in ("mesh", "deco"):
            name = tile[key]
            if not name:
                continue
            folder = baked if name in ("city_96", "detail_96") else None
            for section, mat, vertices, faces in sections({**tile, "mesh": name}, folder):
                if (not vertices or min(p[0] for p in vertices) > -1555.3 or
                        max(p[0] for p in vertices) < -1599.3):
                    continue
                v = [local(p) for p in vertices]
                if any(max(p[k] for p in v) < lo or min(p[k] for p in v) > hi
                       for k, (lo, hi) in enumerate(box)):
                    continue
                m = materials[mat]
                kind = "detail" if key == "deco" else m.get("roadSurface", "ground" if m.get("ground") else "other")
                for index, face in enumerate(faces):
                    tri = [v[j] for j in face]
                    if all(max(p[k] for p in tri) >= lo and min(p[k] for p in tri) <= hi
                           for k, (lo, hi) in enumerate(box)):
                        yield kind, mat, name, section, index, tri


def audit(folder, world, local):
    faces = list(nearby(world, folder, local))
    road = [f for f in faces if f[0] == "road"]
    # Точки -PosadkaSmoke. Проверяем, что верхний слой действительно
    # принадлежит city_96, а луч не заканчивается на грунте под асфальтом.
    for x in (-9., -4., -1.):
        for y in (-1.75, 0., 1.75):
            visible = [(hit[2], name, kind) for kind, _, name, _, _, tri in faces if kind != "detail"
                       and (hit := interval((x, y), (x, y), tri)) and .90 <= hit[2] <= 2.]
            z, tile, layer = max(visible, default=(0., None, None))
            if not 1.20 <= z <= 1.45 or (tile, layer) != ("city_96", "road"):
                raise ValueError(f"unexpected surface at {(x, y)}: {visible}")
    heights, probes = [], []
    # Проверяем продольные линии через каждые 25 см, с запасом до кромки.
    for k in range(-12, 13):
        y = k/4.
        rows = trace(road, [(x, y) for x in WINDOW])
        runs = merged(rows, {"road"})
        if len(runs) != 1 or abs(runs[0][0])+abs(runs[0][1]-12.) > 1.e-6:
            raise ValueError(f"gap on road at y={y}: {runs}")
        heights.extend(z for r in rows for z in r[-2:])
        probes.extend(rows)
    walls = list(profile([f for f in faces if f[0] != "detail"], [(x, 0.) for x in WINDOW], WIDTH))
    # В последних 12 м слева стоит подтверждённый дом B[2558]. Отдельно
    # контролируем область дома, середину улицы и последние 10 м целиком.
    counts = Counter()
    preserved = []
    for_layer = {"solid": math.inf, "detail": math.inf}
    for kind, mat, name, section, index, tri in faces:
        cut = clip(clip(clip(tri, 0, *WINDOW), 1, -WIDTH/2, WIDTH/2), 2, *HEIGHT)
        if not cut:
            continue
        layer = "detail" if kind == "detail" else "solid"
        counts[layer] += 1
        low, high = min(p[1] for p in cut), max(p[1] for p in cut)
        dist = max(0., low, -high)
        for_layer[layer] = min(for_layer[layer], dist)
        end = clip(cut, 0, -10., 0.)
        if end:
            counts[layer+"_end"] += 1
            if clip(clip(end, 1, -1.10, 1.10), 2, 1.60, 3.30):
                counts[layer+"_sweep"] += 1
        if clip(cut, 1, -2., 2.):
            counts[layer+"_middle"] += 1
        if low > 2. and max(p[0] for p in cut) < -11.:
            preserved.append((name, mat, tri))
    print(folder.name, counts, "wall-road hits", len(walls), "pavement Z", min(heights), max(heights), for_layer)
    return counts, walls, probes, heights, preserved, for_layer


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("baked", type=Path)
    args = parser.parse_args()
    world = json.loads((DATA/"runtime/world.json").read_bytes())
    local = local_frame(world)
    gaps = []
    for tile in world["tiles"]:
        for group in tile["foliage"]:
            if not group.get("trunk"):
                continue
            for x, y, z, yaw, scale in group["instances"]:
                u, v, _ = local((x/100., y/100., z/100.))
                gaps.append(math.hypot(max(WINDOW[0]-u, 0., u-WINDOW[1]), max(0., abs(v)-WIDTH/2))-.22*scale)
    print("gap to nearest trunk capsule in XY", min(gaps))
    a = audit(args.baked/"Before", world, local)
    b = audit(args.baked/"After", world, local)
    if a[2:5] != b[2:5] or len(a[1]) != 8 or b[1]:
        raise ValueError("review house, wall or road geometry")
    if (b[0] != Counter(solid=7, detail=6) or len(b[4]) != 13 or min(gaps) <= 0. or max(b[3]) >= HEIGHT[0]
            or not a[0]["solid_sweep"] or not a[0]["solid_middle"] or not a[0]["solid_end"] or not a[0]["detail_end"]):
        raise ValueError("review remaining obstacles")
    with (args.baked/"Clearance.csv").open("w", newline="", encoding="utf-8") as output:
        writer = csv.writer(output, lineterminator="\n")
        keys = ("solid", "detail", "solid_end", "detail_end", "solid_middle", "detail_middle", "solid_sweep", "detail_sweep")
        writer.writerow(["version", "station_min", "station_max", "width", "min_z", "max_z", *keys,
                         "wall_hits", "road_min_z", "road_max_z", "trunk_gap", "solid_min_y", "detail_min_y"])
        for version, (hits, walls, _, h, _, near) in zip(("before", "after"), (a, b)):
            writer.writerow([version, *WINDOW, WIDTH, *HEIGHT, *(hits[key] for key in keys),
                             len(walls), min(h), max(h), min(gaps), near["solid"], near["detail"]])


if __name__ == "__main__":
    main()
