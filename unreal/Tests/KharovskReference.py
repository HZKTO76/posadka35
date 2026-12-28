"""Проверка переноса осей в UE и масштаба по именованным перекрёсткам.

Из unreal/ после RestoreData — python3 Tests/KharovskReference.py
Данные © OpenStreetMap contributors, ODbL 1.0. Сравнивается имеющаяся
выгрузка со связанным экспортом игры. Это не независимая топосъёмка.
"""
from collections import defaultdict
from itertools import combinations
import csv
import hashlib
import json
import math
from pathlib import Path
import re
from statistics import median
import sys
import xml.etree.ElementTree as XML

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / "Content/PosadkaData"
OSM = ROOT.parent / "tools/osm/data/k.osm"


def name(value):
    full = {"ул": "улица", "пер": "переулок", "пл": "площадь", "пр-т": "проспект"}
    return " ".join(full.get(word, word) for word in re.findall(r"[а-яё0-9-]+", value.lower()))


def project(lat, lon):
    """Касательная плоскость WGS84 в метрах. X UE на юг, Y на запад."""
    def xyz(phi, lam):
        e2 = 6.6943799901413165e-3
        n = 6378137.0 / math.sqrt(1.0 - e2 * math.sin(phi)**2)
        return (n * math.cos(phi) * math.cos(lam), n * math.cos(phi) * math.sin(lam),
                n * (1.0 - e2) * math.sin(phi))

    a, b = math.radians(59.95), math.radians(40.20)
    x, y, z = (p - q for p, q in zip(xyz(math.radians(lat), math.radians(lon)), xyz(a, b)))
    north = z * math.cos(a) - math.sin(a) * (x * math.cos(b) + y * math.sin(b))
    east = y * math.cos(b) - x * math.sin(b)
    return -north, -east


def source(path):
    root = XML.parse(path).getroot()
    coords = {int(o.get("id")): (float(o.get("lat")), float(o.get("lon"))) for o in root.iter("node")}
    streets = defaultdict(set)
    for way in root.iter("way"):
        tags = {s.get("k"): s.get("v") for s in way.iter("tag")}
        if tags.get("highway") not in {"residential", "unclassified", "primary", "secondary",
                                      "tertiary", "living_street", "service"}:
            continue
        if tags.get("name") and tags.get("area") != "yes":
            for point in way.iter("nd"):
                streets[int(point.get("ref"))].add(name(tags["name"]))
    return coords, streets, max(el.get("timestamp", "") for el in root)


def axes(city, world):
    nodes = city["N"]
    streets = defaultdict(set)
    runtime = {}
    vertices = 0
    length = 0.
    max_error = 0.
    if len(city["E"]) != len(world["roads"]):
        raise ValueError("road count changed between exports")
    for (a, b, bends, _, title, *_), road in zip(city["E"], world["roads"]):
        points = [nodes[a], *bends, nodes[b]]
        if len(points) != len(road):
            raise ValueError(f"vertex count changed at {a}..{b}")
        for (x, z), actual in zip(points, road):
            max_error = max(max_error, math.dist((100. * z, -100. * x), actual))
        for index, point in [(a, road[0]), (b, road[-1])]:
            location = tuple(value / 100. for value in point)
            if runtime.setdefault(index, location) != location:
                raise ValueError(f"endpoints disagree in UE at node {index}")
        if title:
            streets[a].add(name(title))
            streets[b].add(name(title))
        vertices += len(road)
        length += sum(math.dist(p, q) for p, q in zip(road, road[1:])) / 100.
    if max_error > .51:
        raise ValueError(f"road export drift {max_error} cm")
    print(f"{len(nodes)} nodes, {len(world['roads'])} roads, {vertices} vertices, "
          f"{length:.1f} m, max export delta {max_error:.6f} cm")
    return runtime, streets


def pairs(streets):
    result = defaultdict(list)
    for node, titles in streets.items():
        for key in combinations(sorted(titles - {""}), 2):
            result[key].append(node)
    return result


def match(game, osm):
    # Названия определяют соответствие независимо от расстояния.
    # Если на узле 3+ улиц, этот узел используется лишь один раз.
    g, m = pairs(game), pairs(osm)
    candidates = defaultdict(list)
    for key in sorted(g.keys() & m.keys()):
        if len(g[key]) == len(m[key]) == 1:
            candidates[g[key][0], m[key][0]].append(key)
    left, right = defaultdict(set), defaultdict(set)
    for i, j in candidates:
        left[i].add(j)
        right[j].add(i)
    return sorted((j, i, candidates[i, j][0]) for i, j in candidates
                  if len(left[i]) == len(right[j]) == 1)


def compare(ue, coords, matched):
    if len(matched) < 12:
        raise ValueError("insufficient unambiguous junctions")
    # Каждый четвёртый по возрастанию OSM ID служит только для смещения.
    # Масштаб, угол и форма сети фиксированы для всей области.
    offset = []
    for j, i, _ in matched[::4]:
        x, y = project(*coords[j])
        offset.append((ue[i][0]-x, ue[i][1]-y))
    dx, dy = map(median, zip(*offset))
    print(f"translation X {dx:.3f} Y {dy:.3f} m, {len(offset)} for registration")
    rows = []
    for k, (j, i, (s1, s2)) in enumerate(matched):
        x, y = project(*coords[j])
        e, f = ue[i]
        error = math.hypot(x+dx-e, y+dy-f)
        rows.append((i, j, "check" if k % 4 else "fit", s1, s2, *coords[j],
                     round(e, 3), round(f, 3), round(x+dx, 3), round(y+dy, 3), round(error, 3)))
    return rows


def main():
    for path in (OSM, DATA/"osm.json", DATA/"runtime/world.json"):
        print(path.name, hashlib.sha256(path.read_bytes()).hexdigest())
    coords, original, last = source(OSM)
    print("Latest object edit in OSM", last)
    ue, city = axes(json.loads((DATA/"osm.json").read_text(encoding="utf-8")),
                    json.loads((DATA/"runtime/world.json").read_text(encoding="utf-8")))
    rows = compare(ue, coords, match(city, original))
    checks = sorted(row[-1] for row in rows if row[2] == "check")
    print(f"holdout {len(checks)}, median {median(checks):.3f}, "
          f"p95 {checks[math.ceil(.95*len(checks))-1]:.3f}, max {max(checks):.3f} m")
    # Разность расстояний устойчива к выбору начала координат.
    for axis, direction in enumerate(("NS", "EW")):
        deviations = []
        for a, b in combinations((r for r in rows if r[2] == "check"), 2):
            span = abs(b[9+axis] - a[9+axis])
            if span >= 500 and abs(b[10-axis] - a[10-axis]) <= .1*span:
                ratio = math.dist(a[7:9], b[7:9]) / math.dist(a[9:11], b[9:11])
                deviations.append((ratio-1.)*1000.)
        if not deviations:
            raise ValueError(f"no independent baselines for {direction}")
        print(f"{direction} {len(deviations)} distances, median {median(deviations):+.3f} m/km")
    path = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "Saved/Kharovsk/Junctions.csv"
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", encoding="utf-8", newline="") as out:
        writer = csv.writer(out, lineterminator="\n")
        writer.writerow(["ue_node", "osm_node", "group", "street_a", "street_b", "lat", "lon",
                         "ue_x_m", "ue_y_m", "map_x_m", "map_y_m", "delta_m"])
        writer.writerows(rows)


if __name__ == "__main__":
    main()
