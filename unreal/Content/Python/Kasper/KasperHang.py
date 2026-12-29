"""Relax the hanging forearms and fingers of Kasper's standing P35H portraits."""
import numpy as np
from KasperCloth import _smooth as ease
from KasperStance import _normals
from KasperSeat import _knuckles


def _curve(y, heights, shifts):
    # Centred tangents on a non-uniform grid, flat where the sleeve is
    # anchored and a rigid translation below the wrist.
    x = np.asarray(heights, float)
    v = np.asarray(shifts, float)
    tangent = np.r_[0., (v[2:]-v[:-2])/(x[2:]-x[:-2]), 0.]
    i = np.searchsorted(x, y).clip(1, len(x)-1)
    d = x[i]-x[i-1]
    t = ((y-x[i-1])/d).clip(0., 1.)
    return ((1.-t)**2*((1.+2.*t)*v[i-1]+t*d*tangent[i-1]) +
            t*t*((3.-2.*t)*v[i]+(t-1.)*d*tangent[i]))


def fit(body):
    p = body['positions'].copy()
    p[body['finger_ids']] = body['finger_pose']
    arm = (body['kind'] == 0) & (p[:, 1] < 1.15)
    points = p[arm].astype(float)*1000.
    sign = np.sign(points[:, 0])
    a, y, z = points.T
    a = abs(a)
    # Restore the forearm axis in both projections, keeping space for the
    # abdomen behind each sleeve. The left elbow has a little more room.
    knots = (816., 850., 880., 905., 940., 977., 1012., 1052., 1093., 1125., 1150.)
    lateral = _curve(y, knots, (35., 38., 35., 25., 10., -3., -7., -4., -1., 0., 0.))
    lateral += sign*_curve(y, knots, (-3., -3., -2., -1., -1., -2., -2., -2., -1., 0., 0.))
    depth = _curve(y, knots, (-24., -16., -3., 0., 4., 1., -5., -12., -7., -1., 0.))
    depth -= sign*_curve(y, knots, (7., 9., 6., 3., 1., 0., 0., 0., 0., 0., 0.))
    lateral += 5.*ease(373., 290., a)*ease(930., 998., y)*ease(1090., 1040., y)
    # Turn the palms toward the thighs.
    angle = (.428+.023*sign)*ease(1025., 836., y)
    c, s = np.cos(angle), np.sin(angle)
    u = a-(315.+5.*sign)-.25*np.maximum(y-861., 0.)
    v = z-(110.+19.*sign)+.34*np.maximum(y-861., 0.)
    a += (c-1.)*u-s*v
    z += s*u+(c-1.)*v
    # Reduce the splay along the knuckle line toward the fingertips.
    spread = (a-(345.+5.*sign))*0.26+(z-(148.+20.*sign))*.966
    tuck = spread*.16*ease(767., 680., y)
    a -= .26*tuck
    z -= .966*tuck
    carry = ease(879., 748., y)
    lateral += (10.5+1.2*sign)*carry
    depth += (16.+4.*sign)*carry
    q = p.copy()
    q[arm] = np.column_stack((sign*(a+lateral), y, z+depth))*.001
    import KasperWristRoll
    q = KasperWristRoll.fit(body, q)
    return _knuckles(dict(body, positions=q, normals=_normals(body, q)), weld=True)
