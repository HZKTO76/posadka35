"""Fit the original Utug suit before P35H packing and wardrobe extraction."""
import numpy as np

FIRST, END = 5658, 6985
# Compact LOD0 path from back rise to fly. Includes the stitch at the
# inseam junction which the source assigned to only one leg.
STITCH = (5827, 6196, 6197, 6158, 6198, 6164, 6167, 6200, 6201, 6202)


def _smooth(a, b, t):
    k = np.clip((t-a)/(b-a), 0., 1.)
    return k*k*(3.-2.*k)


def _pattern(points, triangles, leg, seam):
    """Relax both overlapping inside panels with the outside silhouette pinned."""
    x, y, _ = points.T
    offset = np.maximum(0., 6.-leg*x)*_smooth(42, 19, abs(x))
    q = points.copy()
    q[:, 0] += leg*offset*_smooth(550, 680, y)*_smooth(900, 850, y)
    q[seam, 0] = 0.
    # One neighbour per welded edge, including at UV splits.
    pairs = np.column_stack((triangles.ravel(), np.roll(triangles, -1, axis=1).ravel()))
    edges = np.unique(np.sort(pairs, axis=1), axis=0)
    i, j = np.vstack((edges, edges[:, ::-1])).T
    degree = np.bincount(i)[:, None]
    blend = _smooth(65, 13, abs(x))*_smooth(570, 770, y)*_smooth(914, 860, y)
    for _ in range(4):
        total = np.zeros_like(q)
        np.add.at(total, i, q[j])
        q += .49*blend[:, None]*(total/degree-q)
    # Extra ease on the inside of the thighs as they pass in a run.
    # Leave the crotch seam and the outer silhouette alone.
    x, y, _ = q.T
    ease = _smooth(450, 575, y)*_smooth(830, 740, y)*_smooth(65, 12, abs(x))
    q[:, 0] += 6.*ease*np.sign(x)
    # Keep the source grid of 1/8000 m.
    return np.rint(q*8.)/8.


def _bind(body, q, ids, weld, first=FIRST, end=END):
    """Weight the fabric through the knee bend and the seated hip flexion."""
    x, y, z = q.T
    bones = np.eye(25)
    # Keep the shins independent. Share motion across the rise gradually.
    right = (x > 0).astype(int)
    across = _smooth(720, 850, y)
    side = (1.-across)*right+across*_smooth(-50, 50, x)
    thigh = side[:, None]*bones[13]+(1.-side[:, None])*bones[17]
    shin = bones[np.where(right, 14, 18)]
    spine = (.9*_smooth(880, 1090, y))[:, None]
    trunk = spine*bones[1]+(1.-spine)*bones[0]
    # A short smoothstep at the front of the hip folds back on itself at
    # 110 degrees. Limit the gradient across the lap with a linear ramp.
    hip = np.clip((y-632.)/480., 0., 1.)[:, None]
    # The lower back of the trousers bears on the cushion with the pelvis.
    hip += .29*(1.-hip)*(_smooth(-30, -103, z)*_smooth(690, 815, y))[:, None]
    # Spare the cloth behind the knee during the deep running stride.
    # Ease only part of the ramp so the middle stays below 0.003/mm.
    back = .75*np.clip((y-310.)/380., 0., 1.)+.25*_smooth(310, 690, y)
    # Preserve the kneecap and keep the flexion crease on the rear panel.
    above = (back+_smooth(-45, 60, z)*(_smooth(401, 599, y)-back))[:, None]
    weights = (1.-above)*shin+above*((1.-hip)*thigh+hip*trunk)
    old = (bones[body['joints'][ids]]*body['weights'][ids, :, None]).sum(axis=1)/255.
    weights += _smooth(985, 1060, y)[:, None]*(old-weights)
    joints = np.argsort(-weights, axis=1, kind='stable')[:, :4]
    packed = np.rint(np.take_along_axis(weights, joints, axis=1)*255.).astype(int)
    packed[:, 0] += 255-packed.sum(axis=1)
    change = ((y >= 310) & (y < 1060))[weld]
    if first == END:
        # Sleeves pass the hem in the rest pose. Keep their entire binding.
        arm = np.isin(body['joints'][first:end, 0], [5, 6, 7, 9, 10, 11])
        change &= ~arm
        if np.count_nonzero(change) != 1156:
            raise ValueError('Unexpected Utug jacket hem')
    body['joints'][first:end][change] = joints[weld[change]]
    body['weights'][first:end][change] = packed[weld[change]]


def fit(body):
    """Only touch the separate trouser component. Retain each UV chart."""
    indices = body['triangles']
    in_panel = (indices >= FIRST) & (indices < END)
    if (np.any(in_panel.any(1) != in_panel.all(1)) or in_panel.all(1).sum() != 2187
            or not np.all(body['kind'][FIRST:END] == 1)):
        raise ValueError('Unexpected Utug trouser topology')
    points, ids, weld = np.unique(body['positions'][FIRST:END], axis=0,
                                  return_index=True, return_inverse=True)
    ids += FIRST
    weld = weld.ravel()
    tri = weld[indices[in_panel.all(1)]-FIRST]
    seam = weld[np.array(STITCH)-FIRST]
    if len(points) != 1128 or np.max(abs(points[seam, 0])) > .008:
        raise ValueError('Unexpected Utug centre seam')
    links, weights = body['joints'][ids], body['weights'][ids].astype(int)
    leg = np.sign(((links == 13)*weights).sum(1)-((links == 17)*weights).sum(1))
    leg[seam] = 0
    q = _pattern(points.astype(float)*1000., tri, leg, seam)
    _bind(body, q, ids, weld)
    # The separate tuxedo panels rest on the trousers at the hips.
    # Keep all positions, split normals and texture charts from the source.
    jacket = np.arange(END, 13738)
    _bind(body, body['positions'][jacket].astype(float)*1000., jacket,
          np.arange(len(jacket)), END, 13738)
    posed = (q*.001).astype('<f4')
    a, b, c = posed[tri].astype(float).transpose(1, 0, 2)
    area = np.cross(b-a, c-a)
    normals = np.zeros_like(q)
    np.add.at(normals, tri.ravel(), np.repeat(area, 3, axis=0))
    lengths = np.linalg.norm(normals, axis=1)
    if np.any(lengths < 1.e-12):
        raise ValueError('Collapsed trouser panel')
    normals /= lengths[:, None]
    if np.any((area*normals[tri].sum(1)).sum(1) <= 0):
        raise ValueError('Folded trouser panel')
    dirty = np.any(posed != points, axis=1)[tri].any(1)
    update = np.isin(weld, tri[dirty])
    body['positions'][FIRST:END] = posed[weld]
    body['normals'][FIRST:END][update] = normals[weld[update]]
