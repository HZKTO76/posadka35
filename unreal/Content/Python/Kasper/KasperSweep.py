"""Loosen the combed crown of Kasper's short cut while retaining the part."""
import numpy as np

from KasperGroom import _unit
from KasperStance import _smooth as ease


def fit(head, hair):
    """Adjust only the free portions of the upper scalp after KasperPart.fit."""
    ids = hair['strand_ids']
    guide = head['hair']['scalp']
    f = head['triangles'][guide['triangle'][ids]]
    n = _unit(np.einsum('ij,ijk->ik', guide['barycentric'][ids].astype(float),
                        head['normals'][f]))
    p = hair['positions'].astype(float).reshape(-1, 4, 2, 3)*1000.
    mid = p.mean(2)
    x, y, z = mid[:, 0].T
    d = mid[:, -1]-mid[:, 0]
    length = np.linalg.norm(d, axis=1)
    along = _unit(d-n*(d*n).sum(1, keepdims=True))
    across = np.cross(n, along)
    # An underlayer spans the thin area behind the front wave. Vary the
    # crest height by lock rather than inflating the entire silhouette.
    crown = ease(1711, 1746, y)*ease(5, 64, z)
    front = ease(70, 121, z)
    part = x+28.+.18*(z-110.)+2.8*np.sin(.103*z)
    split = np.exp(-(part/6.)**2)
    fringe = ease(1714, 1736, y)*front
    line = z-.35*x+.0075*x*x+4.*np.sin(.091*x+.028*z)
    ridge = .68*np.sin(.32*line)+.32*np.cos(.52*line+.088*x)
    curl = np.sin(.21*line+.07*x+.8)
    # Persistent variation, independent of strand order and blink state.
    k = ids.astype('i8')
    loft = ((k*24851+1113) % 48383)/48383.
    kick = ((k*31813+3373) % 62563)/62563.-.5
    loose = ease(.893, .993, loft)
    crest = np.exp(-((x+16.)/34.)**2)
    t = np.linspace(0., 1., 4)[None, :]
    calm = ease(69., 31., abs(x))
    layer = crown*(.88-.52*split)*calm
    fringe *= calm
    rise = .079+.09*ridge+.035*curl+.061*crest+.06*kick+.155*loose
    lift = layer[:, None]*t*(rise[:, None]+.12*(1.-t))
    lift += fringe[:, None]*t*(.055+.045*ridge+.043*loose)[:, None]
    drift = (.13*crown-.18*fringe)*curl
    loose_end = (.12*ridge+.32*kick+.40*kick*loose)*crown
    bend = t*(drift[:, None]*(1.-t)+loose_end[:, None]*t**2)
    reach = t*(crown*(.18+.14*kick+.16*loose)*(.42+.58*calm)-fringe*.045)[:, None]
    delta = (n[:, None]*lift[:, :, None]+across[:, None]*bend[:, :, None]
             +along[:, None]*reach[:, :, None])*length[:, None, None]
    # Retain more taper on flyaways, a fuller midsection on the underlayer.
    width = 1.+crown[:, None]*(.157+.70*t*t)*ease(0, .33, t)
    width -= (.48*loose*crown)[:, None]*t*t
    bent = mid+delta
    tangent = _unit(np.gradient(bent, axis=1))
    edge = p[:, :, 1]-p[:, :, 0]
    span = _unit(edge)
    # Rotate the ribbon width towards the new tangent plane. The front
    # fibres turn over the brow in the same direction as the fringe.
    radial = _unit(np.cross(tangent, n[:, None]))
    roll = n+[0., 0., 2.15]
    projected = _unit(np.cross(tangent, roll[:, None]))
    bias = np.maximum(0., (projected*radial).sum(2))
    aim = _unit(.20*radial+1.08*projected*np.sqrt(bias[:, :, None])+.30*span)
    amount = (crown[:, None]*ease(0., .43, t))[:, :, None]
    side = _unit(span+amount*(aim-span))
    half = .5*side*np.linalg.norm(edge, axis=2, keepdims=True)*width[:, :, None]
    pos = np.stack((bent-half, bent+half), axis=2)
    curve = _unit(np.cross(pos[:, :, 1]-pos[:, :, 0], np.gradient(pos.mean(2), axis=1)))
    old = hair['normals'].astype(float).reshape(pos.shape)
    weight = (.47*np.maximum(crown, fringe)[:, None]*ease(0, .7, t))[:, :, None, None]
    normal = np.where(weight > 0., _unit(old+weight*(curve[:, :, None]-old)), old)
    rgba = hair['colors'].astype(float).reshape(-1, 4, 2, 4)
    sheen = .17*ridge+.12*kick+.065*loose
    tint = np.maximum(crown, fringe)[:, None]*t
    rgba[:, :, :, :3] *= 1.+(tint*sheen[:, None])[:, :, None, None]
    rgba[:, :, :, 3] -= (tint*(8.+6.*ridge)[:, None])[:, :, None]
    return dict(hair, positions=(pos*.001).reshape(-1, 3).astype('f4'),
                normals=normal.reshape(-1, 3).astype('f4'),
                colors=np.rint(rgba).reshape(-1, 4).astype('u1'))
