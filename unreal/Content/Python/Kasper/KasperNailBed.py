"""Nail plates, surrounding folds and distal joints on Kasper's hand charts."""
import numpy as np
from PIL import Image

from KasperCloth import _smooth as ease, chart_positions
from KasperSkin import SIZE, CHARTS, _arm


# Body LOD0 indices along the raised edge of each plate, thumb to little
# finger. Each hand has its own topology and cut. The axes run from the
# lunula towards the tip in UV texels. Last value locates the distal fold.
_BEDS = (
    ((845, 846, 785, 854, 851, 848, 849, 842, 852, 850), (.61, .79), 16.7),
    ((179, 174, 175, 184, 185, 180, 177, 178, 171, 182, 183), (.32, .95), 16.2),
    ((284, 281, 388, 389, 397, 395, 393, 391, 392, 385, 394), (-.38, .92), 18.3),
    ((574, 570, 568, 569, 576, 445, 579, 571, 577, 565), (-.74, .67), 15.8),
    ((742, 736, 644, 661, 739, 737, 735), (-.995, .10), 11.6),
    ((2158, 2156, 2092, 2160, 2159, 2165, 2154, 2153, 2164, 2162), (-.61, .79), 16.9),
    ((1502, 1490, 1487, 1498, 1503, 1492, 1491, 1497, 1485, 1484, 1494), (-.32, .95), 16.3),
    ((1598, 1701, 1702, 1699, 1709, 1704, 1563, 1703, 1697, 1696, 1706), (.38, .92), 18.1),
    ((1891, 1884, 1885, 1895, 1889, 1881, 1882, 1886, 1887), (.74, .67), 15.6),
    ((2049, 2045, 2048, 2041, 2042, 2043, 2044, 2046), (.995, .10), 11.3),
)


def _frame(uv, digit):
    ids, axis, joint = _BEDS[digit]
    u, v = np.asarray(axis)/np.linalg.norm(axis)
    basis = np.array([[v, u], [-u, v]])
    boundary = uv[list(ids)]@basis
    centre = (boundary.max(0)+boundary.min(0))*.5
    radius = np.ptp(boundary, axis=0)*.5
    if not (3. < radius[0] < 6.1 and 3. < radius[1] < 7.3):
        raise ValueError('Unexpected nail outline')
    return centre@basis.T, basis, boundary-centre, radius, joint


def _distance(local, ring):
    # Intersect the inward half planes of the convex plate, rounding the
    # corners slightly. The two hands do not use identical winding.
    start, end = ring, np.roll(ring, -1, axis=0)
    edge = end-start
    inward = np.stack((-edge[:, 1], edge[:, 0]), axis=1)
    length = np.linalg.norm(inward, axis=1, keepdims=True)
    if length.min() < .1:
        raise ValueError('Collapsed nail edge')
    inward /= length
    offsets = -(start*inward).sum(1)
    sign = np.sign(offsets[0])
    if (sign*offsets < 1.).any():
        raise ValueError('Invalid nail boundary')
    dist = sign*(local@inward.T+offsets)
    a, b = np.partition(dist, 1, axis=-1)[..., :2].transpose(2, 0, 1)
    return a-.28*np.maximum(0., 1.-(b-a)/1.12)**2


def _tissue(rgb, local, ring, radius, joint, digit):
    x, y = local.transpose(2, 0, 1)
    s, t = x/radius[0], y/radius[1]
    d = _distance(local, ring)
    phase = 1.76*digit
    # A translucent plate with faint longitudinal striae, a pink band
    # proximal to the pale free edge and a softer half moon at its base.
    coverage = ease(-.54, .73, d)
    striae = np.sin(2.85*x+.061*y+phase)+.43*np.sin(1.50*x-.055*y)
    tip = t+.16*s*s+.031*np.sin(1.15*x+phase)
    edge = ease(.49, .82, tip+.16*ease(6., 3., radius[1]))*ease(2.1, .42, d)
    flush = np.exp(-((tip-.51)/.19)**2)
    moon = ease(.35, .77, -t-.86*s*s+.039*np.sin(phase))
    moon *= (1., .78, .70, .51, .38)[digit % 5]
    plate = .22*rgb+.78*np.array([223., 159., 151.])
    plate += striae[..., None]*[1.5, 1.8, 1.7]
    plate += moon[..., None]*[12., 32., 29.]-flush[..., None]*[1., 9., 7.]
    plate += edge[..., None]*([236., 213., 190.]-plate)
    # Lateral and proximal nail folds. The distal rim remains free.
    base = ease(.91, .48, t)
    cleft = np.exp(-((d+.07)/.65)**2)
    fold = np.exp(-((d+1.13)/.82)**2)*base
    bed = np.exp(-((d+1.26)/1.96)**2)*base
    # Distal interphalangeal skin creases, changing arc and spacing
    # independently of the neighbouring finger and of the opposite hand.
    v = y+joint-.037*x*x+.17*np.sin(x*.79+phase)
    span = np.exp(-(s/1.15)**4)
    grooves = span*(np.exp(-(v/.72)**2)+.61*np.exp(-((v-2.24-.10*x)/.69)**2)
                    +.43*np.exp(-((v+2.46+.08*x)/.83)**2))
    out = rgb+coverage[..., None]*(plate-rgb)
    out += bed[..., None]*[4., -8., -6.]+fold[..., None]*[6., 6., 5.]
    out -= cleft[..., None]*[17., 21., 18.]+grooves[..., None]*[14., 19., 16.]
    # Heights in mm. The plate already has a convex silhouette in Body.
    height = coverage*(.11+.13*(1.-s*s)+.012*striae+.035*edge)
    height += .145*fold-.113*cleft-.124*grooves
    return out, height


