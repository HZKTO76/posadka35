"""python3 Tests/StoryWorld.py [Content/PosadkaData/runtime/world.json]

Доступность точек «Два ключа» по дорожной сети world.json. Плоские
координаты в см, как в StoryDistance. Соединяются только общие узлы.
Проверка не учитывает одностороннее движение, рельеф и коллизии UE.
"""
import argparse
import csv
import heapq
import json
import math
from pathlib import Path
import re
import sys


ROOT = next(p for p in Path(__file__).resolve().parents if (p / "Source/Posadka35/PosadkaTwoKeys.h").is_file())
SOURCE = ROOT / "Source/Posadka35"
STOPS = ("Projector", "Parts", "Shop", "Station", "Paint", "Square", "Garage")


def radii():
    # Читаем пороги непосредственно из тестируемого ядра истории. Если формат
    # выражений изменится, тест должен запросить проверку вместо скрытого отката.
    source = "".join((SOURCE/"PosadkaStory.h").read_text(encoding="utf-8").split())
    shop = re.search(r"returnPlace==Stop::Shop\?([0-9.]+):([0-9.]+);", source)
    station = re.search(r"In\.Metres<=([0-9.]+)&&In\.SpeedKmh>=6", source)
    garage = re.search(r"In\.GarageMetres<=([0-9.]+)", source)
    if not (shop and station and garage and "In.Metres<=Radius()" in source):
        raise ValueError("Review trigger radii in Campaign::Advance")
    result = dict.fromkeys(STOPS, float(shop[2]))
    result.update(Shop=float(shop[1]), Station=float(station[1]), Garage=float(garage[1]))
    return result


def xy(position):
    x, y = position[:2]
    if not math.isfinite(x) or not math.isfinite(y):
        raise ValueError("non-finite map coordinates")
    return x, y


def graph(roads):
    links, edges = {}, []
    for index, road in enumerate(roads):
        for part, (a, b) in enumerate(zip(road, road[1:])):
            a, b = xy(a), xy(b)
            length = math.dist(a, b)
            if length:
                links.setdefault(a, {})[b] = length
                links.setdefault(b, {})[a] = length
                edges.append((index, part, a, b))
    return links, edges


def nearest(p, edges):
    def distance(edge):
        index, part, a, b = edge
        dx, dy = b[0]-a[0], b[1]-a[1]
        t = ((p[0]-a[0])*dx + (p[1]-a[1])*dy)/(dx*dx + dy*dy)
        t = min(1., max(0., t))
        q = a[0]+t*dx, a[1]+t*dy
        return math.dist(p, q), index, part, q, a, b
    return min(map(distance, edges))


def connected(links, start):
    # Начало пути в проекции штатной стартовой позиции на ближайший отрезок.
    _, _, _, point, a, b = start
    costs = {v: math.dist(point, v) for v in (a, b)}
    queue = [(cost, v) for v, cost in costs.items()]
    heapq.heapify(queue)
    while queue:
        cost, v = heapq.heappop(queue)
        if cost > costs[v]:
            continue
        for w, length in links[v].items():
            new = cost + length
            if new < costs.get(w, math.inf):
                costs[w] = new
                heapq.heappush(queue, (new, w))
    return costs


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("world", nargs="?", type=Path, default=ROOT/"Content/PosadkaData/runtime/world.json")
    data = json.loads(parser.parse_args().world.read_text(encoding="utf-8-sig"))
    header = (SOURCE/"PosadkaTwoKeys.h").read_text(encoding="utf-8")
    names = dict(re.findall(r'case\s+Stop::(\w+)\s*:\s*return\s*"([^"]+)";',
                            header.split("PointId(Stop At)", 1)[1].split("}", 1)[0]))
    limits = radii()
    if names.keys() != limits.keys():
        raise ValueError("Update story stops and trigger radii for PointId")
    points = {entry["id"]: xy(entry["position"]) for entry in data["poi"]}
    if len(points) != len(data["poi"]):
        raise ValueError("duplicate poi id")
    links, edges = graph(data["roads"])
    starts = [nearest(xy(s["position"]), edges) for s in data["starts"]]
    costs = connected(links, starts[0])
    if any(p[4] not in costs for p in starts):
        raise ValueError("disconnected starts")
    reachable = [edge for edge in edges if edge[2] in costs]
    print(f"starts={len(starts)} connected_nodes={len(costs)}/{len(links)} "
          f"connected_segments={len(reachable)}/{len(edges)}", file=sys.stderr)
    out = csv.writer(sys.stdout, lineterminator="\n")
    out.writerow(["stop", "poi", "road", "segment", "road_x_cm", "road_y_cm", "from_start_m",
                  "gap_m", "within_35m", "trigger_m", "margin_m"])
    missed = []
    for stop, radius in limits.items():
        key = names[stop]
        gap, road, part, q, a, b = nearest(points[key], reachable)
        route = min(costs[v]+math.dist(v, q) for v in (a, b))
        if (road, part) == starts[0][1:3]:
            route = math.dist(q, starts[0][3])
        out.writerow([stop, key, road, part, round(q[0], 2), round(q[1], 2), round(route/100, 2),
                      round(gap/100, 3), int(gap <= 3500), radius, round(radius-gap/100, 3)])
        if gap > radius*100:
            missed.append(key)
    if missed:
        raise ValueError("outside trigger radius on connected roads: "+", ".join(missed))


if __name__ == "__main__":
    try:
        main()
    except (ValueError, KeyError, IndexError, OSError) as exc:
        sys.exit(str(exc))
