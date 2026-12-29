"""Original interlocked silver-colour chain for Kasper's fitted collar.

Work in millimetres, Y up. Sweep a ball along each horizontal ray against
the actual neck and shirt. A rigid detail layer for this fit, not simulated
jewellery. No photos or additional textures.
"""
import numpy as np


def _dot(u, v):
    return np.sum(u*v, axis=-1)


def _unit(x):
    n = np.linalg.norm(x, axis=-1, keepdims=True)
    if np.any(n < 1.e-10):
        raise ValueError('Kasper chain frame')
    return x/n


def _ring(part, shirt=False, *, minimum=1465.):
    tri = part['triangles']
    if shirt:
        tri = tri[part['kind'][tri[:, 0]] == 1]
    t = part['positions'][tri].astype('f8')*1000 - [0., 0., 42.]
    return t[(t[:, :, 1].min(1) < 1590) & (t[:, :, 1].max(1) > minimum)]


def _hit(p, d, radius):
    """Outermost centre of a ball touching a triangle face, edge or vertex.
    p contains candidate triangles translated to the current ray's origin.
    """
    a, b, c = p.transpose(1, 0, 2)
    n = _unit(np.cross(b-a, c-a))
    nd = n@d
    t = (_dot(a, n)+radius*np.sign(nd))/np.where(np.abs(nd) > 1.e-12, nd, np.nan)
    at = t[:, None]*d
    inside = np.ones(len(p), bool)
    for i, j in ((a, b), (b, c), (c, a)):
        inside &= _dot(np.cross(j-i, at-i), n) >= -1.e-10
    best = t[inside & (t > 0)].max(initial=0.)
    start = p.reshape(-1, 3)
    depth = start@d
    disc = radius**2 - _dot(start, start) + depth**2
    ok = disc >= 0
    best = max(best, (depth[ok]+np.sqrt(disc[ok])).max(initial=0.))
    edge = _unit(np.roll(p, -1, axis=1).reshape(-1, 3)-start)
    u = start-_dot(start, edge)[:, None]*edge
    v = d-(edge@d)[:, None]*edge
    aa, ab = _dot(v, v), _dot(u, v)
    disc = ab**2-aa*(_dot(u, u)-radius**2)
    ok = (disc >= 0) & (aa > 1.e-12)
    t = (ab[ok]+np.sqrt(disc[ok]))/aa[ok]
    along = _dot(t[:, None]*d-start[ok], edge[ok])
    length = np.linalg.norm(np.roll(p, -1, axis=1).reshape(-1, 3)-start, axis=1)
    return max(best, t[(along >= 0) & (along <= length[ok])].max(initial=0.))


def _path(head, body):
    neck, shirt = _ring(head), _ring(body, True)
    solid = np.concatenate((neck, shirt, _ring(body)))
    phi = np.arange(360)*np.pi/180
    d = np.stack((np.sin(phi), np.zeros_like(phi), np.cos(phi)), axis=1)
    # Sample the top edge in the same radial planes as the support mesh.
    a, b = shirt.reshape(-1, 3), np.roll(shirt, -1, axis=1).reshape(-1, 3)
    heights = []
    for axis in d:
        across = [axis[2], 0, -axis[0]]
        u, v = a@across, b@across
        ok = (u >= 0) != (v >= 0)
        cut = a[ok]+(b[ok]-a[ok])*(u[ok]/(u[ok]-v[ok]))[:, None]
        heights.append(cut[cut@axis > 0, 1].max())
    height = np.asarray(heights)
    if height.min() < 1490 or height.max() > 1570:
        raise ValueError('Unknown Kasper collar')
    # Keep the central dip close to the seam under the chin.
    for _ in range(5):
        height = (np.roll(height, 2)+2*height+np.roll(height, -2))*.25
    height += 4.6 - 1.25*np.cos(phi) - 32.*np.maximum(np.cos(phi), 0.)**2
    path, slopes = [], []
    radius = 3.16
    low, high = solid[:, :, 1].min(1), solid[:, :, 1].max(1)
    for y, axis in zip(height, d):
        t = solid[(high >= y-radius-.5) & (low <= y+radius+.5)] - [0., y, 0.]
        side = t@[axis[2], 0, -axis[0]]
        t = t[(side.min(1) <= radius) & (side.max(1) >= -radius) & ((t@axis).max(1) > 0)]
        r = _hit(t, axis, radius)
        if not 60 < r < 150:
            raise ValueError('No neck support')
        path.append(axis*r+[0., y, 42.])
        # Approximate the support normal by differentiating the offset
        # surface in height. The remaining degree of freedom is fixed
        # by the tangent of the necklace itself.
        slope = _hit(t-[0, .5, 0], axis, radius)-_hit(t+[0, .5, 0], axis, radius)
        slopes.append(np.clip(slope, -1., 1.))
    # Ease the direction change where links roll off the shirt lip onto
    # skin. Keep enough room for the short transition between normals.
    rates = np.asarray(slopes)
    travel = np.abs(np.roll(rates, -3)-np.roll(rates, 3))
    turn = np.minimum(1., np.maximum(0., (travel-.28)*1.2))
    for _ in range(4):
        turn = (np.roll(turn, 1)+2*turn+np.roll(turn, -1))*.25
    return np.array(path)+d*(turn[:, None]*.57), rates


