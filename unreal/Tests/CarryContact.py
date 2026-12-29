"""Check the two C++ WALK exports from unreal/. Coordinates are UE axes in mm."""
import argparse
from collections import Counter
import json
from pathlib import Path
import struct

import numpy as np
from scipy.spatial import cKDTree

from UtugSource import read_layer
from KasperBake import SECTIONS
from KasperSeatScan import _crossings, _gap, _regions
from KasperSpecsTest import _bounds


def _suit(v, tri):
    # Choose the dominant joint of the triangle, not its first vertex.
    w = np.zeros((len(v), 25))
    np.add.at(w, (np.arange(len(v))[:, None], v['joints']), v['weights'])
    j = w[tri].sum(1).argmax(1)
    names = np.full(len(tri), 'suit', dtype='U24')
    for i, side in enumerate(('back', 'thighs')):
        arm = 5+4*i
        names[j == arm] = side+'_upper'
        names[j == arm+1] = side+'_forearm'
        names[j == arm+2] = side+'_palm'
        names[np.isin(j, (arm+3, 21+i, 23+i))] = side+'_fingers'
    return names


def _grey(v, tri):
    p = v['p'].astype(float)*1000.
    names, _ = _regions(v, tri, p)
    # Bind-space labels survive the seated deformation and the actor transform.
    _, y, z = p[tri].mean(1).T
    names[(names == 'shirt') & (z < 0.)] = 'back'
    names[(names == 'hands') & (p[tri, 0].mean(1) < 0.)] = 'brace'
    names[(names == 'trousers') & (y > 500.)] = 'thighs'
    return names


def _load(data, poses, actor, prefix='after'):
    points, faces, labels = [], [], []
    start = 0
    body_checks = {}
    with (data/'runtime'/(actor+'.rig')).open('rb') as rig, \
            (poses/(prefix+'-'+actor+'.bin')).open('rb') as pose:
        if struct.unpack('<4sII', rig.read(12)) != (b'P35H', 2, len(SECTIONS)) or pose.read(4) != b'WALK':
            raise ValueError('Expected P35H v2 and a WALK capture')
        rig.seek(36)
        for name in SECTIONS:
            v, tri, _ = read_layer(rig)
            raw = np.fromfile(pose, '<f4', len(v)*6).reshape(len(v), 6)
            if not np.isfinite(raw).all() or tri.min() < 0 or tri.max() >= len(v):
                raise ValueError('Invalid capture or rig topology')
            if name == 'Glasses':
                continue  # Not rendered in the rehearsal.
            if name == 'Body':
                labels.append((_suit if actor == 'utug' else _grey)(v, tri))
                if actor == 'utug':
                    # Identify shoes in bind space, even on a raised or crossing foot.
                    sole = (v['colors'][:, 0] == 102) & (v['p'][:, 1] < .025)
                    body_checks['feet'] = [float(raw[sole & (v['p'][:, 0]*side > 0.), 2].min())*10.
                                           for side in (1, -1)]
                else:
                    xyz = raw[:, :3].astype(float)*10.
                    a, b, c = xyz[tri].transpose(1, 0, 2)
                    # P35H -> UE swaps handedness, keeping the original indices.
                    face = np.cross(c-a, b-a)
                    area2 = np.linalg.norm(face, axis=1)
                    face /= np.maximum(area2[:, None], 1.e-20)
                    facing = (face[:, None]*raw[tri, 3:]).sum(2)
                    body_checks = dict(self_crossings=len(_crossings(xyz, tri)),
                                       min_area_mm2=float(area2.min()/2.),
                                       min_corner_dot=float(facing.min()))
            else:
                labels.append(np.full(len(tri), name))
            points.append(raw[:, :3].astype(float)*10.)
            faces.append(tri+start)
            start += len(v)
        if pose.read(1) or rig.read(1):
            raise ValueError('Unexpected trailing data')
    return np.vstack(points), np.vstack(faces), np.concatenate(labels), body_checks


