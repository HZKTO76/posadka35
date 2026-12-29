"""Fit the shirt opening around the neck, including a folded cotton binding."""
import numpy as np
import KasperChain


def _unit(x):
    n = np.linalg.norm(x, axis=-1, keepdims=True)
    if not (n > 1.e-12).all():
        raise ValueError('Collapsed collar normal')
    return x/n


def _neckline(body):
    # UV splits must not enlarge the topological boundary of the neck hole.
    p = body['positions']
    f = body['triangles']
    top = f[(body['kind'][f[:, 0]] == 1) & (p[f, 1].max(1) > 1.480)]
    _, index, weld = np.unique(p, axis=0, return_index=True, return_inverse=True)
    a, b, c = weld.ravel()[top].T
    edges = np.column_stack((np.r_[a, b, c], np.r_[b, c, a]))
    _, key, count = np.unique(np.sort(edges, axis=1), axis=0,
                              return_index=True, return_counts=True)
    open_edge = index[edges[key[count == 1]]]
    open_edge = open_edge[p[open_edge, 1].min(1) > 1.500]
    if len(open_edge) != 160 or len(np.unique(open_edge[:, 0])) != 160:
        raise ValueError('Unknown Kasper collar topology')
    w = p[open_edge[:, 0]]-[0., 0., .042]
    ids, previous = open_edge[np.argsort(np.arctan2(w[:, 0], w[:, 2]))].T
    if not np.array_equal(np.roll(ids, 1), previous):
        raise ValueError('Unexpected neckline order')
    return ids


def _support(skin, rims, margin):
    r = np.linalg.norm(rims[:, [0, 2]], axis=1)
    direction = (rims*[1, 0, 1])/r[:, None]
    high, low = skin[:, :, 1].max(1), skin[:, :, 1].min(1)
    result = []
    for height, axis in zip(rims[:, 1], direction):
        near = skin[(high > height-margin) & (low < height+margin)]-[0, height, 0]
        side = near@[axis[2], 0, -axis[0]]
        close = (side.min(1) <= margin) & (side.max(1) >= -margin) & ((near@axis).max(1) > 0)
        result.append(KasperChain._hit(near[close], axis, margin))
    lower = np.array(result)
    goal = lower.copy()
    for _ in range(4):
        goal = np.maximum(lower, .25*(np.roll(goal, 1)+2*goal+np.roll(goal, -1)))
    return goal-r


def _resize(head, body, rim):
    p = body['positions'].astype('f8')*1000.-[0., 0., 42.]
    # The inner throat strip duplicates the base of the portrait under the
    # crew neck. Seat this strip fully below the outside skin of the neck.
    neck = (body['kind'] == 0) & (p[:, 1] > 1420.)
    if neck.sum() != 50:
        raise ValueError('Unknown neck section')
    p[neck, ::2] *= .82
    top = (body['kind'] == 1) & (p[:, 1] > 1410)
    radius = np.linalg.norm(p[:, [0, 2]], axis=1)
    angle = np.arctan2(p[:, 0], p[:, 2])
    def local(v):
        return np.interp(angle[top], angle[rim], v, period=2*np.pi)

    # Reserve space for the rolled hem and for the slight overhang
    # between consecutive rays where the lower cheek curves inward.
    shift = _support(KasperChain._ring(head), p[rim], 3.25)
    radius0 = local(radius[rim])
    height0 = local(p[rim, 1])
    span = radius[top]-radius0
    drop = height0-p[top, 1]
    t = np.clip(np.sqrt((span/65.)**2+(np.maximum(drop, 0.)/41.)**2), 0., 1.)
    delta = local(shift)*(1.-t)**2
    p[top, ::2] *= (1+delta/radius[top])[:, None]
    return p


def _bind(body, p, rim):
    # Work in a radial cross section, in mm. The turned edge rolls in
    # under the knit. A narrower relief follows the seam all the way round.
    edge = p[rim]
    axis = _unit(edge*[1, 0, 1])
    section = np.array([
        [-.48, .10], [-.84, .10], [-1.07, .27], [-1.30, .23],
        [-1.49, .07], [-1.78, .11], [-2.10, .07], [-2.32, -.15],
        [-2.36, -.53], [-2.13, -.98], [-1.79, -1.30], [-1.20, -1.49]])
    # Duplicate the UV seam at the back of the shirt, while welding
    # positions for normal generation.
    du = np.r_[np.arange(len(rim)), 0]
    n = len(du)
    xyz = edge[None]+axis[None]*section[:, :1, None]+section[:, 1:, None]*[0., 1., 0.]
    rows = np.concatenate((edge[None], xyz))[:, du]
    slope = np.diff(np.vstack((np.zeros(2), section)), axis=0)
    v = np.r_[0., np.cumsum(np.linalg.norm(slope, axis=1))]
    arc = np.r_[0., np.cumsum(np.linalg.norm(np.diff(edge[du], axis=0), axis=1))]
    uv = np.stack(np.meshgrid(.210+arc*.000475, .241+v*.000915), axis=-1)
    ids = np.arange(rows.size//3).reshape(rows.shape[:2])+len(p)
    a, b, c, d = ids[:-1, :-1], ids[:-1, 1:], ids[1:, :-1], ids[1:, 1:]
    faces = np.stack((a, b, c, c, b, d), axis=-1).reshape(-1, 3)
    return rows.reshape(-1, 3), uv.reshape(-1, 2), faces, np.tile(rim[du], len(rows))


def fit(head, body):
    """Return a new fitted body in P35H coordinates before attaching the chain."""
    edge = _neckline(body)
    p = _resize(head, body, edge)
    xyz, uv, faces, source = _bind(body, p, edge)
    new = dict(body)
    points = np.vstack((p, xyz))
    new['positions'] = ((points+[0., 0., 42.])*.001).astype(body['positions'].dtype)
    new['uv'] = np.vstack((body['uv'], uv)).astype(body['uv'].dtype)
    for name in ('joints', 'weights', 'kind', 'normals'):
        new[name] = np.concatenate((body[name], body[name][source]))
    tri = np.vstack((body['triangles'], faces)).astype('i4')
    new['triangles'] = tri
    _, weld = np.unique(new['positions'], axis=0, return_inverse=True)
    weld = weld.ravel()
    a, b, c = points[tri].transpose(1, 0, 2)
    normal = np.zeros_like(points)
    np.add.at(normal, weld[tri].ravel(), np.repeat(np.cross(b-a, c-a), 3, axis=0))
    active = np.r_[(new['positions'][:len(p)] != body['positions']).any(1), np.ones(len(xyz), bool)]
    dirty = np.isin(weld, weld[tri[active[tri].any(axis=1)]])
    new['normals'][dirty] = _unit(normal[weld[dirty]])
    return new
