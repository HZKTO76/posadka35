"""Shape the upper lid over the cornea in the relaxed Kasper portrait."""
import numpy as np

import KasperExpression
from KasperHead import _normals
from KasperCloth import _smooth as ease


def fit(opened, closed):
    """Slide the margin over the eyeball, preserving the authored blink seal."""
    ids = opened['source_vertex']
    first = np.unique(ids, return_index=True)[1]
    quads = ids[opened['triangles'].reshape(-1, 6)[:, [0, 1, 2, 5]]]
    old = opened['positions'][first].astype(float)*1000.
    xyz = old.copy()
    for side, centre in enumerate(opened['eyes']['centers'].astype(float)*1000.):
        x, y, z = (old-centre).T
        # Slightly nasal apex. Let the crease roll up with the lid,
        # fading out before the brow, inner corner and outer canthus.
        out = x*np.sign(centre[0])
        span = np.maximum(0., 1.-((out+.55)/11.2)**2)**2
        patch = ease(-2., .6, y)*ease(7., 2.1, y)
        patch *= ease(4., 11., z)*ease(19., 15., z)
        angle = (1.19-.10*side)*span*patch/14.8
        c, s = np.cos(angle)-1., np.sin(angle)
        xyz[:, 1] += y*c+z*s
        xyz[:, 2] += z*c-y*s
    dirty = np.zeros(len(xyz), bool)
    dirty[quads[(old != xyz).any(1)[quads].any(1)]] = True
    normals = opened['normals'].copy()
    normals[dirty[ids]] = _normals(xyz, quads)[ids[dirty[ids]]]
    head = dict(opened, positions=(xyz[ids]*.001).astype('<f4'), normals=normals)
    return KasperExpression.seat(head, closed)