def _overlap(a, b):
    """Only pass faces with an overlapping box on the other actor to the SAT test."""
    ac, ar = _bounds(a)
    bc, br = _bounds(b)
    active = []
    for x, r, y, s in ((ac, ar, bc, br), (bc, br, ac, ar)):
        active.append(np.flatnonzero(((x+r >= (y-s).min(0)) & (x-r <= (y+s).max(0))).all(1)))
    i, j = active
    if not len(i) or not len(j):
        return i[:0], j[:0]
    # Bin both actors' box radii. A large jacket panel should not expand the
    # neighbourhood of every tiny triangle of hair.
    def bins(indices, radii):
        scale = np.ceil(np.log2(np.maximum(1., radii[indices].max(1))))
        for level in np.unique(scale):
            yield indices[scale == level], 2.**level

    left, right = np.zeros(len(a), bool), np.zeros(len(b), bool)
    for ia, ra in bins(i, ar):
        tree = cKDTree(ac[ia])
        for ib, rb in bins(j, br):
            pairs = tree.sparse_distance_matrix(cKDTree(bc[ib]), ra+rb, p=np.inf, output_type='coo_matrix')
            x, y = ia[pairs.row], ib[pairs.col]
            hit = (abs(ac[x]-bc[y]) <= ar[x]+br[y]).all(1)
            left[x[hit]] = True
            right[y[hit]] = True
    return np.flatnonzero(left), np.flatnonzero(right)


def _pairs(a, b):
    u, k = _overlap(a, b)
    if not len(u):
        return u, k
    points = np.vstack((a[u], b[k])).reshape(-1, 3)
    p, q = _crossings(points, np.arange(len(points)).reshape(-1, 3)).T
    both = (p < len(u)) & (q >= len(u))
    return u[p[both]], k[q[both]-len(u)]


def _contact(part, surfaces, target):
    distance = _gap(part, surfaces[target])
    nearest, gap = target, distance
    lo, hi = part.min((0, 1)), part.max((0, 1))
    for name, tris in surfaces.items():
        if name == target or not gap:
            continue
        # Prune surfaces outside the current upper bound, including distant
        # hair and facial details. Measure the final gap on whole triangles.
        near = ((tris.max(1) >= lo-gap) & (tris.min(1) <= hi+gap)).all(1)
        if near.any():
            candidate = _gap(part, tris[near])
            if candidate < gap:
                nearest, gap = name, candidate
    # Raising this patch by 0.1 mm must reduce its gap to the supported
    # fabric. Reject a hand touching the top of a thigh or shoulder.
    lifted = _gap(part+[0., 0., .1], surfaces[target])
    return dict(target_gap_mm=distance, nearest_mm=gap, nearest_region=str(nearest),
                gap_after_0_1_mm_lift=lifted)


def scan(data, poses, prefix='after'):
    up, uf, ul, shoes = _load(data, poses, 'utug', prefix)
    kp, kf, kl, body_checks = _load(data, poses, 'kasper', prefix)
    a, b = up[uf], kp[kf]
    p, q = _pairs(a, b)
    counts = Counter(x+'/'+y for x, y in zip(ul[p], kl[q]))
    surfaces = {name: b[kl == name] for name in np.unique(kl)}
    arms = {}
    for target in ('back', 'thighs'):
        arms[target] = {part: _contact(a[ul == target+'_'+part], surfaces, target)
                        for part in ('forearm', 'palm', 'fingers')}
    # Kasper's right hand braces against the jacket near the shoulder.
    # Count the fingers separately from potential elbow/chest contact.
    shoulder = _gap(b[kl == 'brace'], a[ul == 'thighs_upper'])
    return dict(visible_triangles=dict(utug=len(a), kasper=len(b)), crossings=len(p),
                hand_to_jacket_mm=shoulder, lowest_sole_mm=shoes['feet'], kasper_body=body_checks,
                by_region=dict(sorted(counts.items())), supports=arms)


def check(report, airborne=None):
    if report['crossings']:
        raise ValueError('Transverse intersections between the two characters')
    body = report['kasper_body']
    if body['self_crossings'] or body['min_area_mm2'] <= 0. or body['min_corner_dot'] <= 0.:
        raise ValueError('Self-intersection, degenerate face or reversed normal on Kasper')
    if not 0. < report['hand_to_jacket_mm'] <= 2.:
        raise ValueError('No shoulder contact for Kasper')
    for index, height in enumerate(report['lowest_sole_mm']):
        if index == airborne:
            if not 70. < height < 95.:
                raise ValueError('Missing mid-stride clearance')
        elif not abs(height) <= 1.:
            raise ValueError('Witness support foot off the stage')
    for target, patches in report['supports'].items():
        for name, measurement in patches.items():
            gap = measurement['target_gap_mm']
            if not (0. < gap <= 2. and measurement['nearest_region'] == target
                    and measurement['gap_after_0_1_mm_lift'] < gap):
                raise ValueError(f'{name} does not support {target} from below within 2 mm')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('data', type=Path)
    cli.add_argument('poses', type=Path)
    cli.add_argument('--check', action='store_true',
                     help='Require non-intersecting supports from below within 2 mm')
    args = cli.parse_args()
    result = scan(args.data, args.poses)
    print(json.dumps(result, indent=2, allow_nan=False))
    if args.check:
        check(result)
