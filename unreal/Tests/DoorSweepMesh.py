"""Check stock 2114 door sweep boxes in UE centimetres against baked P35M panels.

Pipe the C++ CSV to python Tests/DoorSweepMesh.py <panel directory> or
supply the CSV path as a second argument. Requires NumPy, no engine or Blender.
"""
import argparse
import csv
import math
from pathlib import Path
import struct
import sys

import numpy as np


HEADER = 'leaf,side,yaw,pin_x,pin_y,part,min_x,min_y,min_z,max_x,max_y,max_z'
VERTEX = np.dtype([('xyz', '<3f4'), ('other', 'V24')])  # Normal, UV, RGBA


def load_panel(path, front):
    """Include unreferenced vertices and both ends of triangles at the mirror root."""
    body, mirror = [], []
    with path.open('rb') as stream:
        magic, version, sections = struct.unpack('<4sII', stream.read(12))
        if magic != b'P35M' or version != 1 or not sections:
            raise ValueError(f'{path}: expected P35M v1')
        for _ in range(sections):
            _, count, n = struct.unpack('<3I', stream.read(12))
            xyz = np.fromfile(stream, VERTEX, count)['xyz'].astype(float)
            indices = np.fromfile(stream, '<u4', n)
            if (not n or n % 3 or len(indices) != n or indices.max() >= count
                    or len(xyz) != count or not np.isfinite(xyz).all()):
                raise ValueError(f'{path}: invalid vertex or index data')
            # Only the mirror protrudes beyond the belt line this high on the 2114.
            outer = front & (np.abs(xyz[:, 1]) > 82.2) & (xyz[:, 2] > 90.)
            body.append(xyz[~outer])
            if outer.any():
                faces = indices.reshape(-1, 3)
                attached = outer.copy()
                attached[faces[outer[faces].any(axis=1)]] = True
                mirror.append(xyz[attached])
        if stream.read(1) or front != bool(mirror):
            raise ValueError(f'{path}: unexpected trailing data or missing mirror')
    return [np.vstack(body)] + ([np.vstack(mirror)] if mirror else [])


def sweep(points, pin_x, pin_y, yaw):
    """Extrema over the continuous arc, including interior turning points."""
    angle = math.radians(yaw)
    c, s = math.cos(angle), math.sin(angle)
    start, end = sorted((0., angle))

    def axis(a, b, origin):
        # f(t) = origin + a*cos(t) + b*sin(t). For |t| <= pi each
        # stationary direction has a representative given by atan2.
        last = a*c + b*s
        radius = np.hypot(a, b)
        peak = np.arctan2(b, a)
        trough = np.arctan2(-b, -a)
        high = np.where((start <= peak) & (peak <= end), radius, np.maximum(a, last))
        low = np.where((start <= trough) & (trough <= end), -radius, np.minimum(a, last))
        return origin + low.min(), origin + high.max()

    x, y, z = points.T
    dx, dy = x-pin_x, y-pin_y
    return np.array([axis(dx, -dy, pin_x), axis(dy, dx, pin_y), (z.min(), z.max())]).T


def check(directory, stream):
    reader = csv.reader(stream)
    if next(reader, None) != HEADER.split(','):
        raise ValueError(f'Expected {HEADER}')
    parts = {i: load_panel(directory / f'torp_{i+2}.p35', i < 10) for i in range(8, 12)}
    seen = set()
    pins = {}
    for row in reader:
        leaf, side, yaw, px, py, part, *limits = map(float, row)
        key = (leaf, yaw, part)
        if (len(limits) != 6 or not np.isfinite([leaf, side, yaw, px, py, part, *limits]).all()
                or leaf not in parts or side != (-1 if leaf % 2 == 0 else 1)
                or not 0 <= -side*yaw <= 180 or part not in range(len(parts[leaf]))
                or pins.setdefault(leaf, (px, py)) != (px, py) or key in seen):
            raise ValueError(f'Invalid or duplicate sweep at line {reader.line_num}: {row}')
        seen.add(key)
        lower, upper = sweep(parts[leaf][int(part)], px, py, yaw)
        gaps = np.r_[lower - limits[:3], limits[3:] - upper]
        if gaps.min() < -1e-4:  # one micrometre of CSV round-off in cm
            column = HEADER.split(',')[6 + gaps.argmin()]
            raise ValueError(f'leaf={leaf:g}, yaw={yaw:g}, part={part:g}: '
                             f'{column} misses by {-gaps.min():.6f} cm')
    for leaf, sections in parts.items():
        angles = {a for i, a, _ in seen if i == leaf}
        if not any(angles) or any((leaf, a, k) not in seen
                                  for a in angles for k in range(len(sections))):
            raise ValueError(f'leaf={leaf}: missing sweep or mirror')
    print(f'PASS 2114: 4 doors, 2 mirrors, {len(seen)} continuous sweep boxes')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('panels', type=Path)
    cli.add_argument('csv', nargs='?', type=argparse.FileType('r', encoding='utf-8-sig'),
                     default=sys.stdin)
    args = cli.parse_args()
    check(args.panels, args.csv)
