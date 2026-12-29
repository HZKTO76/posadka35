"""Kasper's brushed flannel trousers. Paint the standing Body after KasperSkin.finish."""
import numpy as np
from PIL import Image

from KasperCloth import _smooth as ease, chart_positions
from KasperSkin import SIZE, _bleed

_BOX = (932, 586, 1628, 1098)


def _seams(body, faces):
    # Match the two edges by welded positions. Some coincident edges at
    # the fly already occupy identical texels and need no extra work.
    e = np.stack((faces.ravel(), np.roll(faces, 1, axis=1).ravel()), axis=1)
    edges, count = np.unique(np.sort(e, axis=1), axis=0, return_counts=True)
    rim = edges[count == 1]
    weld = np.unique(body['positions'], axis=0, return_inverse=True)[1].ravel()
    rim = np.take_along_axis(rim, np.argsort(weld[rim]), axis=1)
    _, group, count = np.unique(weld[rim], axis=0, return_inverse=True, return_counts=True)
    paired = rim[np.argsort(group.ravel())[np.repeat(count == 2, count)]].reshape(-1, 2, 2)
    uv = body['uv'][paired]*SIZE
    return uv[np.abs(uv[:, 0]-uv[:, 1]).max((1, 2)) > 1.]


def _grain(seams, cols, rows, points):
    # Each chart opens down the inseam. Follow the changing width of its
    # cut at every row, carrying nine repeats around each thigh. The legs
    # are mirrored in U. Do not classify them by X near the crotch.
    x, y, z = points.T
    u, v = cols+.5+_BOX[0], rows+.5+_BOX[1]
    cloth = np.zeros(len(u))
    for side, cuts in ((1, (932, 1100, 1280)), (-1, (1628, 1440, 1280))):
        ids = side*(1280-u) > 0.
        edges = []
        for a, b in zip(cuts, cuts[1:]):
            q = seams.reshape(-1, 2)
            q = q[(q[:, 0] > min(a, b)) & (q[:, 0] < max(a, b))]
            if not len(q):
                raise ValueError('Missing trouser seam')
            s, t = q[np.argsort(q[:, 1])].T
            # Keep the boundary pinned but soften the short return at
            # the crotch before it crosses the front of the leg.
            edge = np.interp(v[ids], t, s)
            avg = sum(np.interp(v[ids]+d, t, s) for d in range(-48, 49, 8))/13.
            edges.append(edge+(avg-edge)*ease(0., 60., abs(u[ids]-edge)))
        cloth[ids] = (u[ids]-edges[0])/(edges[1]-edges[0])
    # The two flat patterns have different waist angles. Blend the
    # unstrained weft back to the same physical height at the seam.
    arc = ease(0., .21, np.minimum(cloth, 1.-cloth))
    drop = np.where(u < 1280., 0., 24.*(1.-cloth))
    rest = 991.-1.92*(v+drop-610.)
    weft = y + .46*arc*(rest-y)
    weft += 4.*np.sin(.009*y+.015*z)+.034*abs(x)
    return 9.*cloth, weft/76.


def _check(phase):
    # Broad charcoal set, a lighter selvedge thread, then a narrow
    # muted red overcheck in the warm grey field. Filter the fine stripe
    # over the actual pixel pitch (~2 to 3 mm) to avoid a dotted line.
    d = abs((phase+.5) % 1.-.5)
    band = ease(.216, .169, d) - .20*np.exp(-((d-.129)/.026)**2)
    line = np.exp(-((d-.44)/.035)**2)
    return band, line


def _join(seams, patch):
    # Fit both bilinear samples at each edge to a common value. Do not
    # average normals across charts with different tangent frames.
    t = np.linspace(0., 1., 41)
    a, b = seams.transpose(2, 0, 1, 3)
    uv = (a[:, None]+t[:, None, None]*(b-a)[:, None]).reshape(-1, 2, 2)-_BOX[:2]-.5
    base = np.floor(uv).astype(int)
    u, v = (uv-base).transpose(2, 0, 1)
    w = patch.shape[1]
    index = (base[:, :, 1]*w+base[:, :, 0])[:, :, None]+[0, 1, w, w+1]
    weights = np.stack(((1-u)*(1-v), u*(1-v), (1-u)*v, u*v), axis=2)
    ids, compact = np.unique(index, return_inverse=True)
    compact = compact.reshape(index.shape)
    total = np.bincount(compact.ravel(), weights.ravel())
    table = patch.reshape(-1, 6)
    rgb = table[ids, :3].astype(float)
    for _ in range(42):
        samples = (weights[..., None]*rgb[compact]).sum(2)
        diff = samples.mean(1, keepdims=True)-samples
        change = np.zeros_like(rgb)
        np.add.at(change, compact, diff[:, :, None]*weights[..., None])
        rgb += 1.34*change/np.maximum(.001, total[:, None])
    table[ids, :3] = np.clip(np.rint(rgb), 0, 255)
    n = table[ids, 3:]/127.5-1.
    n[:, :2] *= 1.-.8*ease(0., 2., total[:, None])
    table[ids, 3:] = np.rint(127.5*(1.+n/np.linalg.norm(n, axis=1, keepdims=True)))


