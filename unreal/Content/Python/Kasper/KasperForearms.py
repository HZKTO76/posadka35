"""Rest Kasper's hands over the lap of the seated grey-shirt portrait."""
import numpy as np

from KasperCloth import _shirt, _smooth as ease
from KasperStance import _normals


def _pronate(delta, a, y, z, s):
    """Rotate around the forearm axis in a frame mirrored at the sternum."""
    axis = np.array([-.4, -.54, .74])
    axis /= np.linalg.norm(axis)
    angle = (1.32+.03*s)*ease(1105., 877., y)
    pivot = np.column_stack((a-265., y-944.-5.*s, z-355.+5.*s))
    rotated = delta.copy()
    rotated[:, 0] *= s
    v = np.cross(axis, pivot+rotated)
    rotated += v*np.sin(angle)[:, None]+np.cross(axis, v)*(1.-np.cos(angle))[:, None]
    rotated[:, 0] *= s
    return rotated


def _round_elbows(body, arm, posed):
    """Diffuse the tight skin bend over adjacent rings across UV splits."""
    p = body['positions']
    tri = body['triangles']
    tri = tri[arm[tri].all(1)]
    ids, f = np.unique(tri, return_inverse=True)
    _, first, weld = np.unique(p[ids], axis=0, return_index=True, return_inverse=True)
    weld = weld.ravel()
    t = weld[f.reshape(-1, 3)]
    edges = np.stack((t, np.roll(t, 1, axis=1)), axis=-1).reshape(-1, 2)
    edges = np.unique(np.sort(edges, axis=1), axis=0)
    i, j = np.vstack((edges, edges[:, ::-1])).T
    bound = p[ids[first]]
    weights = 1./np.linalg.norm(bound[i]-bound[j], axis=1)
    weights /= np.bincount(i, weights)[i]
    a, y, _ = bound.astype(float).T*1000.
    relax = ease(915., 1030., y)*ease(1210., 1135., y)*ease(285., 346., abs(a))
    points = posed[ids[first]].astype(float)
    for _ in range(5):
        total = np.zeros_like(points)
        np.add.at(total, i, weights[:, None]*points[j])
        points += .50*relax[:, None]*(total-points)
    posed[ids] = points[weld]


def fit(body):
    """Deform the grey jersey and arms in P35H millimetres, before chest compression."""
    p = body['positions']
    q = p.copy()
    x, y, z = p.astype(float).T*1000.
    arm = (body['kind'] == 0) & (y < 1400.)
    shirt = _shirt(body)
    s = np.sign(x)
    a = abs(x)
    # Separate the moving sleeve from the torso by distance across the
    # shoulder, sharing the same deformation with the skin below the cuff.
    blend = ease(185.+.37*np.clip(z, 0., 350.), 342., a)
    attached = blend*ease(1020., 1170., y)
    weight = np.where(arm, attached+(1.-attached)*ease(1190., 1065., y), shirt*attached)
    dy, dz, dx = y-1092., z-17.-7.*s, a-360.-4.*s
    pitch = .55-.043*s
    turn = .245+.018*s
    # Tip the upper arms forward and lift the shoulders into a gentler
    # slope. Ease the bend out across the sleeve and into the shoulder cap.
    lift = 38.-2.*s
    depth = 145.-13.*s
    cos, sin = np.cos(pitch), np.sin(pitch)
    bent = ease(1161., 1057., y)
    up = lift+(cos-1.)*dy+sin*dz
    above = lift+ease(1446., 1190., y)*(.255*dz-.085*dy)
    shift_y = above+(up-above)*bent
    shift_z = depth+(cos-1.)*dz-sin*dy
    roll = depth*ease(1415., 960., y)
    shift_z = roll+(shift_z-roll)*bent
    # Adduct the forearms independently while leaving the hand grip rigid.
    yaw = turn*ease(1135., 883., y)
    u, v = np.cos(yaw), np.sin(yaw)
    reach = dz+shift_z-depth
    shift_x = (u-1.)*dx-v*reach
    shift_x += arm*ease(1184., 1110., y)*ease(990., 1080., y)*13.*ease(440., 325., a)
    shift_y -= arm*(37.-8.*s)*ease(1155., 875., y)
    shift_z += v*dx+(u-1.)*reach
    delta = np.column_stack((s*shift_x, shift_y, shift_z))*weight[:, None]
    # Shoulder muscle lifts together with the sleeve. The arm nearer
    # the camera rolls forward, stopping short of the chain and collar.
    upper = (arm | shirt)*ease(185.+.37*np.clip(z, 0., 180.), 318., a)
    delta[:, 1] += upper*ease(1180., 1415., y)*(33.+17.*s)
    delta[:, 2] += upper*ease(960., 1210., y)*ease(1520., 1360., y)*37.
    front = ease(30., 180., z)
    cap = (arm | shirt)*ease(136., 182., x)*(1.-front*ease(345., 250., x))
    delta[:, 1] += cap*ease(1220., 1450., y)*(44.+8.*ease(175., 224., x)-29.*ease(220., 293., x))
    delta[:, 2] += cap*ease(1240., 1440., y)*27.*ease(174., 265., x)

    # The trapezius fills the dip between the rolled collar and the raised
    # shoulder. Feather across the back while keeping the tuck at the chain.
    edge = 136.-4.*ease(-6., 20., z)*ease(69., 44., z)
    slope = ease(edge, 147., x)*(1.-front)*ease(1365., 1510., y)
    delta[:, 1] += shirt*slope*(11.*ease(233., 206., x)+10.*ease(171., 147., x))

    far = (arm | shirt)*ease(147., 238., -x)*(1.-front*ease(345., 250., -x))
    delta[:, 1] += far*ease(1200., 1440., y)*36.

    # The near armpit folds obliquely underneath the sleeve. Move both
    # sides of the crease together to avoid closing the physical gap.
    front = ease(85., 180., z)
    side = ease(185.+66.*front, 255.+84.*front, x+delta[:, 0])*ease(407., 303., x)
    side *= ease(1378., 1225., y)*ease(944., 1080., y)
    delta[:, 0] -= (arm | shirt)*side*23.*np.tanh((z+delta[:, 2]-78.)/64.)
    # Compress the upper arm slightly inside the gathered cotton.
    muscle = arm*ease(1150., 1210., y)*ease(1390., 1320., y)
    delta[:, 2] -= muscle*.058*(z+1.)
    delta[:, 0] -= muscle*.058*s*(a-321.)
    delta[arm] = _pronate(delta[arm], a[arm], y[arm], z[arm], s[arm])
    delta[arm, 1] -= 2.*ease(1070., 875., y[arm])
    q += (delta*.001).astype(q.dtype)
    _round_elbows(body, arm, q)
    return dict(body, positions=q, normals=_normals(body, q))
