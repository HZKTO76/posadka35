"""Fit Kasper's oral lining around the unmodified tongue and dental arch."""
import numpy as np

from KasperCloth import _smooth as ease
from KasperHead import _normals


def fit(head):
    """Shape only the interior chart, retaining a fixed rim at the lip seal."""
    ids = head['source_vertex']
    first = np.unique(ids, return_index=True)[1]
    original = head['positions'][first]
    q = ids[head['triangles'].reshape(-1, 6)[:, [0, 1, 2, 5]]]
    internal = np.ones(len(first), bool)
    internal[ids[head['source_uv'][:, 1] <= .86]] = False
    # Leave an extra ring of unmoved quads to preserve shading on the
    # outside. This includes vertices duplicated across the lip UV split.
    internal[q[~internal[q].all(1)]] = False
    if not internal.any():
        raise ValueError('Unknown Kasper oral chart')

    pos = original.astype(float)*1000.
    x, y, z = pos[internal].T
    # Extend the recess behind the tongue root and make room at the floor
    # under the rear gum support. P35H local coordinates, in millimetres.
    back = ease(136., 86., z)
    floor = ease(135., 110., z)*ease(1596., 1582., y)
    # The short upper vestibule intersects the front of the gum support.
    upper = ease(145., 155., z)*ease(1605., 1610., y)*ease(1627., 1620., y)
    pos[internal, 0] += .15*x*back
    pos[internal, 1] += .14*(y-1601.)*back-6.*floor
    pos[internal, 2] += 1.7*upper-16.*back

    updated = (pos*.001).astype('f4')
    changed = (updated != original).any(1)
    dirty = np.zeros(len(first), bool)
    dirty[q[changed[q].any(1)]] = True
    normals = head['normals'].copy()
    normals[dirty[ids]] = _normals(pos, q)[ids[dirty[ids]]]
    return dict(head, positions=updated[ids], normals=normals)
