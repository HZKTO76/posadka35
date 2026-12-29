"""Crown and side-swept locks for Kasper's outdoor portrait. Units are mm."""
import numpy as np

from KasperCloth import _smooth as ease
from KasperGroom import _unit
from KasperHead import _normals


def _lower(points):
    # Blend into the existing forehead behind the hairline. The longer
    # side of the part keeps a little more volume than the clipped side.
    x, y, z = np.moveaxis(points, -1, 0)
    shift = 14.-6.3*ease(30., 78., abs(x))-2.3*ease(18., 56., x)
    result = points.copy()
    result[..., 1] -= shift*ease(1692., 1765., y)*(1.-.80*ease(114., 151., z))
    return result


def fit(head):
    ids = head['source_vertex']
    first = np.unique(ids, return_index=True)[1]
    old = head['positions'][first]
    points = _lower(old.astype(float)*1000.)
    p = (points*.001).astype('f4')
    quads = ids[head['triangles'].reshape(-1, 6)[:, [0, 1, 2, 5]]]
    moved = (p != old).any(1)
    changed = np.zeros(len(p), bool)
    changed[quads[moved[quads].any(1)]] = True
    n = head['normals'].copy()
    active = changed[ids]
    n[active] = _normals(points, quads)[ids[active]]
    return dict(head, positions=p[ids], normals=n)


def _rotate(before, after, v):
    # Minimum rotation between unit tangents keeps the taper and roll of
    # each individual ribbon. Do not twist a strip to face the viewer.
    k = np.cross(before, after)
    cross = np.cross(k, v)
    return v+cross+np.cross(k, cross)/(1.+(before*after).sum(-1, keepdims=True))


