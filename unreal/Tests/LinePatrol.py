"""№81. Домовые контуры для C++ и фон карты. Данные © участники OpenStreetMap, ODbL 1.0."""
import csv
import json
import math
from pathlib import Path
import sys


def build(data, tracks, out):
    points = []
    for index in range(1, 4):
        with (tracks / f"track{index}.csv").open() as src:
            points.extend((float(p["x"]), float(p["y"])) for p in csv.DictReader(src))
    limits = [(min(axis)-300, max(axis)+300) for axis in zip(*points)]
    osm = json.loads((data / "osm.json").read_bytes())
    world = json.loads((data / "runtime/world.json").read_bytes())
    out.mkdir(parents=True, exist_ok=True)
    with (out / "line-map.csv").open("w", newline="") as dst:
        write = csv.writer(dst, lineterminator="\n").writerow
        write(["kind", "id", "x_m", "y_m"])

        def add(kind, key, path):
            for axis, (lo, hi) in zip(zip(*path), limits):
                if max(axis) < lo or min(axis) > hi:
                    return
            for x, y in path:
                write([kind, key, round(x, 5), round(y, 5)])

        for i, line in enumerate(world["roads"]):
            add("road", i, [(x*.01, y*.01) for x, y in line])
        corners = [(1, 1), (-1, 1), (-1, -1), (1, -1), (1, 1)]
        for i, (east, south, w, h, angle) in enumerate(osm["B"]):
            s, c = math.sin(angle), math.cos(angle)
            add("house", i, [(south + (-s*w*u + c*h*v)/2, -east - (c*w*u + s*h*v)/2)
                             for u, v in corners])


if __name__ == "__main__":
    build(*map(Path, sys.argv[1:]))
