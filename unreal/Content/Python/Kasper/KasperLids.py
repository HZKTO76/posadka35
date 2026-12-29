"""Fit the margins of Kasper's eyelids around the original eye centres.

Call separately on the open head and on the result of KasperEyes.close_lids,
before attaching lashes. The closure correction measures the original
descent of each vertex and must precede the change to the aperture.
"""
import numpy as np

from KasperHead import _normals


def _fade(a, b, value):
    t = np.clip((value-a)/(b-a), 0., 1.)
    return t*t*(3.-2.*t)


def fit(head):
    """Return a separate head with unchanged UV, guides, weights and eye data."""
    ids = head['source_vertex']
    verts, first = np.unique(ids, return_index=True)
    if not np.array_equal(verts, np.arange(len(verts))):
        raise ValueError('Unknown Kasper head indexing')
    centres = np.asarray(head['eyes']['centers'], dtype='f8')
    if (centres.shape != (2, 3) or not np.isfinite(centres).all() or
            not centres[0, 0] > .024 or not centres[1, 0] < -.024):
        raise ValueError('Invalid Kasper eye centres')
    p = head['positions'][first].astype('f8')
    out = p.copy()
    for c, shift in zip(centres, (1.60, 1.15)):
        d = (p-c)*1000.
        x, y, z = d.T
        # Keep a single affine transform across the margin and its fine
        # folds. Fade out towards the bridge, brow and cheek in mm.
        r = np.linalg.norm(d, axis=1)
        w = (_fade(24., 16.5, abs(x))*_fade(14., 7.5, abs(y))*
             _fade(-2., 3., z)*_fade(24., 18.5, r))
        # Move each asymmetric opening towards the nose by its own arc
        # length on a nominal 15 mm radius. The optical axes stay fixed.
        yaw = -np.sign(c[0])*shift*w*.067
        t = d.copy()
        t[:, 0] = x*np.cos(yaw)+z*np.sin(yaw)
        t[:, 2] = z*np.cos(yaw)-x*np.sin(yaw)+.08*w
        # Raise the lower rim and partly hood the upper edge.
        t[:, 1] += (.60-.13*(y+2.))*w
        out[w > 0] = c+t[w > 0]*.001
    q = ids[head['triangles'].reshape(-1, 6)[:, [0, 1, 2, 5]]]
    touched = np.any(out != p, axis=1)
    dirty = np.zeros(len(p), dtype=bool)
    dirty[q[touched[q].any(1)]] = True
    normals = head['normals'].copy()
    normals[dirty[ids]] = _normals(out, q)[ids[dirty[ids]]]
    return dict(head, positions=out[ids].astype('f4'), normals=normals)
