"""Fit Kasper's P35H shading frames through the blink without moving the lid."""
import numpy as np


# PosadkaRig::Skin projects the rest tangent onto the animated tangent plane.
# Bound the length before normalisation, including between sampled poses.
MIN_PROJECTION = .26
_PHASE = np.linspace(0., 1., 65)[:, None]


def _unit(v):
    size = np.linalg.norm(v, axis=-1, keepdims=True)
    if np.any(size < 1.e-12):
        raise ValueError('Collapsed eyelid frame')
    return v/size


def _limit(opened, shut, tangent):
    # In the plane of the two normals the interpolant sweeps the shorter arc.
    # Its greatest tangent component occurs at the end, or at the equator
    # if the arc goes past 90 degrees. Keep the polar angle and rotate the
    # azimuth only as far as necessary to avoid a tangent reversal.
    height = np.sum(opened*shut, axis=-1, keepdims=True)
    lateral = shut-opened*height
    width = np.linalg.norm(lateral, axis=-1, keepdims=True)
    limit = np.sqrt(1.-MIN_PROJECTION**2)*np.where(height < 0., width, 1.)
    u = np.sum(lateral*tangent, axis=-1, keepdims=True)
    side = np.cross(opened, tangent)
    v = np.sum(lateral*side, axis=-1, keepdims=True)
    bound = np.copysign(limit, u)
    other = np.copysign(np.sqrt(np.maximum(0., width**2-limit**2)), v)
    return np.where(abs(u) > limit, opened*height+tangent*bound+side*other, shut)


def _orient(fan, opened, shut, tangent):
    # A fold can turn away halfway through closure even when both endpoints
    # are good. Alternate the tangent constraint and the worst facing corner.
    for _ in range(32):
        t = _unit(tangent-opened*np.dot(opened, tangent))
        shut = _limit(opened, shut, t)
        normals = opened+_PHASE*(shut-opened)
        dot = np.einsum('ijk,ik->ij', fan, normals)
        step, face = np.unravel_index(dot.argmin(), dot.shape)
        if dot[step, face] > .026:
            return opened, shut, t
        turn = fan[step, face]*(.031-dot[step, face])
        phase = _PHASE[step, 0]
        # Only the early fold at the tear duct needs a change at rest.
        if phase < .35:
            opened = _unit(opened+turn/(1.-phase))
        else:
            shut = _unit(shut+turn/phase)
    raise ValueError('Unresolved eyelid fold')


def fit(vertices, triangles, closed, centres):
    """Work after tangent generation so shading splits inherit the same UV frame."""
    p = vertices['p'].astype(float)
    q = closed['positions'].astype(float)
    opened, shut = (_unit(v.astype(float)) for v in (vertices['n'], closed['normals']))
    tangent = vertices['t'].astype(float)
    tangent = _unit(tangent-opened*np.sum(tangent*opened, axis=1, keepdims=True))
    near = np.linalg.norm(p[:, None]-centres, axis=2).min(1) < .023
    rows = np.flatnonzero(near[triangles].any(1))
    tri = triangles[rows]
    opposed = np.zeros(tri.shape, dtype=bool)
    directions = []
    for phase in _PHASE[:, 0]:
        a, b, c = (p+phase*(q-p))[tri].transpose(1, 0, 2)
        face = _unit(np.cross(b-a, c-a))
        directions.append(face)
        normal = opened+phase*(shut-opened)
        opposed |= np.einsum('ij,ikj->ik', face, normal[tri]) <= 0.
    directions = np.array(directions)
    risky = (_limit(opened, shut, tangent) != shut).any(1)
    affected = np.union1d(tri[opposed], np.flatnonzero(near & risky))
    index = triangles.copy()
    copies, changes = [], []
    for i in affected:
        incident = np.flatnonzero((tri == i).any(1))
        neighbours = np.unique(tri[incident])
        # At each canthus two distinct rim points coincide at full closure.
        # Their common corner then has two opposing fans. Give the underside
        # its own normal while retaining exactly the same position and dP.
        if len(np.unique(q[neighbours], axis=0)) < len(neighbours):
            lower = directions[-1, incident, 1] < 0.
            if not lower.any() or lower.all():
                raise ValueError('Ambiguous blink seam')
            copy = len(vertices)+len(copies)
            copies.append(i)
            faces = rows[incident[lower]]
            index[faces] = np.where(index[faces] == i, copy, index[faces])
            groups = ((i, incident[~lower]), (copy, incident[lower]))
        else:
            groups = ((i, incident),)
        for target, ring in groups:
            changes.append((target, i, _orient(directions[:, ring], opened[i], shut[i], tangent[i])))

    order = np.r_[np.arange(len(vertices)), np.array(copies, dtype=int)]
    rest = vertices[order]
    normals = closed['normals'][order]
    for target, i, (a, b, t) in changes:
        if not np.array_equal(a, opened[i]):
            rest['n'][target], rest['t'][target] = a, t
        if not np.array_equal(b, shut[i]):
            normals[target] = b
    return rest, index, dict(positions=closed['positions'][order], normals=normals, triangles=index)
