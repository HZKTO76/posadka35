"""Forearm pronation and finger pads for Kasper's standing pose, in mm."""
import numpy as np

from KasperStance import _smooth as ease


def _turn(points, pivot, axis, radians):
    axis = axis / np.linalg.norm(axis)
    a = radians[:, None]
    v = np.cross(axis, points-pivot)
    return points+np.sin(a)*v+(1.-np.cos(a))*np.cross(axis, v)


def _edges(p, tri, ids):
    # UV duplicates must receive exactly the same displacement.
    xyz, first, weld = np.unique(p[ids], axis=0, return_index=True, return_inverse=True)
    weld = weld.ravel()
    lookup = np.full(len(p), -1)
    lookup[ids] = weld
    faces = lookup[tri]
    faces = faces[(faces >= 0).all(1)]
    return xyz, first, weld, faces.ravel(), np.roll(faces, -1, 1).ravel()


def _rays(p, tri, ids):
    # Four separate rays share one finger joint. Split by mesh connectivity
    # before the palm rolls, when depth still runs from little finger to index.
    xyz, _, weld, i, j = _edges(p, tri, ids)
    label = np.arange(len(xyz))
    while True:
        prev = label.copy()
        np.minimum.at(label, i, label[j])
        np.minimum.at(label, j, label[i])
        label = label[label]
        if np.array_equal(prev, label):
            break
    groups = [ids[label[weld] == k] for k in np.unique(label)]
    if len(groups) != 4:
        raise ValueError('Expected four separate fingers on Kasper hand')
    return sorted(groups, key=lambda ray: p[ray, 2].mean())


def _pad(rest, q, ids, weight, *, thumb=False):
    # Local rigid registration of the distal phalanx. Pull the nail and
    # pulp back into proportion without locking the proximal finger joints.
    xyz, first, weld = np.unique(q[ids], axis=0, return_index=True, return_inverse=True)
    src = rest[ids[first]].astype(float)*1000.
    centred = src-src.mean(0)
    axis = np.linalg.svd(centred, full_matrices=False)[2][0]
    u = centred@axis * (-1. if axis[1] > 0. else 1.)
    distal = u > np.percentile(u, 34.)
    a, b = src[distal].mean(0), xyz[distal].mean(0)
    left, _, right = np.linalg.svd((src[distal]-a).T@(xyz[distal]-b))
    rotation = left@right
    if np.linalg.det(rotation) <= 0.:
        raise ValueError('Mirrored distal phalanx')
    width = 1.075 if thumb else 1.035
    target = (src-a)@rotation*width+b
    blend = ease(-19., 10., u) if thumb else ease(-17., 6., u)
    blend *= ease(63., 160., weight[ids[first]])
    q[ids] += ((target-xyz)*blend[:, None])[weld.ravel()]


def _oppose(q, tri, weight, axis):
    # Blend across the thenar web by distance along the skin. A spatial
    # falloff could pull the nearby index finger along with the thumb.
    ids = np.flatnonzero(weight)
    xyz, first, weld, i, j = _edges(q, tri, ids)
    i, j = np.r_[i, j], np.r_[j, i]
    distal = weight[ids[first]] >= 128
    base = np.unique(i[distal[i] & ~distal[j]])
    if len(base) != 11:
        raise ValueError('Unexpected thenar attachment')
    span = np.linalg.norm(xyz[i]-xyz[j], axis=1)
    d = np.full(len(xyz), 42.)
    d[base] = 0.
    while True:
        prev = d.copy()
        np.minimum.at(d, i, d[j]+span)
        if np.array_equal(d, prev):
            break
    amount = ease(-29., 40., np.where(distal, d, -d))
    q[ids] = _turn(xyz, xyz[base].mean(0), axis, np.linalg.norm(axis)*.93*amount)[weld]


def _carpus(p, q, tri, arm):
    ids = np.flatnonzero(arm & (p[:, 1] > 721.) & (p[:, 1] < 918.))
    xyz, first, weld, i, j = _edges(p, tri, ids)
    degree = np.bincount(i, minlength=len(xyz))
    y = xyz[:, 1]
    blend = .355*ease(754., 792., y)*ease(866., 826., y)
    a = q[ids[first]]
    for _ in range(5):
        total = np.zeros_like(a)
        np.add.at(total, i, a[j])
        a += (blend/np.maximum(1, degree))[:, None]*(total-degree[:, None]*a)
    q[ids] = a[weld]


def fit(body, posed):
    from KasperHang import _curve
    p = posed.astype(float)*1000.
    q = p.copy()
    arm = (body['kind'] == 0) & (p[:, 1] < 1150.)
    tri = body['triangles']
    tri = tri[arm[tri].all(1)]
    rest = body['finger_rest']

    def weight(joint):
        return ((body['joints'] == joint)*body['weights']).sum(1)

    for side, top, fingers, roll, axis in ((-1, 9, 22, 1.36, [.55, 0., -.257]),
                                          (1, 5, 21, 1.01, [.52, 0., .234])):
        w = weight(fingers)
        rays = _rays(p, tri, np.flatnonzero(arm & (w >= 65)))
        offsets = ([0., .7, 1.], [0., 0., .5], [0., 1., .5], [0., -7., -1.8])
        for ids, offset in zip(rays, offsets):
            _pad(rest, q, ids, w)
            q[ids] += ease(65., 237., w[ids])[:, None]*offset
        _oppose(q, tri, weight(fingers+2), axis)

        # Estimate the arm axis from the actual shared influence rings.
        # Keep a small finger curl and let the twist die out at the elbow.
        elbow, wrist, knuckle = [p[arm & (weight(k) > 67) & (weight(k+1) > 67)].mean(0)
                                 for k in range(top, top+3)]
        direction = .68*(wrist-elbow)/250.+.32*(knuckle-wrist)/100.
        mask = arm & (p[:, 0]*side > 0.)
        down = (p[mask]-wrist)@direction/np.linalg.norm(direction)
        hand = q[mask]
        reach = (hand-knuckle)@[-.15*side, -.97, .21]
        hand = _turn(hand, knuckle+[0., -24., 5.], [.26*side, .19, .96],
                     -side*.222*ease(5., 72., reach))
        hand = _turn(hand, wrist, direction, side*roll*ease(-217., 9., down))
        y = p[mask, 1]
        hand[:, 0] += side*8.*ease(869., 828., y)*ease(756., 821., y)
        shifts = ([0., 1., 2., -1., 1., .4, -.6, 0., 0.] if side < 0 else
                  [0., 1., 2., -4., -1., 2., 1., 0., 0.])
        hand[:, 0] += side*_curve(hand[:, 1], [740., 805., 830., 860., 890., 920., 950., 980., 1010.], shifts)
        q[mask] = hand

    _carpus(p, q, tri, arm)
    # Thumbs span the palm blend. Fit their tips only after the wrist settles.
    for joint in (24, 23):
        w = weight(joint)
        _pad(rest, q, np.flatnonzero(w >= 65), w, thumb=True)
    out = posed.copy()
    out[arm] = q[arm]*.001
    return out
