"""Comb and trim the chin tuft of Kasper's red-shirt portrait in P35H millimetres."""
import numpy as np

from KasperCloth import _smooth as ease
from KasperGroom import _unit


def fit(head, layer):
    ids = layer['strand_ids']
    p = layer['positions'].astype(float).reshape(-1, 3, 2, 3)*1000.
    mid = p.mean(2)
    root = mid[:, 0]
    x, y, z = root.T
    path = mid[:, 1:]-root[:, None]
    length = np.linalg.norm(path[:, -1], axis=1)
    # The growth beneath the lower lip merges into the tuft. Leave the
    # moustache, sparse cheek stubble and the roots in their original frames.
    weight = ease(1575., 1561., y)*ease(37., 24., abs(x))*ease(6., 18., length)
    drift, tint = np.random.default_rng(35087).uniform(-1., 1., (2, len(head['hair']['beard']['length'])))[:, ids]
    # Brush neighbouring hairs together around a slightly off-centre part.
    phase = x+.14*(y-1557.)+.31*(z-154.)+1.15*np.sin(.39*x+.22*z)
    lock = np.sin(1.32*phase)+.38*np.cos(.57*phase)
    strand = np.sin(.68*phase+.73)
    sweep = -.37*path[:, 1, 0]-.062*x+2.6*lock+1.05*drift
    path[:, 0, 0] += weight*(.42*sweep-1.15*strand)
    path[:, 1, 0] += weight*sweep
    # Shorter sides and longer central locks. Blend the curved cut into
    # the original distribution so tips never stop along a straight edge.
    side = x+path[:, 1, 0]-.8
    edge = 1526.+.0105*side**2+1.6*strand+1.3*drift
    trim = .68*np.maximum(0., edge-y-path[:, 1, 1])+1.7+.88*lock
    path[:, 0, 1] += weight*(.44*trim+.65*strand)
    path[:, 1, 1] += weight*trim
    path[:, 1, 2] += weight*(1.05*lock-.045*path[:, 1, 2])
    # Keep the same axis across each ribbon, with denser midsections
    # and fine tips. Let warm glints follow the direction of the locks.
    across = p[:, 0, 1]-p[:, 0, 0]
    half = (p[:, 1:, 1]-p[:, 1:, 0])*.5
    half *= 1.+weight[:, None, None]*np.array([.075, -.19])[None, :, None]
    p[:, 1:, 0], p[:, 1:, 1] = root[:, None]+path-half, root[:, None]+path+half
    along = np.stack((path[:, 1], path[:, 1]-path[:, 0]), axis=1)
    face = _unit(np.cross(across[:, None], along))
    normal = layer['normals'].astype(float).reshape(p.shape)
    amount = .62*weight[:, None, None, None]
    bent = _unit(normal[:, 1:]*(1.-amount)+amount*face[:, :, None])
    normal[:, 1:] = np.where(amount > 0., bent, normal[:, 1:])
    colors = layer['colors'].astype(float).reshape(-1, 3, 2, 4)
    tone = .19*strand+.12*lock+.14*tint
    tint_rgb = weight[:, None]*(tone[:, None]+[-.16, .04])
    colors[:, 1:, :, :3] *= 1.+tint_rgb[:, :, None, None]
    colors[:, 1:, :, 3] += (weight*(5.*tint-4.*strand))[:, None, None]
    return dict(layer, positions=(p*.001).reshape(-1, 3).astype('f4'),
                normals=normal.reshape(-1, 3).astype('f4'),
                colors=np.rint(colors.clip(0., 255.)).reshape(-1, 4).astype('u1'))
