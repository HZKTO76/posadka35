"""Inspect garment crossings and leg clearance over the sampled carry (UE mm)."""
import argparse
import csv
import json
from pathlib import Path
import struct

import numpy as np
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components
from scipy.spatial import cKDTree

from CarryContact import _pairs
from KasperSeatScan import _crossings
from UtugSource import read_layer
from KasperBake import SECTIONS


def _parts(vertices, faces):
    # The jacket and trousers share a material. Weld UV splits in bind space
    # and classify whole connected garments, including the waistband and cuffs.
    _, weld = np.unique(vertices['p'], axis=0, return_inverse=True)
    ids = weld.ravel()[faces]
    edges = coo_matrix((np.ones(ids.size), (ids.ravel(), np.roll(ids, 1, axis=1).ravel())))
    _, groups = connected_components(edges, directed=False)
    parts = np.full(len(faces), 'other', dtype='U12')
    components = groups[ids[:, 0]]
    for region in np.unique(components):
        mask = components == region
        section = vertices[faces[mask]]
        low, high = section['p'][:, :, 1].min(), section['p'][:, :, 1].max()
        if (section['colors'][:, :, 0] == 230).all():
            if low < .15 and high > .9:
                parts[mask] = 'trousers'
            elif low < .9 and high > 1.4:
                parts[mask] = 'jacket'
        elif high < .3 and (section['colors'][:, :, 0] == 102).all():
            parts[mask] = 'shoe' if low < .01 else 'sock'
    if not {'trousers', 'jacket', 'shoe', 'sock'}.issubset(parts):
        raise ValueError('Expected the suited Utug rig')
    return parts


class _Rig:
    def __init__(self, data, actor):
        with (data/'runtime'/(actor+'.rig')).open('rb') as stream:
            if struct.unpack('<4sII', stream.read(12)) != (b'P35H', 2, len(SECTIONS)):
                raise ValueError('Expected P35H v2')
            stream.seek(36)
            self.count = 0
            layers = []
            for section in SECTIONS:
                vertices, faces, _ = read_layer(stream)
                if section == 'Body':
                    self.body_count = len(vertices)
                    self.body_faces = len(faces)
                if section == 'Body' and actor == 'utug':
                    self.parts = _parts(vertices, faces)
                    self.y = vertices['p'][faces, 1].mean(1)
                if section != 'Glasses':
                    layers.append(faces+self.count)
                self.count += len(vertices)
            self.faces = np.vstack(layers)
            if actor == 'utug':
                other = len(self.faces)-len(self.parts)
                self.parts = np.pad(self.parts, (0, other), constant_values='other')
                self.y = np.pad(self.y, (0, other))
                self.legs = np.isin(self.parts, ('trousers', 'shoe', 'sock'))

    def read(self, file):
        with file.open('rb') as stream:
            if stream.read(4) != b'WALK':
                raise ValueError(f'Invalid WALK header in {file}')
            raw = np.fromfile(stream, '<f4', self.count*6).reshape(self.count, 6)
            if stream.read(1) or not np.isfinite(raw).all():
                raise ValueError(f'Invalid WALK capture in {file}')
            return raw[:, :3].astype(float)*10.


def _near(points, faces, low, high):
    # Keep all triangles whose boxes could overlap, including triangles
    # spanning the entire interval with all three vertices outside it.
    outside = np.zeros(len(points), np.uint8)
    for axis in range(3):
        outside |= (points[:, axis] < low[axis]).astype(np.uint8) << axis
        outside |= (points[:, axis] > high[axis]).astype(np.uint8) << (3+axis)
    i, j, k = faces.T
    return np.flatnonzero((outside[i] & outside[j] & outside[k]) == 0)


def _self(rig, points, indices):
    pairs = indices[_crossings(points, rig.faces[indices])]
    pairs = pairs[rig.legs[pairs].any(1)]
    regions = rig.parts[pairs]
    both = (regions == 'trousers').all(1)
    knees = rig.y[pairs].mean(1) < .70
    report = dict(knee=both & knees, seat=both & ~knees)
    for name in ('jacket', 'shoe', 'sock'):
        report[name] = (regions == 'trousers').any(1) & (regions == name).any(1)
    report['other'] = ~np.any(list(report.values()), axis=0)
    return {name: set(map(tuple, pairs[mask])) for name, mask in report.items()}


def _margin(a, b, maximum):
    # A conservative lower bound, not an estimate of the actual distance.
    # Every triangle is inside its centroid sphere. All discarded triangles
    # are at least maximum mm from the bounding box of the legs.
    if not len(b):
        return maximum
    ca, cb = a.mean(1), b.mean(1)
    ra = np.linalg.norm(a-ca[:, None], axis=2).max(1)
    rb = np.linalg.norm(b-cb[:, None], axis=2).max()
    distances, _ = cKDTree(cb).query(ca, distance_upper_bound=maximum+ra.max()+rb)
    return min(maximum, max(0., float((distances-ra-rb).min())))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data', type=Path)
    parser.add_argument('frames', type=Path, help='000..108 pairs of WALK captures at 24 Hz')
    parser.add_argument('--csv', type=Path)
    parser.add_argument('--check-suit', action='store_true', help='Require clear trousers, shoes and socks')
    parser.add_argument('--reference', type=Path, help='Static Utug WALK baseline, default frame 108')
    args = parser.parse_args()
    u, k = _Rig(args.data, 'utug'), _Rig(args.data, 'kasper')
    ref = u.read(args.reference or args.frames/'108-utug.bin')
    baseline = _self(u, ref, np.arange(len(u.faces)))
    rows = []
    for frame in range(109):
        a = u.read(args.frames/f'{frame:03d}-utug.bin')
        b = k.read(args.frames/f'{frame:03d}-kasper.bin')
        legs = a[u.faces[u.legs]]
        low, high = legs.min((0, 1)), legs.max((0, 1))
        others = _near(b, k.faces, low-100., high+100.)
        passenger = b[k.faces[others]]
        hits = len(_pairs(legs, passenger)[0]) if len(others) else 0
        margin = _margin(legs, passenger, 100.)
        row = dict(frame=frame, seconds=round(frame/24., 6), kasper=hits, lower_mm=margin)
        cloth = _self(u, a, _near(a, u.faces, low, high))
        for name, pairs in cloth.items():
            row[name] = len(pairs)
            row[name+'_new'] = len(pairs-baseline[name])
        rows.append(row)
    if args.csv:
        with args.csv.open('w', newline='', encoding='utf-8') as out:
            writer = csv.DictWriter(out, fieldnames=rows[0], lineterminator='\n')
            writer.writeheader()
            writer.writerows(rows)
    report = dict(samples=len(rows), hz=24, duration_s=4.5,
                  baseline={name: len(pairs) for name, pairs in baseline.items()},
                  min_clearance_lower_bound_mm=min(row['lower_mm'] for row in rows))
    for name in ('kasper', *baseline):
        peak = max(rows, key=lambda row: row[name])
        report[name] = dict(peak_pairs=peak[name], first_peak_frame=peak['frame'],
                            affected_frames=sum(bool(row[name]) for row in rows))
        if name in baseline:
            report[name]['peak_new_pairs'] = max(row[name+'_new'] for row in rows)
    print(json.dumps(report, sort_keys=True, indent=2))
    if report['kasper']['peak_pairs']:
        raise SystemExit('Utug legs crossed Kasper')
    if args.check_suit and any(report[name]['peak_pairs'] for name in baseline):
        raise SystemExit('Garment crossing during carry')


if __name__ == '__main__':
    main()
