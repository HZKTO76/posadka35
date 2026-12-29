"""Close Kasper's lips on the posed, subdivided cage. Work in millimetres."""
import numpy as np
from KasperHead import _normals


def _unit(x):
    length = np.linalg.norm(x, axis=-1, keepdims=True)
    if not (length > 1.e-12).all():
        raise ValueError('Collapsed lip face')
    return x/length


def _cross(u, v):
    return u[..., 0]*v[..., 1]-u[..., 1]*v[..., 0]


def _overlap(v, f):
    """At each corner of the XZ overlap, return the six barycentric weights.

    With fixed X and Z the vertical distance is linear across the overlap
    polygon. Its minimum is at a vertex from one mouth surface or a crossing
    of two edges. Testing only guide vertices misses parts of the lip seal.
    """
    xyz = v[f]
    a, b, c = xyz.transpose(1, 0, 2)
    ny = _unit(np.cross(b-a, c-a))[:, 1]
    x, y, z = xyz.mean(1).T
    band = (abs(x) < 26.) & (abs(y-1602.25) < 1.5) & (z > 143.)
    # The near-vertical sides of the two commissures roll into each other.
    # Only opposite, substantially horizontal surfaces can form a seal.
    low = np.flatnonzero(band & (ny > .6))
    high = np.flatnonzero(band & (ny < -.6))
    xz = xyz[:, :, ::2]
    lo, hi = xz.min(1), xz.max(1)
    i, j = np.where(((lo[low, None] <= hi[high]) & (hi[low, None] >= lo[high])).all(2))
    low, high = low[i], high[j]
    disjoint = (f[low, :, None] != f[high, None, :]).all((1, 2))
    low, high = low[disjoint], high[disjoint]
    lower, upper = xz[low], xz[high]
    rows = []
    for first, second, swap in ((lower, upper, False), (upper, lower, True)):
        a, b, c = second.transpose(1, 0, 2)
        u, t, r = b-a, c-a, first-a[:, None]
        det = _cross(u, t)[:, None]
        s, h = _cross(r, t[:, None])/det, _cross(u[:, None], r)/det
        bary = np.stack((1.-s-h, s, h), axis=2)
        i, j = np.where((bary >= -1.e-10).all(2))
        l, m = np.eye(3)[j], bary[i, j]
        rows.append((i, np.c_[m, l] if swap else np.c_[l, m]))

    u = (np.roll(lower, -1, axis=1)-lower)[:, :, None]
    t = (np.roll(upper, -1, axis=1)-upper)[:, None]
    r = upper[:, None]-lower[:, :, None]
    det = _cross(u, t)
    valid = abs(det) > 1.e-12
    safe = np.where(valid, det, 1.)
    s, h = _cross(r, t)/safe, _cross(r, u)/safe
    i, j, k = np.where(valid & (s >= 0.) & (s <= 1.) & (h >= 0.) & (h <= 1.))

    def edge(start, fraction):
        w = np.eye(3)[start]
        return w+(np.roll(w, 1, axis=1)-w)*fraction[i, j, k, None]

    rows.append((i, np.c_[edge(j, s), edge(k, h)]))
    pairs, weights = map(np.concatenate, zip(*rows))
    return np.c_[f[low[pairs]], f[high[pairs]]], weights


