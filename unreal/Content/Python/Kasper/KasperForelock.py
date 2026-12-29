"""Kasper's side part and brushed fringe in the red-shirt portrait. Millimetres."""
import numpy as np

from KasperGroom import _unit
from KasperStance import _smooth as ease
from KasperWisps import _refine


def _part(x, z):
    return x+28.+.18*(z-110.)+2.8*np.sin(.103*z)


def shade(head, mask):
    """Reveal the narrow part at the crest, keep shadow under the wave."""
    x, y, z = head['positions'].astype(float).T*1000.
    split = np.exp(-(_part(x, z)/4.)**2)*ease(65., 115., z)*ease(135., 115., z)
    top = ease(1726., 1756., y)*ease(38., 90., z)*ease(60., 28., abs(x))
    fade = ease(140., 152., z)*ease(1740., 1716., y)
    shadow = mask+(1.-mask)*ease(.26, .72, mask)*top
    return (shadow*(1.-.17*split-.14*fade)).astype('f4')


def fit(head, layer, *, crown=None):
    ids = layer['strand_ids']
    guides = head['hair']['scalp']
    tri = head['triangles'][guides['triangle'][ids]]
    up = _unit(np.einsum('ij,ijk->ik', guides['barycentric'][ids].astype(float),
                         head['normals'][tri]))
    p = layer['positions'].astype(float).reshape(-1, 4, 2, 3)*1000.
    mid = p.mean(2)
    root = mid[:, 0]
    x, y, z = root.T
    part = _part(x, z)
    upper = ease(1705., 1732., y)*ease(3., 50., z)
    top = upper*ease(1740., 1763., y)*ease(60., 36., abs(x))
    front = upper*ease(80., 120., z)*ease(58., 33., abs(x))
    edge = front*ease(126., 149., z)
    split = np.exp(-(part/7.)**2)
    # Neighbours fall in locks, with a separate bend on stray hairs.
    drift, light, fly = np.random.default_rng(3576).uniform(-1., 1., (3, len(guides['length'])))[:, ids]
    line = x-.48*(z-138.)+2.7*np.cos(.14*z+.1*x)
    crest = np.sin(.26*line+.4*np.sin(.18*z))
    wave = np.sin(.53*line+.8)
    loose = ease(.56, .98, fly)
    t = np.linspace(0., 1., 4)[None, :]
    delta = mid-root[:, None]
    # Let the crown settle against the head above the roots. Move the
    # leading edge forward in an arc, then drop tips over the forehead.
    high = (delta*up[:, None]).sum(2)
    fall = np.maximum(0., high-1.95*t)*top[:, None]
    volume = .60+.11*crest-.08*loose
    bent = mid-up[:, None]*(fall*volume[:, None])[:, :, None]
    bend = t*(1.-t)
    swing = np.tanh(part/5.)
    roll = front*(5.+2.5*crest+2.4*drift)*swing
    sweep = (roll+top*2.5*swing+edge*(5.*wave+4.*drift))[:, None]
    bent[:, :, 0] += t*sweep+edge[:, None]*bend*(9.*crest)[:, None]
    bent[:, :, 2] += t*(top*5.+front*(2.1+2.3*wave+2.1*loose))[:, None]
    bent[:, :, 2] += bend*(edge*17.)[:, None]
    bent[:, :, 1] += bend*(front*(11.+7.*crest+9.*loose))[:, None]
    bent[:, :, 1] -= t**2*(edge*(11.+6.*crest+3.5*drift+7.*loose))[:, None]
    # A few locks gather over the brow. Diverge gradually at the ends so
    # individual hairs still read along the edges of each lock.
    for center, spread, drop in ((-17., 6., 6.), (5., 6., 10.), (18., 4., 7.), (38., 7., 4.)):
        offset = bent[:, -1, 0].copy()-center
        clump = edge*np.exp(-(offset/spread)**2)
        bent[:, :, 0] -= t**2*(clump*(.88*offset+1.5))[:, None]
        bent[:, :, 1] -= t**1.5*(clump*drop)[:, None]
    lift = ((bent-root[:, None])*up[:, None]).sum(2)
    bent += up[:, None]*(upper[:, None]*np.maximum(0., 1.85*t-lift))[:, :, None]
    # Taper at the hairline. Keep a fuller layer behind the fringe.
    thin = front*(.18+.30*loose+.14*split)+.16*edge
    width = 1.-thin[:, None]*t**1.4
    pos = bent[:, :, None]+(p-mid[:, :, None])*width[:, :, None, None]
    normal = layer['normals'].astype(float).reshape(p.shape)
    face = _unit(np.cross(pos[:, :, 1]-pos[:, :, 0], np.gradient(bent, axis=1)))
    strength = np.maximum(front, top)[:, None]*ease(0., .32, t)*.68
    adjusted = _unit(normal+strength[:, :, None, None]*(face[:, :, None]-normal))
    normal = np.where((strength > 0.)[:, :, None, None], adjusted, normal)
    rgba = layer['colors'].astype(float).reshape(-1, 4, 2, 4)
    tint = upper*(-.28+.15*crest+.09*wave+.13*light+.14*loose)
    rgba[:, :, :, :3] *= 1.+(tint[:, None]*t)[:, :, None, None]*[1., .91, .79]
    rgba[:, :, :, 3] += (upper*(5.*drift-11.*crest))[:, None, None]*t[:, :, None]
    result = dict(layer, positions=(pos*.001).reshape(-1, 3).astype('f4'),
                  normals=normal.reshape(-1, 3).astype('f4'),
                  colors=np.rint(rgba).reshape(-1, 4).astype('u1'))
    if crown is not None:
        import KasperCrown
        result = KasperCrown.comb(crown, result)
        bent = result['positions'].astype(float).reshape(-1, 4, 2, 3).mean(2)
    tangent = _unit(np.diff(bent, axis=1))
    change = 1.-(tangent[:, 1:]*tangent[:, :-1]).sum(2).min(1)
    rank = change if crown is not None else change*ease(1705., 1714., y)+.008*front*(loose+edge)
    return _refine(result, np.sort(np.argsort(-rank, kind='stable')[:288]))
