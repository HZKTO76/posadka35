"""Из unreal/ после check_partial_contact.sh — python3 -B Tests/StampCross.py Saved/Partial.XXXXXX --check > Saved/stamp.csv

38 поз с поворотами нормалей в PR43 и по два соседних шага с каждой стороны.
Два слоя одной шины MI_1 проверяются на треугольниках после CPU TYRE_CONTACT.
"""
import argparse
import csv
import ctypes
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

import numpy as np
from scipy.sparse import csr_matrix
from scipy.sparse.csgraph import connected_components
from TornContact import PROFILES, seated, tread_mask
from TyreFootprint import normals
from TyreSurface import mesh, offset

KEYS = 'id side wet camber tick'.split()


def poses(folder):
    with (folder/'poses.csv').open() as stream:
        return {tuple(int(row[k]) for k in KEYS): {k: float(v) for k, v in row.items()}
                for row in csv.DictReader(stream)}


def cases():
    selected = {(model, side, wet, camber, tick)
                for model in (3, 17) for side in (-1, 1) for wet in (0, 1)
                for camber in (0, 10, 20) for tick in ((10, 17) if model == 3 else (10,))}
    return selected | {(3, 1, 0, 20, 238), (17, 1, 1, 10, 192)}


class Tyre:
    def __init__(self, root, model, side):
        path = root/f"stock_{PROFILES[model]}_tyre_{'r' if side > 0 else 'l'}.p35"
        vertices, faces = mesh(path)
        raw = path.read_bytes()
        if struct.unpack_from('<I', raw, 12)[0] != 1:
            raise ValueError("MI_1 expected")
        self.side = side
        self.points, ids = np.unique(vertices[:, :3], axis=0, return_inverse=True)
        ids = ids.reshape(-1)
        self.faces = ids[faces]
        self.lugs = tread_mask(vertices, faces, ids) if model == 17 else None
        self.valid = np.linalg.norm(normals(self.points, self.faces), axis=1) > 1.e-6

        # Сопоставляем UV-швы по точному XYZ. Основа образует связную
        # оболочку. Объёмный оттиск входит в неё основанием штриха.
        a, b, c = self.faces.T
        edges = np.r_[a, b, c], np.r_[b, c, a]
        graph = csr_matrix((np.ones(len(edges[0])), edges), shape=(len(self.points),)*2)
        _, component = connected_components(graph, directed=False)
        self.labels = component[a]
        shell = self.labels == np.argmax(np.bincount(self.labels))
        alpha = np.frombuffer(raw, np.uint8, len(vertices)*36, offset=24)[35::36]
        rubber = (alpha[faces] == 255).all(1)
        p = self.points[self.faces]
        depth = (p[:, :, 1]*side).min(1)
        radius = np.hypot(p[:, :, 0], p[:, :, 2]).max(1)
        u = vertices[faces, 6]
        # Только два профиля с закраиной 19,1 см до масштабирования. Радиус исключает отдельные шашки MT.
        self.prints = (~shell & rubber & (depth > 8.) & (radius < 26.18)
                       & (u.min(1) >= -12.7901) & (u.max(1) <= -12.5999))
        self.base = shell & rubber & (depth > 5.)
        # Парные скосы Самары используют меньше граней. У полной и
        # частичной прорезей проверяем также число отдельных оттисков.
        paired = (model == 3 and self.prints.sum() >= 3700 and
                  len(np.unique(self.labels[self.prints])) >= 281)
        if self.base.sum() < 7000 or (self.prints.sum() < 4000 and not paired):
            raise ValueError("incomplete stamp or shell")

    def deform(self, row):
        scale = np.array([row['scale'], row['width'], row['scale']])
        n = scale*np.array([row['nx'], row['axis'], row['nz']])
        down = -n[[0, 2]]/np.linalg.norm(n[[0, 2]])
        p = self.points
        q = p+offset(p, row['drop'], row['tear'], 0., self.side, row['flange'], down, True,
                     row['shift'], row['angle'], row['arc'],heel=True)
        v = seated(p, q, n, row['height'], row['drop'], row['flange'],
                   self.side, row['weight'], lugs=self.lugs, heel=True, tear=row["tear"])
        return p*scale, v*scale

    def contact(self, scan, points):
        if not np.isfinite(points).all():
            raise ValueError("invalid pose")
        base = np.ascontiguousarray(points[self.faces[self.base]], dtype=np.float64)
        stamps = np.ascontiguousarray(points[self.faces[self.prints]], dtype=np.float64)
        flags = np.zeros(len(stamps), np.uint32)
        height = np.empty((len(stamps), 2), np.float64)
        scan(base.ctypes.data, len(base), stamps.ctypes.data, len(stamps),
             self.side, flags.ctypes.data, height.ctypes.data)
        return flags, height


