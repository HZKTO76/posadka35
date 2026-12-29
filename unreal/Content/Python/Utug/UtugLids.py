"""Stabilise Utug's thin lid folds during linear P35H blink interpolation."""
import numpy as np
from KasperHead import _normals


def fit(head, lid):
    """Change only the closed target. Fit shared points before attaching lashes."""
    ids = head['source_vertex']
    if (not np.array_equal(ids, lid['source_vertex']) or
            not np.array_equal(head['triangles'], lid['triangles'])):
        raise ValueError('Incompatible Utug eyelids')
    unique, first = np.unique(ids, return_index=True)
    if not np.array_equal(unique, np.arange(len(unique))):
        raise ValueError('Unexpected Utug vertex order')
    p = head['positions'][first].astype(float)*1000.
    q = lid['positions'][first].astype(float)*1000.
    faces = ids[head['triangles']]
    centres = np.asarray(head['eyes']['centers'])*1000.
    near = np.linalg.norm(p[:, None]-centres, axis=2).min(1) < 24.
    tri = faces[near[faces].all(1)]
    # The vector area of each triangle is quadratic in blink phase. Near a
    # fold it can pass almost through zero. Find the closest approach on
    # each short interval and give the sheet a little room to turn there.
    steps = 32
    phase = np.linspace(0., 1., steps+1)[:, None, None, None]
    for _ in range(16):
        a, b, c = (p[tri][None] + phase*(q-p)[tri][None]).transpose(2, 0, 1, 3)
        area = np.cross(b-a, c-a)
        change = np.diff(area, axis=0)
        squared = np.sum(change*change, axis=2)
        t = np.clip(-np.sum(area[:-1]*change, axis=2)/np.maximum(1.e-20, squared), 0., 1.)
        closest = area[:-1]+t[..., None]*change
        size = np.linalg.norm(closest, axis=2)
        # A change in magnitude alone is harmless. Screen by direction,
        # with margin for conversion to float and intermediate phases.
        directions = area / np.linalg.norm(area, axis=2, keepdims=True)
        cosine = np.sum(directions[:-1]*directions[1:], axis=2)
        keys = np.flatnonzero(cosine.min(axis=0) < .6)
        if not len(keys):
            break
        for j in keys:
            k = np.argmin(cosine[:, j])
            # At phase zero the closed target has no influence.
            u = max(.5, k+t[k, j])/steps
            if size[k, j] < 1.e-12:
                raise ValueError('Collapsed Utug eyelid')
            n = closest[k, j]/size[k, j]
            f = tri[j]
            x = p[f]+u*(q[f]-p[f])
            # Minimum norm closed displacement along the area gradient.
            g = np.cross(x[[1, 2, 0]]-x[[2, 0, 1]], n)
            h = np.dot(n, np.cross(x[1]-x[0], x[2]-x[0]))
            q[f] += g*((1.3*np.sqrt(squared[k, j])-h)/(u*np.sum(g*g)))
    else:
        raise ValueError('Utug eyelid fold did not converge')

    if not np.isfinite(q).all() or np.linalg.norm(q-lid['positions'][first]*1000., axis=1).max() > .10:
        raise ValueError('Excessive Utug eyelid correction')
    points = (q*.001).astype('f4')
    moved = np.any(points != lid['positions'][first], axis=1)
    quads = faces.reshape(-1, 6)[:, [0, 1, 2, 5]]
    dirty = np.zeros(len(first), dtype=bool)
    dirty[quads[moved[quads].any(1)]] = True
    normals = lid['normals'].copy()
    normals[dirty[ids]] = _normals(points.astype(float), quads)[ids[dirty[ids]]]
    return dict(lid, positions=points[ids], normals=normals)
