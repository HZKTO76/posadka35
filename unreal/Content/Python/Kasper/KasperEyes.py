"""Corneal caps, limbus and iris colours for the P35H Eye section.

Pass the 'eyes' dictionary from KasperHead.decode(). Metres in bind space,
+Y up, +Z out. The P35H opaque eye material consumes linear RGB and roughness.
"""
import numpy as np

_IRIS = .00595
_SIDES = 72
# Dense sampling at pupil and limbus, dimensions in mm.
_FRONT = np.array([.68, 1.28, 1.82, 2.11, 2.27, 2.44, 2.62, 2.86, 3.15, 3.51,
                   3.94, 4.36, 4.78, 5.14, 5.42, 5.71, 5.91, 6.06, 6.23, 6.60])*.001
_REAR = 1.75  # cut hidden part at the same angle as the project
_EXTRA = 14


def _smooth(start, end, x):
    s = np.clip((x-start)/(end-start), 0., 1.)
    return s*s*(3.-2.*s)


def _paint(rho, phi, base, side):
    """One continuous opaque surface. No highlights are baked in."""
    mm = rho*1000.
    # Keep the two eyes close in tone, but give the radial fibres separate phases.
    r = rho / _IRIS
    fibre = (.22*np.sin(27.*phi+side*.42+1.7*r) + .14*np.cos(16.*phi+side*2.8-3.5*r)
             + .11*np.sin(7.*phi+.84*side-1.25*r))
    # Warm inner collarette, low-albedo outer band, pupil.
    inner = 1.-_smooth(.44, .76, r)
    iris = base * (1.+inner[:, None]*[.28, .04, -.21])
    iris *= ((.90+fibre)*(1.-.73*_smooth(.78, .99, r)))[:, None]
    iris *= (1.+.14*np.exp(-((mm-3.12-.16*np.sin(9.*phi))/.27)**2))[:, None]
    pupil = _smooth(2.18, 2.57, mm)[:, None]
    iris = iris*pupil + np.array([.0035, .0028, .0028])*(1.-pupil)
    outer = _smooth(7., 14., mm)
    sclera = np.array([.425, .372, .342])*(1.-outer[:, None]*[.58, .66, .68])
    # Increase warmth at the nasal poles. Attenuate the sclera behind the lids.
    corner = _smooth(9.4, 13., -side*mm*np.cos(phi))
    sclera *= 1.-corner[:, None]*[.08, .30, .35]
    sclera *= (1.-.12*np.exp(-((mm-6.25)/.38)**2))[:, None]
    edge = _smooth(5.79, 6.23, mm)[:, None]
    rgb = iris*(1.-edge)+sclera*edge
    rgb *= (1.-.35*_smooth(1., 5., mm*np.sin(phi)))[:, None]
    rough = .103+.107*_smooth(5.9, 8., mm)
    return np.floor(np.clip(np.column_stack((rgb, rough)), 0., 1.)*255.+.5).astype('u1')


def _surface(center, radius, rise, base, index):
    angle = np.arcsin(_FRONT/radius)
    angle = np.concatenate([angle, np.linspace(angle[-1], _REAR, _EXTRA+1)[1:]])
    # A single shared vertex at the pole avoids zero-area triangles.
    theta = np.r_[0., np.repeat(angle, _SIDES)]
    phi = np.r_[0., np.tile(np.arange(_SIDES)*(2.*np.pi/_SIDES), len(angle))]
    dx, dy = np.cos(phi), np.sin(phi)
    rho = radius*np.sin(theta)
    depth = radius*np.cos(theta)
    # The fitted globe radius and the measured front vertex are independent.
    # The height and derivative of the extra dome both reach zero at the limbus.
    cap = np.maximum(0., 1.-(rho/_IRIS)**2)
    xyz = np.column_stack((dx*rho, dy*rho, depth + rise*cap**2))
    nr = rho + 4.*rise*cap*rho*depth/_IRIS**2
    normals = np.column_stack((dx*nr, dy*nr, depth))
    normals /= np.linalg.norm(normals, axis=1)[:, None]
    side = 1. if index == 0 else -1.
    # Aim both rest axes at a common point 2.4 m ahead, slightly below
    # globe height to centre the pupil in the measured asymmetric opening.
    axis = np.array([0., 1.660-.158, 2.535])-center
    axis /= np.linalg.norm(axis)
    right = np.cross([0., 1., 0.], axis)
    right /= np.linalg.norm(right)
    rotation = np.array([right, np.cross(axis, right), axis])
    # Polar disc in UV space. Arc length stays monotone beyond the equator.
    uv = .5 + .5*np.column_stack((dx, -dy))*(theta/_REAR)[:, None]
    ring = np.arange(1, len(theta), dtype='i4').reshape(-1, _SIDES)
    following = np.roll(ring, -1, axis=1)
    tip = np.stack((np.zeros(_SIDES, dtype='i4'), ring[0], following[0]), axis=1)
    strips = np.stack((ring[:-1], ring[1:], following[:-1],
                       following[:-1], ring[1:], following[1:]), axis=2)
    triangles = np.vstack((tip, strips.reshape(-1, 3)))
    joints = np.zeros((len(theta), 4), dtype='u1')
    weights = np.zeros_like(joints)
    joints[:, 0] = 25+index
    weights[:, 0] = 255
    return dict(positions=(xyz@rotation+center).astype('<f4'),
                normals=(normals@rotation).astype('<f4'), uv=uv.astype('<f4'),
                triangles=triangles, joints=joints, weights=weights,
                colors=_paint(rho, phi, base, side))


