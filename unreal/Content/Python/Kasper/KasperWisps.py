"""Break up the short cut of Kasper's seated, grey-shirt portrait."""
import numpy as np

from KasperCloth import _smooth as ease
from KasperGroom import _unit


def _sides(x, y, z):
    # Blend the clipper taper behind the temples into the longer top.
    line = 1738.+6.*np.sin(.067*z)+4.*np.tanh(x/12.)
    return ease(38., 64., abs(x))*ease(line, line-37., y)*ease(15., 62., z)


def shade(head, mask):
    """Let the shorter nap show some of the underlying skin at the hairline."""
    x, y, z = head['positions'].astype(float).T*1000.
    fade = _sides(x, y, z)*ease(1642., 1688., y)
    return (mask*(1.-.16*fade)).astype(mask.dtype)


def _refine(layer, picks):
    """Use nine spans on the long escaping hairs and three on the rest.

    Keep old P35H vertices in place, inserting two stations per span via
    cubic Hermite interpolation. The new indices reference
    the exact existing endpoints at each join.
    """
    n = len(layer['strand_ids'])
    out = dict(layer)
    t = np.tile([1./3., 2./3.], 3)[:, None, None]
    i = np.repeat(np.arange(3), 2)
    for key in ('positions', 'normals', 'uv', 'joints', 'weights', 'colors'):
        old = layer[key]
        values = old.reshape(n, 4, 2, -1)[picks].astype(float)
        a, b = values[:, i], values[:, i+1]
        extra = a+(b-a)*t
        if key == 'positions':
            # A cubic on width can overshoot at the taper. Give the
            # centre a smooth tangent, then interpolate width linearly.
            tangent = np.gradient(values.mean(2, keepdims=True), axis=1, edge_order=2)
            chord = (b-a).mean(2, keepdims=True)
            curve = (1.-t)*(tangent[:, i]-chord)-t*(tangent[:, i+1]-chord)
            centre = extra.mean(2, keepdims=True)+t*(1.-t)*curve
            edge = np.diff(values, axis=2)
            width = np.linalg.norm(edge, axis=3, keepdims=True)
            span = _unit(np.diff(extra, axis=2))*(width[:, i]*(1.-t)+width[:, i+1]*t)
            extra = centre+span*np.array([-.5, .5])[:, None]
        elif key == 'normals':
            extra = _unit(extra)
        elif key in ('joints', 'weights', 'colors'):
            extra = np.rint(extra)
        out[key] = np.concatenate((old, extra.reshape(-1, old.shape[1]).astype(old.dtype)))
    idx = np.empty((len(picks), 10), dtype='i4')
    idx[:, ::3] = 8*picks[:, None]+2*np.arange(4)
    idx[:, [1, 2, 4, 5, 7, 8]] = 8*n+2*np.arange(len(picks)*6).reshape(-1, 6)
    a, b = idx[:, :-1], idx[:, 1:]
    f = np.stack((a, a+1, b, a+1, b+1, b), axis=2).reshape(len(picks), 18, 3)
    tri = layer['triangles'].reshape(n, 6, 3).copy()
    tri[picks] = f[:, :6]
    out['triangles'] = np.vstack((tri.reshape(-1, 3), f[:, 6:].reshape(-1, 3)))
    return out


def fit(head, layer):
    """Shape the free parts of the existing three-segment strips after trimming."""
    ids = layer['strand_ids']
    g = head['hair']['scalp']
    tri = head['triangles'][g['triangle'][ids]]
    n = _unit(np.einsum('ij,ijk->ik', g['barycentric'][ids].astype(float), head['normals'][tri]))
    p = layer['positions'].astype(float).reshape(-1, 4, 2, 3)*1000.
    mid = p.mean(2)
    root = mid[:, 0]
    x, y, z = root.T
    side = _sides(x, y, z)*ease(1682., 1701., y)
    top = ease(1726., 1761., y)*ease(32., 86., z)*ease(58., 26., abs(x))
    # Neighbouring hairs follow the same arc. Use the original strand ID
    # for strand-scale variations so the result is stable across bakes.
    height, drift, offset = np.random.default_rng(356815).random((3, len(g['length'])))[:, ids]
    crest = np.sin(.115*x-.114*z+.64*np.sin(.22*x+.098*z))
    wave = np.sin(.166*x+.081*z+.4*np.sin(.09*z))
    part = np.exp(-((x+15.+.12*(z-108.))/34.)**2)
    fine = ease(.80-.04*crest, .94-.044*crest, height)
    fine *= ease(5., 14., abs(x+25.))
    loose = top*fine*(.51+.49*part)
    t = np.linspace(0., 1., 4)[None, :]
    chord = mid[:, -1]-root
    axis = _unit(chord-n*(n*chord).sum(1, keepdims=True))
    across = np.cross(n, axis)
    # The fine strands curve up over the part and settle back down.
    # Keep the heavier undercoat on the original side of the part.
    peak = (21.+5.*wave+14.*offset)*loose+top*(1.8*wave+1.25*crest+1.)
    arc = peak[:, None]*t*(2.8-2.1*t)
    sweep = loose[:, None]*t*(18.+22.*drift)[:, None]
    turn = loose[:, None]*t*t*(13.*wave+16.*(offset-.5))[:, None]
    bent = mid-(mid-root[:, None])*(side*(.17+.12*drift))[:, None, None]
    bent += n[:, None]*arc[:, :, None]+axis[:, None]*sweep[:, :, None]+across[:, None]*turn[:, :, None]
    taper = 1.+(.098*top*(1.-fine))[:, None]*t**1.3-(.22*side+.65*loose+.05*top)[:, None]*ease(0., .75, t)
    pos = bent[:, :, None]+(p-mid[:, :, None])*taper[:, :, None, None]
    normal = layer['normals'].astype(float).reshape(p.shape)
    face = _unit(np.cross(pos[:, :, 1]-pos[:, :, 0], np.gradient(bent, axis=1)))
    strength = (.92*loose+.06*top)[:, None]*ease(0., .31, t)
    adjusted = _unit(normal+strength[:, :, None, None]*(face[:, :, None]-normal))
    normal = np.where((strength > 0.)[:, :, None, None], adjusted, normal)
    lofted = dict(layer, positions=(pos*.001).reshape(-1, 3).astype('f4'),
                  normals=normal.reshape(-1, 3).astype('f4'))
    chosen = np.argsort(-loose, kind='stable')[:160]
    return _refine(lofted, np.sort(chosen))
