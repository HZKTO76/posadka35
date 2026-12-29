"""Turn the jersey's two cuffs and its waist under, preserving skin weights."""
import numpy as np
from KasperCloth import _shirt
from KasperCollar import _unit


def _openings(body):
    # The imported jersey is split along UV islands. Walk each welded,
    # directed boundary in reverse for consistently oriented new triangles.
    p, f = body['positions'], body['triangles']
    f = f[_shirt(body)[f[:, 0]]]
    _, index, weld = np.unique(p, axis=0, return_index=True, return_inverse=True)
    tri = weld.ravel()[f]
    e = np.column_stack((tri.ravel(), np.roll(tri, -1, axis=1).ravel()))
    _, i, degree = np.unique(np.sort(e, axis=1), axis=0, return_index=True, return_counts=True)
    edge = index[e[i[degree == 1]]]
    edge = edge[p[edge, 1].max(1) < 1.4]
    if len(edge) != 596 or any(len(np.unique(k)) != len(edge) for k in edge.T):
        raise ValueError('Unexpected Kasper hem topology')
    step = dict(edge[:, ::-1])
    rings = []
    while step:
        start = next(iter(step))
        ring = [start]
        while True:
            k = step.pop(ring[-1], None)
            if k is None:
                raise ValueError('Broken hem loop')
            if k == start:
                break
            ring.append(k)
        rings.append(np.array(ring))
    if sorted(map(len, rings)) != [152, 156, 288]:
        raise ValueError('Expected two cuffs and waist')
    return rings


def _allowance(body, rings):
    # In places there is less cloth-to-skin clearance than the depth of
    # the return. Raise the sleeve locally, tapering to zero over 18 mm.
    p = body['positions'].copy()
    for ring in rings:
        if len(ring) == 288:
            continue
        edge = p[ring]
        zone = (p > edge.min(0)-.018) & (p < edge.max(0)+.018)
        ids = np.flatnonzero(_shirt(body) & zone.all(1))
        distance2 = np.sum((p[ids, None]-edge)**2, axis=2).min(1)
        lift = .00255*np.maximum(0., 1.-distance2/.018**2)**2
        p[ids] += body['normals'][ids]*lift[:, None]
    return dict(body, positions=p)


def _turn(body, rim, start):
    edge = body['positions'][rim].astype('f8')*1000.
    axis = _unit(np.roll(edge, -1, axis=0)-np.roll(edge, 1, axis=0))
    inward = _unit(np.cross(body['normals'][rim], axis))
    outer = np.cross(axis, inward)
    # Profile in mm. A fine welt marks the seam, followed by a round fold
    # with a short return towards the inside of the shirt.
    if len(rim) == 288:
        # The waist already turns under the abdomen. Smooth the frame
        # around the tight crease at the back without smoothing the edge.
        for _ in range(24):
            axis = _unit(np.roll(axis, 1, axis=0)+2*axis+np.roll(axis, -1, axis=0))
            outer = _unit(np.roll(outer, 1, axis=0)+2*outer+np.roll(outer, -1, axis=0))
        inward = _unit(np.cross(outer, axis))
        outer = np.cross(axis, inward)
        profile = [[0., 0.], [.52, .32], [1.08, .05], [2.9, .20], [3.65, -.22],
                   [3.68, -1.08], [2.90, -1.55]]
    else:
        profile = [[0., 0.], [.39, .32], [.78, .03], [2.95, .15], [3.53, -.05],
                   [3.73, -.57], [3.43, -1.08], [2.79, -1.19]]
    u, v = np.array(profile).T
    points = edge+inward*u[:, None, None]+outer*v[:, None, None]
    du = np.r_[np.arange(len(rim)), 0]
    points = points[:, du].reshape(-1, 3)
    # A split at the end of the ring keeps all texture triangles valid.
    s = np.r_[0., np.cumsum(np.linalg.norm(np.diff(edge[du], axis=0), axis=1))]
    g = np.r_[0., np.cumsum(np.linalg.norm(np.diff(profile, axis=0), axis=1))]
    uv = np.stack(np.meshgrid(.21+s*min(.000475, .39/s[-1]), .241+g*.000915), axis=-1)
    ids = np.arange(uv.size//2).reshape(uv.shape[:2])+start
    a, b = ids[:-1, :-1], ids[:-1, 1:]
    c, d = ids[1:, :-1], ids[1:, 1:]
    faces = np.stack((a, b, c, c, b, d), axis=-1).reshape(-1, 3)
    return points*.001, uv.reshape(-1, 2), faces, np.tile(rim[du], len(profile))


def fit(body):
    """Fit to the fully draped P35H shirt, after the shoulder and neck passes."""
    rings = _openings(body)
    original = body['positions']
    body = _allowance(body, rings)
    active = len(original)
    pieces = []
    for ring in rings:
        part = _turn(body, ring, active)
        active += len(part[0])
        pieces.append(part)
    p, uv, f, source = map(np.concatenate, zip(*pieces))
    new = dict(body)
    for name, value in (('positions', p), ('uv', uv), ('triangles', f)):
        new[name] = np.vstack((body[name], value)).astype(body[name].dtype)
    for name in ('kind', 'joints', 'weights', 'normals'):
        new[name] = np.concatenate((body[name], body[name][source]))
    # Join normals at the UV split and update the relieved area of each cuff.
    q, weld = np.unique(new['positions'].astype('f8'), axis=0, return_inverse=True)
    weld = weld.ravel()
    tri = weld[new['triangles']]
    a, b, c = q[tri].transpose(1, 0, 2)
    n = np.zeros_like(q)
    np.add.at(n, tri.ravel(), np.repeat(np.cross(b-a, c-a), 3, axis=0))
    moved = np.r_[(original != body['positions']).any(1), np.ones(len(p), bool)]
    dirty = np.isin(weld, tri[moved[new['triangles']].any(1)])
    new['normals'][dirty] = _unit(n[weld[dirty]])
    return new
