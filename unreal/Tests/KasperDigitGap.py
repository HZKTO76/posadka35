"""Minimum surface gaps on the free digits of Kasper's standing Body, in mm."""
from pathlib import Path

import numpy as np

from KasperBody import decode


def _axes(a, b):
    # For convex triangles a closest pair lies on a face, on two edge
    # interiors, or at a vertex and the opposite (possibly clamped) edge.
    # Include the last case even for parallel edges and coplanar triangles.
    u, v = np.roll(a, -1, 1)-a, np.roll(b, -1, 1)-b
    yield np.cross(u[:, 0], u[:, 1])
    yield np.cross(v[:, 0], v[:, 1])
    for i in range(3):
        for j in range(3):
            yield np.cross(u[:, i], v[:, j])
    for start, edge, target in ((a, u, b), (b, v, a)):
        for i in range(3):
            e = edge[:, i]
            den = (e*e).sum(1)
            for j in range(3):
                delta = target[:, j]-start[:, i]
                t = ((delta*e).sum(1)/den).clip(0., 1.)
                yield delta-t[:, None]*e


def _distance(a, b):
    # Rank triangle pairs by a lower bound, then stop only when no
    # untested pair can beat the current exact surface distance.
    lo = np.maximum(a.min(1)[:, None]-b.max(1), b.min(1)-a.max(1)[:, None])
    bound = np.sum(np.maximum(lo, 0.)**2, axis=2).ravel()
    order = np.argsort(bound)
    best = np.inf
    for offset in range(0, len(order), 128):
        batch = order[offset:offset+128]
        if bound[batch[0]] >= best*best:
            break
        x, y = a[batch//len(b)], b[batch % len(b)]
        gap = np.zeros(len(batch))
        for axis in _axes(x, y):
            axis /= np.maximum(np.linalg.norm(axis, axis=1)[:, None], 1.e-14)
            px = np.einsum('ijk,ik->ij', x, axis)
            py = np.einsum('ijk,ik->ij', y, axis)
            gap = np.maximum(gap, np.maximum(px.min(1)-py.max(1), py.min(1)-px.max(1)))
        best = min(best, float(gap.min()))
    return best


def _groups(raw, side):
    # Classify only in the original unposed mesh. The finger rays share
    # bones, and the two hands differ by 2.375 mm in the original Y.
    x, y, z = np.rint(raw['positions'].astype(float).T*8000.)/8.
    if side < 0:
        y -= 2.375
    skin = (raw['kind'] == 0) & (side*x > 0.)
    # The web at the little finger sits farther up the hand. Retain
    # the last separate facets of each pair in the 1/8 mm source grid,
    # stopping before the shared web would give a trivial zero distance.
    limit = np.select((z < -12., z < 13.), (726.25, 714.375), default=713.)
    choose = skin & (y <= limit)
    xyz, weld = np.unique(raw['positions'][choose], axis=0, return_inverse=True)
    local = np.full(len(x), -1)
    local[choose] = weld.ravel()
    tri = raw['triangles']
    faces = local[tri[choose[tri].all(1)]]
    label = np.arange(len(xyz))
    while True:
        prev = label.copy()
        np.minimum.at(label, faces, label[faces].min(1)[:, None])
        label = label[label]
        if np.array_equal(label, prev):
            break
    order = sorted(np.unique(label[faces]), key=lambda i: xyz[label == i, 2].mean())
    if len(order) != 4:
        raise ValueError('Expected four free finger rays')
    groups = [choose & (label[local] == i) for i in order]
    thumb = 23 if side > 0 else 24
    mass = np.where(raw['joints'] == thumb, raw['weights'], 0).sum(1)
    # The pad is the distal portion of the branch attached exclusively
    # to the thumb joint. Include the proximal index up to its knuckle
    # opposite the pad, while excluding the shared skin of the web.
    cap = mass == 255
    pad = cap & ((abs(x)+y) < (abs(x[cap])+y[cap]).min()+46.)
    index = groups[-1] | (skin & (mass == 0) & (y < 737.) & (z > 22.))
    return groups, pad, index


def measure(p, triangles):
    """Accept the full posed Body in source axes and mm. Right is negative X."""
    raw = decode(Path(__file__).resolve().parents[2]/'ppl'/'kasper.json')
    p = np.asarray(p, float)
    tri = np.asarray(triangles)
    if p.ndim != 2 or p.shape[1] != 3 or len(p) < len(raw['positions']) or not np.isfinite(p).all():
        raise ValueError('Invalid Body points')
    if tri.ndim != 2 or tri.shape[1] != 3 or tri.min() < 0 or tri.max() >= len(p):
        raise ValueError('Invalid Body faces')
    tri = tri[tri.max(1) < len(raw['positions'])]

    def surface(mask):
        f = tri[mask[tri].all(1)]
        source = raw['triangles']
        original = source[mask[source].all(1)]
        if not len(f) or not np.array_equal(f, original):
            raise ValueError('Unexpected digit topology')
        points = p[f]
        a, b, c = points.transpose(1, 0, 2)
        if (np.linalg.norm(np.cross(b-a, c-a), axis=1) < 1.e-10).any():
            raise ValueError('Collapsed digit triangle')
        return points

    result = {}
    for side, name in ((-1, 'right'), (1, 'left')):
        groups, pad, index = _groups(raw, side)
        fingers = list(map(surface, groups))
        data = {}
        for i, pair in enumerate(('little_ring_mm', 'ring_middle_mm', 'middle_index_mm')):
            data[pair] = _distance(fingers[i], fingers[i+1])
        data['thumb_index_mm'] = _distance(surface(pad), surface(index))
        result[name] = data
    return result
