"""Kasper's flat silver curb chain, tucked through the real shirt opening.

Distances are in P35H millimetres. The necklace is fitted to the portrait,
not simulated. Keep the original chain module for its skin support queries.
"""
import numpy as np

from KasperChain import _hit, _ring, _unit


def _collar(shirt, rays):
    # Find the actual high point of the folded collar along each radial cut,
    # including the thin turned edge between consecutive angular samples.
    a = shirt.reshape(-1, 3)
    b = np.roll(shirt, -1, axis=1).reshape(-1, 3)
    heights = []
    for ray in rays:
        across = [ray[2], 0., -ray[0]]
        u, v = a@across, b@across
        valid = (u >= 0) != (v >= 0)
        t = (u[valid]/(u[valid]-v[valid]))[:, None]
        intersection = a[valid]+t*(b[valid]-a[valid])
        heights.append(intersection[intersection@ray > 0., 1].max())
    y = np.asarray(heights)
    for _ in range(5):
        y = .25*(np.roll(y, 2)+2*y+np.roll(y, -2))
    return y


def _path(head, body, *, scooped=False):
    # Extend the support below the lowest tucked link on the red tee.
    minimum = 1427. if scooped else 1465.
    neck = _ring(head, minimum=minimum)
    phi = np.deg2rad(np.arange(360))
    rays = np.stack((np.sin(phi), np.zeros_like(phi), np.cos(phi)), axis=1)
    collar = _collar(_ring(body, True, minimum=minimum), rays)
    # At the front the chain slips between the neck and the top of the
    # knit. Leave a small asymmetry and reduce the standoff in both slots.
    u = np.cos(np.deg2rad(40. if scooped else 37.))-np.cos(phi-.025)
    t = np.tanh(6.*u)
    height = collar+84.*t/(10.+4.*t)  # -14 mm under the front, +6 mm behind.
    if scooped:
        # The steeper neckline already provides a channel. A shallower
        # radial dip here keeps the inside of each link off the throat.
        distance = 1.18-.10*np.exp(-(u/.16)**2)
    else:
        distance = 1.15-.38*np.exp(-(u/.108)**2)
    low, high = neck[:, :, 1].min(1), neck[:, :, 1].max(1)
    path, slopes = [], []
    for y, axis, radius in zip(height, rays, distance):
        band = radius+.6
        skin = neck[(high >= y-band) & (low <= y+band)]-[0., y, 0.]
        side = skin@[axis[2], 0., -axis[0]]
        skin = skin[(side.min(1) <= band) & (side.max(1) >= -band) & ((skin@axis).max(1) > 0)]
        reach = _hit(skin, axis, radius)
        if not 60. < reach < 150.:
            raise ValueError('Kasper chain missing neck support')
        path.append(axis*reach+[0., y, 42.])
        delta = [0., .5, 0.]
        slope = _hit(skin-delta, axis, radius)-_hit(skin+delta, axis, radius)
        slopes.append(np.clip(slope, -1.5, 1.5))
    return np.asarray(path), np.asarray(slopes)


def _mesh(path, slopes, *, scooped=False):
    # Equal arc-length pitch. Each oval climbs over the next link along
    # one side and passes underneath on its return, including the last pair.
    count = 112
    p = np.vstack((path, path[0]))
    arc = np.r_[0., np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1))]
    pitch = arc[-1]/count
    s = np.arange(count)*pitch
    centres = np.column_stack([np.interp(s, arc, v) for v in p.T])
    tangent = _unit(np.roll(centres, -1, axis=0)-np.roll(centres, 1, axis=0))
    rate = np.interp(s, arc, np.r_[slopes, slopes[0]])
    for _ in range(4):
        rate = .25*(np.roll(rate, 1)+2*rate+np.roll(rate, -1))
    radial = _unit((centres-[0., 0., 42.])*[1., 0., 1.])
    up = _unit(np.cross(radial-[0., 1., 0.]*rate[:, None], tangent))
    outer = np.cross(tangent, up)
    phi = np.arange(14)*2*np.pi/14
    phi -= .075*np.sin(2.*phi)
    # A flatter wire and a little more twist let successive links pass
    # each other where the scooped collar turns steeply over the shoulder.
    major = .5*pitch+1.1
    minor, twist, width, gauge = ((2.40, .47, .50, .22) if scooped
                                  else (2.35, .43, .555, .24))
    u, v = np.cos(phi)[:, None], np.sin(phi)[:, None]
    ring = (centres[:, None]+major*u*tangent[:, None]+minor*v*up[:, None]
            +twist*(2.*u*v)*outer[:, None])
    rim = _unit(minor*u*tangent[:, None]+major*v*up[:, None])
    roll = np.arange(6)[:, None]*2.*np.pi/6
    xyz = (ring[:, :, None]+width*rim[:, :, None]*np.cos(roll)
           +gauge*outer[:, None, None]*np.sin(roll))
    i = np.arange(xyz.size//3).reshape(xyz.shape[:-1])
    j, k = np.roll(i, -1, 1), np.roll(i, -1, 2)
    q = np.roll(j, -1, 2)
    faces = np.stack((i, j, k, k, j, q), axis=-1).reshape(-1, 3)

    # Normal of the twisted surface, slightly rounded at the rolled edges.
    along = np.roll(xyz, -1, axis=1)-np.roll(xyz, 1, axis=1)
    across = np.roll(xyz, -1, axis=2)-np.roll(xyz, 1, axis=2)
    n = _unit(_unit(np.cross(along, across))+.55*_unit(xyz-ring[:, :, None]))

    # Warm silver in linear RGB. The inner groove is less polished than
    # the exposed flats. Alpha is the roughness channel of the P35H detail.
    inside = .5-.5*np.cos(roll[:, 0])
    wear = .5+.5*np.sin(2.31*np.arange(count)[:, None]+phi[None, :]*3.)
    shade = (1.-.045*wear[:, :, None])*(1.-.21*inside)
    colors = np.empty(xyz.shape[:-1]+(4,))
    colors[:, :, :, :3] = shade[:, :, :, None]*[208., 205., 197.]
    colors[:, :, :, 3] = 47.+23.*inside+10.*wear[:, :, None]
    return xyz.reshape(-1, 3), n.reshape(-1, 3), faces, colors.reshape(-1, 4)


def build(head, body, *, scooped=False):
    """Build after the final collar, before merging with the detail layer."""
    xyz, normals, tri, rgba = _mesh(*_path(head, body, scooped=scooped), scooped=scooped)
    # Negative U selects the metallic branch before and after the P35H merge.
    uv = np.column_stack((-np.ones(len(xyz)), (xyz[:, 1]-1400.)/200.))
    return dict(positions=(xyz*.001).astype('<f4'), normals=normals.astype('<f4'),
                uv=uv.astype('<f4'), triangles=tri.astype('<i4'), colors=np.rint(rgba).astype('u1'),
                joints=np.tile(np.array([4, 0, 0, 0], 'u1'), (len(xyz), 1)),
                weights=np.tile(np.array([255, 0, 0, 0], 'u1'), (len(xyz), 1)))