def _guard(uv, faces, shape):
    # Retain the full bilinear footprint on both sides of every UV cut,
    # including the short splits around the tips. Sample more densely
    # than the guard's extra 0.1 texel on each side.
    edges = np.stack((faces.ravel(), np.roll(faces, 1, axis=1).ravel()), axis=1)
    unique, counts = np.unique(np.sort(edges, axis=1), axis=0, return_counts=True)
    a, b = uv[unique[counts == 1]].transpose(1, 0, 2)
    steps = np.ceil(np.linalg.norm(b-a, axis=1)*10).astype(int)+1
    ids = np.repeat(np.arange(len(steps)), steps)
    t = (np.arange(len(ids))-(np.cumsum(steps)-steps)[ids])/(steps[ids]-1)
    samples = a[ids]+t[:, None]*(b-a)[ids]
    mask = np.zeros(shape, dtype=bool)
    centres = np.floor(samples).astype(int)
    for i in (-1, 0, 1):
        for j in (-1, 0, 1):
            coords = centres+[i, j]
            live = (abs(coords+.5-samples) <= 1.1).all(1)
            mask[coords[live, 1], coords[live, 0]] = True
    return mask


def finish(body, color, normal):
    """Modify only the two hand islands of the 2240 x 1136 Body atlas."""
    if any(m.size != SIZE or m.mode != 'RGB' for m in (color, normal)):
        raise ValueError('Unexpected Kasper nail atlas')
    uv = body['uv']*SIZE
    tri = body['triangles']
    maps = [np.array(color), np.array(normal)]
    for side, hand, _, rect, _ in CHARTS:
        if not hand:
            continue
        x0, y0, x1, y1 = rect
        active = _arm(body) & (body['positions'][:, 0]*side > 0.) & (uv[:, 0] < 410.)
        ids = range(5) if side < 0 else range(5, 10)
        for i in ids:
            if max(_BEDS[i][0]) >= len(active) or not active[list(_BEDS[i][0])].all():
                raise ValueError('Missing nail vertices')
        other = uv[tri[~active[tri].all(1)]]
        if ((other.min(1) < [x1, y1]).all(1) & (other.max(1) > [x0, y0]).all(1)).any():
            raise ValueError('Foreign chart in nail atlas')
        faces = tri[active[tri].all(1)]
        xyz = chart_positions(body, faces, rect)*1000.
        visible = (xyz[:, :, 1] > 0.) & ~_guard(uv-[x0, y0], faces, xyz.shape[:2])
        pitch = [np.maximum(.60, np.linalg.norm(np.gradient(xyz, axis=k), axis=2))
                 for k in (1, 0)]
        for i in ids:
            centre, basis, ring, radius, joint = _frame(uv, i)
            u, v = np.floor(centre).astype(int)
            ys, xs = slice(max(y0, v-26), min(y1, v+27)), slice(max(x0, u-26), min(x1, u+27))
            region = (slice(ys.start-y0, ys.stop-y0), slice(xs.start-x0, xs.stop-x0))
            grid = np.stack(np.mgrid[ys, xs][::-1], axis=2)+.5
            rgb, n = (m[ys, xs] for m in maps)
            # A little fingernail spans just seven texels. Average the
            # keratin edge and cuticle over the pixel before taking slopes.
            samples = [_tissue(rgb, (grid-centre+[x, y])@basis, ring, radius, joint, i)
                       for x in (-.25, .25) for y in (-.25, .25)]
            out, height = (np.mean(layer, axis=0) for layer in zip(*samples))
            dy, dx = np.gradient(height)
            slopes = np.stack((-dx/pitch[0][region], dy/pitch[1][region]), axis=2)
            live = visible[region] & ((abs(height) > 1.e-4) | (np.abs(slopes).max(2) > .001))
            rgb[live] = np.clip(np.rint(out[live]), 0., 255.)
            # OpenGL: V points down in the image, tangent Y points up.
            tangent = n[live].astype(float)/127.5-1.
            tangent[:, :2] += slopes[live]
            tangent /= np.linalg.norm(tangent, axis=1, keepdims=True)
            n[live] = np.rint(127.5*(1.+tangent))
    return tuple(Image.fromarray(m) for m in maps)