def _lift(v, f, quads, normal):
    points, weights = _overlap(v, f)
    signed = weights*[-1., -1., -1., 1., 1., 1.]
    # Leave 20 microns along the central seal. Taper the allowance down
    # to the joined corners rather than separating their shared vertices.
    gap = (signed*v[points, 1]).sum(1)
    goal = .020*np.clip((24.-abs(v[points, 0].mean(1)))/6., .19, 1.)
    close = gap < goal+.012
    points, signed, need = points[close], signed[close], (goal-gap)[close]
    sign = -np.sign(normal[:, 1])
    basis = np.maximum(signed*sign[points], 0.)
    length2 = (basis*basis).sum(1, keepdims=True)
    if (length2 < 1.e-8).any():
        raise ValueError('Unknown lip contact orientation')
    basis /= length2
    x, y, z = v.T
    region = (abs(x) < 26.) & (abs(y-1602.25) < 2.5) & (z > 144.)
    a, b = quads.ravel(), np.roll(quads, 1, axis=1).ravel()
    a, b = a[region[a]], b[region[a]]
    weight = 1./np.linalg.norm(v[a]-v[b], axis=1)
    weight /= np.bincount(a, weight)[a]
    dy = np.zeros(len(v))
    # Alternate contact projection with elastic relaxation along actual
    # edges only. Finish on the contact constraints to prevent re-entry.
    for step in range(40):
        error = np.maximum(0., need-(signed*dy[points]).sum(1))
        shift = np.zeros_like(dy)
        np.maximum.at(shift, points, basis*error[:, None])
        dy += sign*shift
        if step < 38:
            mean = np.bincount(a, dy[b]*weight, minlength=len(v))
            dy += .35*(.90*mean-dy)
    return dy*region


def fit(head):
    """Apply after the smile and eyelid fits, before generating facial hair."""
    ids = head['source_vertex']
    first = np.unique(ids, return_index=True)[1]
    f = ids[head['triangles']]
    q = f.reshape(-1, 6)[:, [0, 1, 2, 5]]
    original = head['positions'][first]
    v = original.astype('f8')*1000.
    prior = head['normals'][first].astype('f8')
    v[:, 1] += _lift(v, f, q, prior)
    out = (v*.001).astype(original.dtype)
    changed = (out != original).any(1)
    local = q[changed[q].any(1)]
    dirty = np.zeros(len(v), bool)
    dirty[local] = True
    v = out.astype('f8')*1000.
    result = _normals(v, q).astype('f8')
    # At the corner fold the smallest faces can face away from the
    # area-weighted average of much larger neighbours. Correct these few
    # shared normals while retaining the orientation of the original rim.
    tri = f[dirty[f].any(1)]
    a, b, c = v[tri].transpose(1, 0, 2)
    face = _unit(np.cross(b-a, c-a))
    poor = (result[tri].mean(1)*face).sum(1) < .12
    corners = np.unique(tri[poor])
    result[corners] = _unit(result[corners]+prior[corners])
    for _ in range(12):
        error = np.maximum(.08-(result[tri].mean(1)*face).sum(1), 0.)
        shift = np.zeros_like(v)
        np.add.at(shift, tri, (error[:, None]*face)[:, None])
        result[corners] = _unit(result[corners]+.6*shift[corners])
    normals = head['normals'].copy()
    normals[dirty[ids]] = result[ids[dirty[ids]]]
    return dict(head, positions=out[ids], normals=normals)


def shade(head):
    """Keep each normal inside the visible half-space of its incident faces.

    At the lip corners the skin turns through almost 180 degrees. An
    area-weighted mean there can face away from a tiny triangle even when
    the triangle's average shading passes the winding test.
    """
    from itertools import combinations
    p = head['positions'].astype(float)*1000.
    tri = head['triangles']
    a, b, c = p[tri].transpose(1, 0, 2)
    faces = _unit(np.cross(b-a, c-a))
    normals = head['normals'].copy()
    opposed = np.sum(faces[:, None]*normals[tri], axis=2) <= 0.
    x, y, z = p.T
    corners = (abs(abs(x)-23.) < 6.) & (abs(y-1604.) < 7.) & (z > 141.)
    for vertex in np.unique(tri[opposed & corners[tri]]):
        ring = faces[(tri == vertex).any(1)]
        # The smallest spherical cap covering the fan is supported by one,
        # two or three face directions. Test their possible centres.
        candidates = list(ring)
        candidates.extend(a+b for a, b in combinations(ring, 2))
        for a, b, c in combinations(ring, 3):
            pole = np.cross(b-a, c-a)
            candidates.extend((pole, -pole))
        candidates = np.array(candidates)
        units = _unit(candidates[np.linalg.norm(candidates, axis=1) > 1.e-10])
        score = (units@ring.T).min(1)
        if score.max() <= 0.:
            raise ValueError('Folded lip corner needs a mesh correction')
        normals[vertex] = units[score.argmax()]
    return dict(head, normals=normals)