def _links(path, slopes):
    # Arc-length spacing. Adjacent rings turn by 90 degrees. Always use
    # an even count so the last pair closes like every other pair.
    p = np.vstack((path, path[0]))
    arc = np.r_[0., np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1))]
    count = 2*round(arc[-1]/12.75)
    pitch = arc[-1]/count
    if not 92 <= count <= 118:
        raise ValueError('Kasper necklace outside fit range')
    s = np.arange(count)*pitch
    centres = np.column_stack([np.interp(s, arc, v) for v in p.T])
    tangent = _unit(np.roll(centres, -1, 0)-np.roll(centres, 1, 0))
    rate = np.interp(s, arc, np.r_[slopes, slopes[:1]])
    for _ in range(5):
        rate = (np.roll(rate, 1)+2*rate+np.roll(rate, -1))*.25
    radial = _unit((centres-[0, 0, 42])*[1, 0, 1])
    up = _unit(np.cross(radial-[0, 1, 0]*rate[:, None], tangent))
    off = np.cross(up, tangent)
    cross = _unit(up + off*np.where(np.arange(count)[:, None]%2, 1., -1.))
    phi = np.arange(14)*2*np.pi/14
    major, minor = .5*pitch+1.18, 2.56
    u, v = np.cos(phi)[:, None], np.sin(phi)[:, None]
    ring = centres[:, None] + major*u*tangent[:, None] + minor*v*cross[:, None]
    outward = _unit(minor*u*tangent[:, None] + major*v*cross[:, None])
    normal = np.cross(tangent, cross)
    roll = np.arange(6)[:, None]*np.pi/3
    n = outward[:, :, None]*np.cos(roll)+normal[:, None, None]*np.sin(roll)
    xyz = ring[:, :, None] + .81*n
    i = np.arange(n.size//3).reshape(n.shape[:-1])
    j, k = np.roll(i, -1, 1), np.roll(i, -1, 2)
    q = np.roll(j, -1, 2)
    tri = np.stack((i, j, k, k, j, q), axis=-1).reshape(-1, 3)
    shade = .96 + .04*np.sin(np.arange(count)*2.86)
    color = np.empty(n.shape[:-1]+(4,))
    color[:, :, :, :3] = np.array([139, 143, 149])*shade[:, None, None, None]
    color[:, :, :, 3] = 58
    return xyz.reshape(-1, 3), n.reshape(-1, 3), tri, color.reshape(-1, 4)


def build(head, body):
    """Return indexed arrays for merging with the rigid P35H detail layer."""
    xyz, normals, tri, colors = _links(*_path(head, body))
    uv = (xyz - [0, 1530, 40]) @ np.array([[1., .37], [.41, .29], [.17, 1.]])/340 + .5
    return dict(positions=(xyz*.001).astype('<f4'), normals=normals.astype('<f4'),
                uv=uv.astype('<f4'), triangles=tri.astype('<i4'), colors=np.rint(colors).astype('u1'),
                joints=np.tile(np.array([4, 0, 0, 0], 'u1'), (len(xyz), 1)),
                weights=np.tile(np.array([255, 0, 0, 0], 'u1'), (len(xyz), 1)))
