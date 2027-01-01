"""№93. Опоры и колёса на штатной Читырке, по выгрузкам LegacyExport и SpotBrake."""
import csv
import math
import struct
import sys
from pathlib import Path

import numpy as np


def geometry(path):
    with path.open("rb") as f:
        magic, version, sections = struct.unpack("<4sII", f.read(12))
        assert (magic, version) == (b"P35M", 1)
        for _ in range(sections):
            _, nv, ni = struct.unpack("<III", f.read(12))
            vertices = np.fromfile(f, dtype=("<f4", 9), count=nv)[:, :3]
            triangles = np.fromfile(f, dtype="<u4", count=ni).reshape(-1, 3)
            yield vertices, triangles


def underside(body, x, y):
    # Отсекаем треугольники кузова по внешнему квадрату пятки 12,8 см.
    # На всей проекции проверяем отсутствие пробоя, в центре — сам контакт.
    p = body - [x, y, 0.]
    keep = ((p[:, :, :2].min(axis=1) <= 6.4) & (p[:, :, :2].max(axis=1) >= -6.4)).all(axis=1)
    low = center = math.inf
    for tri in p[keep]:
        for radius in (6.4, .001):
            poly = list(tri)
            for axis, sign in ((0, 1), (0, -1), (1, 1), (1, -1)):
                cut = []
                for a, b in zip(poly, poly[1:] + poly[:1]):
                    u, v = a[axis]*sign - radius, b[axis]*sign - radius
                    if u <= 0:
                        cut.append(a)
                    if (u <= 0) != (v <= 0):
                        cut.append(a + (b-a)*(u/(u-v)))
                poly = cut
            if poly:
                z = min(v[2] for v in poly)
                if radius > 1:
                    low = min(low, z)
                else:
                    center = min(center, z)
    return low, center


def main(data, out):
    rows = [list(map(float, s.split())) for s in (out/"scene/take.txt").read_text().splitlines()]
    assert len(rows) == 721*22
    poses = np.array([rows[i+6:i+15] for i in range(0, len(rows), 22)])
    assert (poses[:, :, 3] == -90).all() and (poses[:, 1:5] == poses[:, 5:]).all()
    lift = np.array([arm[2] for arm in rows[2::22]])
    # Поворот -90° вокруг Z в UE. Сначала сравниваем жёсткие детали в локальных осях.
    body = np.concatenate([v[tri] for v, tri in geometry(out/"car/spot_torp.p35")])
    body = body[:, :, [1, 0, 2]] * [1., -1., 1.] + [*poses[0, 0, :2], 0.]
    arms = np.concatenate([v for v, _ in geometry(out/"scene/part1.p35")])
    with (out/"brakes.csv").open(encoding="ascii") as f:
        gaps = {r["wheel"]: float(r["first_contact_cm"]) for r in csv.DictReader(f)}
    print("wheel,pad_x,pad_y,pad_gap_min_cm,pad_gap_final_cm,tyre_floor_cm,tyre_arch_min_cm")
    for i, side in enumerate(("fl", "fr", "rl", "rr"), 1):
        x, y = (573 if i % 2 else 707), (-136 if i < 3 else 6)
        pad = arms[(abs(arms[:, 0]-x) <= 6.41) & (abs(arms[:, 1]-y) <= 6.41)]
        low, center = underside(body, x, y)
        assert abs(low-center) < .001
        clearance = poses[:, 0, 2] + low - (lift + pad[:, 2].max())
        assert abs(clearance[:454]).max() < .001 and clearance.min() > -.001
        assert abs(clearance[-1]-.64) < .001
        key = f"torp_wheel_{side}"
        bottom = min(v[:, 2].min() for v, _ in geometry(data/f"meshes/{key}.p35"))
        ground = poses[:, i, 2] + bottom
        assert ground[:454].min() > .001 and abs(ground[454:]).max() < .001
        arch = gaps[key] + poses[:, 0, 2] - poses[-1, 0, 2] - (poses[:, i, 2] - poses[-1, i, 2])
        assert arch.min() > 7.
        print(f"{key},{x},{y},{clearance.min():.6f},{clearance[-1]:.6f},{ground.min():.6f},{arch.min():.5f}")


if __name__ == "__main__":
    main(*map(Path, sys.argv[1:]))
