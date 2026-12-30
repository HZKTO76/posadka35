"""Direct visibility between the two P35M shells on the flat C++ test course."""
import argparse
import csv
import struct
from pathlib import Path

import numpy as np


def rotate(points, yaw):
    c, s = np.cos(yaw), np.sin(yaw)
    x, y, z = points.T
    return np.column_stack((c*x - s*y, s*x + c*y, z))


def shells(panels, taxi):
    for panel in range(15):
        with (panels / f"torp_{panel}.p35").open("rb") as stream:
            tag, version, sections = struct.unpack("<4sII", stream.read(12))
            assert tag == b"P35M" and version == 1
            for _ in range(sections):
                material, nv, ni = struct.unpack("<III", stream.read(12))
                vertices = np.fromfile(stream, "<f4", nv*9).reshape(nv, 9)
                indices = np.fromfile(stream, "<u4", ni).reshape(ni//3, 3)
                # The endpoint lies on the number plate itself.
                if not (taxi and panel == 2 and material == 18):
                    yield material, vertices[indices, :3]


def trace(panels, taxi, origins, ends):
    rays, index = np.unique(np.hstack((origins, ends)), axis=0, return_inverse=True)
    start, direction = rays[:, :3], rays[:, 3:] - rays[:, :3]
    # Both sets of segments run from the corresponding body out through +X.
    assert (direction[:, 0] > 0).all() and start[:, 0].max() < 219 < rays[:, 3].min()
    far = start + direction * ((219 - start[:, 0]) / direction[:, 0])[:, None]
    low = np.minimum(start, far).min(axis=0) - .001
    high = np.maximum(start, far).max(axis=0) + .001
    hits = np.zeros((len(rays), 2), dtype=int)
    for material, faces in shells(panels, taxi):
        if not len(faces):
            continue
        assert faces[:, :, 0].max() < 219
        keep = ((faces.max(axis=1) >= low) & (faces.min(axis=1) <= high)).all(axis=1)
        if not keep.any():
            continue
        a, b, c = faces[keep].astype(float).transpose(1, 0, 2)
        ab, ac = b - a, c - a
        dot = lambda x, y: np.sum(x*y, axis=-1)
        for i in range(0, len(rays), 128):
            v = direction[i:i+128, None, :]
            offset = start[i:i+128, None, :] - a
            h = np.cross(v, ac)
            det = dot(ab, h)
            det[np.abs(det) < 1e-12] = np.nan
            q = np.cross(offset, ab)
            u, w, depth = dot(offset, h)/det, dot(v, q)/det, dot(ac, q)/det
            hit = (u >= 0) & (w >= 0) & (u+w <= 1) & (depth >= 0) & (depth <= 1)
            hits[i:i+128, int(material != 2)] += hit.sum(axis=1)
    counts = hits[index.ravel()]
    print("taxi" if taxi else "player", len(origins), "rays,", len(rays), "unique, glass / solid", counts.sum(axis=0))
    return counts


def check(directory, panels):
    rows = []
    for name, total in (("StationRun", 720), ("StationTraffic", 192)):
        with (directory / f"{name}-physical.csv").open() as handle:
            batch = list(csv.DictReader(handle))
        assert len(batch) == total
        rows.extend(r for r in batch if r["caught"] == "1")
    assert len(rows) == 840 and all(r["plate"] == "1" and float(r["lift"]) == 1 for r in rows)
    def column(name):
        return np.array([float(row[name]) for row in rows])
    player, taxi = column("player_yaw"), column("taxi_yaw")
    lens = np.column_stack([column(f"lens_{axis}_cm") for axis in "xyz"])
    delta = np.column_stack([100*(column("taxi_"+k) - column("player_"+k)) for k in "xy"]
                            + [np.zeros(len(rows))])
    eye = rotate(rotate(lens, player) - delta, -taxi)
    targets, numbers = [], []
    for y, z in [(0, 0), (-23, -4), (-23, 4), (23, -4), (23, 4)]:
        plate = np.tile([215., y, 41.9 + z], (len(rows), 1))
        targets.append(rotate(delta + rotate(plate, taxi), -player))
        numbers.append(plate)
    own = trace(panels, False, np.tile(lens, (5, 1)), np.vstack(targets))
    other = trace(panels, True, np.vstack(numbers), np.tile(eye, (5, 1)))
    assert (own[:, 0] == 1).all() and not own[:, 1].any() and not other.any()


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("results", type=Path)
    parser.add_argument("panels", type=Path)
    args = parser.parse_args()
    check(args.results, args.panels)
