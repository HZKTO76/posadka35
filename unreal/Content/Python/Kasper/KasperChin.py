"""Soften the submental fold between the goatee and the front of the neck."""
import numpy as np

from KasperCloth import _smooth as ease
from KasperHead import _normals


def fit(head):
    ids = head['source_vertex']
    first = np.unique(ids, return_index=True)[1]
    old = head['positions'][first]
    points = old.astype(float)*1000.
    q = ids[head['triangles'].reshape(-1, 6)[:, [0, 1, 2, 5]]]
    x, y, z = points.T
    # Track the rising fold on either side of the goatee. Keep the
    # centre, the oral chart, and the edge in contact with fabric fixed.
    d = y-1546.-.49*abs(x)+1.2*np.tanh(-x/14.)
    w = (ease(3., 20., abs(x))*ease(53., 32., abs(x))*ease(126., 136., z)
         *ease(20., 7., abs(d)))
    w[ids[head['source_uv'][:, 1] > .86]] = 0.
    i, j = q.ravel(), np.roll(q, 1, axis=1).ravel()
    active = w[i] > 0.
    i, j = i[active], j[active]
    weight = .8*w/np.maximum(1, np.bincount(i, minlength=len(first)))
    # Equalise the spacing in height as well as depth. The source
    # doubles back over itself here. Keep the width of the jaw.
    for _ in range(100):
        for v in (y, z):
            v += weight*np.bincount(i, weights=v[j]-v[i], minlength=len(first))
    updated = (points*.001).astype('f4')
    dirty = np.zeros(len(first), bool)
    dirty[q[(old != updated).any(1)[q].any(1)]] = True
    n = head['normals'].copy()
    n[dirty[ids]] = _normals(points, q)[ids[dirty[ids]]]
    ao = head['ao'].astype(float)
    ao += .56*w[ids]*np.maximum(240.-ao, 0.)
    return dict(head, positions=updated[ids], normals=n, ao=np.rint(ao).astype('u1'))
