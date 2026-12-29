"""Soften the brow arch without disturbing the source follicle positions."""
import numpy as np
from KasperStance import _smooth
from KasperGroom import _unit


def fit(head, hair):
    guides = head['hair']['brow']
    if not np.array_equal(hair['strand_ids'], np.flatnonzero(guides['length'] > 0)):
        raise ValueError('Expected the authored Kasper brow guides')
    strips = hair['positions'].astype(float).reshape(-1, 3, 2, 3)
    centre = strips.mean(2)
    x, y, z = centre[:, 0].T
    side = np.sign(x)
    x = abs(x)
    k = hair['strand_ids'].astype('i8')
    tint = ((k*41371+127) % 57301)/57301.
    spread = ((k*6791+1127) % 27239)/27239.
    t = np.array([0., .5, 1.])
    tail = _smooth(.034, .051, x)
    nasal = _smooth(.019, .010, x)
    peak = np.exp(-((x-.035)/.007)**2)
    # In P35H the brows stay on the head joint while the upper eyelid
    # slides under them. Ease the inner low hairs over the whole blink
    # envelope in front of the lash line, without lifting the follicles.
    lower = (_smooth(1.6674, 1.6644, y-.145*(x-.017))*_smooth(.031, .021, x)*
             _smooth(.1564, .151, z))
    # Round the crest and turn the hairs at the inner corners upward.
    rise = (.00045*nasal-.00083*peak+.00022*side*tail+
            .00055*(spread-.5)+.00016*np.sin(270.*x+.42*side))
    offset = np.zeros_like(centre)
    offset[:, :, 1] = rise[:, None]*t-.00016*lower[:, None]*[0., .82, 1.]
    offset[:, :, 2] = .00262*lower[:, None]*[0., .84, 1.]
    pull = .17*tail+.075*nasal+.075*lower
    offset -= (centre-centre[:, :1])*pull[:, None, None]
    # Feather the free edge, retaining the taper and both original roots.
    half = strips-centre[:, :, None]
    thinning = .26+.31*tail+.15*nasal+.16*(tint-.5)
    pos = strips+offset[:, :, None]-half*(thinning[:, None]*np.array([0., .78, 1.]))[:, :, None, None]
    normals = hair['normals'].astype(float).reshape(pos.shape)
    along = np.gradient(pos.mean(2), axis=1)
    curve = _unit(np.cross(pos[:, :, 1]-pos[:, :, 0], along))
    normals[:, 1:] = _unit(.74*normals[:, 1:]+.26*curve[:, 1:, None])
    # Lighten only mid-lengths and tips, with slightly paler fine hairs.
    rgba = hair['colors'].astype(float).reshape(-1, 3, 2, 4)
    warmth = .18+.13*tail+.08*nasal+.23*(spread-.5)
    rgba[:, :, :, :3] *= 1.+(warmth[:, None]*t)[:, :, None, None]*[.87, 1., 1.14]
    return dict(hair, positions=pos.reshape(-1, 3).astype('f4'),
                normals=normals.reshape(-1, 3).astype('f4'),
                colors=np.rint(rgba).reshape(-1, 4).astype('u1'))
