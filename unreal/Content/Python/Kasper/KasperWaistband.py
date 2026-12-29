"""Turn down the standing flannel waistband and expose a welded skin boundary."""
import numpy as np


def _cut(p, tri):
    # A plane through the hips, lower at the front. Work in millimetres.
    # Clip the existing triangles instead of compressing the hidden part
    # of the trousers underneath the abdomen.
    height = p[:, 1]+.111*(p[:, 2]-42.)-909.7
    below = height[tri] <= 0.
    faces = tri[below.all(1)].tolist()
    cuts, lip = {}, []
    for face in tri[below.any(1) & ~below.all(1)]:
        ids = []
        for i, j in zip(face, np.roll(face, -1)):
            if height[i] <= 0.:
                ids.append(i)
            if (height[i] <= 0.) != (height[j] <= 0.):
                # Always interpolate upwards. Independent UV charts then
                # produce bit-identical seam positions on the same edge.
                pair = (i, j) if height[i] <= 0. else (j, i)
                ids.append(cuts.setdefault(pair, len(cuts))+len(p))
        for k in range(1, len(ids)-1):
            faces.append([ids[0], ids[k], ids[k+1]])
        for i, j in zip(ids, np.roll(ids, -1)):
            if i >= len(p) and j >= len(p):
                lip.append((j-len(p), i-len(p)))
    if not lip:
        raise ValueError('Missing trouser waist')
    i, j = np.array(list(cuts)).T
    u = -height[i]/(height[j]-height[i])
    return np.asarray(faces), np.asarray(lip), i, j, u


def _skin(body, i, j, u):
    # Reconcile the two sets of influences before choosing four channels.
    load = np.zeros((len(i), 25))
    rows = np.arange(len(i))[:, None]
    for source, part in ((i, 1.-u), (j, u)):
        np.add.at(load, (rows, body['joints'][source]), body['weights'][source]*part[:, None])
    joints = np.argsort(-load, axis=1, kind='stable')[:, :4]
    weights = np.take_along_axis(load, joints, axis=1)
    weights = np.rint(255.*weights/weights.sum(1, keepdims=True))
    weights[:, 0] += 255.-weights.sum(1)
    return joints, weights


def _turn(edge, lip):
    # The outer cord turns towards the wearer. Keep the change of height
    # relative to the cut plane, including the slope at the front and back.
    angle = np.arctan2(edge[:, 0], edge[:, 2]-42.)
    a, b = lip[np.argsort(angle[lip[:, 0]])].T
    if len(a) != 124 or not np.array_equal(edge[b], np.roll(edge[a], -1, axis=0)):
        raise ValueError('Unexpected open or reversed trouser waist')
    dr, dh = np.array([[0., 0.], [.32, .58], [.28, 1.08], [-.18, 1.60],
                       [-1., 1.98], [-2.16, 2.10], [-3.5, 1.90]]).T
    dz = dr[:, None]*np.cos(angle)
    offset = np.stack((dr[:, None]*np.sin(angle), dh[:, None]-.111*dz, dz), axis=2)
    points = edge+offset
    # Advance through the unused part of each original plaid chart,
    # retaining the UV cuts at the fly and back rather than bridging them.
    arc = np.r_[0., np.cumsum(np.hypot(np.diff(dr), np.diff(dh)))]
    rows = np.arange(len(dr)-1)[:, None]*len(edge)
    x, y = rows+a, rows+b
    z, w = x+len(edge), y+len(edge)
    faces = np.stack((x, y, z, z, y, w), axis=-1).reshape(-1, 3)
    return points, arc, faces, a+(len(dr)-1)*len(edge)


def _normals(points, faces, start):
    # Share angle-weighted normals across UV splits. The clipped triangles
    # are much deeper than the short rolled edge, so area weighting would
    # disproportionately flatten the first row of stitching.
    f = faces[(faces >= start).any(1)]
    xyz = points[f]
    u, v = np.roll(xyz, -1, 1)-xyz, np.roll(xyz, 1, 1)-xyz
    cross = np.cross(u, v)
    length = np.linalg.norm(cross, axis=2)
    if not (length > 1.e-8).all():
        raise ValueError('Degenerate waistband')
    angle = np.arctan2(length, (u*v).sum(2))
    corner = cross*(angle/length)[:, :, None]
    index = np.unique(points[start:], axis=0, return_inverse=True)[1].ravel()
    n = np.zeros((index.max()+1, 3))
    active = f >= start
    np.add.at(n, index[f[active]-start], corner[active])
    return (n/np.linalg.norm(n, axis=1, keepdims=True))[index]


def trim(body):
    """Return a compact Body and the inner lip in increasing atan2(X, Z-42)."""
    pants = (body['kind'] == 1) & (body['uv'][:, 1] >= .515)
    tri = body['triangles']
    p = body['positions'].astype(float)*1000.
    active = pants[tri[:, 0]]
    faces, lip, i, j, u = _cut(p, tri[active])
    def interpolate(value):
        return value[i]+(value[j]-value[i])*u[:, None]
    points, arc, turn, ring = _turn(interpolate(p), lip)
    uv = interpolate(body['uv'].astype(float))+arc[:, None, None]*[0., -1./(2.25*1136.)]
    joints, weights = _skin(body, i, j, u)
    triangles = np.vstack((tri[~active], faces, turn+len(p)))
    q = points.reshape(-1, 3)
    n = _normals(np.vstack((p, q)), triangles, len(p))
    extra = dict(positions=q*.001, normals=n, uv=uv.reshape(-1, 2))
    for name, value in (('colors', body['colors'][i]), ('joints', joints), ('weights', weights)):
        extra[name] = np.tile(value, (len(arc), 1))
    # Prune the removed waistband, including isolated UV duplicates.
    used, inverse = np.unique(triangles, return_inverse=True)
    out = dict(triangles=inverse.reshape(-1, 3).astype('i4'))
    for name, value in extra.items():
        out[name] = np.vstack((body[name], value.astype(body[name].dtype)))[used]
    return out, np.searchsorted(used, ring+len(p))
