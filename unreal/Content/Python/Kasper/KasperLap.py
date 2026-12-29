"""Bent trouser legs on Kasper's existing cage. P35H coordinates in mm."""
import numpy as np

from KasperCloth import _shirt
from KasperStance import _smooth as ease, _normals

SEAT_MM = 696.
FLOOR_MM = 266.


def _plant(p):
    # Measured support triangle in one original sole, mirrored on the other.
    # Undo the slight roll and pitch about the ankle as a rigid motion.
    heel, outer, ball = np.array([[69.75, .25, -10.], [109.125, .375, 12.25],
                                  [116.5, -1., 87.]])
    up = np.cross(ball-heel, outer-heel)
    up /= np.linalg.norm(up)
    right = np.cross(up, [0., 0., 1.])
    right /= np.linalg.norm(right)
    local = p.copy()
    local[:, 0] = abs(local[:, 0])
    ankle = np.array([98., 95., 0.])
    basis = np.stack((right, up, np.cross(right, up)))
    q = (local-ankle)@basis.T+ankle
    # Retain the original lowest point of -1.75 mm until the seat lift.
    q[:, 1] -= (heel-ankle)@up+ankle[1]+1.75
    q[:, 0] *= np.sign(p[:, 0])
    return p+ease(340., 230., p[:, 1, None])*(q-p)


def _bend(p):
    p = _plant(p)
    x, y, z = p.T
    q = p.copy()
    # Arc from the pelvis to the lap. Leave the standing waistline fixed.
    pivot, high, lap = 214., 896., 700.
    upper, low = 575., 375.
    # The outer fabric travels farther around the hips. Distribute
    # that stretch over the rear panel rather than the top edge alone.
    rear = ease(45., -74., z)
    y = y+12.*rear*ease(high, 805., y)*ease(630., 840., y)
    hip = (y < high) & (y >= lap)
    u = ease(high+14., lap, y)
    a = (high-y)*(.5*np.pi/(high-lap))
    r = (pivot-z)*(1.-u)+(111.-.67*(z-29.))*u
    q[hip, 1] = (high-r*np.sin(a))[hip]
    q[hip, 2] = (pivot-r*np.cos(a))[hip]

    # Bend over the knee with a finite inside radius. Below the calf,
    # the sole, upper, socks and hem retain the same rigid transform.
    rise = FLOOR_MM+1.75
    radius = (upper-low)*2./np.pi
    forward = pivot+lap-upper
    height = low+rise
    shin = y < low
    t = (y-low)/radius
    knee = (y >= low) & (y < upper)
    f = ease(low, upper, y)
    r = radius+(z+17.-24.*f)*(1.-.20*f)
    q[knee, 1] = (height+r*np.sin(t))[knee]
    q[knee, 2] = (forward+r*np.cos(t))[knee]
    q[shin, 1] = y[shin]+rise
    q[shin, 2] = forward+radius+z[shin]+17.

    # Flatten the thigh against the seat and ease into the patella.
    thigh = (y >= upper) & (y < lap)
    v = ease(lap, upper, y)
    q[thigh, 2] = pivot+lap-y[thigh]
    q[thigh, 1] = ((1.-v)*(high-111.+.67*(z-29.))+
                    v*(height+radius+.80*(z-7.)))[thigh]

    # Relax the knees apart and turn both feet slightly outwards.
    side = np.sign(x)
    yaw = side*.12*ease(465., 255., y)
    q[:, 0] += side*90.*ease(818., 465., y)+(x-side*98.)*(np.cos(yaw)-1.)+(z+17.)*np.sin(yaw)
    q[:, 2] += (z+17.)*(np.cos(yaw)-1.)-(x-side*98.)*np.sin(yaw)

    # Spread the compression at the groin and hold the rear pocket back.
    front = ease(10., 142., z)
    q[:, 1] += 18.*rear*ease(high, high-34., y)*ease(812., 880., y)
    q[:, 2] -= 48.*rear*ease(high, 739., y)*ease(535., 770., y)
    q[:, 2] += 61.*front*ease(853., 685., y)*ease(482., 713., y)
    q[:, 1] -= 16.*rear*ease(860., 765., y)*ease(540., 656., y)
    # Ease out the front crease. Move the opposing fold down the calf
    # without pulling the rigid ankle opening into the bend.
    q[:, 1] -= 8.*front*ease(high, 820., y)*ease(605., 805., y)
    q[:, 1] -= 27.*rear*ease(232., 340., y)*ease(557., 286., y)
    # Continuous support profile behind the knee with a small positive
    # clearance so that the upholstery can meet the cloth without clipping.
    d = q[:, 1]-SEAT_MM
    q[:, 1] += .5*(np.sqrt(d*d+9.)-d)*ease(493., 575., y)*ease(high, 850., y)
    return q


def fit(body):
    """Apply only to trousers, socks and shoes after the standing fit."""
    active = ((body['kind'] == 1) & ~_shirt(body)) | (body['kind'] == 2)
    posed = body['positions'].copy()
    posed[active] = .001*_bend(posed[active].astype(float)*1000.)
    return dict(body, positions=posed, normals=_normals(body, posed))
