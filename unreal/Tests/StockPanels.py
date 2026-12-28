"""Проверка 360 готовых панелей из Coachwork. Единицы длины — сантиметры UE.

Каждая пара каталогов <root>/<0..23> содержит 15 штатных P35M.
python3 unreal/Tests/StockPanels.py <до> <после> [--csv report.csv]
"""
import argparse
import csv
from contextlib import nullcontext
from pathlib import Path
import struct
import sys

import numpy as np

from FleetGlass import PAINT, SOURCE

VERTEX = np.dtype([("p", "<3f4"), ("n", "<3f4"), ("uv", "<2f4"), ("c", "4u1")])


def sections(path):
    data = path.read_bytes()
    if data[:8] != b"P35M\x01\0\0\0":
        raise ValueError(f"{path}: bad header")
    count, = struct.unpack_from("<I", data, 8)
    offset = 12
    for _ in range(count):
        material, nv, ni = struct.unpack_from("<III", data, offset)
        offset += 12
        v = np.frombuffer(data, VERTEX, nv, offset)
        offset += VERTEX.itemsize * nv
        f = np.frombuffer(data, "<u4", ni, offset).reshape(-1, 3)
        offset += 4 * ni
        if not len(f) or f.max() >= nv:
            raise ValueError(f"{path}: invalid indices")
        if not all(np.isfinite(v[key]).all() for key in ("p", "n", "uv")):
            raise ValueError(f"{path}: invalid attribute")
        if (np.einsum("ij,ij->i", v["n"], v["n"]) < 1.e-8).any():
            raise ValueError(f"{path}: missing normals")
        yield material, v, f
    if offset != len(data):
        raise ValueError(f"{path}: trailing data")


def seat(v, f):
    # Идентифицируем сечения по физическому профилю резины и среза
    # стекла. Проверяем именно новые грани, не внутренности каркаса.
    rough = -12. - v["uv"][:, 0]
    starts = np.flatnonzero((abs(rough - .73) < .001) & (v["c"][:, 0] == 2))
    rows = starts[starts+9 < len(v), None] + np.arange(10)
    profile = [.73, .58, .48, .43, .54, .68, .65, .25, .19, .28]
    rows = rows[(abs(rough[rows] - profile) < .001).all(1)]
    mask = np.zeros(len(v), bool)
    mask[rows] = True
    faces = f[mask[f].all(1)]
    tri = v["p"][faces]
    cross = np.cross(tri[:, 1]-tri[:, 0], tri[:, 2]-tri[:, 0])
    area = np.linalg.norm(cross, axis=1)
    winding = np.einsum("ij,ij->i", cross, v["n"][faces].sum(1))
    if (area < 1.e-6).any() or (winding >= 0).any():
        raise ValueError("degenerate or inverted glass seat")
    return len(faces)


def check(before, after, model):
    old_count = new_count = slots = press = glazing = mould = lamps = 0
    for panel in range(15):
        name = Path(str(model)) / f"{SOURCE[model]}_{panel}.p35"
        old, new = (list(sections(folder/name)) for folder in (before, after))
        if [s[0] for s in old] != [s[0] for s in new]:
            raise ValueError(f"{name}: material slots changed")
        slots += len(new)
        has_lens = any(m == 5 for m, _, _ in new)
        has_window = any(m == 2 for m, _, _ in new)
        rim = 0
        for (_, a, ta), (material, b, tb) in zip(old, new):
            old_count += len(ta)
            new_count += len(tb)
            if material in PAINT:
                if not np.array_equal(a["c"], b["c"][:len(a)]) or not np.array_equal(a["uv"], b["uv"][:len(a)]):
                    raise ValueError(f"{name}: paint mask or UV changed")
                press += np.count_nonzero(np.linalg.norm(a["p"]-b["p"][:len(a)], axis=1) > .1)
            if material == 2:
                if not all(np.array_equal(a[k], b[k]) for k in ("p", "uv", "c")) or not np.array_equal(ta, tb):
                    raise ValueError(f"{name}: glass contour or print moved")
                glazing += np.count_nonzero(np.linalg.norm(a["n"]-b["n"], axis=1) > 1.e-5)
            if material == 3 and model in (2, 12, 13) and panel in (5, 6):
                # У 2108, 2109 и 21099 вместо прямоугольника теперь выпуклая
                # лампа H4. Ось света и габариты контролируем на каждой стороне.
                width, height = np.ptp(b["p"][:, 1:], axis=0)
                dy, dz = np.abs(b["p"][:, 1:].mean(0) - a["p"][:, 1:].mean(0))
                if not (3.5 < width < 4.4 and 3.5 < height < 4.4 and
                        max(dy, dz) < .18 and b["n"][:, 0].min() > .5):
                    raise ValueError(f"{name}: H4 emitter profile")
                lamps += len(tb) - len(ta)
            elif material in (3, 4, 5) and (not np.array_equal(a, b) or not np.array_equal(ta, tb)):
                raise ValueError(f"{name}: lamp emitter or cover changed")
            if material == 1:
                added = seat(b, tb)
                rim += added
                if has_lens:
                    lamps += len(tb)-len(ta)-added
        if has_window and not rim:
            raise ValueError(f"{name}: missing glass seat")
        mould += rim
    if min(press, glazing, mould, lamps) <= 0:
        raise ValueError(f"{model}: missing stock detail {press,glazing,mould,lamps}")
    return dict(model=model, before=old_count, after=new_count, slots=slots,
                paint_moved_over_1mm=press, glass_normals=glazing, seal_triangles=mould, optics_triangles=lamps)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("before", type=Path)
    parser.add_argument("after", type=Path)
    parser.add_argument("--csv", type=Path)
    args = parser.parse_args()
    result = [check(args.before, args.after, i) for i in range(len(SOURCE))]
    with args.csv.open("w", encoding="utf8", newline="") if args.csv else nullcontext(sys.stdout) as stream:
        writer = csv.DictWriter(stream, fieldnames=list(result[0]))
        writer.writeheader()
        writer.writerows(result)


if __name__ == "__main__":
    main()
