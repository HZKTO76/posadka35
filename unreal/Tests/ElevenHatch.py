"""python3 unreal/Tests/ElevenHatch.py <stock> <style1> <style2>   (NumPy, SciPy)

Каждый каталог — самостоятельная выгрузка Coachwork для ВАЗ-2111.
Проверяем металл и стекло пятой двери против крыши, проёма и заднего бампера.
"""

import argparse
from pathlib import Path
import struct
import sys

import numpy as np
from scipy.spatial import cKDTree


# PosadkaPanels::Cut[10] в сантиметрах UE. Ось и угол проверяет также Panels.cpp.
PIVOT = np.array([-171., 0., 139.])
ANGLES = (0., .001, .005, .01, .02, .04, .06, .08, .12, .16, .20, .26, .34,
          .42, .50, .58, .66, .74, .82, .88, .96, 1.04, 1.11, 1.17, 1.23)


def sections(path, required):
    data = path.read_bytes()
    if len(data) < 12 or data[:8] != b"P35M\x01\x00\x00\x00":
        raise ValueError(f"{path.name}: expected P35M version 1")
    count, = struct.unpack_from("<I", data, 8)
    result = {}
    offset = 12
    for _ in range(count):
        if offset + 12 > len(data):
            raise ValueError(f"{path.name}: truncated section header")
        material, vertices, indices = struct.unpack_from("<III", data, offset)
        offset += 12
        end = offset + 36 * vertices + 4 * indices
        if indices % 3 or end > len(data):
            raise ValueError(f"{path.name}: malformed MI{material}")
        if material in required:
            if material in result or not vertices or not indices:
                raise ValueError(f"{path.name}: repeated or empty MI{material}")
            xyz = np.frombuffer(data, "<f4", 9 * vertices, offset).reshape(-1, 9)[:, :3]
            ids = np.frombuffer(data, "<u4", indices, offset + 36 * vertices)
            if ids.max() >= vertices or not np.isfinite(xyz).all():
                raise ValueError(f"{path.name}: invalid vertices or indices in MI{material}")
            tri = xyz[ids].reshape(-1, 3, 3).astype(float)
            normal = np.cross(tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0])
            if np.any(np.linalg.norm(normal, axis=1) < 1.e-10):
                raise ValueError(f"{path.name}: degenerate triangle in MI{material}")
            result[material] = tri
        offset = end
    if offset != len(data):
        raise ValueError(f"{path.name}: unexpected trailing bytes")
    if missing := set(required) - result.keys():
        raise ValueError(f"{path.name}: missing materials {sorted(missing)}")
    return result


def pierces(edge, face):
    """Пересечение внутренности грани открытым отрезком, без касания кромок."""
    direction = edge[:, 1] - edge[:, 0]
    delta = edge[:, 0] - face[:, 0]
    u, v = face[:, 1] - face[:, 0], face[:, 2] - face[:, 0]
    p, q = np.cross(direction, v), np.cross(delta, u)

    def dot(a, b):
        return np.einsum("ij,ij->i", a, b)

    det = dot(u, p)
    sign = np.sign(det)
    x, y, t = sign * dot(delta, p), sign * dot(direction, q), sign * dot(v, q)
    size = np.abs(det)
    eps = 1.e-9 * size
    return ((size > 1.e-12) & (x > eps) & (y > eps) & (x + y < size - eps)
            & (t > eps) & (t < size - eps))


class Surface:
    def __init__(self, groups):
        self.triangles = np.concatenate(list(groups.values()))
        self.bounds = []
        start = 0
        for name, triangles in groups.items():
            self.bounds.append((name, start, start + len(triangles)))
            start += len(triangles)
        self.lo = self.triangles.min(axis=1)
        self.hi = self.triangles.max(axis=1)
        self.tree = cKDTree((self.lo + self.hi) * .5)
        self.radius = (self.hi - self.lo).max() * .5

    def label(self, index):
        for name, start, end in self.bounds:
            if start <= index < end:
                return f"{name} triangle {index - start}"
        raise IndexError(index)

    def check(self, other, angle):
        # Радиус поиска охватывает оба ограничивающих параллелепипеда
        # даже для длинных треугольников. Затем отбрасываем разнесённые пары.
        pairs = self.tree.sparse_distance_matrix(
            other.tree, self.radius + other.radius, p=np.inf, output_type="ndarray")
        i, j = pairs["i"], pairs["j"]
        keep = np.all((self.lo[i] <= other.hi[j]) & (other.lo[j] <= self.hi[i]), axis=1)
        i, j = i[keep], j[keep]
        a, b = self.triangles[i], other.triangles[j]
        for source, target in ((a, b), (b, a)):
            for edge in ([0, 1], [1, 2], [2, 0]):
                hits = np.flatnonzero(pierces(source[:, edge], target))
                if len(hits):
                    k = hits[0]
                    pos = a[k].mean(axis=0).round(2)
                    raise ValueError(f"angle {angle:g} rad: {self.label(i[k])} crosses "
                                     f"{other.label(j[k])} near {pos} cm")


def check_export(folder):
    gate = sections(folder / "partner_14.p35", (21, 2))
    body = sections(folder / "partner_0.p35", (21, 2))
    bumper = sections(folder / "partner_3.p35", (21, 1))
    glass = gate[2].reshape(-1, 3)
    if not (glass[:, 0].min() < -195. and -175. < glass[:, 0].max() < -160.
            and glass[:, 2].max() > 135. and bumper[21][:, :, 0].min() < -210.):
        raise ValueError("expected VAZ-2111 rear glass and rear bumper in UE centimetres")
    fixed = Surface({f"{part} MI{m}": triangles
                     for part, mesh in (("body", body), ("bumper", bumper))
                     for m, triangles in mesh.items()})
    for angle in ANGLES:
        s, c = np.sin(angle), np.cos(angle)
        rotation = np.array([[c, 0., -s], [0., 1., 0.], [s, 0., c]])
        moving = Surface({f"hatch MI{m}": (triangles - PIVOT) @ rotation + PIVOT
                          for m, triangles in gate.items()})
        moving.check(fixed, angle)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folders", type=Path, nargs="+", help="Coachwork export directory")
    failed = False
    for folder in parser.parse_args().folders:
        try:
            check_export(folder)
        except (OSError, ValueError) as error:
            print(f"{folder}: {error}", file=sys.stderr)
            failed = True
        else:
            print(f"{folder}: hatch clear at {len(ANGLES)} angles (0 to 1.23 rad)")
    return int(failed)


if __name__ == "__main__":
    sys.exit(main())
