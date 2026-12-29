"""Shorter clipper cut and freshly shaved face for Kasper's grey shirt only."""
import numpy as np

from KasperCloth import _smooth as ease
from KasperGroom import _unit


def _stubble(p, n, variation, tint, rgba):
    root = p[:, 0].mean(1)
    x, y, z = root.T
    # Preserve the grain of the moustache but keep its shadow faint,
    # including the corners just below the upper lip.
    lip = (y > 1585.) & ((abs(x) > 20.) | (y > 1597.))
    grain = _unit(p[:, -1].mean(1)-root)
    dot = (grain*n).sum(1)
    grain = _unit(grain+n*np.maximum(0., .59-dot)[:, None])
    cheek = ease(14., 37., abs(x))
    length = .42+.63*variation+.12*cheek
    length[lip] *= .69+.18*ease(24., 8., abs(x[lip]))
    # The pad under the chin turns back on itself. Shorten this undercoat
    # independently of the exposed chin and the cheek stubble.
    length *= 1.-.39*ease(1568., 1550., y)*ease(160., 147., z)
    mid = root[:, None]+grain[:, None]*(length[:, None, None]*np.array([.52, 1.])[None, :, None])
    half = (p[:, 0, 1]-p[:, 0, 0])*.5
    width = np.where(lip, .81, 1.)[:, None]*np.array([.60, .15])
    half = half[:, None]*width[:, :, None]
    p[:, 1:, 0], p[:, 1:, 1] = mid-half, mid+half
    # Let the short tips pick up some of the warmer skin tone.
    tone = (24.+16.*tint+11.*lip)[:, None]*np.array([1., .63, .42])
    rgba[:, 1:, :, :3] = .32*rgba[:, 1:, :, :3]+.68*tone[:, None, None]
    rgba[:, 1:, :, 3] = (184.+15.*tint)[:, None, None]


def _crop(p, n, variation, tint, rgba):
    mid = p.mean(2)
    root = mid[:, 0]
    x, y, z = root.T
    upper = ease(1700., 1752., y)*ease(-10., 74., z)
    temple = ease(43., 66., abs(x))*ease(33., 73., z)*ease(1738., 1704., y)
    # Blend the short sides into the brushed crown. Keep the already
    # clipped tips near the arms of the glasses close to the temple.
    length = np.linalg.norm(np.diff(mid, axis=1), axis=2).sum(1)
    wave = np.sin(.12*x+.32*z+.58*np.cos(.21*x))
    crest = ease(1734., 1768., y)*ease(26., 95., z)
    fly = ease(.924, .998, variation)*upper
    cut = (6.1+3.3*variation-2.35*temple+upper*(21.+3.5*wave+5.*variation)+2.*crest)
    scale = np.minimum(1., cut/length)
    scale += .16*fly
    t = np.linspace(0., 1., 4)[None, :]
    span = (mid-root[:, None])*scale[:, None, None]
    lift = .014*upper+.044*crest+.22*fly+.042*wave*upper
    span += (n*(length*scale*lift)[:, None])[:, None]*(t*t)[:, :, None]
    width = 1.-(.41*temple+.04*upper+.60*fly)[:, None]*t*t
    p[:] = (root[:, None]+span)[:, :, None]+(p-mid[:, :, None])*width[:, :, None, None]
    rgba[:, :, :, :3] *= 1.+((.1-.08*upper+.13*tint)[:, None]*t)[:, :, None, None]


def fit(head, group, layer):
    """Style the result of KasperBake.groom, retaining the actual root pairs."""
    if group not in ('scalp', 'beard'):
        raise ValueError('Expected scalp or beard')
    ids = layer['strand_ids']
    guide = head['hair'][group]
    f = head['triangles'][guide['triangle'][ids]]
    a, b, c = head['positions'][f].astype(float).transpose(1, 0, 2)
    n = _unit(np.cross(b-a, c-a))
    p = layer['positions'].astype(float).reshape(len(ids), -1, 2, 3)*1000.
    rgba = layer['colors'].astype(float).reshape(len(ids), -1, 2, 4)
    rng = np.random.default_rng(35773)
    variation, tint = rng.random((2, len(guide['length'])))[:, ids]
    style = _crop if group == 'scalp' else _stubble
    style(p, n, variation, tint, rgba)

    # Smooth the cross-section through each bend after shortening.
    mid = p.mean(2)
    face = _unit(np.cross(p[:, :, 1]-p[:, :, 0], np.gradient(mid, axis=1)))
    old = layer['normals'].astype(float).reshape(p.shape)
    normals = _unit(.48*old+.52*face[:, :, None])
    normals[:, 0] = old[:, 0]
    return dict(layer, positions=(p*.001).reshape(-1, 3).astype('<f4'),
                normals=normals.reshape(-1, 3).astype('<f4'),
                colors=np.rint(np.clip(rgba, 0., 255.)).reshape(-1, 4).astype('u1'))