def comb(head, layer):
    ids = layer['strand_ids']
    guide = head['hair']['scalp']
    f = head['triangles'][guide['triangle'][ids]]
    w = guide['barycentric'][ids].astype(float)
    w /= w.sum(1, keepdims=True)
    anchor = np.einsum('ij,ijk->ik', w, head['positions'][f])*1000.
    p = layer['positions'].astype(float).reshape(-1, 4, 2, 3)*1000.
    old = p.mean(2)
    x, y, z = old[:, 0].T
    # Warp the centreline first, then restore its exact attachment to the
    # new triangles. The nonlinear warp of a root is only approximate.
    path = _lower(old)
    active = (path != old).any((1, 2)) | (head['positions'][f, 1].max(1) > 1.692)
    path[active] += (anchor-path[:, 0])[active, None]

    # Divide the fringe according to the exit direction, so strands from
    # different depths join the same lock above the brow.
    end, height, reach = old[:, -1].T
    top = ease(1698., 1732., y)*ease(20., 90., z)
    front = ease(1700., 1719., y)*ease(118., 153., reach)*ease(76., 48., abs(end))
    part = x+28.+.18*(z-110.)+2.8*np.sin(.103*z)
    main = ease(-5., 6., part)
    line = end+.29*(height-1717.)+.10*(reach-154.)
    lock = np.zeros_like(end)
    gather = np.zeros_like(end)
    for centre, span, length in ((-33., 7., 7.), (-11., 5., 10.), (9., 9., 12.),
                                  (26., 5.5, 8.), (41., 9., 9.)):
        dist = line-centre
        band = np.exp(-(dist/span)**2)
        lock += band*length
        gather += band*dist
    # Keep soft irregular ridges around the part and direct the outer
    # tips down, including those that used to stick out horizontally.
    phase = .31*line+.13*z+1.2*np.sin(.058*end)
    ridge = .68*np.cos(phase)+.32*np.sin(phase*.59+.5)
    grain = np.random.default_rng(3594).uniform(-1., 1., len(guide['length']))[ids]
    curl = ease(45., 76., end)*top*main
    t = np.linspace(0., 1., 4)[None, :]
    fall = front*(2.+lock+1.7*grain)+curl*(6.+2.1*ridge)
    # The top layer follows the long side of the part, turning back
    # towards the temple before it reaches the right-hand silhouette.
    sweep = ease(1728., 1760., y)*ease(28., 84., z)*main*ease(0., 33., end)
    fall += sweep*(5.4+2.3*ridge)
    bent = path.copy()
    bent[:, :, 1] += (top*(2.1*ridge+1.4*grain))[:, None]*t
    bent[:, :, 1] -= fall[:, None]*t**1.75
    bent[:, :, 1] += (sweep*(11.+6.*ridge))[:, None]*t*(1.-t)
    bent[:, :, 2] += (sweep*(3.8+1.8*ridge))[:, None]*t**1.6
    bent[:, :, 0] -= (front*1.35*gather+5.6*curl)[:, None]*t**1.8
    bent[:, :, 0] += (front*(4.8*main-.8)+2.*top*ridge)[:, None]*t
    bent[:, :, 2] += (front*(3.8+1.9*ridge)+1.8*curl)[:, None]*t
    bent[:, :, 2] += (front*6.)[:, None]*t*(1.-t)
    # Guard the surface where short under-hairs lie close to the scalp.
    up = _unit(np.einsum('ij,ijk->ik', w, head['normals'][f]))
    lift = np.sum((bent-bent[:, :1])*up[:, None], axis=2)
    gain = np.maximum(top, front)
    bent += np.maximum(0., 1.9*t-lift)[:, :, None]*gain[:, None, None]*up[:, None]
    # Keep sharp bends on the strands that will get extra samples.
    # On the rest relax the inner stations along the chord. Retain both
    # the attachment point and the tip of each lock.
    for _ in range(3):
        axis = _unit(np.diff(bent, axis=1))
        turn = 1.-(axis[:, 1:]*axis[:, :-1]).sum(2)
        peak = turn.max(1)
        threshold = np.partition(peak, -288)[-288]
        relax = .30*ease(.089, .146, turn)*(peak < threshold)[:, None]
        bent[:, 1:-1] += relax[:, :, None]*(.5*(bent[:, 2:]+bent[:, :-2])-bent[:, 1:-1])
    # The smooth normal differs from the supporting triangle at grazing
    # angles. A short outward lead keeps the shaft above its actual anchor.
    a, b, c = head['positions'][f].astype(float).transpose(1, 0, 2)
    support = _unit(np.cross(b-a, c-a))
    distance = ((bent[:, 1]-bent[:, 0])*support).sum(1)
    correction = np.maximum(0., .32-distance)*active
    bent[:, 1:] += correction[:, None, None]*support[:, None]*np.array([1., .7, .35])[None, :, None]
    tangent = _unit(np.gradient(bent, axis=1))
    prior = _unit(np.gradient(old, axis=1))
    span = _rotate(prior, tangent, .5*(p[:, :, 1]-p[:, :, 0]))
    out = np.stack((bent-span, bent+span), axis=2)
    normal = layer['normals'].astype(float).reshape(p.shape)
    new_n = _unit(_rotate(prior[:, :, None], tangent[:, :, None], normal))
    out[~active] = p[~active]
    new_n[~active] = normal[~active]
    # Vertex RGB is linear. Preserve the warm ends of a few loose strands
    # while reducing the uniform copper cast on the upper layers.
    color = layer['colors'].astype(float).reshape(-1, 4, 2, 4)
    contrast = (.33*ridge+.08*grain)[:, None]*(.55+.45*t)
    amount = gain[:, None, None, None]
    color[..., :3] *= 1.+amount*(contrast[:, :, None, None]-[.22, .11, .025])
    color[..., 3] -= gain[:, None, None]*(9.+19.*ridge[:, None, None])
    return dict(layer, positions=(out*.001).reshape(-1, 3).astype('f4'),
                normals=new_n.reshape(-1, 3).astype('f4'),
                colors=np.rint(color.clip(0., 255.)).reshape(-1, 4).astype('u1'))
