"""Fit the nose base and mouth of the standing portrait in the P35H bind pose."""
import numpy as np

from KasperCloth import _smooth as ease
from KasperHead import _normals

LIFT = 4.45  # mm, +Y in the bind pose


def fit(head):
    ids = head['source_vertex']
    first = np.unique(ids, return_index=True)[1]
    q = ids[head['triangles'].reshape(-1, 6)[:, [0, 1, 2, 5]]]
    before = head['positions'][first].astype(float)*1000.
    x, y, z = before.T
    # Move the closed lips, lining and both rigid inserts together. The
    # outer rings ease into the bridge below the glasses and into the chin.
    lift = LIFT*ease(1540., 1588., y)*ease(1646., 1627., y)
    lift *= ease(67., 30., abs(x))*ease(101., 133., z)
    # The palate continues above the teeth into the eye sockets. Keep
    # its vault in place through the full blink, well above the inserts.
    oral = ids[head['source_uv'][:, 1] > .86]
    lift[oral] = LIFT*ease(1638., 1625., y[oral])
    after = before.copy()
    after[:, 1] += lift
    # Transfer the change of normal only in the transition. This preserves
    # authored shading at the lip seal, split vertices and eyelid margins.
    varies = np.ptp(lift[q], axis=1) > 0.
    dirty = np.isin(ids, q[varies])
    normals = head['normals'].copy()
    delta = _normals(after, q)-_normals(before, q)
    n = normals[dirty]+delta[ids[dirty]]
    normals[dirty] = n/np.linalg.norm(n, axis=1, keepdims=True)
    solids = {}
    for name, part in head['solids'].items():
        p = part['positions'].copy()
        p[:, 1] += LIFT*.001
        solids[name] = dict(part, positions=p)
    return dict(head, positions=(after[ids]*.001).astype('f4'), normals=normals,
                solids=solids, complexion_positions=head['positions'])


def carry(bind, head, layer):
    """Translate each combed strip by its own root displacement, retaining curl."""
    guide = bind['hair']['beard']
    ids = layer['strand_ids']
    triangles = bind['triangles'][guide['triangle'][ids]]
    weights = guide['barycentric'][ids].astype(float)
    weights /= weights.sum(1, keepdims=True)
    shift = (head['positions']-bind['positions'])[triangles]
    delta = np.einsum('ij,ijk->ik', weights, shift)
    p = layer['positions'].copy()
    p.reshape(len(ids), 6, 3)[:] += delta[:, None, :]
    return dict(layer, positions=p)
