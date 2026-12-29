"""Seat the sock tubes and the split trouser cuffs around Kasper's own shoes.

Run on the posed, refined body. Coordinates in metres, Y up, Z forward.
No vertex is removed, reindexed or welded across a material boundary.
"""
import numpy as np


def _fade(a, b, x):
    t = np.clip((x-a)/(b-a), 0., 1.)
    return t*t*(3.-2.*t)


def fit(body):
    p = body['positions']
    tri, kind = body['triangles'], body['kind']
    u, v = body['uv'].T
    # The two sock islands share material 2 with the two complete shoes.
    socks = (kind == 2) & (u > .950) & (v > .359)
    if socks.sum() != 308 or (socks[tri].any(1) != socks[tri].all(1)).any():
        raise ValueError('Unknown Kasper sock seams')

    q = p.copy()
    x, y, z = p.astype('f8').T
    # The opening is centred about 4 mm medial to the ankle bind axis.
    # Taper the knitted lower edge just inside the inner shoe wall.
    t = _fade(.151, .085, y)*socks
    q[:, 0] -= t*np.sign(x)*(.004+.10*(abs(x)-.097))
    q[:, 2] -= t*(.18*z+.001)
    # Let each hem gather above the high heel counter and tongue. The sides
    # dip over the ankle, retaining the original asymmetric fold directions.
    heel = .0195*_fade(.010, -.057, z)
    tongue = .0085*_fade(0., .065, z)
    q[:, 1] += (heel+tongue)*_fade(.200, .100, y)*(kind == 1)

    # Preserve normals on untouched faces. Sum only over original UV seams
    # with matching positions, normals and material.
    old = body['normals']
    normal = old.copy()
    _, weld = np.unique(np.column_stack((kind, p, old)), axis=0, return_inverse=True)
    weld = weld.ravel()
    touched = (p != q).any(1)[tri].any(1)
    active = np.isin(weld, weld[tri[touched]])
    faces = tri[active[tri].any(1)]
    a, b, c = q[faces].astype('f8').transpose(1, 0, 2)
    accum = np.zeros_like(q, dtype='f8')
    np.add.at(accum, weld[faces].ravel(), np.repeat(np.cross(b-a, c-a), 3, axis=0))
    values = accum[weld[active]]
    length = np.linalg.norm(values, axis=1)
    if not np.all(length > 1.e-12):
        raise ValueError('Invalid ankle normals')
    normal[active] = values/length[:, None]
    return dict(body, positions=q, normals=normal)
