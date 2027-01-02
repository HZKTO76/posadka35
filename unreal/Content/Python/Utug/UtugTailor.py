"""Fit the original Utug suit before P35H packing and wardrobe extraction."""
import numpy as np

FIRST, END = 5658, 6985
# Compact LOD0 path from back rise to fly. Includes the stitch at the
# inseam junction which the source assigned to only one leg.
STITCH = (5827, 6196, 6197, 6158, 6198, 6164, 6167, 6200, 6201, 6202)


def _smooth(a, b, t):
    k = np.clip((t-a)/(b-a), 0., 1.)
    return k*k*(3.-2.*k)


def _relax(q, triangles, blend, steps):
    # One neighbour per welded edge, including at UV splits.
    pairs = np.column_stack((triangles.ravel(), np.roll(triangles, -1, axis=1).ravel()))
    edges = np.unique(np.sort(pairs, axis=1), axis=0)
    i, j = np.vstack((edges, edges[:, ::-1])).T
    degree = np.bincount(i)[:, None]
    if len(degree) != len(q) or np.any(degree == 0):
        raise ValueError('Unconnected fabric vertex')
    for _ in range(steps):
        total = np.zeros_like(q)
        np.add.at(total, i, q[j])
        q += blend[:, None]*(total/degree-q)


def _pattern(points, triangles, leg, seam):
    """Relax both overlapping inside panels with the outside silhouette pinned."""
    x, y, _ = points.T
    offset = np.maximum(0., 6.-leg*x)*_smooth(42, 19, abs(x))
    q = points.copy()
    q[:, 0] += leg*offset*_smooth(550, 680, y)*_smooth(900, 850, y)
    q[seam, 0] = 0.
    blend = _smooth(65, 13, abs(x))*_smooth(570, 770, y)*_smooth(914, 860, y)
    _relax(q, triangles, .49*blend, 4)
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
    # Let the inner edge of the underlap follow the chest with the rim.
    # Without this the fourth joint changes across the thin return seam.
    start = 985.
    if first == END:
        start -= 9.*_smooth(17, 10, x)*_smooth(-1, 8, x)*_smooth(90, 137, z)
    weights += _smooth(start, 1060, y)[:, None]*(old-weights)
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


def _surface(points, posed, tri, weld, *, whole=False):
    # Change shading normals only on the one-ring of the moved vertices.
    a, b, c = posed[tri].astype(float).transpose(1, 0, 2)
    area = np.cross(b-a, c-a)
    normals = np.zeros_like(posed, dtype=float)
    np.add.at(normals, tri.ravel(), np.repeat(area, 3, axis=0))
    lengths = np.linalg.norm(normals, axis=1)
    dirty = np.any(posed != points, axis=1)[tri].any(1)
    check = tri if whole else tri[dirty]
    if np.any(lengths[check] < 1.e-12):
        raise ValueError('Collapsed suit panel')
    normals /= np.maximum(lengths[:, None], 1.e-20)
    if np.any(((area if whole else area[dirty])*normals[check].sum(1)).sum(1) <= 0):
        raise ValueError('Folded suit panel')
    update = np.isin(weld, tri[dirty])
    return update, normals


def _jacket(body):
    # Relax the two sharp turns at the hem and the back vent. Keep the
    # upper placket, the buttons and the outer silhouette pinned.
    ids = np.arange(END, 13738)
    faces = body['triangles']
    inside = (faces >= END) & (faces < 13738)
    points, weld = np.unique(body['positions'][ids], axis=0, return_inverse=True)
    weld = weld.ravel()
    if (len(points) != 6060 or inside.all(1).sum() != 11767
            or np.any(inside.any(1) != inside.all(1))):
        raise ValueError('Unexpected Utug jacket topology')
    tri = weld[faces[inside.all(1)]-END]
    q = points.astype(float)*1000.
    x, y, z = q.T
    front = _smooth(65, 18, abs(x))*_smooth(940, 880, y)*_smooth(126, 143, z)
    rear = _smooth(45, 14, abs(x))*_smooth(1060, 1030, y)*_smooth(-66, -91, z)
    _relax(q, tri, .48*front+.35*rear, 12)
    posed = (np.rint(q*8.)/8000.).astype('<f4')
    # Two returns of the front seam. Lift the tiny lapel fold away from
    # its facing and recess the underlap where the waist flexes in a run.
    returns = weld[np.array([13597, 9658, 9659, 9665])-END]
    # Offsets in steps of 1/8 mm on the original packing grid.
    posed[returns, 2] = (np.rint(posed[returns, 2]*8000.) + [5, -9, -12, -12])/8000.
    update, normals = _surface(points, posed, tri, weld)
    body['positions'][ids] = posed[weld]
    body['normals'][ids[update]] = normals[weld[update]]
    _bind(body, body['positions'][ids].astype(float)*1000., ids,
          np.arange(len(ids)), END, 13738)


def fit(body):
    """Retain each UV chart and the source grid on both layers of the suit."""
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
    _jacket(body)
    posed = (q*.001).astype('<f4')
    update, normals = _surface(points, posed, tri, weld, whole=True)
    body['positions'][FIRST:END] = posed[weld]
    body['normals'][FIRST:END][update] = normals[weld[update]]