def finish(body, color, normal):
    """Preserve all skin, shirt and shoe islands. RGB in, RGB out."""
    if any(im.mode != 'RGB' or im.size != SIZE for im in (color, normal)):
        raise ValueError('Unexpected flannel atlas')
    x0, y0, x1, y1 = _BOX
    pants = (body['kind'] == 1) & (body['uv'][:, 1] >= .515)
    tri = body['triangles']
    if (pants[tri].any(1) != pants[tri].all(1)).any() or not pants.any():
        raise ValueError('Unexpected trouser topology')
    other = body['uv'][tri[~pants[tri[:, 0]]]]*SIZE
    if (((other.min(1) < [x1, y1]).all(1)) & ((other.max(1) > [x0, y0]).all(1))).any():
        raise ValueError('Foreign chart in flannel atlas')
    faces = tri[pants[tri[:, 0]]]
    seams = _seams(body, faces)
    xyz = chart_positions(body, faces, _BOX)*1000.
    live = xyz[:, :, 1] > 0.
    rows, cols = np.nonzero(live)
    points = xyz[live]
    _, y, z = points.T
    s, t = _grain(seams, cols, rows, points)
    warp, stripe = _check(s)
    weft, tracer = _check(t)
    rng = np.random.default_rng(35497)
    h, w = live.shape

    def fuzz(dx, dy):
        field = rng.standard_normal((h//dy, w//dx)).astype('f4')
        return np.asarray(Image.fromarray(field).resize((w, h), Image.Resampling.BICUBIC))[live]

    # Short brushed fibre tufts and bands of slightly uneven yarn.
    slub = fuzz(2, 10)+fuzz(9, 2)
    nap = fuzz(1, 1)
    wash = fuzz(25, 21)
    twill = np.sin(1.96*cols+1.27*rows+.47*wash)
    weave = .5*(warp+weft)+.053*(warp-weft)*twill
    rgb = [187., 178., 159.]-weave[:, None]*[132., 127., 112.]
    rgb -= np.maximum(stripe, tracer)[:, None]*[41., 62., 55.]
    # Preserve the double-stitched outseam and wear in the previous pass.
    seam = np.asarray(color)[rows+y0, cols+x0, 0].astype(float)
    wear = np.clip(seam-35., -9., 12.)
    knee = ease(22., 91., z)*np.exp(-((y-476.)/94.)**2)
    rgb += (3.3*slub+4.2*nap+3.*wash+1.6*twill+.62*wear+5.*knee)[:, None]
    height = np.zeros_like(live, dtype='f4')
    height[live] = .068*slub+.065*nap+.032*twill+.043*weave
    n = np.asarray(normal)[rows+y0, cols+x0].astype(float)/127.5-1.
    # Tangent-space green stays Y up until UE import. Use the true texel
    # span along each chart to scale the relief across compressed folds.
    for axis, channel, sign in ((1, 0, -1.), (0, 1, 1.)):
        span = np.linalg.norm(np.gradient(xyz, axis=axis), axis=2)
        ok = np.roll(live, 1, axis) & np.roll(live, -1, axis)
        slope = np.gradient(height, axis=axis)/np.maximum(1., span)
        n[:, channel] += sign*(ok*slope)[live]*ease(.78, .92, n[:, 2])
    n /= np.linalg.norm(n, axis=1, keepdims=True)
    patch = np.zeros((h, w, 6), 'u1')
    patch[live] = np.clip(np.rint(np.column_stack((rgb, 127.5*(1.+n)))), 0., 255.)
    _bleed(patch, live, count=7)
    _join(seams, patch)
    base, relief = np.array(color), np.array(normal)
    base[y0:y1, x0:x1][live] = patch[live, :3]
    relief[y0:y1, x0:x1][live] = patch[live, 3:]
    return Image.fromarray(base), Image.fromarray(relief)
