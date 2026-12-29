"""Finish the skin across Kasper's wrist charts after the garment passes."""
import numpy as np
from KasperStance import _smooth


def fit(body):
    """Ease the outer forearm and share area normals across the wrist UV cut."""
    p, f = body['positions'], body['triangles']
    arm = (body['kind'] == 0) & (p[:, 1] < 1.39)
    ids = np.flatnonzero(arm)
    xyz, first, inv = np.unique(p[arm], axis=0, return_index=True, return_inverse=True)
    inv = inv.ravel()
    index = np.full(len(p), -1)
    index[ids] = inv
    tri = index[f[arm[f].all(1)]]
    # Keep the carpus, thumb and fingers in place. Weight shorter edges
    # more to keep the sparse oblique rings from pulling across the arm.
    q = xyz.astype('f8')
    x, y, _ = q.T
    blend = (_smooth(.890, .944, y)*_smooth(1.116, 1.015, y)*
             (.30+.70*_smooth(.27, .36, abs(x))))
    i, j = tri.ravel(), np.roll(tri, -1, axis=1).ravel()
    weight = 1./np.linalg.norm(q[j]-q[i], axis=1)
    total = np.bincount(i, weights=weight, minlength=len(q))
    for _ in range(3):
        offset = np.zeros_like(q)
        np.add.at(offset, i, weight[:, None]*(q[j]-q[i]))
        q += .36*blend[:, None]*offset/total[:, None]

    result = p.copy()
    result[ids] = q[inv]
    # Source normals can differ on the two sides of the hand atlas. Only
    # combine coincident skin vertices here. UVs and tangent charts stay split.
    normals = body['normals'].copy()
    split = (normals[ids] != normals[ids[first[inv]]]).any(1)
    dirty = np.zeros(len(q), bool)
    dirty[inv[split]] = True
    moved = (result[ids[first]] != xyz).any(1)
    dirty[tri[moved[tri].any(1)]] = True
    a, b, c = result[ids[first]][tri].astype('f8').transpose(1, 0, 2)
    area = np.zeros_like(q)
    np.add.at(area, tri.ravel(), np.repeat(np.cross(b-a, c-a), 3, axis=0))
    affected = dirty[inv]
    n = area[inv[affected]]
    length = np.linalg.norm(n, axis=1)
    if not (length > 1.e-12).all():
        raise ValueError('Undefined wrist normal')
    normals[ids[affected]] = n/length[:, None]
    return dict(body, positions=result, normals=normals)