def build(eyes):
    """Create both eyes from the original measurements with one draw layer."""
    c = np.asarray(eyes['centers'], dtype='f8')
    r = np.asarray(eyes['radii'], dtype='f8')
    z = np.asarray(eyes['front_z'], dtype='f8')
    if c.shape != (2, 3) or r.shape != (2,) or z.shape != (2,):
        raise ValueError('Invalid eye dimensions')
    rise = z-c[:, 2]-r
    if not (c[0, 0] > 0 > c[1, 0] and np.all(np.linalg.norm(c, axis=1) < 1.8)
            and np.all(c[:, 1] >= 1.5) and np.all((r > .008) & (r < .022))
            and np.all((rise > 0.) & (rise < .0025))):
        raise ValueError('Invalid globe centres or measured corneal height')
    code = eyes['iris']
    if not isinstance(code, str) or len(code) != 7 or code[0] != '#' or not all(
            ch in '0123456789abcdefABCDEF' for ch in code[1:]):
        raise ValueError('Invalid iris colour')
    srgb = np.array(list(bytes.fromhex(code[1:])))/255.
    base = np.where(srgb <= .04045, srgb/12.92, ((srgb+.055)/1.055)**2.4)
    a, b = [_surface(c[i], r[i], rise[i], base, i) for i in range(2)]
    b['triangles'] += len(a['positions'])
    return {key: np.concatenate([a[key], b[key]]) for key in a}


def close_lids(neutral, blink):
    """Return an adjusted full-blink target, leaving the source poses intact.

    With the original two simultaneous blink morphs a slit survives beside
    each inner canthus. Extend only already descending vertices of the upper
    lid, over the nasal part of its sweep. Run before attaching eyelashes.
    """
    if (neutral['positions'].shape != blink['positions'].shape or
            not np.array_equal(neutral['triangles'], blink['triangles']) or
            not np.array_equal(neutral['source_vertex'], blink['source_vertex'])):
        raise ValueError('Mismatched eyelid topology')
    points = blink['positions'].copy()
    descent = (neutral['positions'][:, 1]-points[:, 1])*1000.
    for center in neutral['eyes']['centers']:
        x, y, z = ((blink['positions']-center)*1000.).T
        nasal = -x*np.sign(center[0])
        mask = (_smooth(0., 4., nasal)*_smooth(14., 10.5, nasal)
                *_smooth(.5, 3., descent)*_smooth(-.5, -3.5, y)*_smooth(6., 10., z))
        points[:, 1] -= .00065*mask

    # Recompute only affected normals, sharing the quad diagonal normal
    # across UV splits as in the neutral Catmull-Clark mesh.
    from KasperHead import _normals
    ids = blink['source_vertex']
    unique, first = np.unique(ids, return_index=True)
    if not np.array_equal(unique, np.arange(len(unique))):
        raise ValueError('Invalid source vertex order')
    normals = blink['normals'].copy()
    quads = ids[blink['triangles'].reshape(-1, 6)[:, [0, 1, 2, 5]]]
    touched = points[first, 1] != blink['positions'][first, 1]
    changed = np.zeros(len(first), dtype=bool)
    changed[quads[touched[quads].any(axis=1)]] = True
    corrected = _normals(points[first].astype('f8'), quads)
    normals[changed[ids]] = corrected[ids[changed[ids]]]
    return dict(blink, positions=points, normals=normals)