def run(root, scan):
    rows = poses(root)
    chosen = cases()
    watch = sorted({(*k[:4], k[-1]+delta) for k in chosen for delta in range(-2, 3)})
    if len(chosen) != 38 or len(watch) != 190:
        raise ValueError("unexpected watch list")
    for model in (3, 17):
        for side in (-1, 1):
            tyre = Tyre(root, model, side)
            rest = None
            for k in watch:
                if k[:2] != (model, side):
                    continue
                p, v = tyre.deform(rows[k])
                if rest is None:
                    rest, initial = tyre.contact(scan, p)
                    reference = normals(p, tyre.faces)
                flags, final = tyre.contact(scan, v)
                turns = tyre.valid & ((reference*normals(v, tyre.faces)).sum(1) < 0.)
                touched = (flags & 1) != 0
                through = (flags & 2) != 0
                new = through & ((rest & 2) == 0)
                raised = new & (initial[:, 0] > 1.e-6) & np.isfinite(initial[:, 0])
                buried = new & (initial[:, 1] < -1.e-6) & np.isfinite(initial[:, 1])
                # Выход скрытой фаски наружу и погружение внешней под
                # поверхность считаем раздельно. Глубина вдоль оси в мм.
                low = -min(0., final[raised, 0].min(initial=0.))
                high = final[buried, 1].max(initial=0.)
                yield [*k, int(k in chosen), turns.sum(), (touched & ~through).sum(),
                       (through & ~new).sum(), raised.sum(), buried.sum(),
                       (new & ~(raised | buried)).sum(), (through & ((flags & 4) == 0)).sum(), low, high]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    parser.add_argument("--check", action="store_true", help="enforce bounds on the revised rings")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        library = Path(tmp)/"StampCross.so"
        subprocess.run([os.getenv("CXX", "g++"), "-std=c++20", "-O3", "-ITests",
                        "-Wall", "-Wextra", "-Wshadow", "-Werror", "-pedantic", "-shared",
                        "-fPIC", str(Path(__file__).with_suffix(".cpp")), "-o", str(library)], check=True)
        scan = ctypes.CDLL(str(library)).StampCross
        ptr, count = ctypes.c_void_p, ctypes.c_int
        scan.argtypes = [ptr, count, ptr, count, count, ptr, ptr]
        scan.restype = None
        rows = list(run(args.folder, scan))
    out = csv.writer(sys.stdout, lineterminator='\n')
    out.writerow(KEYS+'target turns touching existing entering emerging unclear unconfirmed in_mm out_mm'.split())
    out.writerows(rows)
    for target, limit, depth in ((1, 44, .067), (0, 210, .134)):
        subset = np.array([r for r in rows if r[5] == target])
        total = subset.sum(0)
        maximum = subset.max(0)
        print(f"{len(subset)} poses, turns {int(total[6])}, entering {int(total[9])} "
              f"{maximum[13]:.6f} mm, emerging {int(total[10])} {maximum[14]:.6f} mm", file=sys.stderr)
        if args.check and (total[6] or total[9] > limit or total[11] or total[12]
                           or maximum[13] > depth or maximum[14] > .114):
            raise ValueError("stamp contact regression")


if __name__ == '__main__':
    main()
